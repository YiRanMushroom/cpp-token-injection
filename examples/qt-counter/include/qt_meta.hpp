// qt_meta.hpp: Qt meta-objects without moc, from decorators and reflection.
//
//   @qt::object
//   class Counter : public QObject {
//   public:
//     @qt::property int m_value = 0;          // value() / setValue() /
//     valueChanged(int)
//     @qt::property(count) int m_n = 0;       // an explicit name: count() /
//     setCount() / countChanged(int)
//     @qt::slot   void increment() { setValue(value() + 1); }
//     @qt::signal void overflowed();          // the decorator gives the signal
//     its body
//   };
//
// Also: @qt::enumeration / @qt::flags on a nested enum (Q_ENUM / Q_FLAG; a
// property of that type is an enum property), and @qt::object on a class
// template, before or after the template-head (each specialization gets a
// meta-object when it is instantiated, named like "Box<int>"; code in the
// template calls the accessors as this->setValue(v), the members being the
// specialization's; staticMetaObject is a reference there). The superclass is
// the first base.
//
// The member decorators mark their member (an annotation). @qt::signal also
// gives the signal its body. @qt::object, at the closing brace of the class,
// adds what Q_OBJECT declares, plus the accessors and the notify signal of each
// property. When the class is complete, it generates what moc would have
// generated: the meta-object data (with Qt's QtMocHelpers, as moc does),
// staticMetaObject, metaObject(), qt_metacast(), qt_metacall() and
// qt_static_metacall(). Everything is derived from the class by reflection.
#pragma once

#include <gtl/tokens>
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
    const char *name; // the property's name (static storage)
};
struct enum_tag {
    bool is_flag; // @qt::flags (Q_FLAG) rather than @qt::enumeration (Q_ENUM)
};

consteval bool has_annotation(info m, info type) {
    return !annotations_of_with_type(m, type).empty();
}
consteval bool is_signal(info m) {
    return is_function(m) && has_annotation(m, ^^signal_tag);
}
consteval bool is_slot(info m) {
    return is_function(m) && has_annotation(m, ^^slot_tag);
}
consteval bool is_property(info m) {
    return is_nonstatic_data_member(m) && has_annotation(m, ^^property_tag);
}
consteval std::string property_name(info m) {
    return extract<property_tag>(annotations_of_with_type(m, ^^property_tag)[0])
        .name;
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
consteval bool is_qt_enum(info m) {
    return is_type(m) && is_enum_type(m) && has_annotation(m, ^^enum_tag);
}
// The enums of the meta-object, in member declaration order.
consteval std::vector<info> enums_of(info cls) {
    std::vector<info> r;
    for (info m : all_members(cls))
        if (is_qt_enum(m))
            r.push_back(m);
    return r;
}
consteval bool is_flag_enum(info e) {
    return extract<enum_tag>(annotations_of_with_type(e, ^^enum_tag)[0])
        .is_flag;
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
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
               (c >= '0' && c <= '9') || c == '_';
    };
    // Short names, longest first, on whole words.
    constexpr std::pair<std::string_view, std::string_view> names[] = {
        {"unsigned long long", "qulonglong"},
        {"long long", "qlonglong"},
        {"unsigned int", "uint"},
        {"unsigned short", "ushort"},
        {"unsigned long", "ulong"},
        {"unsigned char", "uchar"},
    };
    for (auto [from, to] : names)
        for (std::size_t at = s.find(from); at != std::string::npos;
             at = s.find(from, at + to.size())) {
            std::size_t end = at + from.size();
            if ((at > 0 && word(s[at - 1])) ||
                (end < s.size() && word(s[end]))) {
                at += 1;
                continue;
            }
            s.replace(at, from.size(), to);
        }
    std::string out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == ' ' &&
            !(i > 0 && word(s[i - 1]) && i + 1 < s.size() && word(s[i + 1])))
            continue;
        out += s[i];
    }
    return out;
}

template <class C, class F> using member_function_pointer = F C::*;

// The class as a name usable in the scope define_outside puts declarations in
// (the namespace of the outermost class).
consteval token_sequence class_name(info cls) {
    token_sequence own;
    if (has_template_arguments(cls)) {
        // A specialization of a class template: Box<int>.
        token_sequence args;
        bool first = true;
        for (info a : template_arguments_of(cls)) {
            args += first ? ^^{ \(a) } : ^^{ , \(a) };
            first = false;
        }
        own = ^^{ \(id(identifier_of(template_of(cls)))) < \(args) > };
    } else {
        own = ^^{ \(id(identifier_of(cls))) };
    }
    info p = parent_of(cls);
    if (is_type(p) && is_class_type(p))
        return ^^{ \(class_name(p)) :: \(own) };
    return own;
}

// The class's name in the meta-object: its identifier, or for a specialization
// of a class template the specialization as written ("Box<int>"; moc has no
// templates, this is our choice).
consteval std::string meta_class_name(info cls) {
    if (has_template_arguments(cls))
        return normalized_type(cls);
    return std::string(identifier_of(cls));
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
        return extract<bool>(substitute(^^builtin_type, {t}))
                   ? 0
                   : add(normalized_type(t));
    }
};

consteval token_sequence access_flag(info m) {
    if (is_public(m))
        return ^^{ QtMocConstants::AccessPublic };
    if (is_protected(m))
        return ^^{ QtMocConstants::AccessProtected };
    return ^^{ QtMocConstants::AccessPrivate };
}

consteval token_sequence num(unsigned v) {
    return ^^{ \(reflect_constant(v)) };
}

// The superclass: the first base.
consteval info first_base(info cls) {
    std::vector<info> bases = bases_of(cls, access_context::unchecked());
    if (bases.empty())
        throw "qt::object: the class must derive from QObject";
    return type_of(bases[0]);
}
template <class C> using superclass = [:first_base(^^C):];

// The members of the class that hold the generated code, as Q_OBJECT declares
// them. For a class, they are only declared; the definitions follow the
// complete class (generated).
consteval token_sequence fixed_members(info cls) {
    return ^^{
        public:
          static const QMetaObject staticMetaObject;
          const QMetaObject *metaObject() const override;
          void *qt_metacast(const char *) override;
          int qt_metacall(QMetaObject::Call, int, void **) override;
          static inline QString tr(const char *s, const char *c = nullptr, int n = -1)
          { return staticMetaObject.tr(s, c, n); }
        private:
          template <typename> static constexpr auto qt_create_metaobjectdata();
          static void qt_static_metacall(QObject *, QMetaObject::Call, int, void **);
          struct qt_meta_tag {};
          template <typename Tag> static constexpr inline auto qt_staticMetaObjectContent =
              qt_create_metaobjectdata<Tag>();
          template <typename Tag> static constexpr inline auto qt_staticMetaObjectStaticContent =
              qt_staticMetaObjectContent<Tag>.staticData;
          template <typename Tag> static constexpr inline auto qt_staticMetaObjectRelocatingContent =
              qt_staticMetaObjectContent<Tag>.relocatingData;
          struct QPrivateSignal { explicit QPrivateSignal() = default; };
    };
}

// The members that depend on the class: the accessors and notify signal of each
// property, and what Q_ENUM declares for each enum.
consteval token_sequence class_members(info cls) {
    token_sequence ts;
    for (info e : enums_of(cls))
        ts += ^^{
            public:
              friend constexpr const QMetaObject *qt_getEnumMetaObject(\(e)) noexcept { return &staticMetaObject; }
              friend constexpr const char *qt_getEnumName(\(e)) noexcept { return \(str_lit(identifier_of(e))); }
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

// For a specialization of a class template, all of it: the members that
// depend on the class (class_members), then what Q_OBJECT declares, defined in
// the class. A specialization cannot be given definitions after it, as
// generated() gives a class, so the code moc would generate comes from
// consteval blocks in the bodies, which name the specialization by its
// reflection. qt_create_metaobjectdata's body is read where it is, before the
// initializer of staticMetaObject needs its deduced type, and its block sees
// every member before it; the other bodies are read when they are used, once
// the specialization is complete.
consteval token_sequence specialization_members(info spec) {
    token_sequence self = ^^{ \(reflect_constant(spec)) };
    return class_members(spec) + ^^{
        private:
          template <typename> static constexpr auto qt_create_metaobjectdata() {
            consteval { queue_injection(::qt::detail::metadata_body(\(self))); }
          }
          static void qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a) {
            consteval { queue_injection(::qt::detail::static_metacall_body(\(self))); }
          }
          struct qt_meta_tag {};
          template <typename Tag> static constexpr inline auto qt_staticMetaObjectContent =
              qt_create_metaobjectdata<Tag>();
          template <typename Tag> static constexpr inline auto qt_staticMetaObjectStaticContent =
              qt_staticMetaObjectContent<Tag>.staticData;
          template <typename Tag> static constexpr inline auto qt_staticMetaObjectRelocatingContent =
              qt_staticMetaObjectContent<Tag>.relocatingData;
          struct QPrivateSignal { explicit QPrivateSignal() = default; };
          // The meta-object is a member of a nested template, so that its
          // initializer is checked when it is used; staticMetaObject refers to it.
          template <typename Tag> struct qt_meta_object_holder {
            static inline const QMetaObject value = { {
              QMetaObject::SuperData::link<\(first_base(spec))::staticMetaObject>(),
              qt_staticMetaObjectStaticContent<Tag>.stringdata,
              qt_staticMetaObjectStaticContent<Tag>.data,
              qt_static_metacall,
              nullptr,
              qt_staticMetaObjectRelocatingContent<Tag>.metaTypes,
              nullptr
            } };
          };
        public:
          static constexpr const QMetaObject &staticMetaObject = qt_meta_object_holder<qt_meta_tag>::value;
          const QMetaObject *metaObject() const override {
            return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
          }
          void *qt_metacast(const char *_clname) override {
            consteval { queue_injection(::qt::detail::metacast_body(\(self))); }
          }
          int qt_metacall(QMetaObject::Call _c, int _id, void **_a) override {
            consteval { queue_injection(::qt::detail::metacall_body(\(self))); }
          }
          static inline QString tr(const char *s, const char *c = nullptr, int n = -1)
          { return staticMetaObject.tr(s, c, n); }
    };
}

// The bodies of what moc generates for the complete class cls (a class, or a
// specialization of a class template). They name the class as class_name does,
// so they are valid both in its scope and in the scope define_outside uses.

// qt_create_metaobjectdata: the strings, methods, properties and enums.
consteval token_sequence metadata_body(info cls) {
    token_sequence C = class_name(cls);
    std::vector<info> methods = methods_of(cls);
    std::vector<info> nsignals = signals_of(cls);
    std::vector<info> props = properties_of(cls);
    std::vector<info> enums = enums_of(cls);

    strings str;
    std::string cname = meta_class_name(cls);
    str.add(cname);

    // Methods.
    gtl::list_builder method_data(^^{ , });
    for (info f : methods) {
        std::vector<info> params = parameters_of(f);
        unsigned name = str.add(identifier_of(f));
        unsigned tag = str.add("");
        info ret = return_type_of(f);
        unsigned ret_name = str.add_type(ret);
        gtl::list_builder param_data(^^{ , });
        for (info p : params) {
            info pt = type_of(p);
            unsigned pt_name = str.add_type(pt);
            unsigned p_name =
                str.add(has_identifier(p) ? identifier_of(p) : "");
            param_data +=
                ^^{ { ::qt::detail::type_id<\(pt)>(\(num(pt_name))), \(num(p_name)) } };
        }
        token_sequence kind = is_signal(f) ? ^^{ QtMocHelpers::SignalData }
                                           : ^^{ QtMocHelpers::SlotData };
        token_sequence plist =
            params.empty() ? ^^{ } : ^^{ , {{ \(param_data) }} };
        method_data += ^^{
            \(kind)<\(type_of(f))>(\(num(name)), \(num(tag)), \(access_flag(f)),
                                   ::qt::detail::type_id<\(ret)>(\(num(ret_name))) \(plist))
        };
    }

    // Properties.
    gtl::list_builder prop_data(^^{ , });
    for (info m : props) {
        std::string pname = property_name(m);
        info type = type_of(m);
        unsigned name = str.add(pname);
        // An enum of the meta-object: its name qualified with the class, as moc
        // writes it, and EnumOrFlag.
        bool own_enum = is_qt_enum(type) && parent_of(type) == cls;
        unsigned type_name =
            own_enum ? str.add(cname + "::" + std::string(identifier_of(type)))
                     : str.add_type(type);
        token_sequence enum_flag =
            own_enum ? ^^{ | QtMocConstants::EnumOrFlag } : ^^{ };
        unsigned notify = 0;
        std::string notify_name = pname + "Changed";
        for (unsigned k = 0; k < nsignals.size(); ++k)
            if (identifier_of(nsignals[k]) == notify_name)
                notify = k;
        prop_data += ^^{
            QtMocHelpers::PropertyData<\(type)>(\(num(name)), ::qt::detail::type_id<\(type)>(\(num(type_name))),
                QtMocConstants::DefaultPropertyFlags | QtMocConstants::Writable | QtMocConstants::StdCppSet
                \(enum_flag), \(num(notify)))
        };
    }

    // Enums: name, alias (the same), flags, then the enumerators.
    gtl::list_builder enum_data(^^{ , });
    for (info e : enums) {
        unsigned ename = str.add(identifier_of(e));
        gtl::list_builder entries(^^{ , });
        for (info en : enumerators_of(e))
            entries +=
                ^^{ { \(num(str.add(identifier_of(en)))), \(e)::\(id(identifier_of(en))) } };
        token_sequence eflags =
            is_flag_enum(e) ? ^^{ uint(QtMocConstants::EnumIsFlag) } : ^^{ 0u };
        enum_data += ^^{
            QtMocHelpers::EnumData<\(e)>(\(num(ename)), \(num(ename)), \(eflags)).add({ \(entries) })
        };
    }

    gtl::list_builder string_data(^^{ , });
    for (const std::string &s : str.items)
        string_data += ^^{ \(str_lit(s)) };

    return ^^{
        QtMocHelpers::StringRefStorage qt_stringData { \(string_data) };
        QtMocHelpers::UintData qt_methods { \(method_data) };
        QtMocHelpers::UintData qt_properties { \(prop_data) };
        QtMocHelpers::UintData qt_enums { \(enum_data) };
        return QtMocHelpers::metaObjectData<\(C), \(C)::qt_meta_tag>(
            QtMocConstants::MetaObjectFlag{}, qt_stringData, qt_methods, qt_properties, qt_enums);
    };
}

// qt_static_metacall: invoking a method, the index of a signal, reading and
// writing a property.
consteval token_sequence static_metacall_body(info cls) {
    token_sequence C = class_name(cls);
    std::vector<info> methods = methods_of(cls);
    std::vector<info> props = properties_of(cls);

    token_sequence invoke, index_of;
    for (unsigned i = 0; i < methods.size(); ++i) {
        info f = methods[i];
        std::vector<info> params = parameters_of(f);
        info ret = return_type_of(f);
        gtl::list_builder call_args(^^{ , });
        for (unsigned k = 0; k < params.size(); ++k)
            call_args += ^^{
                *reinterpret_cast<std::add_pointer_t<std::remove_cvref_t<\(type_of(params[k]))>>>(_a[\(num(k + 1))])
            };
        if (ret == ^^void)
            invoke +=
                ^^{ case \(num(i)): _t->\(id(identifier_of(f)))(\(call_args)); break; };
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

    token_sequence read, write;
    for (unsigned i = 0; i < props.size(); ++i) {
        std::string pname = property_name(props[i]);
        info type = type_of(props[i]);
        read +=
            ^^{ case \(num(i)): *reinterpret_cast<\(type) *>(_v) = _t->\(id(pname))(); break; };
        write +=
            ^^{ case \(num(i)): _t->\(id("set", upper_first(pname)))(*reinterpret_cast<\(type) *>(_v)); break; };
    }

    return ^^{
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
    };
}

// qt_metacast: this class by name, else the superclass's.
consteval token_sequence metacast_body(info cls) {
    token_sequence C = class_name(cls);
    return ^^{
        if (!_clname) return nullptr;
        if (!strcmp(_clname, qt_staticMetaObjectStaticContent<\(C)::qt_meta_tag>.strings))
          return static_cast<void *>(this);
        return \(first_base(cls))::qt_metacast(_clname);
    };
}

// qt_metacall: the superclass's first, then this class's methods and
// properties.
consteval token_sequence metacall_body(info cls) {
    token_sequence nmethods = num(methods_of(cls).size());
    token_sequence nprops = num(properties_of(cls).size());
    return ^^{
        _id = \(first_base(cls))::qt_metacall(_c, _id, _a);
        if (_id < 0)
          return _id;
        if (_c == QMetaObject::InvokeMetaMethod) {
          if (_id < \(nmethods))
            qt_static_metacall(this, _c, _id, _a);
          _id -= \(nmethods);
        }
        if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
          if (_id < \(nmethods))
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
          _id -= \(nmethods);
        }
        if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
            || _c == QMetaObject::ResetProperty || _c == QMetaObject::BindableProperty
            || _c == QMetaObject::RegisterPropertyMetaType) {
          qt_static_metacall(this, _c, _id, _a);
          _id -= \(nprops);
        }
        return _id;
    };
}

// The definitions that follow a class (not a class template, which defines
// them in itself: fixed_members).
consteval token_sequence generated(info cls) {
    token_sequence C = class_name(cls);
    return ^^{
        template <> constexpr inline auto \(C)::qt_create_metaobjectdata<\(C)::qt_meta_tag>() {
          \(metadata_body(cls))
        }

        inline const QMetaObject \(C)::staticMetaObject = { {
          QMetaObject::SuperData::link<\(first_base(cls))::staticMetaObject>(),
          qt_staticMetaObjectStaticContent<\(C)::qt_meta_tag>.stringdata,
          qt_staticMetaObjectStaticContent<\(C)::qt_meta_tag>.data,
          qt_static_metacall,
          nullptr,
          qt_staticMetaObjectRelocatingContent<\(C)::qt_meta_tag>.metaTypes,
          nullptr
        } };

        inline void \(C)::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a) {
          \(static_metacall_body(cls))
        }

        inline const QMetaObject *\(C)::metaObject() const {
          return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
        }

        inline void *\(C)::qt_metacast(const char *_clname) {
          \(metacast_body(cls))
        }

        inline int \(C)::qt_metacall(QMetaObject::Call _c, int _id, void **_a) {
          \(metacall_body(cls))
        }
    };
}

consteval decorator_result finish(info cls) {
    return define_outside(generated(cls));
}

// What @qt::object does for each specialization of a class template.
consteval decorator_result object_specialization(info spec) {
    return add_members(specialization_members(spec));
}

// The decorator a @qt::property macro call stands for.
struct property_decorator {
    const char *name; // empty: derived from the data member's name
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
    std::string name =
        args.empty() ? std::string() : std::string(display_string_of(args));
    return ^^{ @(::qt::detail::property_decorator{\(str_lit(name))}) };
}
} // namespace detail

// @qt::object on a class derived from QObject: generates its meta-object. On a
// class template, each specialization gets its own meta-object when it is
// instantiated: written before the template-head, through on_instantiation;
// after it, the decorator runs on the specialization itself.
consteval std::meta::decorator_result object(std::meta::info cls) {
    if (std::meta::is_class_template(cls))
        return std::meta::on_instantiation(^^detail::object_specialization);
    if (std::meta::has_template_arguments(cls))
        return detail::object_specialization(cls);
    std::meta::token_sequence members = detail::fixed_members(cls);
    members += detail::class_members(cls);
    return std::meta::add_members(members).with_next(
        std::meta::on_finalize(^^detail::finish));
}

// @qt::enumeration on an enum member of a @qt::object class: Q_ENUM.
consteval std::meta::decorator_result enumeration(std::meta::info e) {
    std::meta::annotate(e,
                        std::meta::reflect_constant(detail::enum_tag{false}));
    return std::meta::keep();
}

// @qt::flags on an enum member of a @qt::object class: Q_FLAG (the enum is
// both the name and the alias).
consteval std::meta::decorator_result flags(std::meta::info e) {
    std::meta::annotate(e, std::meta::reflect_constant(detail::enum_tag{true}));
    return std::meta::keep();
}

// @qt::signal on a member function declared without a body: a signal; the
// decorator gives it its body. The body names the meta-object as
// this->staticMetaObject: in a class template, the specialization's (spec
// 3a.3), not QObject's, which an unqualified name would find there.
consteval std::meta::decorator_result signal(std::meta::info f) {
    using namespace std::meta;
    annotate(f, reflect_constant(detail::signal_tag{}));
    std::vector<info> params = parameters_of(f);
    gtl::list_builder args(^^{ , });
    for (info p : params) // by reflection: a parameter may have no name
        args += ^^{ \(p) };
    token_sequence index =
        ^^{ ::qt::detail::signal_index(\(reflect_constant(f))) };
    if (params.empty())
        set_body(
            f,
            ^^{ { QMetaObject::activate(this, &this->staticMetaObject, \(index), nullptr); } });
    else
        set_body(
            f,
            ^^{ { QMetaObject::activate<void>(this, &this->staticMetaObject, \(index), nullptr, \(args)); } });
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
