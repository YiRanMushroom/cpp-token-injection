#pragma once

// The mock backend (run time): reflections of a program that exists only as an in-memory model
// built by hand, so generation logic runs as ordinary C++ (unit tests, a debugger) with no compiler involved.
//
//   metalib::mock::model m;                        // the active backend while it lives
//   auto geo = m.add_namespace(m.global(), "geo");
//   auto point = m.add_class(geo, "point");
//   m.add_data_member(point, "x", m.type("int"));
//   metalib::class_type cls = metalib::make_reflection<metalib::class_type>(point);
//
// What is modeled: namespaces, fundamental types, classes and unions, enumerations and enumerators, type
// aliases, data members (non-static and static), member functions, base classes, and the queries metalib
// asks about them (kind predicates, names, parents, types, members, enumerators, bases, sizes, offsets,
// access). A predicate (is_..., has_...) of something not modeled is false; any other query not modeled
// throws metalib::meta::exception("mock: <query> is not modeled").

#include <metalib/dual/config.hpp>

#if METALIB_CONSTEVAL
#error "metalib/dual/mock.hpp is run-time code: define METALIB_RUNTIME (or TOKEN_INJECTION_RUNTIME)"
#endif

#include <algorithm>
#include <cstdint>
#include <metalib/dual/meta.hpp>
#include <string>
#include <string_view>
#include <vector>

namespace metalib::mock {
    using meta::info;

    enum class entity_kind {
        namespace_,
        fundamental,
        class_,
        union_,
        enum_,
        alias,
        data_member,
        static_data_member,
        member_function,
        enumerator,
        variable,
        function,
        base,
        parameter,
    };

    enum class access { public_, protected_, private_ };

    struct entity {
        entity_kind kind;
        std::string name;              // empty: no identifier
        info parent{};
        info type{};                   // members, enumerators, variables, bases, parameters; alias target;
                                       // underlying type of an enumeration; return type of a function
        std::vector<info> members{};   // namespaces, classes, enumerations (enumerators), functions (parameters)
        std::vector<info> bases{};
        access acc = access::public_;
        bool scoped = false;           // enumerations
        bool is_const = false;         // member functions
        bool is_static = false;        // member functions
        bool is_signed = false;        // fundamental types
        bool is_integral = false;
        bool is_floating = false;
        std::int64_t value = 0;        // enumerators
        std::size_t size = 0, alignment = 1;
        std::int64_t offset_bits = 0;  // non-static data members
    };

    class model final : public meta::backend {
    public:
        model() : m_previous(meta::details::current_backend) {
            m_entities.push_back({.kind = entity_kind::namespace_});  // the global namespace, handle 1
            for (auto [name, size, integral, is_signed, floating]: {
                     std::tuple{"void", 0, false, false, false}, {"bool", 1, true, false, false},
                     {"char", 1, true, true, false}, {"signed char", 1, true, true, false},
                     {"unsigned char", 1, true, false, false}, {"short", 2, true, true, false},
                     {"unsigned short", 2, true, false, false}, {"int", 4, true, true, false},
                     {"unsigned int", 4, true, false, false}, {"long", 8, true, true, false},
                     {"unsigned long", 8, true, false, false}, {"long long", 8, true, true, false},
                     {"unsigned long long", 8, true, false, false}, {"float", 4, false, true, true},
                     {"double", 8, false, true, true}}) {
                entity e{.kind = entity_kind::fundamental, .name = name};
                e.size = std::size_t(size);
                e.alignment = std::max<std::size_t>(1, e.size);
                e.is_integral = integral;
                e.is_signed = is_signed;
                e.is_floating = floating;
                add(std::move(e));
            }
            meta::details::current_backend = this;
        }

        ~model() { meta::details::current_backend = m_previous; }

        model(model const &) = delete;
        model &operator=(model const &) = delete;

        info global() const { return info{1}; }

        /// A fundamental type by its name ("int", "unsigned long", ...) or any type by its qualified name.
        info type(std::string_view name) const {
            info r = find(name);
            if (!r.id) throw meta::exception("mock: no type " + std::string(name));
            return r;
        }

        info add_namespace(info parent, std::string name) {
            return add_member(parent, {.kind = entity_kind::namespace_, .name = std::move(name)});
        }

        info add_class(info parent, std::string name, access acc = access::public_) {
            return add_member(parent, {.kind = entity_kind::class_, .name = std::move(name), .acc = acc});
        }

        info add_union(info parent, std::string name) {
            return add_member(parent, {.kind = entity_kind::union_, .name = std::move(name)});
        }

        info add_enum(info parent, std::string name, bool scoped = false, info underlying = {}) {
            entity e{.kind = entity_kind::enum_, .name = std::move(name), .scoped = scoped};
            e.type = underlying.id ? underlying : type("int");
            e.size = get(e.type).size;
            e.alignment = get(e.type).alignment;
            return add_member(parent, std::move(e));
        }

        info add_enumerator(info enumeration, std::string name, std::int64_t value) {
            entity e{.kind = entity_kind::enumerator, .name = std::move(name), .type = enumeration};
            e.value = value;
            return add_member(enumeration, std::move(e));
        }

        info add_alias(info parent, std::string name, info target) {
            entity e{.kind = entity_kind::alias, .name = std::move(name), .type = target};
            e.size = get(target).size;
            e.alignment = get(target).alignment;
            return add_member(parent, std::move(e));
        }

        /// Laid out after the previous non-static data member, by the size and alignment of its type.
        info add_data_member(info cls, std::string name, info member_type, access acc = access::public_) {
            entity e{.kind = entity_kind::data_member, .name = std::move(name), .type = member_type, .acc = acc};
            entity const &t = get(member_type);
            e.size = t.size;
            e.alignment = t.alignment;
            entity &c = get(cls);
            std::size_t offset = c.kind == entity_kind::union_ ? 0 : (c.size + t.alignment - 1) / t.alignment * t.alignment;
            e.offset_bits = std::int64_t(offset * 8);
            c.alignment = std::max(c.alignment, t.alignment);
            std::size_t end = std::max(c.size, offset + t.size);
            c.size = (end + c.alignment - 1) / c.alignment * c.alignment;
            return add_member(cls, std::move(e));
        }

        info add_static_data_member(info cls, std::string name, info member_type, access acc = access::public_) {
            entity e{.kind = entity_kind::static_data_member, .name = std::move(name), .type = member_type,
                     .acc = acc};
            e.size = get(member_type).size;
            return add_member(cls, std::move(e));
        }

        info add_member_function(info cls, std::string name, info return_type, access acc = access::public_,
                                 bool is_const = false, bool is_static = false) {
            return add_member(cls, {.kind = entity_kind::member_function, .name = std::move(name),
                                    .type = return_type, .acc = acc, .is_const = is_const,
                                    .is_static = is_static});
        }

        info add_parameter(info function, std::string name, info parameter_type) {
            return add_member(function, {.kind = entity_kind::parameter, .name = std::move(name),
                                         .type = parameter_type});
        }

        info add_variable(info ns, std::string name, info variable_type) {
            return add_member(ns, {.kind = entity_kind::variable, .name = std::move(name), .type = variable_type});
        }

        info add_function(info ns, std::string name, info return_type) {
            return add_member(ns, {.kind = entity_kind::function, .name = std::move(name), .type = return_type});
        }

        info add_base(info cls, info base_class, access acc = access::public_) {
            info b = add({.kind = entity_kind::base, .parent = cls, .type = base_class, .acc = acc});
            get(cls).bases.push_back(b);
            return b;
        }

        entity &get(info r) {
            if (r.id == 0 || r.id > m_entities.size()) throw meta::exception("mock: invalid reflection");
            return m_entities[r.id - 1];
        }
        entity const &get(info r) const { return const_cast<model *>(this)->get(r); }

        std::string qualified_name(info r) const {
            entity const &e = get(r);
            if (r == global()) return "::";
            if (e.kind == entity_kind::base) return qualified_name(e.type);
            if (!e.parent.id || e.parent == global()) return e.name;
            entity const &p = get(e.parent);
            // unscoped enumerators are named in the scope of their enumeration
            if (e.kind == entity_kind::enumerator && !p.scoped) {
                return p.parent == global() ? e.name : qualified_name(p.parent) + "::" + e.name;
            }
            return qualified_name(e.parent) + "::" + e.name;
        }

        meta::value invoke(std::string_view name, std::span<meta::value const> args) override;

    private:
        info add(entity e) {
            m_entities.push_back(std::move(e));
            return info{std::uint32_t(m_entities.size())};
        }

        info add_member(info parent, entity e) {
            e.parent = parent;
            info r = add(std::move(e));
            get(parent).members.push_back(r);
            return r;
        }

        info find(std::string_view name) const {
            if (name == "::") return global();
            for (std::size_t i = 0; i < m_entities.size(); ++i) {
                entity_kind k = m_entities[i].kind;
                if (k == entity_kind::base || k == entity_kind::parameter) continue;
                info r{std::uint32_t(i + 1)};
                if (r != global() && qualified_name(r) == name) return r;
            }
            return {};
        }

        info dealias(info r) const {
            while (get(r).kind == entity_kind::alias) r = get(r).type;
            return r;
        }

        bool is_type(info r) const {
            switch (get(r).kind) {
                case entity_kind::fundamental:
                case entity_kind::class_:
                case entity_kind::union_:
                case entity_kind::enum_:
                case entity_kind::alias:
                    return true;
                default:
                    return false;
            }
        }

        bool predicate(std::string_view name, info r) const;

        meta::backend *m_previous;
        std::vector<entity> m_entities;
    };

    inline bool model::predicate(std::string_view name, info r) const {
        entity const &e = get(r);
        entity_kind k = e.kind;
        bool const type = is_type(r);
        entity const &d = type ? get(dealias(r)) : e;  // type traits look through aliases
        bool const in_class = e.parent.id && (get(e.parent).kind == entity_kind::class_
                                              || get(e.parent).kind == entity_kind::union_);
        if (name == "is_type") return type;
        if (name == "is_type_alias") return k == entity_kind::alias;
        if (name == "is_namespace") return k == entity_kind::namespace_;
        if (name == "is_function") return k == entity_kind::member_function || k == entity_kind::function;
        if (name == "is_variable") return k == entity_kind::variable || k == entity_kind::static_data_member;
        if (name == "is_nonstatic_data_member") return k == entity_kind::data_member;
        if (name == "is_static_member")
            return k == entity_kind::static_data_member || (k == entity_kind::member_function && e.is_static);
        if (name == "is_class_member") return in_class && k != entity_kind::base;
        if (name == "is_namespace_member")
            return e.parent.id && get(e.parent).kind == entity_kind::namespace_;
        if (name == "is_base") return k == entity_kind::base;
        if (name == "is_enumerator") return k == entity_kind::enumerator;
        if (name == "is_function_parameter") return k == entity_kind::parameter;
        if (name == "is_public") return (in_class || k == entity_kind::base) && e.acc == access::public_;
        if (name == "is_protected") return (in_class || k == entity_kind::base) && e.acc == access::protected_;
        if (name == "is_private") return (in_class || k == entity_kind::base) && e.acc == access::private_;
        if (name == "is_const") return k == entity_kind::member_function && e.is_const;
        if (name == "has_identifier")
            return !e.name.empty() && k != entity_kind::fundamental && k != entity_kind::base;
        if (name == "has_parent") return e.parent.id != 0;
        if (name == "is_complete_type") return type;
        if (!type) return false;
        if (name == "is_class_type") return d.kind == entity_kind::class_;
        if (name == "is_union_type") return d.kind == entity_kind::union_;
        if (name == "is_enum_type") return d.kind == entity_kind::enum_;
        if (name == "is_scoped_enum_type") return d.kind == entity_kind::enum_ && d.scoped;
        if (name == "is_enumerable_type") return d.kind == entity_kind::enum_;
        if (name == "is_void_type") return d.kind == entity_kind::fundamental && d.name == "void";
        if (name == "is_integral_type") return d.is_integral;
        if (name == "is_floating_point_type") return d.is_floating;
        if (name == "is_arithmetic_type") return d.is_integral || d.is_floating;
        if (name == "is_fundamental_type") return d.kind == entity_kind::fundamental;
        if (name == "is_scalar_type")
            return d.is_integral || d.is_floating || d.kind == entity_kind::enum_;
        if (name == "is_object_type") return !(d.kind == entity_kind::fundamental && d.name == "void");
        if (name == "is_compound_type") return d.kind != entity_kind::fundamental;
        if (name == "is_signed_type") return d.is_signed;
        if (name == "is_unsigned_type") return d.is_integral && !d.is_signed;
        if (name == "is_aggregate_type") return d.kind == entity_kind::class_ || d.kind == entity_kind::union_;
        if (name == "is_trivially_copyable_type" || name == "is_standard_layout_type"
            || name == "is_copy_constructible_type" || name == "is_move_constructible_type"
            || name == "is_default_constructible_type" || name == "is_destructible_type")
            return !(d.kind == entity_kind::fundamental && d.name == "void");
        return false;
    }

    inline meta::value model::invoke(std::string_view name, std::span<meta::value const> args) {
        auto arg = [&](std::size_t i) -> info {
            if (i >= args.size() || !std::holds_alternative<info>(args[i]))
                throw meta::exception("mock: " + std::string(name) + ": expected a reflection");
            info r = std::get<info>(args[i]);
            if (!r.id) throw meta::exception("mock: " + std::string(name) + ": null reflection");
            return r;
        };
        auto fail = [&](std::string const &what, info r) -> meta::exception {
            return meta::exception("mock: " + std::string(name) + ": " + what, r);
        };

        if (name.starts_with("is_") || name.starts_with("has_")) {
            if (name == "is_same_type") return dealias(arg(0)) == dealias(arg(1));
            if (name == "is_accessible") {
                info r = arg(0);
                auto ctx = std::get<meta::access_context>(args[1]);
                return ctx.get_mode() != meta::access_context::mode::unprivileged || predicate("is_public", r)
                       || !predicate("is_class_member", r);
            }
            if (args.size() >= 2) return false;
            return predicate(name, arg(0));
        }

        if (name == "identifier_of" || name == "u8identifier_of") {
            info r = arg(0);
            if (!predicate("has_identifier", r)) throw fail("no identifier", r);
            return get(r).name;
        }
        if (name == "display_string_of" || name == "u8display_string_of") return qualified_name(arg(0));
        if (name == "lookup") {
            info r = find(std::get<std::string>(args[0]));
            if (!r.id) throw fail("no entity named " + std::get<std::string>(args[0]), r);
            return r;
        }

        info r = arg(0);
        entity const &e = get(r);
        if (name == "parent_of") {
            if (!e.parent.id) throw fail("no parent", r);
            return e.parent;
        }
        if (name == "type_of") {
            switch (e.kind) {
                case entity_kind::data_member:
                case entity_kind::static_data_member:
                case entity_kind::enumerator:
                case entity_kind::variable:
                case entity_kind::base:
                case entity_kind::parameter:
                    return e.type;
                default:
                    throw fail("has no type", r);
            }
        }
        if (name == "return_type_of") {
            if (e.kind != entity_kind::member_function && e.kind != entity_kind::function)
                throw fail("not a function", r);
            return e.type;
        }
        if (name == "dealias") return dealias(r);
        if (name == "remove_cv" || name == "remove_const" || name == "remove_volatile" || name == "remove_reference"
            || name == "remove_cvref" || name == "decay") {
            if (!is_type(r)) throw fail("not a type", r);
            return r;  // the model has no cv-qualified or reference types
        }
        if (name == "underlying_type") {
            info t = dealias(r);
            if (get(t).kind != entity_kind::enum_) throw fail("not an enumeration", r);
            return get(t).type;
        }

        auto ctx_all = [&] {
            return args.size() < 2 || std::get<meta::access_context>(args[1]).get_mode()
                                          != meta::access_context::mode::unprivileged;
        };
        auto members = [&](auto keep) {
            info scope = is_type(r) ? dealias(r) : r;
            entity const &s = get(scope);
            if (s.kind != entity_kind::class_ && s.kind != entity_kind::union_ && s.kind != entity_kind::namespace_)
                throw fail("not a class or namespace", r);
            std::vector<info> out;
            bool all = ctx_all();
            for (info m: s.members) {
                entity const &me = get(m);
                if (keep(me) && (all || me.acc == access::public_)) out.push_back(m);
            }
            return out;
        };
        if (name == "members_of") return members([](entity const &) { return true; });
        if (name == "nonstatic_data_members_of")
            return members([](entity const &m) { return m.kind == entity_kind::data_member; });
        if (name == "static_data_members_of")
            return members([](entity const &m) { return m.kind == entity_kind::static_data_member; });
        if (name == "bases_of" || name == "subobjects_of") {
            info t = dealias(r);
            if (get(t).kind != entity_kind::class_) throw fail("not a class", r);
            std::vector<info> out;
            for (info b: get(t).bases)
                if (ctx_all() || get(b).acc == access::public_) out.push_back(b);
            if (name == "subobjects_of")
                for (info m: members([](entity const &m) { return m.kind == entity_kind::data_member; }))
                    out.push_back(m);
            return out;
        }
        if (name == "enumerators_of") {
            info t = dealias(r);
            if (get(t).kind != entity_kind::enum_) throw fail("not an enumeration", r);
            return get(t).members;
        }
        if (name == "parameters_of") {
            if (e.kind != entity_kind::member_function && e.kind != entity_kind::function)
                throw fail("not a function", r);
            return e.members;
        }
        if (name == "annotations_of") return std::vector<info>{};
        if (name == "size_of" || name == "alignment_of") {
            entity const &s = is_type(r) ? get(dealias(r)) : e;
            if (name == "size_of" && s.size == 0) throw fail("incomplete or void", r);
            return std::uint64_t(name == "size_of" ? s.size : s.alignment);
        }
        if (name == "offset_of") {
            if (e.kind != entity_kind::data_member) throw fail("not a non-static data member", r);
            return e.offset_bits;
        }
        throw meta::exception("mock: " + std::string(name) + " is not modeled", r);
    }

    /// The value of an enumerator (extract<E>() is compile time only).
    inline std::int64_t enumerator_value(model const &m, info enumerator) { return m.get(enumerator).value; }
}
