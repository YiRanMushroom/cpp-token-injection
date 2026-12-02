#pragma once

// metalib::meta: the reflection queries metalib makes, with the names and semantics of std::meta.
//
// consteval backend: metalib::meta is std::meta (a namespace alias).
// run-time backends: metalib::meta::info is a handle (an integer) and every function forwards to the backend
// by name, through one entry point:  value invoke(std::string_view name, std::span<value const> args).
// The mock backend (mock.hpp) answers from an in-memory model, the native backend (native.hpp) asks the compiler
// through tin_api. A failed query throws metalib::meta::exception, like std::meta::exception.

#include <meta>
#include <metalib/dual/config.hpp>

#if METALIB_CONSTEVAL

// in the inline namespace core, so that the generated module metalib.core exports it with the rest
namespace metalib::inline core {
    namespace meta = std::meta;
}

#else

#include <cstddef>
#include <cstdint>
#include <exception>
#include <initializer_list>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace metalib::meta {
    /// A reflection: a handle of the backend; 0 is the null reflection. Two handles are equal exactly when they
    /// reflect the same thing (the backend keeps one handle per entity).
    struct info {
        std::uint32_t id = 0;

        friend constexpr bool operator==(info, info) = default;
    };

    // Not consteval-only in std::meta, so the run-time backends use the same types.
    using operators = std::meta::operators;
    using member_offset = std::meta::member_offset;

    class access_context {
    public:
        enum class mode : std::uint8_t { current, unprivileged, unchecked };

        /// At run time there is no caller's scope: current() is what the backend gives the generator
        /// (the native backend: unchecked; the mock: unchecked).
        static access_context current() noexcept { return {mode::current}; }
        static access_context unprivileged() noexcept { return {mode::unprivileged}; }
        static access_context unchecked() noexcept { return {mode::unchecked}; }

        access_context via(info cls) const noexcept {
            access_context c = *this;
            c.m_designating = cls;
            return c;
        }

        mode get_mode() const noexcept { return m_mode; }
        info designating_class() const noexcept { return m_designating; }

    private:
        access_context(mode m) : m_mode(m) {}
        mode m_mode;
        info m_designating{};
    };

    class exception : public std::exception {
    public:
        exception(std::string message, info from = {}) : m_message(std::move(message)), m_from(from) {
            m_u8message.assign(m_message.begin(), m_message.end());
        }
        exception(std::u8string_view message, info from = {})
            : exception(std::string(message.begin(), message.end()), from) {}

        char const *what() const noexcept override { return m_message.c_str(); }
        std::u8string_view u8what() const noexcept { return m_u8message; }
        info from() const noexcept { return m_from; }

    private:
        std::string m_message;
        std::u8string m_u8message;
        info m_from;
    };

    /// What crosses to the backend. Enumerations (operators) travel as integers.
    using value = std::variant<std::monostate, info, std::int64_t, std::uint64_t, double, bool, std::string,
                               std::vector<info>, access_context>;

    /// The backend: set by the native entry point for one call, or by a mock model for its lifetime.
    struct backend {
        virtual value invoke(std::string_view name, std::span<value const> args) = 0;

    protected:
        ~backend() = default;
    };

    namespace details {
        inline thread_local backend *current_backend = nullptr;

        /// Strings handed out by the facade live as long as the program (std::meta's are static too).
        inline std::string_view intern(std::string_view text);
        inline std::u8string_view intern(std::u8string_view text);

        inline value call(std::string_view name, std::initializer_list<value> args) {
            if (!current_backend) {
                throw exception("metalib: no reflection backend is active (call " + std::string(name) + ")");
            }
            return current_backend->invoke(name, std::span<value const>(args.begin(), args.size()));
        }

        template<typename T>
        T as(value const &v, std::string_view name) {
            if constexpr (std::is_same_v<T, std::size_t>) {
                if (auto p = std::get_if<std::uint64_t>(&v)) return static_cast<std::size_t>(*p);
                if (auto p = std::get_if<std::int64_t>(&v)) return static_cast<std::size_t>(*p);
            } else if constexpr (std::is_same_v<T, std::int64_t>) {
                if (auto p = std::get_if<std::int64_t>(&v)) return *p;
                if (auto p = std::get_if<std::uint64_t>(&v)) return static_cast<std::int64_t>(*p);
            } else if constexpr (std::is_same_v<T, bool>) {
                if (auto p = std::get_if<bool>(&v)) return *p;
                if (auto p = std::get_if<std::int64_t>(&v)) return *p != 0;
            } else if constexpr (std::is_same_v<T, std::vector<info>>) {
                if (auto p = std::get_if<std::vector<info>>(&v)) return *p;
                if (std::holds_alternative<std::monostate>(v)) return {};
            } else {
                if (auto p = std::get_if<T>(&v)) return *p;
            }
            throw exception("metalib: backend returned a value of the wrong kind for " + std::string(name));
        }

        inline std::string_view as_string(value const &v, std::string_view name) {
            return intern(std::string_view(as<std::string>(v, name)));
        }

        inline std::u8string_view as_u8string(value const &v, std::string_view name) {
            std::string const &s = as<std::string>(v, name);
            return intern(std::u8string_view(reinterpret_cast<char8_t const *>(s.data()), s.size()));
        }

        template<typename R>
        value list_of(R const &range) {
            std::vector<info> out;
            for (auto const &r: range) out.push_back(r);
            return out;
        }
    }

// bool f(info)
#define METALIB_META_PRED1(X)                                                                                         \
    X(is_type) X(is_type_alias) X(is_namespace) X(is_namespace_alias) X(is_function) X(is_variable)                \
    X(is_nonstatic_data_member) X(is_static_member) X(is_class_member) X(is_namespace_member) X(is_base)            \
    X(is_enumerator) X(is_value) X(is_object) X(is_annotation) X(is_structured_binding) X(is_function_parameter)   \
    X(is_explicit_object_parameter) X(is_data_member_spec) X(is_template) X(is_function_template)                 \
    X(is_variable_template) X(is_class_template) X(is_alias_template) X(is_conversion_function_template)          \
    X(is_operator_function_template) X(is_literal_operator_template) X(is_constructor_template) X(is_concept)     \
    X(is_constructor) X(is_destructor) X(is_operator_function) X(is_conversion_function) X(is_literal_operator)   \
    X(is_special_member_function) X(is_default_constructor) X(is_copy_constructor) X(is_move_constructor)         \
    X(is_assignment) X(is_copy_assignment) X(is_move_assignment) X(is_public) X(is_protected) X(is_private)       \
    X(is_virtual) X(is_pure_virtual) X(is_override) X(is_final) X(is_deleted) X(is_defaulted) X(is_user_provided) \
    X(is_user_declared) X(is_explicit) X(is_noexcept) X(is_bit_field) X(is_mutable_member) X(is_const)            \
    X(is_volatile) X(is_lvalue_reference_qualified) X(is_rvalue_reference_qualified) X(is_vararg_function)        \
    X(has_identifier) X(has_parent) X(has_template_arguments) X(has_default_argument)                             \
    X(has_default_member_initializer) X(has_linkage) X(has_internal_linkage) X(has_external_linkage)              \
    X(has_module_linkage) X(has_c_language_linkage) X(has_static_storage_duration)                                \
    X(has_thread_storage_duration) X(has_automatic_storage_duration) X(is_complete_type) X(is_enumerable_type)    \
    X(is_void_type) X(is_null_pointer_type) X(is_integral_type) X(is_floating_point_type) X(is_array_type)        \
    X(is_pointer_type) X(is_lvalue_reference_type) X(is_rvalue_reference_type) X(is_member_object_pointer_type)   \
    X(is_member_function_pointer_type) X(is_enum_type) X(is_union_type) X(is_class_type) X(is_function_type)      \
    X(is_reflection_type) X(is_reference_type) X(is_arithmetic_type) X(is_fundamental_type) X(is_object_type)     \
    X(is_scalar_type) X(is_compound_type) X(is_member_pointer_type) X(is_const_type) X(is_volatile_type)          \
    X(is_trivially_copyable_type) X(is_standard_layout_type) X(is_empty_type) X(is_polymorphic_type)              \
    X(is_abstract_type) X(is_final_type) X(is_aggregate_type) X(is_structural_type) X(is_signed_type)             \
    X(is_unsigned_type) X(is_bounded_array_type) X(is_unbounded_array_type) X(is_scoped_enum_type)                \
    X(is_default_constructible_type) X(is_copy_constructible_type) X(is_move_constructible_type)                  \
    X(is_copy_assignable_type) X(is_move_assignable_type) X(is_swappable_type) X(is_destructible_type)            \
    X(is_trivially_default_constructible_type) X(is_trivially_copy_constructible_type)                            \
    X(is_trivially_move_constructible_type) X(is_trivially_copy_assignable_type)                                  \
    X(is_trivially_move_assignable_type) X(is_trivially_destructible_type) X(is_nothrow_default_constructible_type) \
    X(is_nothrow_copy_constructible_type) X(is_nothrow_move_constructible_type) X(is_nothrow_copy_assignable_type) \
    X(is_nothrow_move_assignable_type) X(is_nothrow_swappable_type) X(is_nothrow_destructible_type)               \
    X(is_implicit_lifetime_type) X(has_virtual_destructor) X(has_unique_object_representations)

// bool f(info, info)
#define METALIB_META_PRED2(X)                                                                                         \
    X(is_same_type) X(is_base_of_type) X(is_virtual_base_of_type) X(is_convertible_type)                           \
    X(is_nothrow_convertible_type) X(is_layout_compatible_type) X(is_pointer_interconvertible_base_of_type)       \
    X(is_assignable_type) X(is_trivially_assignable_type) X(is_nothrow_assignable_type) X(is_swappable_with_type) \
    X(is_nothrow_swappable_with_type) X(reference_constructs_from_temporary) X(reference_converts_from_temporary)

// bool f(info, range of info)
#define METALIB_META_PREDN(X)                                                                                         \
    X(is_constructible_type) X(is_trivially_constructible_type) X(is_nothrow_constructible_type)                   \
    X(is_invocable_type) X(is_nothrow_invocable_type) X(can_substitute)

// info f(info)
#define METALIB_META_INFO1(X)                                                                                         \
    X(type_of) X(parent_of) X(dealias) X(template_of) X(return_type_of) X(variable_of) X(object_of) X(constant_of)  \
    X(remove_cv) X(remove_const) X(remove_volatile) X(remove_reference) X(remove_cvref) X(remove_pointer)           \
    X(remove_extent) X(remove_all_extents) X(add_const) X(add_volatile) X(add_cv) X(add_pointer)                    \
    X(add_lvalue_reference) X(add_rvalue_reference) X(make_signed) X(make_unsigned) X(decay) X(underlying_type)     \
    X(unwrap_reference) X(unwrap_ref_decay)

// std::size_t f(info)
#define METALIB_META_SIZE1(X)                                                                                         \
    X(size_of) X(alignment_of) X(bit_size_of) X(rank) X(tuple_size) X(variant_size)

// vector<info> f(info, access_context)
#define METALIB_META_LIST_CTX(X)                                                                                      \
    X(members_of) X(nonstatic_data_members_of) X(static_data_members_of) X(bases_of) X(subobjects_of)

// vector<info> f(info)
#define METALIB_META_LIST1(X) X(enumerators_of) X(parameters_of) X(template_arguments_of) X(annotations_of)

// bool f(info, access_context)
#define METALIB_META_PRED_CTX(X)                                                                                      \
    X(is_accessible) X(has_inaccessible_nonstatic_data_members) X(has_inaccessible_bases)                         \
    X(has_inaccessible_subobjects)

#define METALIB_DETAILS_DEFINE_PRED1(f)                                                                               \
    inline bool f(info r) { return details::as<bool>(details::call(#f, {r}), #f); }
#define METALIB_DETAILS_DEFINE_PRED2(f)                                                                               \
    inline bool f(info a, info b) { return details::as<bool>(details::call(#f, {a, b}), #f); }
#define METALIB_DETAILS_DEFINE_PREDN(f)                                                                               \
    template<typename R = std::initializer_list<info>>                                                              \
    bool f(info a, R const &args) { return details::as<bool>(details::call(#f, {a, details::list_of(args)}), #f); }
#define METALIB_DETAILS_DEFINE_INFO1(f)                                                                               \
    inline info f(info r) { return details::as<info>(details::call(#f, {r}), #f); }
#define METALIB_DETAILS_DEFINE_SIZE1(f)                                                                               \
    inline std::size_t f(info r) { return details::as<std::size_t>(details::call(#f, {r}), #f); }
#define METALIB_DETAILS_DEFINE_LIST_CTX(f)                                                                            \
    inline std::vector<info> f(info r, access_context ctx) {                                                        \
        return details::as<std::vector<info>>(details::call(#f, {r, ctx}), #f);                                     \
    }
#define METALIB_DETAILS_DEFINE_LIST1(f)                                                                               \
    inline std::vector<info> f(info r) { return details::as<std::vector<info>>(details::call(#f, {r}), #f); }
#define METALIB_DETAILS_DEFINE_PRED_CTX(f)                                                                            \
    inline bool f(info r, access_context ctx) { return details::as<bool>(details::call(#f, {r, ctx}), #f); }

    METALIB_META_PRED1(METALIB_DETAILS_DEFINE_PRED1)
    METALIB_META_PRED2(METALIB_DETAILS_DEFINE_PRED2)
    METALIB_META_PREDN(METALIB_DETAILS_DEFINE_PREDN)
    METALIB_META_INFO1(METALIB_DETAILS_DEFINE_INFO1)
    METALIB_META_SIZE1(METALIB_DETAILS_DEFINE_SIZE1)
    METALIB_META_LIST_CTX(METALIB_DETAILS_DEFINE_LIST_CTX)
    METALIB_META_LIST1(METALIB_DETAILS_DEFINE_LIST1)
    METALIB_META_PRED_CTX(METALIB_DETAILS_DEFINE_PRED_CTX)

    inline std::string_view identifier_of(info r) {
        return details::as_string(details::call("identifier_of", {r}), "identifier_of");
    }
    inline std::u8string_view u8identifier_of(info r) {
        return details::as_u8string(details::call("u8identifier_of", {r}), "u8identifier_of");
    }
    inline std::string_view display_string_of(info r) {
        return details::as_string(details::call("display_string_of", {r}), "display_string_of");
    }
    inline std::u8string_view u8display_string_of(info r) {
        return details::as_u8string(details::call("u8display_string_of", {r}), "u8display_string_of");
    }

    template<typename R = std::initializer_list<info>>
    bool is_invocable_r_type(info ret, info fn, R const &args) {
        return details::as<bool>(details::call("is_invocable_r_type", {ret, fn, details::list_of(args)}),
                                 "is_invocable_r_type");
    }
    template<typename R = std::initializer_list<info>>
    bool is_nothrow_invocable_r_type(info ret, info fn, R const &args) {
        return details::as<bool>(details::call("is_nothrow_invocable_r_type", {ret, fn, details::list_of(args)}),
                                 "is_nothrow_invocable_r_type");
    }
    template<typename R = std::initializer_list<info>>
    info substitute(info templ, R const &args) {
        return details::as<info>(details::call("substitute", {templ, details::list_of(args)}), "substitute");
    }
    template<typename R = std::initializer_list<info>>
    info invoke_result(info fn, R const &args) {
        return details::as<info>(details::call("invoke_result", {fn, details::list_of(args)}), "invoke_result");
    }
    template<typename R = std::initializer_list<info>>
    info common_type(R const &args) {
        return details::as<info>(details::call("common_type", {details::list_of(args)}), "common_type");
    }
    template<typename R = std::initializer_list<info>>
    info common_reference(R const &args) {
        return details::as<info>(details::call("common_reference", {details::list_of(args)}), "common_reference");
    }
    inline info tuple_element(std::size_t i, info r) {
        return details::as<info>(details::call("tuple_element", {std::uint64_t(i), r}), "tuple_element");
    }
    inline info variant_alternative(std::size_t i, info r) {
        return details::as<info>(details::call("variant_alternative", {std::uint64_t(i), r}),
                                 "variant_alternative");
    }
    inline std::size_t extent(info r, unsigned i = 0) {
        return details::as<std::size_t>(details::call("extent", {r, std::uint64_t(i)}), "extent");
    }
    inline member_offset offset_of(info r) {
        // the backend gives the offset in bits
        std::int64_t bits = details::as<std::int64_t>(details::call("offset_of", {r}), "offset_of");
        return member_offset{bits / 8, bits % 8};
    }
    inline operators operator_of(info r) {
        return static_cast<operators>(details::as<std::int64_t>(details::call("operator_of", {r}), "operator_of"));
    }

    /// From the enumerators of std::meta::operators, read when the library is compiled.
    inline std::string_view symbol_of(operators op) {
        template for (constexpr std::meta::info e: std::define_static_array(std::meta::enumerators_of(^^operators))) {
            if (op == [:e:]) {
                return std::meta::symbol_of([:e:]);
            }
        }
        throw exception("symbol_of: not an operator");
    }
    inline std::u8string_view u8symbol_of(operators op) {
        template for (constexpr std::meta::info e: std::define_static_array(std::meta::enumerators_of(^^operators))) {
            if (op == [:e:]) {
                return std::meta::u8symbol_of([:e:]);
            }
        }
        throw exception("u8symbol_of: not an operator");
    }

    /// No std::meta counterpart: a type, namespace or template looked up by its qualified name where the
    /// generator runs (the native backend asks the compiler). The way to name a type in shared code, instead
    /// of ^^T.
    inline info lookup(std::string_view qualified_name) {
        return details::as<info>(details::call("lookup", {std::string(qualified_name)}), "lookup");
    }
}

#include <deque>
#include <mutex>
#include <set>

namespace metalib::meta::details {
    inline std::string_view intern(std::string_view text) {
        static std::set<std::string, std::less<>> pool;
        static std::mutex lock;
        std::lock_guard guard(lock);
        return *pool.emplace(text).first;
    }

    inline std::u8string_view intern(std::u8string_view text) {
        static std::set<std::u8string, std::less<>> pool;
        static std::mutex lock;
        std::lock_guard guard(lock);
        return *pool.emplace(text).first;
    }
}

#endif
