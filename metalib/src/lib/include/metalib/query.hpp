#pragma once

#include <functional>
#include <metalib/dual/meta.hpp>
#include <metalib/handle.hpp>
#include <metalib/literal.hpp>
#include <utility>

namespace metalib::inline core {
    template<typename F>
    struct basic_predicate;

    template<typename F>
    struct basic_transform;

    namespace predicate {
        template<typename F>
        METALIB_EVAL basic_predicate<F> from(F test) {
            return basic_predicate<F>{std::move(test)};
        }
    }

    namespace transform {
        template<typename F>
        METALIB_EVAL basic_transform<F> from(F apply) {
            return basic_transform<F>{std::move(apply)};
        }
    }

    template<typename F>
    struct basic_predicate {
        F test;

        template<typename T>
        METALIB_EVAL bool operator()(T const &candidate) const {
            return std::invoke(test, candidate);
        }

        template<typename G>
        METALIB_EVAL auto and_(G other) const {
            return predicate::from([f = test, g = std::move(other)](auto const &candidate) {
                return std::invoke(f, candidate) && std::invoke(g, candidate);
            });
        }

        template<typename G>
        METALIB_EVAL auto or_(G other) const {
            return predicate::from([f = test, g = std::move(other)](auto const &candidate) {
                return std::invoke(f, candidate) || std::invoke(g, candidate);
            });
        }

        METALIB_EVAL auto not_() const {
            return predicate::from([f = test](auto const &candidate) { return !std::invoke(f, candidate); });
        }

        template<typename G>
        friend METALIB_EVAL auto operator&&(basic_predicate a, basic_predicate<G> b) {
            return a.and_(std::move(b));
        }

        template<typename G>
        friend METALIB_EVAL auto operator||(basic_predicate a, basic_predicate<G> b) {
            return a.or_(std::move(b));
        }

        friend METALIB_EVAL auto operator!(basic_predicate a) {
            return a.not_();
        }
    };

    template<typename F>
    struct basic_transform {
        F apply;

        template<typename T>
        METALIB_EVAL auto operator()(T const &candidate) const {
            return std::invoke(apply, candidate);
        }

        template<typename G>
        METALIB_EVAL auto and_then(G next) const {
            return transform::from([f = apply, g = std::move(next)](auto const &candidate) {
                return std::invoke(g, std::invoke(f, candidate));
            });
        }
    };

    namespace predicate {
        METALIB_EVAL auto of_name(string_literal name) {
            return from([name](auto const &candidate) {
                return details::identifier_is_ascii(candidate.info) &&
                       meta::identifier_of(candidate.info) == name.view();
            });
        }

        METALIB_EVAL auto of_operator(meta::operators op) {
            return from([op](auto const &candidate) {
                return meta::is_operator_function(candidate.info) && meta::operator_of(candidate.info) == op;
            });
        }

        METALIB_EVAL auto of_type(type t) {
            return from([t](auto const &candidate) { return candidate.get_type() == t; });
        }

#if METALIB_CONSTEVAL
        template<typename T>
        METALIB_EVAL auto of_type() {
            return of_type(details::reflect_unchecked<type>(^^T));
        }
#endif
    }
}
