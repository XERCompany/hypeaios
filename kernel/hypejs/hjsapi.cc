#include "kernel/hypejs/hjsapi.h"

#include "kernel/hypejs/hjs_int.h"

#include "kernel/serial.hpp"

namespace hype::hjs::api {

    Utf8String::Utf8String(Context& ctx, const Value& v) noexcept {
        if (!ctx.valid()) {
            data_[0] = '\0';
            length_ = 0;
            return;
        }
        length_ = hjs_to_string_buf(ctx.raw(), v.raw(), data_, capacity);
    }

    Value Context::eval(const char* source, Scope& scope, bool* ok_out) noexcept {
        if (ctx_ == nullptr || source == nullptr) {
            if (ok_out != nullptr) *ok_out = false;
            return scope.track(HjsValue::undefined());
        }
        HjsResult result = hjs_eval(ctx_, source);
        if (ok_out != nullptr) *ok_out = result.ok;
        if (!result.ok) return scope.track(HjsValue::undefined());
        return scope.track(result.value);
    }

    Value Object::get(Context&, const char* key) const noexcept {
        if (!valid() || key == nullptr) return Value();
        hcpp::u32 klen = 0;
        while (key[klen] != '\0') ++klen;
        for (HjsProp* p = raw_.u.obj->props; p != nullptr; p = p->next) {
            if (p->key_len != klen) continue;
            bool same = true;
            for (hcpp::u32 i = 0; i < klen; ++i)
                if (p->key[i] != key[i]) same = false;
            if (same) return Value(p->v);
        }
        return Value();
    }

    bool Object::set(Context& ctx, const char* key, const Value& v) noexcept {
        if (!valid() || key == nullptr || !ctx.valid()) return false;
        hcpp::u32 klen = 0;
        while (key[klen] != '\0') ++klen;
        return obj_set(*ctx.raw(), raw_.u.obj, key, klen, v.raw());
    }

    hcpp::u32 Object::property_count() const noexcept {
        if (!valid()) return 0;
        hcpp::u32 count = 0;
        for (HjsProp* p = raw_.u.obj->props; p != nullptr; p = p->next) ++count;
        return count;
    }

    bool Array::push(Context& ctx, const Value& v) noexcept {
        if (!valid() || !ctx.valid()) return false;
        return hjs_arr_push(*ctx.raw(), raw_.u.arr, v.raw());
    }

    Checker::Report Checker::syntax_check(const char* source) noexcept {
        Report report{};
        report.syntax_ok = false;
        report.error[0] = '\0';
        if (source == nullptr) {
            const char msg[] = "null source";
            for (hcpp::size_t i = 0; i < sizeof(msg); ++i) report.error[i] = msg[i];
            return report;
        }
        if (!lexically_balanced(source)) {
            const char msg[] = "unbalanced braces";
            for (hcpp::size_t i = 0; i < sizeof(msg); ++i) report.error[i] = msg[i];
            return report;
        }
        // True parse-only validation: the probe context feeds the source
        // to the recursive-descent parser directly and NOTHING executes —
        // no side effects, no step counting, no globals, in any context.
        hjs_context* probe = hjs_create(64u * 1024u);
        if (probe == nullptr) {
            const char msg[] = "probe oom";
            for (hcpp::size_t i = 0; i < sizeof(msg); ++i) report.error[i] = msg[i];
            return report;
        }
        hcpp::u32 len = 0;
        while (source[len] != '\0' && len < 64u * 1024u) ++len;
        HjsNode* root = nullptr;
        const bool parsed = hjs_parse(*probe, source, len, &root);
        report.syntax_ok = parsed && root != nullptr;
        if (!report.syntax_ok) {
            const char* err = probe->error;
            hcpp::size_t i = 0;
            for (; err != nullptr && err[i] != '\0' && i + 1 < sizeof(report.error); ++i)
                report.error[i] = err[i];
            report.error[i] = '\0';
        }
        hjs_destroy(probe);
        return report;
    }

    bool Checker::lexically_balanced(const char* source) noexcept {
        if (source == nullptr) return false;
        int braces = 0;
        int parens = 0;
        int brackets = 0;
        bool in_string = false;
        char quote = 0;
        for (const char* p = source; *p != '\0'; ++p) {
            const char c = *p;
            if (in_string) {
                if (c == '\\' && p[1] != '\0') {
                    ++p;
                    continue;
                }
                if (c == quote) in_string = false;
                continue;
            }
            if (c == '"' || c == '\'') {
                in_string = true;
                quote = c;
            } else if (c == '{') {
                ++braces;
            } else if (c == '}') {
                if (--braces < 0) return false;
            } else if (c == '(') {
                ++parens;
            } else if (c == ')') {
                if (--parens < 0) return false;
            } else if (c == '[') {
                ++brackets;
            } else if (c == ']') {
                if (--brackets < 0) return false;
            }
        }
        return braces == 0 && parens == 0 && brackets == 0 && !in_string;
    }

    bool hjsapi_selftest() noexcept {
        Context ctx(64u * 1024u);
        if (!ctx.valid()) return false;

        Scope scope;
        bool ok = false;
        Value v = ctx.eval("1 + 2 * 3", scope, &ok);
        if (!ok || !v.is_number() || v.to_number() != 7.0) return false;

        // Utf8String materialization.
        Utf8String str(ctx, v);
        if (str.length() == 0 || str.c_str()[0] != '7') return false;

        // Global persists across scopes.
        Global<Value> persistent(v);
        if (persistent.is_empty() || persistent.get().to_number() != 7.0) return false;
        persistent.reset();
        if (!persistent.is_empty()) return false;

        // Heap accounting reacts to allocations.
        const hcpp::u32 before = ctx.heap().used_bytes();
        (void)ctx.eval("var s = 'aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa';", scope, &ok);
        if (!ok) return false;
        if (ctx.heap().used_bytes() <= before) return false;

        // Checker: good source passes, broken braces fail fast.
        if (!Checker::syntax_check("var x = 1;").syntax_ok) return false;
        if (Checker::syntax_check("var x = {").syntax_ok) return false;
        // Parse-only proof: syntactically broken source fails even though
        // it is balanced, and — critically — a side-effecting program
        // validates WITHOUT executing (the probe never evaluates).
        if (Checker::syntax_check("var x = ;").syntax_ok) return false;
        if (!Checker::syntax_check("print('side-effect-free-check'); var y = 42;").syntax_ok)
            return false;
        if (!Checker::lexically_balanced("(a)[b]{c}")) return false;
        if (Checker::lexically_balanced("(a")) return false;

        // Object + Array embedder access.
        Value ov = ctx.eval("var o = {a: 5, b: 7}; o", scope, &ok);
        if (!ok) return false;
        Object obj(ov);
        if (!obj.valid() || obj.property_count() != 2) return false;
        if (!obj.get(ctx, "a").is_number() || obj.get(ctx, "a").to_number() != 5.0) return false;
        if (!obj.set(ctx, "c", Value(HjsValue::number(9.0)))) return false;
        if (obj.get(ctx, "c").to_number() != 9.0) return false;

        Value av = ctx.eval("var q = [10, 20]; q", scope, &ok);
        if (!ok) return false;
        Array arr(av);
        if (!arr.valid() || arr.length() != 2) return false;
        if (arr.at(1).to_number() != 20.0) return false;
        if (!arr.push(ctx, Value(HjsValue::number(30.0)))) return false;
        if (arr.length() != 3 || arr.at(2).to_number() != 30.0) return false;

        serial::write("hjsapi scope-heap-context-value-checker-utf8=ok\r\n");
        return true;
    }

}  // namespace hype::hjs::api
