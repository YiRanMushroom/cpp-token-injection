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

int main() {
  for (std::string_view n : {qtx::notes<Counter>, qtx::notes<Sample>, qtx::notes<Derived>,
                             qtx::notes<Leaf>})
    if (!n.empty())
      std::printf("%.*s\n", int(n.size()), n.data());
  // At run time: each meta-object in its chain (superclass, offsets,
  // signatures as Qt normalizes them).
  std::string chain = qtx::chain_diffs<Counter>() + qtx::chain_diffs<Sample>() +
                      qtx::chain_diffs<Derived>() + qtx::chain_diffs<Leaf>();
  if (!chain.empty()) {
    std::printf("FAIL\n%s", chain.c_str());
    return 1;
  }
  std::printf("OK (Counter, Sample, Derived, Leaf: qt_meta.hpp agrees with QMetaObjectBuilder)\n");
}
