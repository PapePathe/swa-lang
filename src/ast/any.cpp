#include <ast/any.h>

bool isZero(const Type *type) {
  return type->GetKind() == TypeKind::Pointer &&
         static_cast<const TypePointer *>(type)->T->GetKind() == TypeKind::Void;
}

std::optional<AnyKind> anyKind(const Type *type) {
  switch (type->GetKind()) {
  case TypeKind::Bool:
    return AnyKind::Bool;
  case TypeKind::Byte:
    return AnyKind::Byte;
  case TypeKind::Int:
    return AnyKind::Int;
  case TypeKind::Int64:
    return AnyKind::Int64;
  case TypeKind::Float:
    return AnyKind::Float;
  case TypeKind::String:
    return AnyKind::String;
  case TypeKind::Slice:
    if (static_cast<const TypeSlice *>(type)->T->GetKind() == TypeKind::Any) {
      return AnyKind::List;
    }
    return std::nullopt;
  case TypeKind::Map: {
    const auto *map = static_cast<const TypeMap *>(type);
    if (map->Key->GetKind() == TypeKind::String &&
        map->Value->GetKind() == TypeKind::Any) {
      return AnyKind::Map;
    }
    return std::nullopt;
  }
  case TypeKind::Pointer:
    if (isZero(type)) {
      return AnyKind::Zero;
    }
    return std::nullopt;
  default:
    return std::nullopt;
  }
}
