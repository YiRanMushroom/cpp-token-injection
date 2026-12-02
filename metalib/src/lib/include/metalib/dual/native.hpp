#pragma once

// The native backend (-DMETALIB_BACKEND=native): metalib inside a structured native function
// (std::meta::native_call, token_injection_native.h). Every query of metalib::meta goes to the compiler through
// tin_api: the slots of version 1 where there is one, invoke (version 2) for the rest.
//
//   #include <metalib/dual/native.hpp>
//   #include "my_generator.hpp"            // METALIB_EVAL void my_generator(metalib::code &, metalib::class_type)
//   METALIB_NATIVE_GENERATOR(my_generator)  // extern "C" tin_result my_generator_native(api, args, result)
//
// The arguments of the call are the entity tokens of the argument sequence, in order (other tokens are
// ignored). A failure (a metalib message, a failed query) becomes the failure of native_call.

#include <metalib/dual/config.hpp>

#if !METALIB_NATIVE
#error "metalib/dual/native.hpp needs -DMETALIB_BACKEND=native"
#endif

#include <cstdint>
#include <metalib/dual/generate.hpp>
#include <string>
#include <token_injection_native.hpp>
#include <utility>
#include <vector>

namespace metalib::native {
    namespace details {
        using meta::info;
        using meta::value;

        inline tin_api const &api() { return tin::detail::api(); }

        [[noreturn]] inline void fail(std::string_view name) {
            char const *e = api().last_error();
            throw meta::exception(e ? std::string(e) : "native: " + std::string(name) + " failed");
        }

        inline info checked(tin_info h, std::string_view name) {
            if (!h) fail(name);
            return info{h};
        }

        inline std::vector<info> list(uint32_t (*f)(tin_info, tin_info *, uint32_t), info r, std::string_view name) {
            uint32_t n = f(r.id, nullptr, 0);
            if (n == UINT32_MAX) fail(name);
            std::vector<tin_info> hs(n);
            f(r.id, hs.data(), n);
            std::vector<info> out;
            for (tin_info h: hs) out.push_back(info{h});
            return out;
        }

        inline info arg(std::span<value const> args, std::size_t i) { return std::get<info>(args[i]); }

        /// Version 1: the slots of the table.
        inline bool slot(std::string_view name, std::span<value const> args, value &out) {
            tin_api const &a = api();
            using pred = int32_t (*)(tin_info);
            struct entry {
                std::string_view name;
                pred f;
            };
            entry const preds[] = {{"has_identifier", a.has_identifier},
                                   {"is_type", a.is_type},
                                   {"is_class_type", a.is_class_type},
                                   {"is_namespace", a.is_namespace},
                                   {"is_function", a.is_function},
                                   {"is_variable", a.is_variable},
                                   {"is_nonstatic_data_member", a.is_nonstatic_data_member},
                                   {"is_class_member", a.is_class_member}};
            for (entry const &e: preds) {
                if (e.name == name) {
                    out = e.f(arg(args, 0).id) != 0;
                    return true;
                }
            }
            if (name == "identifier_of" || name == "u8identifier_of" || name == "display_string_of"
                || name == "u8display_string_of") {
                bool id = name.ends_with("identifier_of");
                char const *s = id ? a.identifier_of(arg(args, 0).id) : a.display_string_of(arg(args, 0).id);
                if (!s) fail(name);
                out = std::string(s);
                return true;
            }
            if (name == "type_of") return out = checked(a.type_of(arg(args, 0).id), name), true;
            if (name == "parent_of") return out = checked(a.parent_of(arg(args, 0).id), name), true;
            if (name == "dealias") return out = checked(a.dealias(arg(args, 0).id), name), true;
            if (name == "members_of") return out = list(a.members_of, arg(args, 0), name), true;
            if (name == "nonstatic_data_members_of")
                return out = list(a.nonstatic_data_members_of, arg(args, 0), name), true;
            return false;
        }

#if TIN_API_VERSION >= 2
        /// Version 2: any std::meta function by name.
        inline value invoke(std::string_view name, std::span<value const> args) {
            tin_api const &a = api();
            std::vector<tin_value> in;
            std::vector<std::string> strings;  // kept alive for the call
            strings.reserve(args.size());
            for (value const &v: args) {
                tin_value t{};
                if (auto p = std::get_if<info>(&v)) {
                    t.kind = TIN_VALUE_INFO;
                    t.handle = p->id;
                } else if (auto p = std::get_if<std::int64_t>(&v)) {
                    t.kind = TIN_VALUE_INT;
                    t.v.i = *p;
                } else if (auto p = std::get_if<std::uint64_t>(&v)) {
                    t.kind = TIN_VALUE_UINT;
                    t.v.u = *p;
                } else if (auto p = std::get_if<double>(&v)) {
                    t.kind = TIN_VALUE_DOUBLE;
                    t.v.d = *p;
                } else if (auto p = std::get_if<bool>(&v)) {
                    t.kind = TIN_VALUE_BOOL;
                    t.v.i = *p;
                } else if (auto p = std::get_if<std::string>(&v)) {
                    t.kind = TIN_VALUE_STRING;
                    t.v.s = strings.emplace_back(*p).c_str();
                } else if (auto p = std::get_if<std::vector<info>>(&v)) {
                    t.kind = TIN_VALUE_ARRAY;
                    t.handle = a.array_new();
                    for (info r: *p) a.array_append(t.handle, r.id);
                } else {
                    continue;  // access_context: the compiler appends unchecked()
                }
                in.push_back(t);
            }
            tin_value r{};
            std::string const fn(name);
            if (!a.invoke(fn.c_str(), in.data(), uint32_t(in.size()), &r)) fail(name);
            switch (r.kind) {
                case TIN_VALUE_INFO:
                    return info{r.handle};
                case TIN_VALUE_INT:
                    return std::int64_t(r.v.i);
                case TIN_VALUE_UINT:
                    return std::uint64_t(r.v.u);
                case TIN_VALUE_DOUBLE:
                    return r.v.d;
                case TIN_VALUE_BOOL:
                    return r.v.i != 0;
                case TIN_VALUE_STRING:
                    return std::string(r.v.s);
                case TIN_VALUE_ARRAY: {
                    std::vector<info> out;
                    for (uint32_t i = 0, n = a.array_size(r.handle); i < n; ++i)
                        out.push_back(info{a.array_at(r.handle, i)});
                    return out;
                }
                default:
                    return {};
            }
        }
#endif

        class backend final : public meta::backend {
        public:
            value invoke(std::string_view name, std::span<value const> args) override {
                // members_of (r, unprivileged()): the compiler lists every member; keep the public ones
                if (args.size() == 2 && std::holds_alternative<meta::access_context>(args[1])
                    && std::get<meta::access_context>(args[1]).get_mode()
                           == meta::access_context::mode::unprivileged) {
                    value all = invoke(name, args.first(1));
                    std::vector<info> kept;
                    for (info m: std::get<std::vector<info>>(all))
                        if (!meta::is_class_member(m) || meta::is_public(m)) kept.push_back(m);
                    return kept;
                }
                if (name == "offset_of") {
                    // member_offset {bytes, bits} -> bits
                    info r = std::get<info>(args[0]);
                    return std::int64_t(meta::details::as<std::int64_t>(call_compiler("offset_of", args), name) * 8
                                        + bit_offset(r));
                }
                return call_compiler(name, args);
            }

        private:
            static std::int64_t bit_offset(info) { return 0; }

            static value call_compiler(std::string_view name, std::span<value const> args) {
                value out;
                if (slot(name, args, out)) return out;
#if TIN_API_VERSION >= 2
                if (api().version >= 2) return details::invoke(name, args);
#endif
                // version 1 without the slot: a predicate is false, anything else fails
                if (name.starts_with("is_") || name.starts_with("has_")) return false;
                throw meta::exception("native: " + std::string(name)
                                      + " needs version 2 of the structured interface");
            }
        };
    }

    template<typename... P>
    tin_result run(void (*gen)(code &, P...), tin_api const *api, tin_seq args, tin_seq *result) {
        return tin::run<1>(api, args, result, [&](tin::token_sequence in) {
            std::vector<meta::info> reflections;
            for (tin::token t: in) {
                if (tin::info e = t.entity()) reflections.push_back(meta::info{e.handle()});
            }
            if (reflections.size() != sizeof...(P)) {
                throw tin::exception("metalib generator: expected " + std::to_string(sizeof...(P))
                                     + " reflections (entity tokens), got " + std::to_string(reflections.size()));
            }
            details::backend b;
            meta::backend *saved = meta::details::current_backend;
            meta::details::current_backend = &b;
            struct restore {
                meta::backend *saved;
                ~restore() { meta::details::current_backend = saved; }
            } restore_backend{saved};
            code out = [&]<std::size_t... I>(std::index_sequence<I...>) {
                return metalib::details::run_generator(gen, reflections[I]...);
            }(std::index_sequence_for<P...>{});
            return out.tokens();
        });
    }
}

/// extern "C" tin_result <gen>_native(const tin_api *, tin_seq, tin_seq *): the native entry of a generator.
#define METALIB_NATIVE_GENERATOR(gen)                                                                                 \
    extern "C" tin_result gen##_native(tin_api const *api, tin_seq args, tin_seq *result) {                         \
        return ::metalib::native::run(&gen, api, args, result);                                                     \
    }
