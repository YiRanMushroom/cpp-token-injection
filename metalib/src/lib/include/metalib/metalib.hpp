#pragma once

#include <metalib/core.hpp>
#if METALIB_CONSTEVAL // reflect<^^x> and registries: compile time only
#include <metalib/reflect.hpp>
#endif

#ifdef METALIB_CODEGEN
#include <metalib/codegen/module_interface.hpp>
#endif
