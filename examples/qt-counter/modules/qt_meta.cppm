// The moc-less Qt library (include/qt_meta.hpp) as a named module.
//
// The headers it needs are in the global module fragment, so that the
// include of qt_meta.hpp in the module purview finds them already included
// and adds only the library itself: namespace qt, decorators, the property!
// macro and the helpers in qt::detail, all exported.
//
// Not exported: Qt itself. A header in the global module fragment does not
// reach an importer, so whoever imports qt_meta and writes @qt::object
// includes the Qt headers its class uses (QObject) and the one the generated
// meta-object code names (QtCore/qtmochelpers.h): what a decorator generates
// is parsed where the decorated class is, and looks names up there.
//
// Qt's preprocessor macros do not reach an importer either (a named module
// exports no preprocessor macros). The module keeps the macro definitions it
// saw after the Qt headers (spec 3.9, qt_macros below) and exports macros
// that forward to them: qt::disable_copy!, qt::declare_metatype!, qt::check!
// and qt::debug! give what Q_DISABLE_COPY, Q_DECLARE_METATYPE, Q_ASSERT and
// qDebug() would give written at the call, with the importer's file and line.
module;
// qDebug() records the file and line of its call (QMessageLogContext) only
// with QT_MESSAGELOGCONTEXT: a choice made here, before the Qt headers, which
// the kept macro definitions carry to every importer.
#define QT_MESSAGELOGCONTEXT
#include <meta>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

#include <QtCore/qdebug.h>
#include <QtCore/qobject.h>
#include <QtCore/qmetatype.h>
#include <QtCore/qtmochelpers.h>

#include <gtl/preprocessor>

export module qt_meta;

export {
#include "qt_meta.hpp"
}

// The preprocessor macros defined at this point: Qt's, the platform's and
// the compiler's (spec 3.9). Kept in the module file, which carries them to
// importers.
export constexpr auto qt_macros =
    std::meta::macro_definitions_of(std::meta::current_preprocessor_context());

namespace qt {

// Function-like macros that generate code: the same macro, a C++ macro
// (gtl::import_macro declares new_name! forwarding to the preprocessor
// macro). The arguments come from the importer.
consteval {
    queue_injection(gtl::import_macro(qt_macros, "Q_DISABLE_COPY",
                                      "disable_copy", {.exported = true}));
    queue_injection(gtl::import_macro(qt_macros, "Q_DECLARE_METATYPE",
                                      "declare_metatype", {.exported = true}));
    queue_injection(
        gtl::import_macro(qt_macros, "Q_ASSERT", "check", {.exported = true}));
}

// qDebug is an object-like macro that names a function (qDebug() << ...):
// qt::debug!(a << b) is qDebug() << a << b, with the file and line of the
// call of qt::debug!.
consteval std::meta::token_sequence debug_impl(std::meta::token_sequence,
                                               std::meta::token_sequence args) {
    auto user = std::meta::current_preprocessor_context();
    return std::meta::preprocess(
        qt_macros, translation_unit_of(user), evaluation_place_of(user),
        std::meta::tokenize("qDebug()") + ^^{ << \(args) });
}
export consteval debug!(...) = debug_impl;

} // namespace qt
