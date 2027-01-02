#pragma once

#include <errors/error.h>

#include <string>

class MissingDialectLine : public SwaError {
public:
  explicit MissingDialectLine(Span span)
      : SwaError(ErrorId::MissingDialectLine, span) {}
};

class UnknownDialect : public SwaError {
public:
  UnknownDialect(Span span, const std::string &dialect)
      : SwaError(ErrorId::UnknownDialect, span, {{"dialect", dialect}}) {}
};

class WrongDialectKeyword : public SwaError {
public:
  WrongDialectKeyword(Span span, const std::string &dialect,
                      const std::string &keyword)
      : SwaError(ErrorId::WrongDialectKeyword, span,
                 {{"dialect", dialect}, {"keyword", keyword}}) {}
};

class StartInModule : public SwaError {
public:
  explicit StartInModule(Span span) : SwaError(ErrorId::StartInModule, span) {}
};

class FunctionDefinedTwice : public SwaError {
public:
  FunctionDefinedTwice(Span span, const std::string &name, size_t firstLine)
      : SwaError(ErrorId::FunctionDefinedTwice, span,
                 {{"name", name}, {"line", std::to_string(firstLine)}}) {}
};

class UnknownModule : public SwaError {
public:
  UnknownModule(Span span, const std::string &module, const std::string &file)
      : SwaError(ErrorId::UnknownModule, span,
                 {{"module", module}, {"file", file}}) {}
};

class UnknownLibrary : public SwaError {
public:
  UnknownLibrary(Span span, const std::string &library, const std::string &file)
      : SwaError(ErrorId::UnknownLibrary, span,
                 {{"library", library}, {"file", file}}) {}
};
