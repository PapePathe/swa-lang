#pragma once

#include <errors/error.h>

#include <cstddef>
#include <string>

class IntOutOfRange : public SwaError {
public:
  explicit IntOutOfRange(Span span) : SwaError(ErrorId::IntOutOfRange, span) {}
};

class UnknownName : public SwaError {
public:
  UnknownName(Span span, const std::string &name)
      : SwaError(ErrorId::UnknownName, span, {{"name", name}}) {}
};

class UnsupportedGlobal : public SwaError {
public:
  UnsupportedGlobal(Span span, const Type *type)
      : SwaError(ErrorId::UnsupportedGlobal, span, {{"type", typeFact(type)}}) {
  }
};

class UnsupportedGlobalMap : public SwaError {
public:
  explicit UnsupportedGlobalMap(Span span)
      : SwaError(ErrorId::UnsupportedGlobalMap, span) {}
};

class GlobalNotConstant : public SwaError {
public:
  explicit GlobalNotConstant(Span span)
      : SwaError(ErrorId::GlobalNotConstant, span) {}
};

class ConstantNotKnown : public SwaError {
public:
  explicit ConstantNotKnown(Span span)
      : SwaError(ErrorId::ConstantNotKnown, span) {}
};

class UnsupportedConstant : public SwaError {
public:
  UnsupportedConstant(Span span, const Type *type)
      : SwaError(ErrorId::UnsupportedConstant, span, {{"type", typeFact(type)}}) {}
};

class ConstantNeedsItself : public SwaError {
public:
  ConstantNeedsItself(Span span, const std::string &name)
      : SwaError(ErrorId::ConstantNeedsItself, span, {{"name", name}}) {}
};

class ConstantChanged : public SwaError {
public:
  ConstantChanged(Span span, const std::string &name)
      : SwaError(ErrorId::ConstantChanged, span, {{"name", name}}) {}
};

class ConstantShared : public SwaError {
public:
  ConstantShared(Span span, const std::string &name)
      : SwaError(ErrorId::ConstantShared, span, {{"name", name}}) {}
};

class IncompatibleType : public SwaError {
public:
  IncompatibleType(Span span, const Type *expected, const Type *actual)
      : SwaError(
            ErrorId::IncompatibleType, span,
            {{"expected", typeFact(expected)}, {"actual", typeFact(actual)}}) {}
};

class IncompatibleValues : public SwaError {
public:
  IncompatibleValues(Span span, const Type *expected, const Type *actual)
      : SwaError(
            ErrorId::IncompatibleValues, span,
            {{"expected", typeFact(expected)}, {"actual", typeFact(actual)}}) {}
};

class VariableDeclaredTwice : public SwaError {
public:
  VariableDeclaredTwice(Span span, const std::string &name)
      : SwaError(ErrorId::VariableDeclaredTwice, span, {{"name", name}}) {}
};

class OneValueForSeveralVariables : public SwaError {
public:
  OneValueForSeveralVariables(Span span, size_t expected, const Type *type)
      : SwaError(ErrorId::OneValueForSeveralVariables, span,
                 {{"expected", std::to_string(expected)},
                  {"type", typeFact(type)}}) {}
};

class WrongValueCount : public SwaError {
public:
  WrongValueCount(Span span, size_t expected, size_t actual, const Type *types)
      : SwaError(ErrorId::WrongValueCount, span,
                 {{"expected", std::to_string(expected)},
                  {"actual", std::to_string(actual)},
                  {"types", typeFact(types)}}) {}
};

class NotAssignable : public SwaError {
public:
  explicit NotAssignable(Span span) : SwaError(ErrorId::NotAssignable, span) {}
};

class AssignmentToNonVariable : public SwaError {
public:
  AssignmentToNonVariable(Span span, const std::string &name)
      : SwaError(ErrorId::AssignmentToNonVariable, span, {{"name", name}}) {}
};

class AddressOfNonVariable : public SwaError {
public:
  AddressOfNonVariable(Span span, const std::string &name)
      : SwaError(ErrorId::AddressOfNonVariable, span, {{"name", name}}) {}
};

class IfConditionNotBool : public SwaError {
public:
  IfConditionNotBool(Span span, const Type *type)
      : SwaError(ErrorId::IfConditionNotBool, span,
                 {{"type", typeFact(type)}, {"if", TokenType::IF}}) {}
};

class WhileConditionNotBool : public SwaError {
public:
  WhileConditionNotBool(Span span, const Type *type)
      : SwaError(ErrorId::WhileConditionNotBool, span,
                 {{"type", typeFact(type)}, {"while", TokenType::WHILE}}) {}
};

class JumpOutsideLoop : public SwaError {
public:
  JumpOutsideLoop(Span span, TokenType keyword)
      : SwaError(ErrorId::JumpOutsideLoop, span,
                 {{"keyword", keyword}, {"while", TokenType::WHILE}}) {}
};

class MainReturnNotInt : public SwaError {
public:
  explicit MainReturnNotInt(Span span)
      : SwaError(ErrorId::MainReturnNotInt, span) {}
};

class TooManyMainArguments : public SwaError {
public:
  explicit TooManyMainArguments(Span span)
      : SwaError(ErrorId::TooManyMainArguments, span) {}
};

class FirstMainArgumentNotInt : public SwaError {
public:
  explicit FirstMainArgumentNotInt(Span span)
      : SwaError(ErrorId::FirstMainArgumentNotInt, span) {}
};

class SecondMainArgumentNotSlice : public SwaError {
public:
  explicit SecondMainArgumentNotSlice(Span span)
      : SwaError(ErrorId::SecondMainArgumentNotSlice, span) {}
};

class MissingReturn : public SwaError {
public:
  MissingReturn(Span span, const Type *type)
      : SwaError(ErrorId::MissingReturn, span, {{"type", typeFact(type)}}) {}
};

class MissingReturnValue : public SwaError {
public:
  MissingReturnValue(Span span, const Type *type)
      : SwaError(ErrorId::MissingReturnValue, span,
                 {{"type", typeFact(type)}}) {}
};

class WrongReturnCount : public SwaError {
public:
  WrongReturnCount(Span span, const Type *type, size_t actual)
      : SwaError(
            ErrorId::WrongReturnCount, span,
            {{"type", typeFact(type)}, {"actual", std::to_string(actual)}}) {}
};

class IncompatibleReturnType : public SwaError {
public:
  IncompatibleReturnType(Span span, const Type *expected, const Type *actual)
      : SwaError(
            ErrorId::IncompatibleReturnType, span,
            {{"expected", typeFact(expected)}, {"actual", typeFact(actual)}}) {}
};

class WrongArgumentCount : public SwaError {
public:
  WrongArgumentCount(Span span, const std::string &function, size_t expected,
                     size_t actual)
      : SwaError(ErrorId::WrongArgumentCount, span,
                 {{"function", function},
                  {"expected", std::to_string(expected)},
                  {"actual", std::to_string(actual)}}) {}
};

class IncompatibleArgument : public SwaError {
public:
  IncompatibleArgument(Span span, size_t position, const std::string &function,
                       const Type *expected, const Type *actual)
      : SwaError(ErrorId::IncompatibleArgument, span,
                 {{"position", std::to_string(position)},
                  {"function", function},
                  {"expected", typeFact(expected)},
                  {"actual", typeFact(actual)}}) {}
};

class CallOfNonFunction : public SwaError {
public:
  CallOfNonFunction(Span span, const std::string &name)
      : SwaError(ErrorId::CallOfNonFunction, span, {{"name", name}}) {}
};

class NotCallable : public SwaError {
public:
  explicit NotCallable(Span span) : SwaError(ErrorId::NotCallable, span) {}
};

class SizeOfNonArray : public SwaError {
public:
  SizeOfNonArray(Span span, const Type *type)
      : SwaError(ErrorId::SizeOfNonArray, span,
                 {{"type", typeFact(type)}, {"size", TokenType::SIZE}}) {}
};

class ErrorMessageNotAString : public SwaError {
public:
  ErrorMessageNotAString(Span span, const Type *type)
      : SwaError(ErrorId::ErrorMessageNotAString, span,
                 {{"type", typeFact(type)}}) {}
};

class StringOfNonError : public SwaError {
public:
  StringOfNonError(Span span, const Type *type)
      : SwaError(ErrorId::StringOfNonError, span,
                 {{"type", typeFact(type)}, {"string", TokenType::STRING}}) {}
};

class AssertionNotBool : public SwaError {
public:
  AssertionNotBool(Span span, TokenType assertion, const Type *type)
      : SwaError(ErrorId::AssertionNotBool, span,
                 {{"assertion", assertion}, {"type", typeFact(type)}}) {}
};

class UnsupportedPrint : public SwaError {
public:
  UnsupportedPrint(Span span, const Type *type)
      : SwaError(ErrorId::UnsupportedPrint, span, {{"type", typeFact(type)}}) {}
};

class FormattedError : public SwaError {
public:
  FormattedError(Span span, const Type *type)
      : SwaError(ErrorId::FormattedError, span,
                 {{"type", typeFact(type)},
                  {"print_f", TokenType::PRINT_F},
                  {"string", TokenType::STRING}}) {}
};

class FormattedValues : public SwaError {
public:
  FormattedValues(Span span, const Type *type)
      : SwaError(ErrorId::FormattedValues, span,
                 {{"type", typeFact(type)}, {"print_f", TokenType::PRINT_F}}) {}
};

class FormattedSlice : public SwaError {
public:
  FormattedSlice(Span span, const Type *type)
      : SwaError(ErrorId::FormattedSlice, span,
                 {{"type", typeFact(type)}, {"print_f", TokenType::PRINT_F}}) {}
};

class FormattedArray : public SwaError {
public:
  FormattedArray(Span span, const Type *type)
      : SwaError(ErrorId::FormattedArray, span,
                 {{"type", typeFact(type)},
                  {"print", TokenType::PRINT},
                  {"print_f", TokenType::PRINT_F}}) {}
};

class DepInsideFunction : public SwaError {
public:
  explicit DepInsideFunction(Span span)
      : SwaError(ErrorId::DepInsideFunction, span, {{"dep", TokenType::DEP}}) {}
};

class DepWithoutLibrary : public SwaError {
public:
  explicit DepWithoutLibrary(Span span)
      : SwaError(ErrorId::DepWithoutLibrary, span, {{"dep", TokenType::DEP}}) {}
};

class DepArgumentType : public SwaError {
public:
  DepArgumentType(Span span, const Type *type)
      : SwaError(ErrorId::DepArgumentType, span,
                 {{"type", typeFact(type)}, {"dep", TokenType::DEP}}) {}
};

class DepReturnType : public SwaError {
public:
  DepReturnType(Span span, const Type *type)
      : SwaError(ErrorId::DepReturnType, span,
                 {{"type", typeFact(type)}, {"dep", TokenType::DEP}}) {}
};

class GlobalDefinedTwice : public SwaError {
public:
  GlobalDefinedTwice(Span span, const std::string &name)
      : SwaError(ErrorId::GlobalDefinedTwice, span, {{"name", name}}) {}
};

class StructDefinedTwice : public SwaError {
public:
  StructDefinedTwice(Span span, const std::string &name) : SwaError(ErrorId::StructDefinedTwice, span, {{"name", name}}) {}
};

class FieldDefinedTwice : public SwaError {
public:
  FieldDefinedTwice(Span span, const std::string &name) : SwaError(ErrorId::FieldDefinedTwice, span, {{"name", name}}) {}
};

class UnknownField : public SwaError {
public:
  UnknownField(Span span, const std::string &field, const std::string &name) : SwaError(ErrorId::UnknownField, span, {{"field", field}, {"name", name}}) {}
};

class FieldOfNonStruct : public SwaError {
public:
  FieldOfNonStruct(Span span, const Type *type) : SwaError(ErrorId::FieldOfNonStruct, span, {{"type", typeFact(type)}}) {}
};

class NotAddressable : public SwaError {
public:
  explicit NotAddressable(Span span) : SwaError(ErrorId::NotAddressable, span) {}
};

class BorrowedSlice : public SwaError {
public:
  BorrowedSlice(Span span, const std::string &name)
      : SwaError(ErrorId::BorrowedSlice, span, {{"name", name}}) {}
};

class BorrowedMap : public SwaError {
public:
  BorrowedMap(Span span, const std::string &name)
      : SwaError(ErrorId::BorrowedMap, span, {{"name", name}}) {}
};

class ListGivenAway : public SwaError {
public:
  ListGivenAway(Span span, TypeKind kind, const std::string &name)
      : SwaError(ErrorId::ListGivenAway, span,
                 {{"collection", kind}, {"name", name}}) {}
};

class ListGivenInLoop : public SwaError {
public:
  ListGivenInLoop(Span span, TypeKind kind, const std::string &name)
      : SwaError(ErrorId::ListGivenInLoop, span,
                 {{"collection", kind}, {"name", name}}) {}
};

class ListReadFromAny : public SwaError {
public:
  ListReadFromAny(Span span, TypeKind kind, const std::string &name)
      : SwaError(ErrorId::ListReadFromAny, span,
                 {{"collection", kind}, {"name", name}}) {}
};

class ListReadFromMap : public SwaError {
public:
  ListReadFromMap(Span span, TypeKind kind, const std::string &name)
      : SwaError(ErrorId::ListReadFromMap, span,
                 {{"collection", kind}, {"name", name}}) {}
};

class MapReadWithoutError : public SwaError {
public:
  explicit MapReadWithoutError(Span span)
      : SwaError(ErrorId::MapReadWithoutError, span) {}
};

class MapExpected : public SwaError {
public:
  MapExpected(Span span, const std::string &function, const Type *type)
      : SwaError(ErrorId::MapExpected, span,
                 {{"function", function}, {"type", typeFact(type)}}) {}
};

class MapAddressExpected : public SwaError {
public:
  MapAddressExpected(Span span, const std::string &function)
      : SwaError(ErrorId::MapAddressExpected, span, {{"function", function}}) {}
};

class AnyCannotHold : public SwaError {
public:
  AnyCannotHold(Span span, const Type *type)
      : SwaError(ErrorId::AnyCannotHold, span, {{"type", typeFact(type)}}) {}
};

class AnyReadWithoutError : public SwaError {
public:
  AnyReadWithoutError(Span span, const Type *type)
      : SwaError(ErrorId::AnyReadWithoutError, span,
                 {{"type", typeFact(type)}}) {}
};

class AnyNotRead : public SwaError {
public:
  explicit AnyNotRead(Span span) : SwaError(ErrorId::AnyNotRead, span) {}
};

class ErrorNeverChecked : public SwaError {
public:
  ErrorNeverChecked(Span span, const std::string &name)
      : SwaError(ErrorId::ErrorNeverChecked, span, {{"name", name}}) {}
};

class ErrorThrownAway : public SwaError {
public:
  ErrorThrownAway(Span span, const std::string &function)
      : SwaError(ErrorId::ErrorThrownAway, span, {{"function", function}}) {}
};

class ErrorThrownAwayWithValues : public SwaError {
public:
  ErrorThrownAwayWithValues(Span span, const std::string &function)
      : SwaError(ErrorId::ErrorThrownAwayWithValues, span,
                 {{"function", function}}) {}
};

class ErrorNotLast : public SwaError {
public:
  ErrorNotLast(Span span, size_t position, size_t count)
      : SwaError(ErrorId::ErrorNotLast, span,
                 {{"position", std::to_string(position)},
                  {"count", std::to_string(count)}}) {}
};
