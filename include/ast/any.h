#pragma once

#include <ast/type.h>

#include <optional>
#include <string>
#include <vector>

enum class AnyKind { Zero, Bool, Byte, Int, Int64, Float, String, List, Map };

const std::vector<std::string> ANY_KIND_NAMES = {
    "zero",    "a bool",   "a byte", "an int", "an int64",
    "a float", "a string", "a list", "a map"};

bool isZero(const Type *type);
std::optional<AnyKind> anyKind(const Type *type);
