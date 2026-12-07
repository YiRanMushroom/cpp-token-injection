// qt_meta.hpp: Qt meta-objects without moc, from decorators and reflection.
//
//   @qt::object
//   class Counter : public QObject {
//   public:
//     @qt::property int m_value = 0;          // value() / setValue() / valueChanged(int)
//     @qt::property(count) int m_n = 0;       // an explicit name: count() / setCount() / countChanged(int)
//     @qt::slot   void increment() { setValue(value() + 1); }
//     @qt::signal void overflowed();          // the decorator gives the signal its body
//   };
//
// The member decorators mark their member (an annotation). @qt::signal also gives
// the signal its body. @qt::object, at the closing brace of the class, adds what
// Q_OBJECT declares, plus the accessors and the notify signal of each property.
// When the class is complete, it generates what moc would have generated: the
// meta-object data (with Qt's QtMocHelpers, as moc does), staticMetaObject,
// metaObject(), qt_metacast(), qt_metacall() and qt_static_metacall().
// Everything is derived from the class by reflection.
#pragma once

#include <meta>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

#include <QtCore/qobject.h>
#include <QtCore/qmetatype.h>
#include <QtCore/qtmochelpers.h>

namespace qt {
namespace detail {
using namespace std::meta;

// The annotations the member decorators leave.
struct signal_tag {};
struct slot_tag {};
struct property_tag {
  const char *name;   // the property's name (static storage)
};

consteval bool has_annotation(info m, info type) {
  return !annotations_of_with_type(m, type).empty();
}
consteval bool is_signal(info m) { return is_function(m) && has_annotation(m, ^^signal_tag); }
consteval bool is_slot(info m) { return is_function(m) && has_annotation(m, ^^slot_tag); }
consteval bool is_property(info m) {
  return is_nonstatic_data_member(m) && has_annotation(m, ^^property_tag);
}
consteval std::string property_name(info m) {
  return extract<property_tag>(annotations_of_with_type(m, ^^property_tag)[0]).name;
}

consteval std::vector<info> all_members(info cls) {
  return members_of(cls, access_context::unchecked());
}

// The methods in the order of the meta-object: signals first, then slots.
consteval std::vector<info> signals_of(info cls) {
  std::vector<info> r;
  for (info m : all_members(cls))
    if (is_signal(m))
      r.push_back(m);
  return r;
}
consteval std::vector<info> methods_of(info cls) {
  std::vector<info> r = signals_of(cls);
  for (info m : all_members(cls))
    if (is_slot(m))
      r.push_back(m);
  return r;
}
consteval std::vector<info> properties_of(info cls) {
  std::vector<info> r;
  for (info m : all_members(cls))
    if (is_property(m))
      r.push_back(m);
  return r;
}

// The local index of the signal f (used in its body).
consteval int signal_index(info f) {
  std::vector<info> s = signals_of(parent_of(f));
  for (int i = 0; i < int(s.size()); ++i)
    if (s[i] == f)
      return i;
  throw "qt::signal: not a signal of its class";
}

consteval std::string upper_first(std::string s) {
  if (!s.empty() && s[0] >= 'a' && s[0] <= 'z')
    s[0] = char(s[0] - 'a' + 'A');
  return s;
}

// The type entry of a method or property: the built-in meta-type id, or the
// index of the type's name in the string table (as moc writes it).
template <class T> constexpr uint type_id(uint name_index) {
  if constexpr (std::is_void_v<T>)
    return QMetaType::Void;
  else if constexpr (QMetaTypeId2<T>::IsBuiltIn)
    return uint(QMetaTypeId2<T>::MetaType);
  else
    return 0x80000000u | name_index;
}

template <class T>
constexpr bool builtin_type = std::is_void_v<T> || QMetaTypeId2<T>::IsBuiltIn;

// A type's name as moc and QMetaObject::normalizedType write it: a const
// reference is the type itself, no spaces but between two words,
// "unsigned int" is "uint" (and the other short names Qt uses).
consteval std::string normalized_type(info t) {
  if (is_lvalue_reference_type(t) && is_const(remove_reference(t)))
    t = remove_cv(remove_reference(t));
  std::string s(display_string_of(t));
  auto word = [](char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
  };
  // Short names, longest first, on whole words.
  constexpr std::pair<std::string_view, std::string_view> names[] = {
      {"unsigned long long", "qulonglong"}, {"long long", "qlonglong"},
      {"unsigned int", "uint"},             {"unsigned short", "ushort"},
      {"unsigned long", "ulong"},           {"unsigned char", "uchar"},
  };
  for (auto [from, to] : names)
    for (std::size_t at = s.find(from); at != std::string::npos; at = s.find(from, at + to.size())) {
      std::size_t end = at + from.size();
      if ((at > 0 && word(s[at - 1])) || (end < s.size() && word(s[end]))) {
        at += 1;
        continue;
      }
      s.replace(at, from.size(), to);
    }
  std::string out;
  for (std::size_t i = 0; i < s.size(); ++i) {
    if (s[i] == ' ' && !(i > 0 && word(s[i - 1]) && i + 1 < s.size() && word(s[i + 1])))
      continue;
    out += s[i];
  }
  return out;
}

template <class C, class F> using member_function_pointer = F C::*;

// The class as a name usable in the scope define_outside puts declarations in
// (the namespace of the outermost class).
consteval token_sequence class_name(info cls) {
  info p = parent_of(cls);
  token_sequence own = ^^{ \(id(identifier_of(cls))) };
  if (is_type(p) && is_class_type(p))
    return ^^{ \(class_name(p)) :: \(own) };
  return own;
}

// The string table.
struct strings {
  std::vector<std::string> items;
  consteval unsigned add(std::string_view s) {
    for (unsigned i = 0; i < items.size(); ++i)
      if (items[i] == s)
        return i;
    items.push_back(std::string(s));
    return items.size() - 1;
  }
  // A type's entry: only a type that is not built in has its name here.
  consteval unsigned add_type(info t) {
    return extract<bool>(substitute(^^builtin_type, {t})) ? 0 : add(normalized_type(t));
  }
};

consteval token_sequence access_flag(info m) {
  if (is_public(m))
    return ^^{ QtMocConstants::AccessPublic };
  if (is_protected(m))
    return ^^{ QtMocConstants::AccessProtected };
  return ^^{ QtMocConstants::AccessPrivate };
}

consteval token_sequence num(unsigned v) { return ^^{ \(reflect_constant(v)) }; }

// The members of the class that hold the generated code, as Q_OBJECT declares
// them, and the accessors and notify signal of each property.
consteval token_sequence object_members(info cls) {
  token_sequence ts = ^^{
  public:
    static const QMetaObject staticMetaObject;
    const QMetaObject *metaObject() const override;
    void *qt_metacast(const char *) override;
    int qt_metacall(QMetaObject::Call, int, void **) override;
    static inline QString tr(const char *s, const char *c = nullptr, int n = -1)
    { return staticMetaObject.tr(s, c, n); }
  private:
    struct qt_meta_tag {};
    template <typename> static constexpr auto qt_create_metaobjectdata();
    template <typename Tag> static constexpr inline auto qt_staticMetaObjectContent =
        qt_create_metaobjectdata<Tag>();
    template <typename Tag> static constexpr inline auto qt_staticMetaObjectStaticContent =
        qt_staticMetaObjectContent<Tag>.staticData;
    template <typename Tag> static constexpr inline auto qt_staticMetaObjectRelocatingContent =
        qt_staticMetaObjectContent<Tag>.relocatingData;
    static void qt_static_metacall(QObject *, QMetaObject::Call, int, void **);
    struct QPrivateSignal { explicit QPrivateSignal() = default; };
  };
  for (info m : all_members(cls)) {
    if (!is_property(m))
      continue;
    std::string name = property_name(m);
    std::string cap = upper_first(name);
    info type = type_of(m);
    ts += ^^{
    public:
      \(type) \(id(name))() const { return this->\(id(identifier_of(m))); }
      void \(id("set", cap))(\(type) v) {
        if (this->\(id(identifier_of(m))) == v)
          return;
        this->\(id(identifier_of(m))) = v;
        \(id(name, "Changed"))(this->\(id(identifier_of(m))));
      }
      @::qt::signal void \(id(name, "Changed"))(\(type) \(id(name)));
    };
  }
  return ts;
}

// Everything moc would generate for the complete class cls.
consteval token_sequence generated(info cls) {
  token_sequence C = class_name(cls);
  std::vector<info> methods = methods_of(cls);
  std::vector<info> nsignals = signals_of(cls);
  std::vector<info> props = properties_of(cls);
  std::vector<info> bases = bases_of(cls, access_context::unchecked());
  if (bases.empty())
    throw "qt::object: the class must derive from QObject";
  info base = type_of(bases[0]);

  strings str;
  str.add(identifier_of(cls));

  // Methods.
  list_builder method_data(^^{ , });
  token_sequence invoke, index_of;
  for (unsigned i = 0; i < methods.size(); ++i) {
    info f = methods[i];
    std::vector<info> params = parameters_of(f);
    unsigned name = str.add(identifier_of(f));
    unsigned tag = str.add("");
    info ret = return_type_of(f);
    unsigned ret_name = str.add_type(ret);
    list_builder param_data(^^{ , });
    list_builder call_args(^^{ , });
    for (unsigned k = 0; k < params.size(); ++k) {
      info pt = type_of(params[k]);
      unsigned pt_name = str.add_type(pt);
      unsigned p_name = str.add(has_identifier(params[k]) ? identifier_of(params[k]) : "");
      param_data += ^^{ { ::qt::detail::type_id<\(pt)>(\(num(pt_name))), \(num(p_name)) } };
      call_args += ^^{ *reinterpret_cast<std::add_pointer_t<std::remove_cvref_t<\(pt)>>>(_a[\(num(k + 1))]) };
    }
    token_sequence kind = is_signal(f) ? ^^{ QtMocHelpers::SignalData } : ^^{ QtMocHelpers::SlotData };
    token_sequence plist = params.empty() ? ^^{ } : ^^{ , {{ \(param_data) }} };
    method_data += ^^{
      \(kind)<\(type_of(f))>(\(num(name)), \(num(tag)), \(access_flag(f)),
                             ::qt::detail::type_id<\(ret)>(\(num(ret_name))) \(plist))
    };
    if (ret == ^^void)
      invoke += ^^{ case \(num(i)): _t->\(id(identifier_of(f)))(\(call_args)); break; };
    else
      invoke += ^^{
        case \(num(i)): {
          \(ret) _r = _t->\(id(identifier_of(f)))(\(call_args));
          if (_a[0]) *reinterpret_cast<\(ret) *>(_a[0]) = std::move(_r);
        } break;
      };
    if (is_signal(f))
      index_of += ^^{
        if (QtMocHelpers::indexOfMethod<::qt::detail::member_function_pointer<\(C), \(type_of(f))>>(
                _a, &\(C)::\(id(identifier_of(f))), \(num(i))))
          return;
      };
  }

  // Properties.
  list_builder prop_data(^^{ , });
  token_sequence read, write;
  for (unsigned i = 0; i < props.size(); ++i) {
    info m = props[i];
    std::string pname = property_name(m);
    info type = type_of(m);
    unsigned name = str.add(pname);
    unsigned type_name = str.add_type(type);
    unsigned notify = 0;
    std::string notify_name = pname + "Changed";
    for (unsigned k = 0; k < nsignals.size(); ++k)
      if (identifier_of(nsignals[k]) == notify_name)
        notify = k;
    prop_data += ^^{
      QtMocHelpers::PropertyData<\(type)>(\(num(name)), ::qt::detail::type_id<\(type)>(\(num(type_name))),
          QtMocConstants::DefaultPropertyFlags | QtMocConstants::Writable | QtMocConstants::StdCppSet,
          \(num(notify)))
    };
    read += ^^{ case \(num(i)): *reinterpret_cast<\(type) *>(_v) = _t->\(id(pname))(); break; };
    write += ^^{ case \(num(i)): _t->\(id("set", upper_first(pname)))(*reinterpret_cast<\(type) *>(_v)); break; };
  }

  list_builder string_data(^^{ , });
  for (const std::string &s : str.items)
    string_data += ^^{ \(str_lit(s)) };

  unsigned nmethods = methods.size(), nprops = props.size();
  return ^^{
    template <> constexpr inline auto \(C)::qt_create_metaobjectdata<\(C)::qt_meta_tag>() {
      QtMocHelpers::StringRefStorage qt_stringData { \(string_data) };
      QtMocHelpers::UintData qt_methods { \(method_data) };
      QtMocHelpers::UintData qt_properties { \(prop_data) };
      QtMocHelpers::UintData qt_enums { };
      return QtMocHelpers::metaObjectData<\(C), \(C)::qt_meta_tag>(
          QtMocConstants::MetaObjectFlag{}, qt_stringData, qt_methods, qt_properties, qt_enums);
    }

    inline const QMetaObject \(C)::staticMetaObject = { {
      QMetaObject::SuperData::link<\(base)::staticMetaObject>(),
      qt_staticMetaObjectStaticContent<\(C)::qt_meta_tag>.stringdata,
      qt_staticMetaObjectStaticContent<\(C)::qt_meta_tag>.data,
      qt_static_metacall,
      nullptr,
      qt_staticMetaObjectRelocatingContent<\(C)::qt_meta_tag>.metaTypes,
      nullptr
    } };

    inline void \(C)::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a) {
      auto *_t = static_cast<\(C) *>(_o);
      (void)_t;
      if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
          \(invoke)
          default: ;
        }
      }
      if (_c == QMetaObject::IndexOfMethod) {
        \(index_of)
      }
      if (_c == QMetaObject::ReadProperty) {
        void *_v = _a[0];
        (void)_v;
        switch (_id) {
          \(read)
          default: break;
        }
      }
      if (_c == QMetaObject::WriteProperty) {
        void *_v = _a[0];
        (void)_v;
        switch (_id) {
          \(write)
          default: break;
        }
      }
    }

    inline const QMetaObject *\(C)::metaObject() const {
      return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
    }

    inline void *\(C)::qt_metacast(const char *_clname) {
      if (!_clname) return nullptr;
      if (!strcmp(_clname, qt_staticMetaObjectStaticContent<\(C)::qt_meta_tag>.strings))
        return static_cast<void *>(this);
      return \(base)::qt_metacast(_clname);
    }

    inline int \(C)::qt_metacall(QMetaObject::Call _c, int _id, void **_a) {
      _id = \(base)::qt_metacall(_c, _id, _a);
      if (_id < 0)
        return _id;
      if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < \(num(nmethods)))
          qt_static_metacall(this, _c, _id, _a);
        _id -= \(num(nmethods));
      }
      if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < \(num(nmethods)))
          *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= \(num(nmethods));
      }
      if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
          || _c == QMetaObject::ResetProperty || _c == QMetaObject::BindableProperty
          || _c == QMetaObject::RegisterPropertyMetaType) {
        qt_static_metacall(this, _c, _id, _a);
        _id -= \(num(nprops));
      }
      return _id;
    }
  };
}

consteval decorator_result finish(info cls) { return define_outside(generated(cls)); }

// The decorator a @qt::property macro call stands for.
struct property_decorator {
  const char *name;   // empty: derived from the data member's name
  consteval decorator_result operator()(info m) const {
    if (!is_nonstatic_data_member(m))
      throw "qt::property: applies to a non-static data member";
    std::string n = name;
    if (n.empty()) {
      n = identifier_of(m);
      if (n.starts_with("m_"))
        n = n.substr(2);
    }
    annotate(m, reflect_constant(property_tag{define_static_string(n)}));
    return keep();
  }
};

consteval token_sequence property_macro(token_sequence, token_sequence args) {
  std::string name = args.empty() ? std::string() : std::string(display_string_of(args));
  return ^^{ @(::qt::detail::property_decorator{\(str_lit(name))}) };
}
} // namespace detail

// @qt::object on a class derived from QObject: generates its meta-object.
consteval std::meta::decorator_result object(std::meta::info cls) {
  return std::meta::add_members(detail::object_members(cls))
      .with_next(std::meta::on_finalize(^^detail::finish));
}

// @qt::signal on a member function declared without a body: a signal; the
// decorator gives it its body.
consteval std::meta::decorator_result signal(std::meta::info f) {
  using namespace std::meta;
  annotate(f, reflect_constant(detail::signal_tag{}));
  std::vector<info> params = parameters_of(f);
  list_builder args(^^{ , });
  for (info p : params)   // by reflection: a parameter may have no name
    args += ^^{ \(p) };
  token_sequence index = ^^{ ::qt::detail::signal_index(\(reflect_constant(f))) };
  if (params.empty())
    set_body(f, ^^{ { QMetaObject::activate(this, &staticMetaObject, \(index), nullptr); } });
  else
    set_body(f, ^^{ { QMetaObject::activate<void>(this, &staticMetaObject, \(index), nullptr, \(args)); } });
  return keep();
}

// @qt::slot on a member function: a slot.
consteval std::meta::decorator_result slot(std::meta::info f) {
  std::meta::annotate(f, std::meta::reflect_constant(detail::slot_tag{}));
  return std::meta::keep();
}

// @qt::property or @qt::property(name) on a non-static data member: a property
// with a getter, a setter and a notify signal (name, setName, nameChanged).
consteval property!(...) = detail::property_macro;
} // namespace qt
