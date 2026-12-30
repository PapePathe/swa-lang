#include <ast/map.h>

const TypeMap *indexedMap(const Expr *value) {
  const Type *type = value->datatype.get();
  if (const auto *pointer = dynamic_cast<const TypePointer *>(type)) {
    type = pointer->T.get();
  }
  return dynamic_cast<const TypeMap *>(type);
}

const Array_Access_Expr *mapAccess(const Expr *value) {
  const auto *access = dynamic_cast<const Array_Access_Expr *>(value);
  return access && indexedMap(access->Array.get()) ? access : nullptr;
}

Array_Access_Expr *mapAccess(Expr *value) {
  auto *access = dynamic_cast<Array_Access_Expr *>(value);
  return access && indexedMap(access->Array.get()) ? access : nullptr;
}
