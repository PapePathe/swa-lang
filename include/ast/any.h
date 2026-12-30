#pragma once

#include <ast/type.h>

#include <optional>
#include <string>
#include <vector>

enum class AnyKind { Zero, Bool, Byte, Int, Float, String, List, Map };

const std::vector<std::string> ANY_KIND_NAMES = {
    "zero",    "a bool",   "a byte", "an int",
    "a float", "a string", "a list", "a map"};

bool isZero(const Type *type);
std::optional<AnyKind> anyKind(const Type *type);
