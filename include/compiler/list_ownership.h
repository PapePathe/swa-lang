#pragma once

#include <lexer/lexer.h>

#include <cstddef>
#include <map>
#include <set>
#include <string>

struct UnavailableList {
  enum Reason { GivenAway, ReadFromAny };
  Reason reason;
  std::string name;
  Span span;
  bool renewedInLoop;
};

struct ListOwnership {
  std::map<size_t, UnavailableList> unavailable;
  std::set<size_t> renewedInLoop;
  bool reachable = true;

  void renew(size_t list);
  void merge(const ListOwnership &other);
  void addPreviousTurn(const ListOwnership &previous);
};
