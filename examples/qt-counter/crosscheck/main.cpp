// The cross-check: for each class, the meta-object qt_meta.hpp generated
// agrees with the one Qt's QMetaObjectBuilder builds from the class's
// description (crosscheck.hpp). A disagreement fails the compile, with the
// list of differences as the message. At run time the program prints what
// differs only in layout.
#include "../decorators/counter.h"
#include "crosscheck.hpp"
#include "samples.h"

#include <cstdio>

// The meta-object's meta-type refers to the constructor (defined in the
// decorators stage's main.cpp there).
Counter::Counter(QObject *parent) : QObject(parent) {}

static_assert(qtx::diffs<Counter>.empty(), qtx::diffs<Counter>);
static_assert(qtx::diffs<Sample>.empty(), qtx::diffs<Sample>);
static_assert(qtx::diffs<Derived>.empty(), qtx::diffs<Derived>);
static_assert(qtx::diffs<Leaf>.empty(), qtx::diffs<Leaf>);
static_assert(qtx::diffs<Panel>.empty(), qtx::diffs<Panel>);
static_assert(qtx::diffs<Box<int>>.empty(), qtx::diffs<Box<int>>);
static_assert(qtx::diffs<Box<QString>>.empty(), qtx::diffs<Box<QString>>);
static_assert(qtx::diffs<IntBox>.empty(), qtx::diffs<IntBox>);

template <class... C> int run() {
    for (std::string_view n : {qtx::notes<C>...})
        if (!n.empty())
            std::printf("%.*s\n", int(n.size()), n.data());
    // At run time: each meta-object in its chain (superclass, offsets,
    // signatures as Qt normalizes them).
    std::string chain = (qtx::chain_diffs<C>() + ...);
    if (!chain.empty()) {
        std::printf("FAIL\n%s", chain.c_str());
        return 1;
    }
    std::printf(
        "OK (%zu classes: qt_meta.hpp agrees with QMetaObjectBuilder)\n",
        sizeof...(C));
    return 0;
}

int main() {
    return run<Counter, Sample, Derived, Leaf, Panel, Box<int>, Box<QString>,
               IntBox>();
}
