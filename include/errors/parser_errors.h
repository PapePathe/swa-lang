#pragma once

#include <errors/error.h>

#include <cstddef>
#include <string>

class UnexpectedEndOfFile : public SwaError {
public:
  UnexpectedEndOfFile(Span span, TokenType expected)
      : SwaError(ErrorId::UnexpectedEndOfFile, span, {{"expected", expected}}) {
  }
};

class UnexpectedToken : public SwaError {
public:
  UnexpectedToken(Span span, const std::string &token)
      : SwaError(ErrorId::UnexpectedToken, span, {{"token", token}}) {}
};

class UnexpectedType : public SwaError {
public:
  UnexpectedType(Span span, const std::string &token)
      : SwaError(ErrorId::UnexpectedType, span, {{"token", token}}) {}
};

class ReservedName : public SwaError {
public:
  ReservedName(Span span, const std::string &name)
      : SwaError(ErrorId::ReservedName, span, {{"name", name}}) {}
};

class FunctionInBlock : public SwaError {
public:
  FunctionInBlock(Span span, const std::string &name)
      : SwaError(ErrorId::FunctionInBlock, span, {{"name", name}}) {}
};

class IncompleteMap : public SwaError {
public:
  explicit IncompleteMap(Span span)
      : SwaError(ErrorId::IncompleteMap, span,
                 {{"map", TokenType::MAP},
                  {"string", TokenType::STRING},
                  {"float", TokenType::FLOAT}}) {}
};

class UnsupportedMapKey : public SwaError {
public:
  UnsupportedMapKey(Span span, const Type *type)
      : SwaError(ErrorId::UnsupportedMapKey, span,
                 {{"type", typeFact(type)},
                  {"string", TokenType::STRING},
                  {"int", TokenType::INT},
                  {"int64", TokenType::INT64},
                  {"byte", TokenType::BYTE},
                  {"bool", TokenType::BOOL}}) {}
};

class ExpectedExpression : public SwaError {
public:
  ExpectedExpression(Span span, const std::string &token)
      : SwaError(ErrorId::ExpectedExpression, span, {{"token", token}}) {}
};

class UnclosedCall : public SwaError {
public:
  explicit UnclosedCall(Span span) : SwaError(ErrorId::UnclosedCall, span) {}
};

class MissingComma : public SwaError {
public:
  explicit MissingComma(Span span) : SwaError(ErrorId::MissingComma, span) {}
};

class UnclosedIndex : public SwaError {
public:
  explicit UnclosedIndex(Span span) : SwaError(ErrorId::UnclosedIndex, span) {}
};

class UnclosedArrayType : public SwaError {
public:
  explicit UnclosedArrayType(Span span)
      : SwaError(ErrorId::UnclosedArrayType, span) {}
};

class ArrayElementsNotSeparated : public SwaError {
public:
  explicit ArrayElementsNotSeparated(Span span)
      : SwaError(ErrorId::ArrayElementsNotSeparated, span) {}
};

class JumpWithoutSemicolon : public SwaError {
public:
  JumpWithoutSemicolon(Span span, const std::string &keyword)
      : SwaError(ErrorId::JumpWithoutSemicolon, span, {{"keyword", keyword}}) {}
};

class StatementWithoutSemicolon : public SwaError {
public:
  StatementWithoutSemicolon(Span span, const std::string &keyword)
      : SwaError(ErrorId::StatementWithoutSemicolon, span,
                 {{"keyword", keyword}}) {}
};

class FormattedPrintWithoutSemicolon : public SwaError {
public:
  FormattedPrintWithoutSemicolon(Span span, const std::string &keyword)
      : SwaError(ErrorId::FormattedPrintWithoutSemicolon, span,
                 {{"keyword", keyword}}) {}
};

class AssignmentWithoutSemicolon : public SwaError {
public:
  explicit AssignmentWithoutSemicolon(Span span)
      : SwaError(ErrorId::AssignmentWithoutSemicolon, span) {}
};

class DeclarationWithoutSemicolon : public SwaError {
public:
  explicit DeclarationWithoutSemicolon(Span span)
      : SwaError(ErrorId::DeclarationWithoutSemicolon, span) {}
};

class ConstantWithoutValue : public SwaError {
public:
  ConstantWithoutValue(Span span, const std::string &name)
      : SwaError(ErrorId::ConstantWithoutValue, span, {{"name", name}}) {}
};

class ByteLiteralSize : public SwaError {
public:
  ByteLiteralSize(Span span, size_t size)
      : SwaError(ErrorId::ByteLiteralSize, span,
                 {{"size", std::to_string(size)}}) {}
};

class Int64OutOfRange : public SwaError {
public:
  explicit Int64OutOfRange(Span span)
      : SwaError(ErrorId::Int64OutOfRange, span) {}
};

class FloatOutOfRange : public SwaError {
public:
  explicit FloatOutOfRange(Span span)
      : SwaError(ErrorId::FloatOutOfRange, span) {}
};

class ArraySizeOutOfRange : public SwaError {
public:
  explicit ArraySizeOutOfRange(Span span)
      : SwaError(ErrorId::ArraySizeOutOfRange, span) {}
};

class EmptyPrint : public SwaError {
public:
  explicit EmptyPrint(Span span) : SwaError(ErrorId::EmptyPrint, span) {}
};

class EmptyFormattedPrint : public SwaError {
public:
  explicit EmptyFormattedPrint(Span span)
      : SwaError(ErrorId::EmptyFormattedPrint, span) {}
};

class PrintFormatNotAString : public SwaError {
public:
  explicit PrintFormatNotAString(Span span)
      : SwaError(ErrorId::PrintFormatNotAString, span) {}
};

class SingleReturnType : public SwaError {
public:
  explicit SingleReturnType(Span span)
      : SwaError(ErrorId::SingleReturnType, span) {}
};
