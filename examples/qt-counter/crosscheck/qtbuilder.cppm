// Native code (MSVC ABI, links Qt6Core): Qt's own QMetaObjectBuilder builds
// the meta-object of a description; its tables come back as wire data. This
// is the reference the meta-object qt_meta.hpp generates is checked against.
module;
#include "meta_wire.hpp"
#include <QtCore/QObject>
#include <QtCore/private/qmetaobjectbuilder_p.h>
#include <QtCore/private/qmetaobject_p.h>
#include <algorithm>
#include <cstdlib>
#include <string>
export module qtbuilder;

consteval std::meta::decorator_result impl(std::meta::info f) {
    return std::meta::native_consteval_implementation_as(f, "");
}

static QByteArray bytes(const std::string &s) {
    return QByteArray(s.data(), qsizetype(s.size()));
}

export namespace qtx {
// The native code sees what the module makes visible (its types too).
using qtx::description;
using qtx::enumerator;
using qtx::method;
using qtx::property;
using qtx::tables;

@impl tables build(description d) {
    QMetaObjectBuilder b;
    b.setClassName(bytes(d.class_name));
    // Only the superclass pointer depends on it, and the tables do not hold it.
    b.setSuperClass(&QObject::staticMetaObject);
    // The builder keeps the signals apart from the other methods (signal(i),
    // indexOfSignal); the meta-object it builds has them first, as moc does.
    std::vector<std::pair<std::string, std::string>>
        signal_sigs; // name, signature
    for (const method &m : d.methods) {
        std::string sig = m.name + "(";
        for (size_t i = 0; i != m.param_types.size(); ++i)
            sig += (i ? "," : "") + m.param_types[i];
        sig += ")";
        QMetaMethodBuilder mb;
        if (m.kind == 0) {
            mb = b.addSignal(bytes(sig));
            signal_sigs.emplace_back(m.name, sig);
        } else if (m.kind == 1) {
            mb = b.addSlot(bytes(sig));
        } else {
            mb = b.addMethod(bytes(sig));
        }
        mb.setReturnType(bytes(m.return_type));
        QList<QByteArray> names;
        for (const std::string &n : m.param_names)
            names << bytes(n);
        mb.setParameterNames(names);
        mb.setAccess(QMetaMethod::Access(m.access));
        mb.setConst(m.is_const);
    }
    for (const enumerator &e : d.enumerators) {
        QMetaEnumBuilder eb = b.addEnumerator(bytes(e.name));
        if (!e.alias.empty())
            eb.setEnumName(bytes(e.alias));
        eb.setIsFlag(e.is_flag);
        eb.setIsScoped(e.is_scoped);
        for (size_t i = 0; i != e.keys.size(); ++i)
            eb.addKey(bytes(e.keys[i]), e.values[i]);
    }
    for (const property &p : d.properties) {
        // The notify signal by its name (a missing one shows as a difference).
        int notifier = -1;
        for (const auto &[name, sig] : signal_sigs)
            if (name == p.notify)
                notifier = b.indexOfSignal(
                    QMetaObject::normalizedSignature(sig.c_str()));
        QMetaPropertyBuilder pb =
            b.addProperty(bytes(p.name), bytes(p.type), notifier);
        pb.setReadable(p.readable);
        pb.setWritable(p.writable);
        pb.setResettable(p.resettable);
        pb.setStdCppSet(p.std_cpp_set);
        pb.setDesignable(p.designable);
        pb.setScriptable(p.scriptable);
        pb.setStored(p.stored);
        pb.setUser(p.user);
        pb.setConstant(p.constant);
        pb.setFinal(p.final_);
        pb.setRequired(p.required);
        pb.setBindable(p.bindable);
        pb.setEnumOrFlag(p.enum_or_flag);
    }
    QMetaObject *mo = b.toMetaObject();

    tables t;
    const auto *h = QMetaObjectPrivate::get(mo);
    int end = int(sizeof(QMetaObjectPrivate) / sizeof(int));
    end = std::max(end,
                   h->methodData +
                       h->methodCount * int(QMetaObjectPrivate::IntsPerMethod));
    end = std::max(end, h->propertyData +
                            h->propertyCount *
                                int(QMetaObjectPrivate::IntsPerProperty));
    end = std::max(end, h->enumeratorData +
                            h->enumeratorCount *
                                int(QMetaObjectPrivate::IntsPerEnum));
    end = std::max(end, h->constructorData +
                            h->constructorCount *
                                int(QMetaObjectPrivate::IntsPerMethod));
    // Parameter blocks and enum keys follow the headers: up to the end-of-data
    // zero after the last block, found from the blocks themselves.
    for (int i = 0; i != h->methodCount; ++i) {
        const uint *m =
            mo->d.data + h->methodData + i * QMetaObjectPrivate::IntsPerMethod;
        end = std::max(end, int(m[2] + 1 + 2 * m[1]));
    }
    for (int i = 0; i != h->enumeratorCount; ++i) {
        const uint *e = mo->d.data + h->enumeratorData +
                        i * QMetaObjectPrivate::IntsPerEnum;
        end = std::max(end, int(e[4] + 2 * e[3]));
    }
    t.data.assign(mo->d.data, mo->d.data + end);
    // The string table: pairs (offset, length), then the characters; the first
    // offset is where the characters start.
    const uint *sd = mo->d.stringdata;
    unsigned count = sd[0] / (2 * sizeof(uint));
    for (unsigned i = 0; i != count; ++i)
        t.strings.emplace_back(reinterpret_cast<const char *>(sd) + sd[2 * i],
                               sd[2 * i + 1]);
    std::free(mo);
    return t;
}
} // namespace qtx
