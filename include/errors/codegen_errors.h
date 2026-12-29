#pragma once

#include <errors/error.h>

#include <string>

class CodegenError : public SwaError {
protected:
  using SwaError::SwaError;
};

class UndefinedStruct : public CodegenError {
public:
  UndefinedStruct(Span span, const std::string &name)
      : CodegenError(ErrorId::UndefinedStruct, span, {{"name", name}}) {}
};

class RecursiveStruct : public CodegenError {
public:
  RecursiveStruct(Span span, const std::string &name)
      : CodegenError(ErrorId::RecursiveStruct, span, {{"name", name}}) {}
};

class GlobalArrayNotConstant : public CodegenError {
public:
  explicit GlobalArrayNotConstant(Span span)
      : CodegenError(ErrorId::GlobalArrayNotConstant, span) {}
};
