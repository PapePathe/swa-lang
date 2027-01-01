#include <compiler/flow_state.h>

#include <algorithm>
#include <iterator>
#include <utility>

void FlowState::merge(const FlowState &other) {
  if (!other.reachable) {
    return;
  }
  if (!reachable) {
    *this = other;
    return;
  }

  std::set<std::pair<size_t, int>> impossibleInBoth;
  std::set_intersection(
      impossibleValues.begin(), impossibleValues.end(),
      other.impossibleValues.begin(), other.impossibleValues.end(),
      std::inserter(impossibleInBoth, impossibleInBoth.end()));
  impossibleValues = std::move(impossibleInBoth);
  lists.merge(other.lists);
}
