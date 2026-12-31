#pragma once

#include <ast/type.h>
#include <lexer/lexer.h>

#include <cstddef>
#include <map>
#include <set>
#include <string>
#include <utility>

struct UnavailableList {
  enum Reason { GivenAway, ReadFromAny, ReadFromMap };
  Reason reason;
  TypeKind collection;
  std::string name;
  Span span;
  bool renewedInLoop;
};

struct ListOwnership {
  std::map<size_t, UnavailableList> unavailable;
  std::set<size_t> renewedInLoop;
  bool reachable = true;
  std::set<std::pair<size_t, int>> impossibleValues;

  void renew(size_t list);
  void merge(const ListOwnership &other);
  void addPreviousTurn(const ListOwnership &previous);
};
