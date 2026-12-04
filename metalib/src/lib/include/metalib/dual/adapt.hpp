#pragma once

// Adapters: something that exists where the generator runs -> a metalib handle of the right kind, checked like
// try_make_reflection (a failure says why: "reflection 'int' is not a class type", "token 'x' is not an entity
// token").
//
//   metalib::try_from<K>(x) -> meta_result<K>        metalib::from<K>(x) -> K (unwrap)
//
//   both modes:  meta::info (std::meta::info / a run-time handle, e.g. from a mock model)
//   run time:    gtl::native::info, gtl::native::typed::handle (and its kinds), gtl::native::token and metalib::token (an entity token)
//
// What has no run-time counterpart (reflect<^^x>, a reflection as a template argument) stays compile time only.

#include <metalib/dual/token.hpp>
#include <metalib/handle.hpp>
#include <metalib/meta_result.hpp>
#include <string>

namespace metalib::inline core {
    template<details::kind K>
    METALIB_EVAL meta_result<K> try_from(meta::info r) {
        return try_make_reflection<K>(r);
    }

    namespace details {
        METALIB_EVAL meta_error not_an_entity(std::string_view spelling) {
            std::u8string m = u8"token '";
            for (char c: spelling) m += char8_t(c);
            m += u8"' is not an entity token";
            return meta_error(m, meta::info{});
        }
    }

    /// An entity token -> the kind of its entity.
    template<details::kind K>
    METALIB_EVAL meta_result<K> try_from(token const &t) {
        if (t.entity == meta::info{}) return meta_result<K>(details::not_an_entity(t.spelling));
        return try_make_reflection<K>(t.entity);
    }

#if !METALIB_CONSTEVAL
    template<details::kind K>
    meta_result<K> try_from(gtl::native::info r) {
        return try_make_reflection<K>(meta::info{r.handle()});
    }

    template<details::kind K>
    meta_result<K> try_from(gtl::native::typed::handle const &h) {
        return try_make_reflection<K>(meta::info{h.get_info().handle()});
    }

    template<details::kind K>
    meta_result<K> try_from(gtl::native::token t) {
        gtl::native::info e = t.entity();
        if (!e) return meta_result<K>(details::not_an_entity(t.spelling().value_or("")));
        return try_make_reflection<K>(meta::info{e.handle()});
    }
#endif

    template<details::kind K, typename X>
    METALIB_EVAL K from(X const &x) {
        return try_from<K>(x).unwrap();
    }
}
