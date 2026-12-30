#pragma once

#include <ast/node.h>

#include <cstddef>
#include <set>
#include <string>
#include <utility>

using Parameter = std::pair<std::string, size_t>;

std::set<Parameter> findKeptParameters(const BlockExpr &program);
