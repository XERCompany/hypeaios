#pragma once

// hjsapi — proprietary embedder API over the HypeAIJS engine.
//
// Maps the proprietary embedder concepts onto the freestanding kernel
// engine (hjs.h): Context/Heap/Value/Global/HandleScope(Scope)/
// Checker/Utf8String. No JIT, no GC; handles are
// arena-owned and scopes only bound handle bookkeeping, so a script
// can never leak kernel memory. Everything stays in kernel/hypejs.

#include "hcpp/types.hpp"
#include "kernel/hypejs/hjs.h"
#include "kernel/hypejs/hjs_int.h"  // embedder layer is engine-internal

namespace hype::hjs::api {

    class Context;
    template <typename T>
    class Global;

    // ---- Value ---------------------------------------------------------------
    // Thin embedder wrapper over the engine's tagged HjsValue. Copyable,
    // cheap, valid while its context arena lives (or while a Global
    // holds it — same lifetime here because the arena owns everything).
    class Value {
       public:
        Value() noexcept : raw_(HjsValue::undefined()) {}
        explicit Value(HjsValue raw) noexcept : raw_(raw) {}

        bool is_undefined() const noexcept { return raw_.type == HJS_UNDEFINED; }
        bool is_null() const noexcept { return raw_.type == HJS_NULL; }
        bool is_boolean() const noexcept { return raw_.type == HJS_BOOL; }
        bool is_number() const noexcept { return raw_.type == HJS_NUMBER; }
        bool is_string() const noexcept { return raw_.type == HJS_STRING; }
        bool is_object() const noexcept { return raw_.type == HJS_OBJECT; }
        bool is_array() const noexcept { return raw_.type == HJS_ARRAY; }
        bool is_function() const noexcept {
            return raw_.type == HJS_FUNCTION || raw_.type == HJS_NATIVE || raw_.type == HJS_BOUND;
        }

        double to_number() const noexcept { return hjs_to_number(raw_); }
        bool to_bool() const noexcept { return hjs_to_bool(raw_); }
        const char* type_name() const noexcept { return hjs_type_name(raw_); }

        HjsValue raw() const noexcept { return raw_; }

       private:
        HjsValue raw_;
    };

    // ---- Utf8String ------------------------------------------------------------
    // String materialization: materializes a value as UTF-8 into
    // an owned fixed buffer; the string dies with the object.
    class Utf8String {
       public:
        static constexpr hcpp::u32 capacity = 256;

        Utf8String() noexcept : length_(0) { data_[0] = '\0'; }
        Utf8String(Context& ctx, const Value& v) noexcept;

        const char* c_str() const noexcept { return data_; }
        hcpp::u32 length() const noexcept { return length_; }

       private:
        char data_[capacity];
        hcpp::u32 length_;
    };

    // ---- HandleScope (the "Scope" concept) --------------------------------------
    // HandleScope: values created inside a scope are
    // bookkeeping-tracked so embedders can audit handle discipline;
    // memory itself stays arena-owned. Fixed slots, no heap churn.
    class HandleScope {
       public:
        static constexpr hcpp::u32 max_handles = 32;

        HandleScope() noexcept = default;
        ~HandleScope() noexcept { count_ = 0; }

        Value track(HjsValue raw) noexcept {
            if (count_ < max_handles) handles_[count_++] = raw;
            return Value(raw);
        }
        hcpp::u32 handle_count() const noexcept { return count_; }

        HandleScope(const HandleScope&) = delete;
        HandleScope& operator=(const HandleScope&) = delete;

       private:
        HjsValue handles_[max_handles];
        hcpp::u32 count_ = 0;
    };
    using Scope = HandleScope;

    // ---- Heap -------------------------------------------------------------------
    // Embedder view of the context arena: usage/capacity/pressure. The
    // engine arena is bump-allocated and released whole, so "collect"
    // is meaningless — Heap instead reports truthfully and lets the
    // embedder bound future allocations by watching pressure.
    class Heap {
       public:
        hcpp::u32 used_bytes() const noexcept { return used_; }
        hcpp::u32 capacity_bytes() const noexcept { return capacity_; }
        hcpp::u32 usage_percent() const noexcept {
            return capacity_ == 0 ? 0 : (used_ * 100) / capacity_;
        }
        bool near_exhaustion() const noexcept { return usage_percent() >= 90; }

       private:
        friend class Context;
        hcpp::u32 used_ = 0;
        hcpp::u32 capacity_ = 0;
    };

    // ---- Context ------------------------------------------------------------------
    // Owns the engine context. Isolate+context fused in one owner — in the kernel
    // there is exactly one isolate per arena, so the split would be
    // ceremony.
    class Context {
       public:
        explicit Context(hcpp::u32 arena_bytes = hjs_arena_default) noexcept {
            ctx_ = hjs_create(arena_bytes);
            heap_.capacity_ = arena_bytes;
        }
        ~Context() noexcept {
            if (ctx_ != nullptr) hjs_destroy(ctx_);
        }

        bool valid() const noexcept { return ctx_ != nullptr; }
        const Heap& heap() noexcept {
            heap_.used_ = ctx_ != nullptr ? hjs_arena_used(ctx_) : 0;
            return heap_;
        }

        // Parse + run source inside a fresh HandleScope; the embedder
        // receives the completion value as a scoped Value.
        Value eval(const char* source, Scope& scope, bool* ok_out = nullptr) noexcept;
        HjsResult eval_raw(const char* source) noexcept {
            return ctx_ != nullptr ? hjs_eval(ctx_, source) : HjsResult{};
        }

        // globalThis access analog: call a global function by name.
        HjsResult call(const char* name, const HjsValue* args = nullptr, hcpp::u32 argc = 0) noexcept {
            return ctx_ != nullptr ? hjs_call(ctx_, name, args, argc) : HjsResult{};
        }

        bool register_native(const char* name, HjsNativeFn fn) noexcept {
            return ctx_ != nullptr && hjs_register_native(ctx_, name, fn);
        }

        hjs_context* raw() noexcept { return ctx_; }

        Context(const Context&) = delete;
        Context& operator=(const Context&) = delete;

       private:
        hjs_context* ctx_ = nullptr;
        Heap heap_;
    };

    // ---- Global ---------------------------------------------------------------
    // Persistent embedder reference: a long-lived embedder reference.
    // The arena owns memory regardless; Global exists so embedders can
    // hold values across scopes explicitly and Reset() them early.
    template <typename T>
    class Global {
       public:
        Global() noexcept = default;
        explicit Global(const T& v) noexcept : value_(v), live_(true) {}

        T get() const noexcept { return value_; }
        bool is_empty() const noexcept { return !live_; }
        void reset() noexcept {
            value_ = T{};
            live_ = false;
        }

       private:
        T value_{};
        bool live_ = false;
    };

    // ---- Object ----------------------------------------------------------------
    // Property access on object values, walking the engine's property
    // table through the same internal helpers the builtins use.
    class Object {
       public:
        explicit Object(const Value& v) noexcept : raw_(v.raw()) {}
        bool valid() const noexcept { return raw_.type == HJS_OBJECT; }
        // undefined when the key is absent or the value is no object.
        Value get(Context& ctx, const char* key) const noexcept;
        bool set(Context& ctx, const char* key, const Value& v) noexcept;
        hcpp::u32 property_count() const noexcept;
        HjsValue raw() const noexcept { return raw_; }

       private:
        HjsValue raw_;
    };

    // ---- Array -----------------------------------------------------------------
    class Array {
       public:
        explicit Array(const Value& v) noexcept : raw_(v.raw()) {}
        bool valid() const noexcept { return raw_.type == HJS_ARRAY; }
        hcpp::u32 length() const noexcept {
            return valid() ? raw_.u.arr->len : 0;
        }
        Value at(hcpp::u32 index) const noexcept {
            if (!valid() || index >= raw_.u.arr->len) return Value();
            return Value(raw_.u.arr->items[index]);
        }
        bool push(Context& ctx, const Value& v) noexcept;
        HjsValue raw() const noexcept { return raw_; }

       private:
        HjsValue raw_;
    };

    // ---- Checker ---------------------------------------------------------------
    // Static source validation with zero execution: the probe context
    // feeds the recursive-descent parser directly, so no script code
    // ever runs — no side effects, no globals, in any context.
    class Checker {
       public:
        struct Report {
            bool syntax_ok;
            char error[96];
        };

        static Report syntax_check(const char* source) noexcept;
        // Cheap lexical sanity used before probing: balanced braces and
        // no NUL-in-source truncation.
        static bool lexically_balanced(const char* source) noexcept;
    };

    bool hjsapi_selftest() noexcept;

}  // namespace hype::hjs::api
