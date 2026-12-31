#pragma once

#include <ast/expr.h>

#include <cstdint>
#include <optional>
#include <variant>
#include <vector>

using KnownNumber = std::variant<int64_t, float>;

bool isConstant(const Expr *expr);
std::optional<std::vector<KnownNumber>> calculateConstant(const Expr *expr);
