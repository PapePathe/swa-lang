#pragma once

#include <cstddef>
#include <set>
#include <utility>

struct FlowState {
  bool reachable = true;
  std::set<std::pair<size_t, int>> impossibleValues;

  void merge(const FlowState &other);
};
