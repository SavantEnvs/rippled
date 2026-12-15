// Stand-in for the C++23 container member insert_range (P1206, __cpp_lib_containers_ranges),
// which Debian trixie's libstdc++ 14 lacks (it arrived in libstdc++ 15; upstream CI builds
// with GCC 15 / LLVM 23). libxrpl calls it once, on a std::set
// (include/xrpl/ledger/entries/AmendmentsEntry.h: amendments.insert_range(v)); the
// iterator-pair insert it maps to has the same effect. Force-included (-include) by
// mayhem/CMakeLists.txt; does nothing when the standard library has the feature.
#pragma once
#include <version>
#if !defined(__cpp_lib_containers_ranges)
#include <ranges>
#define insert_range(r) insert(std::ranges::begin(r), std::ranges::end(r))
#endif
