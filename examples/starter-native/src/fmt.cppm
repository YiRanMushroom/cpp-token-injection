native target module;

#include <format>
#include <gtl/native>
#include <meta>
#include <string>

export native target module fmt;

@gtl::native_eval
export std::string c_fmt_impl(std::string fmt, auto... args) {
    return std::vformat(fmt, std::make_format_args(args...));
}

template <typename T> struct translate_fmt_arg_impl {
    using type = T;
};

template <> struct translate_fmt_arg_impl<const char *> {
    using type = std::string;
};

export template <typename... Args>
consteval std::string c_fmt(const char *fmt, const Args &...args) {
    return c_fmt_impl(
        std::string(fmt),
        static_cast<translate_fmt_arg_impl<std::remove_cvref_t<Args>>::type>(
            args)...);
}

export consteval std::meta::token_sequence
fmt_macro_impl(std::meta::token_sequence rec, std::meta::token_sequence args) {
    return ^^{
        [&] {
            if consteval {
                return c_fmt(\(args));
            } else {
                return std::format(\(args));
            }
        }()
    };
}

export consteval fmt!(const char* fmt, auto ...args) = fmt_macro_impl;