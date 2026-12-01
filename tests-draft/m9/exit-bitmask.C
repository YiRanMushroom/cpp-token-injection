// P4380R1 §2.10 — M9 exit: an annotation on an enum whose on_complete hook generates the bitmask operators
// Adapted: the paper uses the $ spelling ($ty, $op, ${ty}), which is M2; this exit
// example stays in the \(e) spelling so that it does not depend on that item
// (the verbatim form is m2/dollar-paper-forms.C).
// Adapted: the annotation type lives in namespace `lib`, not in `std`.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>
#include <type_traits>
#include <utility>

namespace lib {
    struct BitmaskType {
        static consteval auto on_complete(std::meta::info ty) -> void {
            // DECISION NEEDED: where a one-argument queue_injection called from a hook injects.
            // §4.1 says "into the current context" and the paper never says
            // what that is during a hook call.  By this example it is the
            // scope enclosing the annotated entity (namespace N below), not
            // the scope of the annotation type (namespace lib) and not the
            // enum itself.
            queue_injection(^^{
                constexpr auto operator+(\(ty) e) {
                    return std::to_underlying(e);
                }

                constexpr auto operator~(\(ty) e) -> \(ty) {
                    return \(ty)(~+e);
                }
            });

            // \(op) with op a std::meta::operators value interpolates the
            // operator token (§2, third dispatch case).
            auto binary = [=](std::meta::operators op, std::meta::operators op_eq){
                queue_injection(^^{
                    constexpr auto operator \(op)(\(ty) lhs, \(ty) rhs) -> \(ty) {
                        return \(ty)(+lhs \(op) +rhs);
                    }

                    constexpr auto operator \(op_eq)(\(ty)& lhs, \(ty) rhs) -> \(ty)& {
                        lhs = lhs \(op) rhs;
                        return lhs;
                    }
                });
            };

            using enum std::meta::operators;
            binary(op_pipe,      op_pipe_equals);
            binary(op_ampersand, op_ampersand_equals);
            binary(op_caret,     op_caret_equals);
        }
    };

    inline constexpr auto bitmask_type = BitmaskType();
}

namespace N {
    enum class [[=lib::bitmask_type]] Permission {
        None    = 0,
        Read    = 1 << 0,
        Write   = 1 << 1,
        Execute = 1 << 2,
    };
}

using N::Permission;

// The operators are found by ADL in N, so they were injected into N.
static_assert(+Permission::Write == 2);
static_assert((Permission::Read | Permission::Write) == Permission(3));
static_assert((Permission(3) & Permission::Write) == Permission::Write);
static_assert((Permission(3) ^ Permission::Read) == Permission::Write);
static_assert(+~Permission::None == ~0);
static_assert(std::is_same_v<decltype(Permission::Read | Permission::Write), Permission>);
static_assert(std::is_same_v<decltype(~Permission::Read), Permission>);

constexpr Permission combine() {
  Permission p = Permission::None;
  p |= Permission::Read;
  p |= Permission::Execute;
  p &= Permission(~+Permission::Read);
  p ^= Permission::Write;
  return p;
}
static_assert(combine() == Permission(6));

// Declared in N, not in lib and not at global scope.
static_assert(requires { N::operator|(Permission::Read, Permission::Write); });
template <class T> concept lib_has_pipe = requires (T a) { lib::operator|(a, a); };
static_assert(!lib_has_pipe<Permission>);
