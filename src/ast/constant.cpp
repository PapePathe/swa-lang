#include <ast/constant.h>
#include <ast/node.h>
#include <ast/type.h>

#include <algorithm>

bool isConstant(const Expr *expr) {
  if (const auto *any = dynamic_cast<const ToAnyExpr *>(expr)) {
    return isConstant(any->Value.get());
  }
  if (const auto *name = dynamic_cast<const IdExpr *>(expr)) {
    return name->Constant;
  }
  if (const auto *array = dynamic_cast<const Array_Init_Expr *>(expr)) {
    return std::all_of(
        array->Elements.begin(), array->Elements.end(),
        [](const auto &element) { return isConstant(element.get()); });
  }
  if (expr->datatype && expr->datatype->GetKind() == TypeKind::Array) {
    return false;
  }

  if (const auto *error = dynamic_cast<const ErrorExpr *>(expr)) {
    return dynamic_cast<const StrExpr *>(error->Message.get()) != nullptr;
  }
  if (const auto *minus = dynamic_cast<const UnaryMinusExpr *>(expr)) {
    return isConstant(minus->Right.get());
  }
  if (const auto *arithmetic = dynamic_cast<const ArithmeticExpr *>(expr)) {
    return isConstant(arithmetic->Left.get()) &&
           isConstant(arithmetic->Right.get());
  }

  return dynamic_cast<const NumberExpr *>(expr) ||
         dynamic_cast<const ByteExpr *>(expr) ||
         dynamic_cast<const ZeroExpr *>(expr) ||
         dynamic_cast<const FloatExpr *>(expr) ||
         dynamic_cast<const StrExpr *>(expr) ||
         dynamic_cast<const BoolExpr *>(expr);
}
