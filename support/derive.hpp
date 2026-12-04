#pragma once

// Derive-style customization points (compile time; part of token_injection.hpp).
//
//   @gtl::hashable struct P { int x; std::string name; };     // std::hash<P> works
//   @gtl::formattable struct P { ... };                       // std::format("{}", p) == "P{x: 1, name: a}"
//   @gtl::hashable template <class T> struct Box { T v; };    // before the template-head: each specialization
//   template <class T> @gtl::hashable struct Box { T v; };    // after it: the same, per instantiation
//
// A decorator annotates its class with a tag ([[=gtl::hash_tag{}]], via std::meta::annotate) and adds a hidden
// friend built from the non-static data members (hash, to_string). Generic constrained partial specializations of
// std::hash and std::formatter, enabled by gtl::has_annotation<T, tag>, call that friend by argument-dependent
// lookup. The same works by hand: annotate the class [[=gtl::hash_tag{}]] and declare friend hash(const C&).
//
// The decorators return std::meta::decorator_result and exist with -fmetaclass; the bridges and has_annotation
// work without it.

#include <metalib/dual/config.hpp>

#if METALIB_CONSTEVAL
#include <cstddef>
#include <format>
#include <functional>
#include <meta>
#include <string>
#include <string_view>
#include <type_traits>

namespace gtl {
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
        // by argument-dependent lookup only: inside std::hash<T>, a plain hash(x) would find the class itself, and
        // from here gtl::hash (constexpr_containers.hpp) would hide the friends; these stop ordinary lookup
        void hash() = delete;
        void to_string() = delete;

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
    }

#if defined(__cpp_impl_metaclass) && defined(__cpp_impl_token_injection)
    namespace detail {
        template<class T>
        consteval std::string_view display_name() {
            return std::meta::display_string_of(^^T);
        }

        // The hidden friends, spelled with the class name `self` and the identifiers of the non-static data members
        // of r: a decorator not written before a template-head runs on a prototype of the class, and entity tokens
        // of the prototype (its members, for a plain class itself) would not name the final class.
        consteval std::meta::token_sequence hash_friend(std::meta::token_sequence self, std::meta::info r) {
            std::meta::token_sequence body;
            for (std::meta::info m: std::meta::nonstatic_data_members_of(r, std::meta::access_context::unchecked()))
                body += ^^{ h = ::gtl::detail::hash_combine(h, ::gtl::detail::hash_value(x.\id(identifier_of(m)))); };
            return ^^{ friend std::size_t hash(const \(self) &x) { std::size_t h = 0; \(body) return h; } };
        }

        consteval std::meta::token_sequence format_friend(std::meta::token_sequence self, std::meta::info r) {
            std::meta::token_sequence body;
            std::string sep = "";
            for (std::meta::info m: std::meta::nonstatic_data_members_of(r, std::meta::access_context::unchecked())) {
                body += ^^{ s += \(std::meta::reflect_constant_string(sep + std::string(identifier_of(m)) + ": "));
                            s += std::format("{}", x.\id(identifier_of(m))); };
                sep = ", ";
            }
            return ^^{
                friend std::string to_string(const \(self) &x) {
                    std::string s(::gtl::detail::display_name<\(self)>());
                    s += "{"; \(body) s += "}"; return s;
                }
            };
        }

        template<class Tag>
        consteval std::meta::decorator_result annotate_with(std::meta::info cls) {
            std::meta::annotate(cls, std::meta::reflect_constant(Tag{}));
            return std::meta::keep();
        }

        // Before the template-head: on each completed specialization.
        consteval std::meta::decorator_result hash_specialization(std::meta::info cls) {
            std::meta::annotate(cls, std::meta::reflect_constant(hash_tag{}));
            return std::meta::add_members(hash_friend(^^{ \(cls) }, cls));
        }

        consteval std::meta::decorator_result format_specialization(std::meta::info cls) {
            std::meta::annotate(cls, std::meta::reflect_constant(format_tag{}));
            return std::meta::add_members(format_friend(^^{ \(cls) }, cls));
        }
    }

    /// @gtl::hashable: annotate the class hash_tag and add  friend std::size_t hash(const C&),  combining std::hash of
    /// every non-static data member. On a plain class (the decorator runs on a prototype: the friend names the class
    /// by its identifier, the annotation is made by an `on_finalize` on the final class); on a class template after
    /// the template-head (per instantiation, on the completed specialization: annotated and the friend added to it);
    /// before the template-head (the decorator runs once on the template and attaches the same work to each
    /// specialization when it is completed, on_instantiation).
    consteval std::meta::decorator_result hashable(std::meta::info r) {
        if (std::meta::is_class_template(r))
            return std::meta::on_instantiation(^^detail::hash_specialization);
        if (std::meta::has_template_arguments(r))
            return detail::hash_specialization(r);
        return std::meta::add_members(detail::hash_friend(^^{ \id(identifier_of(r)) }, r))
                .with_next(std::meta::on_finalize(^^detail::annotate_with<hash_tag>));
    }

    /// @gtl::formattable: annotate the class format_tag and add  friend std::string to_string(const C&),
    /// "Name{member: value, ...}" with std::format("{}") of each non-static data member. Same forms as hashable.
    consteval std::meta::decorator_result formattable(std::meta::info r) {
        if (std::meta::is_class_template(r))
            return std::meta::on_instantiation(^^detail::format_specialization);
        if (std::meta::has_template_arguments(r))
            return detail::format_specialization(r);
        return std::meta::add_members(detail::format_friend(^^{ \id(identifier_of(r)) }, r))
                .with_next(std::meta::on_finalize(^^detail::annotate_with<format_tag>));
    }
#endif
}

/// std::hash of a class annotated gtl::hash_tag: its hidden friend hash.
template<class T>
    requires gtl::has_annotation<T, gtl::hash_tag>
struct std::hash<T> {
    std::size_t operator()(const T &x) const { return gtl::detail::adl_hash(x); }
};

/// std::formatter of a class annotated gtl::format_tag: the text of its hidden friend to_string, formatted like a
/// string (width, fill and alignment work).
template<class T>
    requires gtl::has_annotation<T, gtl::format_tag>
struct std::formatter<T, char> : std::formatter<std::string_view, char> {
    template<class Context>
    auto format(const T &x, Context &ctx) const {
        return std::formatter<std::string_view, char>::format(gtl::detail::adl_to_string(x), ctx);
    }
};
#endif
