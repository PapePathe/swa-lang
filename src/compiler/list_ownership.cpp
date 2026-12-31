#include <compiler/list_ownership.h>

#include <algorithm>
#include <iterator>
#include <utility>

void ListOwnership::renew(size_t list) {
  unavailable.erase(list);
  renewedInLoop.insert(list);
}

void ListOwnership::merge(const ListOwnership &other) {
  if (!other.reachable) {
    return;
  }
  if (!reachable) {
    *this = other;
    return;
  }

  for (const auto &[list, entry] : other.unavailable) {
    auto [known, added] = unavailable.emplace(list, entry);
    if (!added && !entry.renewedInLoop) {
      known->second = entry;
    }
  }

  std::set<size_t> renewedInBoth;
  std::set_intersection(renewedInLoop.begin(), renewedInLoop.end(),
                        other.renewedInLoop.begin(), other.renewedInLoop.end(),
                        std::inserter(renewedInBoth, renewedInBoth.end()));
  renewedInLoop = std::move(renewedInBoth);

  std::set<std::pair<size_t, int>> impossibleInBoth;
  std::set_intersection(
      impossibleValues.begin(), impossibleValues.end(),
      other.impossibleValues.begin(), other.impossibleValues.end(),
      std::inserter(impossibleInBoth, impossibleInBoth.end()));
  impossibleValues = std::move(impossibleInBoth);
}

void ListOwnership::addPreviousTurn(const ListOwnership &previous) {
  if (!previous.reachable) {
    return;
  }
  for (const auto &[list, entry] : previous.unavailable) {
    if (!renewedInLoop.count(list)) {
      unavailable.emplace(list, entry);
    }
  }
}
