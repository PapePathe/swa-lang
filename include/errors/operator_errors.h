#pragma once

#include <errors/error.h>

#include <cstddef>
#include <string>

class MismatchedArithmetic : public SwaError {
public:
  MismatchedArithmetic(Span span, TokenType operation,
                       const std::string &symbol, const Type *left,
                       const Type *right)
      : SwaError(ErrorId::MismatchedArithmetic, span,
                 {{"operation", operation},
                  {"operator", symbol},
                  {"left", typeFact(left)},
                  {"right", typeFact(right)}}) {}
};

class UnsupportedArithmetic : public SwaError {
public:
  UnsupportedArithmetic(Span span, const std::string &symbol, const Type *left,
                        const Type *right)
      : SwaError(ErrorId::UnsupportedArithmetic, span,
                 {{"operator", symbol},
                  {"left", typeFact(left)},
                  {"right", typeFact(right)}}) {}
};

class UnsupportedArrayMaths : public SwaError {
public:
  UnsupportedArrayMaths(Span span, const std::string &symbol, const Type *type)
      : SwaError(ErrorId::UnsupportedArrayMaths, span,
                 {{"operator", symbol}, {"type", typeFact(type)}}) {}
};

class DivisionByZero : public SwaError {
public:
  explicit DivisionByZero(Span span)
      : SwaError(ErrorId::DivisionByZero, span) {}
};

class DivisionByMinusOne : public SwaError {
public:
  explicit DivisionByMinusOne(Span span)
      : SwaError(ErrorId::DivisionByMinusOne, span) {}
};

class UnknownDivisor : public SwaError {
public:
  UnknownDivisor(Span span, const std::string &module, TokenType type)
      : SwaError(ErrorId::UnknownDivisor, span,
                 {{"module", module}, {"type", type}}) {}
};

class DivisorMayBeMinusOne : public SwaError {
public:
  DivisorMayBeMinusOne(Span span, const std::string &module)
      : SwaError(ErrorId::DivisorMayBeMinusOne, span, {{"module", module}}) {}
};

class UnknownDivisorOfArray : public SwaError {
public:
  UnknownDivisorOfArray(Span span, const std::string &module)
      : SwaError(ErrorId::UnknownDivisorOfArray, span, {{"module", module}}) {}
};

class ArithmeticOnBools : public SwaError {
public:
  ArithmeticOnBools(Span span, const std::string &symbol)
      : SwaError(ErrorId::ArithmeticOnBools, span, {{"operator", symbol}}) {}
};

class UnsupportedMinus : public SwaError {
public:
  UnsupportedMinus(Span span, const Type *type)
      : SwaError(ErrorId::UnsupportedMinus, span, {{"type", typeFact(type)}}) {}
};

class NotOfNonBool : public SwaError {
public:
  NotOfNonBool(Span span, const Type *type)
      : SwaError(ErrorId::NotOfNonBool, span, {{"type", typeFact(type)}}) {}
};

class LogicalOperandNotBool : public SwaError {
public:
  LogicalOperandNotBool(Span span, const std::string &symbol, const Type *type)
      : SwaError(ErrorId::LogicalOperandNotBool, span,
                 {{"operator", symbol}, {"type", typeFact(type)}}) {}
};

class MismatchedComparison : public SwaError {
public:
  MismatchedComparison(Span span, const Type *left, const Type *right)
      : SwaError(ErrorId::MismatchedComparison, span,
                 {{"left", typeFact(left)}, {"right", typeFact(right)}}) {}
};

class UnsupportedComparison : public SwaError {
public:
  UnsupportedComparison(Span span, const std::string &symbol, const Type *type)
      : SwaError(ErrorId::UnsupportedComparison, span,
                 {{"operator", symbol}, {"type", typeFact(type)}}) {}
};

class ErrorComparison : public SwaError {
public:
  ErrorComparison(Span span, const std::string &symbol, const Type *left,
                  const Type *right)
      : SwaError(ErrorId::ErrorComparison, span,
                 {{"operator", symbol},
                  {"left", typeFact(left)},
                  {"right", typeFact(right)}}) {}
};

class IndexOfNonArray : public SwaError {
public:
  IndexOfNonArray(Span span, const Type *type)
      : SwaError(ErrorId::IndexOfNonArray, span, {{"type", typeFact(type)}}) {}
};

class IndexNotInt : public SwaError {
public:
  explicit IndexNotInt(Span span) : SwaError(ErrorId::IndexNotInt, span) {}
};

class NegativeIndex : public SwaError {
public:
  NegativeIndex(Span span, int64_t index)
      : SwaError(ErrorId::NegativeIndex, span,
                 {{"index", std::to_string(index)}}) {}
};

class IndexOutOfBounds : public SwaError {
public:
  IndexOutOfBounds(Span span, size_t index, size_t size)
      : SwaError(ErrorId::IndexOutOfBounds, span,
                 {{"index", std::to_string(index)},
                  {"size", std::to_string(size)},
                  {"last", std::to_string(size - 1)}}) {}
};

class IndexOutsideList : public SwaError {
public:
  explicit IndexOutsideList(Span span)
      : SwaError(ErrorId::IndexOutsideList, span) {}
};

class EmptyPointer : public SwaError {
public:
  explicit EmptyPointer(Span span) : SwaError(ErrorId::EmptyPointer, span) {}
};

class IndexInEmptyArray : public SwaError {
public:
  IndexInEmptyArray(Span span, size_t index)
      : SwaError(ErrorId::IndexInEmptyArray, span,
                 {{"index", std::to_string(index)}}) {}
};

class EmptyArrayLiteral : public SwaError {
public:
  explicit EmptyArrayLiteral(Span span)
      : SwaError(ErrorId::EmptyArrayLiteral, span) {}
};

class MixedArrayLiteral : public SwaError {
public:
  explicit MixedArrayLiteral(Span span)
      : SwaError(ErrorId::MixedArrayLiteral, span) {}
};
