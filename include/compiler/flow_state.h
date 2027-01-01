#pragma once

#include <compiler/list_ownership.h>

#include <cstddef>
#include <set>
#include <utility>

struct FlowState {
  bool reachable = true;
  std::set<std::pair<size_t, int>> impossibleValues;
  ListOwnership lists;

  void merge(const FlowState &other);
};
