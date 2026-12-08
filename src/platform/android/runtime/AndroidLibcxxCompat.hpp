#ifndef HELENGINE_ANDROID_LIBCXX_COMPAT_HPP
#define HELENGINE_ANDROID_LIBCXX_COMPAT_HPP

// NDK r27 ships libc++ 18, which lacks std::atomic_ref (libc++ 19) and the floating-point
// std::from_chars overloads (libc++ 20). Generated HelEngine runtime headers use both. This
// header is force-included into Android C++ translation units and supplies minimal,
// standard-shaped replacements only while the selected libc++ is missing them.

#include <atomic>
#include <cerrno>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <string>
#include <system_error>
#include <type_traits>

#if defined(_LIBCPP_VERSION) && !defined(__cpp_lib_atomic_ref)
namespace std {
    /// Minimal atomic_ref over the compiler's __atomic builtins (Interlocked needs fetch_add/fetch_sub/CAS).
    template <class T>
    class atomic_ref {
        static_assert(std::is_trivially_copyable_v<T>, "atomic_ref requires a trivially copyable type.");
        T* ptr_;
        static constexpr int order(memory_order o) noexcept { return static_cast<int>(o); }
        static constexpr int failure_order(memory_order o) noexcept {
            return o == memory_order_acq_rel ? __ATOMIC_ACQUIRE : (o == memory_order_release ? __ATOMIC_RELAXED : static_cast<int>(o));
        }
    public:
        using value_type = T;
        explicit atomic_ref(T& obj) noexcept : ptr_(std::addressof(obj)) {}
        atomic_ref(const atomic_ref&) noexcept = default;
        atomic_ref& operator=(const atomic_ref&) = delete;
        T load(memory_order o = memory_order_seq_cst) const noexcept { T r; __atomic_load(ptr_, &r, order(o)); return r; }
        void store(T v, memory_order o = memory_order_seq_cst) const noexcept { __atomic_store(ptr_, &v, order(o)); }
        T exchange(T v, memory_order o = memory_order_seq_cst) const noexcept { T r; __atomic_exchange(ptr_, &v, &r, order(o)); return r; }
        bool compare_exchange_strong(T& expected, T desired, memory_order o = memory_order_seq_cst) const noexcept {
            return __atomic_compare_exchange(ptr_, &expected, &desired, false, order(o), failure_order(o));
        }
        bool compare_exchange_weak(T& expected, T desired, memory_order o = memory_order_seq_cst) const noexcept {
            return __atomic_compare_exchange(ptr_, &expected, &desired, true, order(o), failure_order(o));
        }
        template <class U = T, class = enable_if_t<is_integral_v<U> || is_pointer_v<U>>>
        T fetch_add(conditional_t<is_pointer_v<U>, ptrdiff_t, U> v, memory_order o = memory_order_seq_cst) const noexcept {
            if constexpr (is_pointer_v<U>) return __atomic_fetch_add(ptr_, v * static_cast<ptrdiff_t>(sizeof(*declval<U>())), order(o));
            else return __atomic_fetch_add(ptr_, v, order(o));
        }
        template <class U = T, class = enable_if_t<is_integral_v<U> || is_pointer_v<U>>>
        T fetch_sub(conditional_t<is_pointer_v<U>, ptrdiff_t, U> v, memory_order o = memory_order_seq_cst) const noexcept {
            if constexpr (is_pointer_v<U>) return __atomic_fetch_sub(ptr_, v * static_cast<ptrdiff_t>(sizeof(*declval<U>())), order(o));
            else return __atomic_fetch_sub(ptr_, v, order(o));
        }
    };
}
#endif

#if defined(_LIBCPP_VERSION) && _LIBCPP_VERSION < 200000
namespace helengine_android_compat {
    inline bool is_digit(char c) noexcept { return c >= '0' && c <= '9'; }
    inline bool iequal(const char* p, const char* last, const char* word) noexcept {
        for (; *word; ++p, ++word) {
            if (p == last) return false;
            char c = *p;
            if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
            if (c != *word) return false;
        }
        return true;
    }

    /// Scans the chars_format::general grammar ([-] digits [. digits] [e [+-] digits], or inf/infinity/nan)
    /// and converts it with bionic strtod, which is locale independent and correctly rounded.
    template <class F>
    std::from_chars_result from_chars_float(const char* first, const char* last, F& value) noexcept {
        const char* p = first;
        if (p != last && *p == '-') ++p;
        const char* end = nullptr;
        if (p != last && (*p == 'i' || *p == 'I' || *p == 'n' || *p == 'N')) {
            if (iequal(p, last, "infinity")) end = p + 8;
            else if (iequal(p, last, "inf")) end = p + 3;
            else if (iequal(p, last, "nan")) {
                end = p + 3;
                if (end != last && *end == '(') {
                    const char* q = end + 1;
                    while (q != last && (is_digit(*q) || (*q >= 'a' && *q <= 'z') || (*q >= 'A' && *q <= 'Z') || *q == '_')) ++q;
                    if (q != last && *q == ')') end = q + 1;
                }
            }
            if (!end) return {first, std::errc::invalid_argument};
        } else {
            std::size_t digits = 0;
            while (p != last && is_digit(*p)) { ++p; ++digits; }
            if (p != last && *p == '.') { ++p; while (p != last && is_digit(*p)) { ++p; ++digits; } }
            if (digits == 0) return {first, std::errc::invalid_argument};
            end = p;
            if (p != last && (*p == 'e' || *p == 'E')) {
                const char* q = p + 1;
                if (q != last && (*q == '+' || *q == '-')) ++q;
                if (q != last && is_digit(*q)) { while (q != last && is_digit(*q)) ++q; end = q; }
            }
        }
        std::string text(first, end);
        const int savedErrno = errno;
        errno = 0;
        char* parsedEnd = nullptr;
        F parsed;
        if constexpr (std::is_same_v<F, float>) parsed = std::strtof(text.c_str(), &parsedEnd);
        else if constexpr (std::is_same_v<F, double>) parsed = std::strtod(text.c_str(), &parsedEnd);
        else parsed = std::strtold(text.c_str(), &parsedEnd);
        const int conversionErrno = errno;
        errno = savedErrno;
        if (parsedEnd != text.c_str() + text.size()) return {first, std::errc::invalid_argument};
        if (conversionErrno == ERANGE && (parsed == 0 || std::isinf(parsed))) return {end, std::errc::result_out_of_range};
        value = parsed;
        return {end, std::errc{}};
    }
}

namespace std {
    inline from_chars_result from_chars(const char* first, const char* last, float& value, chars_format fmt = chars_format::general) noexcept {
        if (fmt != chars_format::general) return {first, errc::invalid_argument};
        return helengine_android_compat::from_chars_float(first, last, value);
    }
    inline from_chars_result from_chars(const char* first, const char* last, double& value, chars_format fmt = chars_format::general) noexcept {
        if (fmt != chars_format::general) return {first, errc::invalid_argument};
        return helengine_android_compat::from_chars_float(first, last, value);
    }
    inline from_chars_result from_chars(const char* first, const char* last, long double& value, chars_format fmt = chars_format::general) noexcept {
        if (fmt != chars_format::general) return {first, errc::invalid_argument};
        return helengine_android_compat::from_chars_float(first, last, value);
    }
}
#endif

#endif
