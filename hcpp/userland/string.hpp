#pragma once

// Userland string over the channel heap - no libc anywhere.
// Value semantics with deep copy; memory comes from allocate/release.

#include "../types.hpp"
#include "heap.hpp"

namespace hcpp::userland {

    class string {
    public:
        string() : data_(nullptr), size_(0) {}
        explicit string(const char* text) {
            size_ = 0;
            if (text != nullptr) {
                while (text[size_] != 0) ++size_;
            }
            if (size_ == 0) {
                data_ = nullptr;
                return;
            }
            data_ = static_cast<char*>(allocate(size_ + 1));
            for (size_t i = 0; i < size_; ++i) data_[i] = text[i];
            data_[size_] = 0;
        }
        string(const string& other) : string(other.data_) {}
        string(string&& other) : data_(other.data_), size_(other.size_) {
            other.data_ = nullptr;
            other.size_ = 0;
        }
        ~string() {
            if (data_ != nullptr) release(data_);
        }

        string& operator=(const string& other) {
            if (this == &other) return *this;
            if (data_ != nullptr) release(data_);
            data_ = nullptr;
            size_ = 0;
            if (other.data_ != nullptr) {
                size_ = other.size_;
                data_ = static_cast<char*>(allocate(size_ + 1));
                for (size_t i = 0; i < size_; ++i) data_[i] = other.data_[i];
                data_[size_] = 0;
            }
            return *this;
        }

        const char* c_str() const { return data_ != nullptr ? data_ : ""; }
        size_t size() const { return size_; }

        void append(char c) {
            char* fresh = static_cast<char*>(allocate(size_ + 2));
            for (size_t i = 0; i < size_; ++i) fresh[i] = data_[i];
            fresh[size_] = c;
            fresh[size_ + 1] = 0;
            if (data_ != nullptr) release(data_);
            data_ = fresh;
            ++size_;
        }

        bool equals(const char* text) const {
            const char* a = c_str();
            if (text == nullptr) return a[0] == 0;
            size_t i = 0;
            while (a[i] != 0 && text[i] != 0 && a[i] == text[i]) ++i;
            return a[i] == text[i];
        }

    private:
        char* data_;
        size_t size_;
    };

    template <typename T>
    class vector {
    public:
        vector() : items_(nullptr), size_(0), capacity_(0) {}
        ~vector() {
            if (items_ != nullptr) release(items_);
        }

        void push(const T& value) {
            if (size_ == capacity_) {
                const size_t fresh_capacity = capacity_ == 0 ? 4 : capacity_ * 2;
                auto* fresh = static_cast<T*>(allocate(fresh_capacity * sizeof(T)));
                for (size_t i = 0; i < size_; ++i) fresh[i] = items_[i];
                if (items_ != nullptr) release(items_);
                items_ = fresh;
                capacity_ = fresh_capacity;
            }
            items_[size_++] = value;
        }

        T& operator[](size_t index) { return items_[index]; }
        const T& operator[](size_t index) const { return items_[index]; }
        size_t size() const { return size_; }

    private:
        T* items_;
        size_t size_;
        size_t capacity_;
    };

}  // namespace hcpp::userland
