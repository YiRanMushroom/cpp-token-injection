#pragma once

#include <metalib/dual/config.hpp>

#include <metalib/codegen/marks.hpp>

#include <metalib/handle.hpp>
#include <metalib/literal.hpp>
#include <metalib/message.hpp>
#include <metalib/meta_result.hpp>
#include <metalib/query.hpp>
// after the rest: the single header expands each part at its first include
#if METALIB_CONSTEVAL
#include <metalib/cache.hpp>
#endif

namespace metalib {
    inline namespace [[=codegen::inject{.at = codegen::inject::at_front,
                                        .content = "#include <metalib/core.hpp>\n"}]] core {
    }
}
