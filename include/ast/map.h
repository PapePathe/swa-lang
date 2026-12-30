#pragma once

#include <ast/node.h>
#include <ast/type.h>

const TypeMap *indexedMap(const Expr *value);
const Array_Access_Expr *mapAccess(const Expr *value);
Array_Access_Expr *mapAccess(Expr *value);
