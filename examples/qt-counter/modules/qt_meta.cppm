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
module;
#include <meta>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

#include <QtCore/qobject.h>
#include <QtCore/qmetatype.h>
#include <QtCore/qtmochelpers.h>

export module qt_meta;

export {
#include "qt_meta.hpp"
}
