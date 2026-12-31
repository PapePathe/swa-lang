#include <ast/constant.h>
#include <ast/node.h>
#include <ast/type.h>

#include <algorithm>
#include <limits>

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

static int64_t wrap(uint64_t number, const Type *type) {
  switch (type->GetKind()) {
  case TypeKind::Byte:
    return static_cast<uint8_t>(number);
  case TypeKind::Int:
    return static_cast<int32_t>(static_cast<uint32_t>(number));
  default:
    return static_cast<int64_t>(number);
  }
}

template <typename Number>
static std::optional<Number> calculate(const ArithmeticExpr *expr, Number left,
                                       Number right) {
  if (dynamic_cast<const AddExpr *>(expr)) {
    return left + right;
  }
  if (dynamic_cast<const SubExpr *>(expr)) {
    return left - right;
  }
  if (dynamic_cast<const MulExpr *>(expr)) {
    return left * right;
  }
  return std::nullopt;
}

static std::optional<KnownNumber>
knownResult(const ArithmeticExpr *expr, KnownNumber left, KnownNumber right) {
  const bool division = dynamic_cast<const DivExpr *>(expr) != nullptr;
  if (const auto *dividend = std::get_if<float>(&left)) {
    const float divisor = std::get<float>(right);
    return division ? *dividend / divisor : calculate(expr, *dividend, divisor);
  }

  const int64_t dividend = std::get<int64_t>(left);
  const int64_t divisor = std::get<int64_t>(right);
  if (division) {
    if (divisor == 0 ||
        (divisor == -1 && dividend == std::numeric_limits<int64_t>::min())) {
      return std::nullopt;
    }
    return wrap(dividend / divisor, expr->datatype.get());
  }
  const auto result = calculate(expr, static_cast<uint64_t>(dividend),
                                static_cast<uint64_t>(divisor));
  if (!result) {
    return std::nullopt;
  }
  return wrap(*result, expr->datatype.get());
}

static std::optional<KnownNumber> knownNumber(const Expr *expr) {
  if (const auto *number = dynamic_cast<const NumberExpr *>(expr)) {
    return number->Value;
  }
  if (const auto *byte = dynamic_cast<const ByteExpr *>(expr)) {
    return int64_t{byte->Value};
  }
  if (const auto *number = dynamic_cast<const FloatExpr *>(expr)) {
    return static_cast<float>(number->Value);
  }
  if (const auto *name = dynamic_cast<const IdExpr *>(expr)) {
    return name->ConstantValue ? knownNumber(name->ConstantValue)
                               : std::nullopt;
  }
  if (const auto *size = dynamic_cast<const SizeExpr *>(expr)) {
    const auto *array =
        dynamic_cast<const TypeArray *>(size->Value->datatype.get());
    return array ? std::optional<KnownNumber>(static_cast<int64_t>(array->Size))
                 : std::nullopt;
  }
  if (const auto *minus = dynamic_cast<const UnaryMinusExpr *>(expr)) {
    const auto number = knownNumber(minus->Right.get());
    if (!number) {
      return std::nullopt;
    }
    if (const auto *decimal = std::get_if<float>(&*number)) {
      return -*decimal;
    }
    return wrap(-static_cast<uint64_t>(std::get<int64_t>(*number)),
                expr->datatype.get());
  }
  if (const auto *arithmetic = dynamic_cast<const ArithmeticExpr *>(expr)) {
    const auto left = knownNumber(arithmetic->Left.get());
    const auto right = knownNumber(arithmetic->Right.get());
    return left && right && left->index() == right->index()
               ? knownResult(arithmetic, *left, *right)
               : std::nullopt;
  }
  return std::nullopt;
}

std::optional<std::vector<KnownNumber>> calculateConstant(const Expr *expr) {
  if (const auto *name = dynamic_cast<const IdExpr *>(expr);
      name && name->ConstantValue) {
    return calculateConstant(name->ConstantValue);
  }

  const auto *array = dynamic_cast<const Array_Init_Expr *>(expr);
  if (!array) {
    const auto number = knownNumber(expr);
    return number ? std::optional(std::vector{*number}) : std::nullopt;
  }

  std::vector<KnownNumber> numbers;
  for (const auto &element : array->Elements) {
    const auto number = knownNumber(element.get());
    if (!number) {
      return std::nullopt;
    }
    numbers.push_back(*number);
  }
  return numbers;
}
