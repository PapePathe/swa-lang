#pragma once

#include <ast/type.h>
#include <lexer/lexer.h>

#include <cstddef>
#include <map>
#include <memory>
#include <set>
#include <string>

struct UnavailableList {
  enum Reason { GivenAway, Borrowed };
  Reason reason;
  std::string name;
  std::shared_ptr<const Type> type;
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
