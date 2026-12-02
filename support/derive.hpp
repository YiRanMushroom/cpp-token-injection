#pragma once

// Derive-style customization points (compile time; part of token_injection.hpp).
//
//   @ti::hashable struct P { int x; std::string name; };     // std::hash<P> works
//   @ti::formattable struct P { ... };                       // std::format("{}", p) == "P{x: 1, name: a}"
//   template <class T> @ti::hashable struct Box { T v; };    // per instantiation
//
// A decorator annotates its class with a tag ([[=ti::hash_tag{}]], via std::meta::annotate) and injects a hidden
// friend built from the non-static data members (hash, to_string). Generic constrained partial specializations of
// std::hash and std::formatter, enabled by ti::has_annotation<T, tag>, call that friend by argument-dependent
// lookup. The same works by hand: annotate the class [[=ti::hash_tag{}]] and declare friend hash(const C&).
//
// Needs std::meta::annotate (branch annotate) for the decorators; the bridges and has_annotation work without it.

#include <metalib/dual/config.hpp>

#if METALIB_CONSTEVAL
#include <cstddef>
#include <format>
#include <functional>
#include <meta>
#include <metalib/dual/code.hpp>
#include <metalib/handle.hpp>
#include <string>
#include <string_view>
#include <type_traits>

namespace ti {
    /// The class has a hidden friend  std::size_t hash(const C&)  (std::hash<C> calls it).
    struct hash_tag {};
    /// The class has a hidden friend  std::string to_string(const C&)  (std::formatter<C> formats it).
    struct format_tag {};

    namespace detail {
        consteval bool annotated(std::meta::info t, std::meta::info tag) {
            t = std::meta::dealias(t);
            if (!std::meta::is_class_type(t) && !std::meta::is_union_type(t) && !std::meta::is_enum_type(t))
                return false;
            try {
                for (std::meta::info a: std::meta::annotations_of(t)) {
                    if (std::meta::dealias(std::meta::remove_cv(std::meta::type_of(a))) == std::meta::dealias(tag))
                        return true;
                }
            } catch (std::meta::exception const &) {
            }
            return false;
        }
    }

    /// T (a class, union or enumeration) carries an annotation of type Tag.
    template<class T, class Tag>
    concept has_annotation = detail::annotated(^^T, ^^Tag);

    namespace detail {
        // by argument-dependent lookup only: inside std::hash<T>, a plain hash(x) would find the class itself
        template<class T>
        std::size_t adl_hash(const T &x) {
            return hash(x);
        }

        template<class T>
        std::string adl_to_string(const T &x) {
            return to_string(x);
        }

        template<class T>
        std::size_t hash_value(const T &v) {
            return std::hash<std::remove_cvref_t<T>>{}(v);
        }

        constexpr std::size_t hash_combine(std::size_t seed, std::size_t h) {
            return seed ^ (h + 0x9e3779b97f4a7c15ull + (seed << 6) + (seed >> 2));
        }

        // std::meta::annotate (branch annotate), found through the using-directive when it exists
        namespace meta_probe {
            using namespace std::meta;

            template<class I>
            consteval bool annotate_entity(I entity, I value) {
                if constexpr (requires { annotate(entity, value); }) {
                    annotate(entity, value);
                    return true;
                } else {
                    return false;
                }
            }
        }

        consteval void annotate(std::meta::info cls, std::meta::info value, std::string_view decorator) {
            if (!meta_probe::annotate_entity(cls, value))
                throw std::meta::exception(std::string(decorator) + ": needs std::meta::annotate", cls);
        }

        consteval std::string quoted(std::string_view text) {
            std::string r = "\"";
            for (char c: text) {
                if (c == '"' || c == '\\') r += '\\';
                r += c;
            }
            return r + "\"";
        }
    }

    /// @ti::hashable on a class: annotate it hash_tag and inject  friend std::size_t hash(const C&) noexcept,
    /// combining std::hash of every non-static data member.
    consteval void hashable(std::meta::info r) {
        metalib::class_type cls = metalib::make_reflection<metalib::class_type>(r);
        detail::annotate(r, std::meta::reflect_constant(hash_tag{}), "ti::hashable");
        metalib::code out;
        out << "friend std::size_t hash(const " << cls << "& x) { std::size_t h = 0;";
        for (metalib::data_member m: cls.get_members<metalib::data_member>(std::meta::access_context::unchecked()))
            out << " h = ::ti::detail::hash_combine(h, ::ti::detail::hash_value(x." << m << "));";
        out << " return h; }";
        std::meta::queue_injection(r, out.tokens());
    }

    /// @ti::formattable on a class: annotate it format_tag and inject  friend std::string to_string(const C&),
    /// "Name{member: value, ...}" with std::format("{}") of each non-static data member.
    consteval void formattable(std::meta::info r) {
        metalib::class_type cls = metalib::make_reflection<metalib::class_type>(r);
        detail::annotate(r, std::meta::reflect_constant(format_tag{}), "ti::formattable");
        metalib::code out;
        out << "friend std::string to_string(const " << cls << "& x) { std::string s = "
            << detail::quoted(std::string(std::meta::display_string_of(r)) + "{") << ";";
        bool first = true;
        for (metalib::data_member m: cls.get_members<metalib::data_member>(std::meta::access_context::unchecked())) {
            out << " s += " << detail::quoted((first ? "" : ", ") + std::string(m.get_identifier()) + ": ") << ";";
            out << " s += std::format(\"{}\", x." << m << ");";
            first = false;
        }
        out << " s += \"}\"; return s; }";
        std::meta::queue_injection(r, out.tokens());
    }
}

/// std::hash of a class annotated ti::hash_tag: its hidden friend hash.
template<class T>
    requires ti::has_annotation<T, ti::hash_tag>
struct std::hash<T> {
    std::size_t operator()(const T &x) const { return ti::detail::adl_hash(x); }
};

/// std::formatter of a class annotated ti::format_tag: the text of its hidden friend to_string, formatted like a
/// string (width, fill and alignment work).
template<class T>
    requires ti::has_annotation<T, ti::format_tag>
struct std::formatter<T, char> : std::formatter<std::string_view, char> {
    template<class Context>
    auto format(const T &x, Context &ctx) const {
        return std::formatter<std::string_view, char>::format(ti::detail::adl_to_string(x), ctx);
    }
};
#endif
