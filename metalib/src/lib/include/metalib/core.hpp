#pragma once

#include <metalib/dual/config.hpp>

#include <metalib/codegen/marks.hpp>

#if METALIB_CONSTEVAL
#include <metalib/cache.hpp>
#endif
#include <metalib/handle.hpp>
#include <metalib/literal.hpp>
#include <metalib/message.hpp>
#include <metalib/meta_result.hpp>
#include <metalib/query.hpp>

namespace metalib {
    inline namespace [[=codegen::inject{.at = codegen::inject::at_front,
                                        .content = "#include <metalib/core.hpp>\n"}]] core {
    }
}
