#pragma once

#include <errors/messages.h>
#include <lexer/lexer.h>

#include <exception>
#include <memory>
#include <string>
#include <unordered_map>
#include <variant>

class Type;

struct TypeInCode {
  std::shared_ptr<const Type> type;
};

using Fact = std::variant<std::string, TokenType, TypeKind,
                          std::shared_ptr<const Type>, TypeInCode>;
using Facts = std::unordered_map<std::string, Fact>;

std::shared_ptr<const Type> typeCopy(const Type *type);
Fact typeFact(const Type *type);
std::string typeName(const Type *type, const std::string &dialect);
std::string typeInCode(const Type *type, const std::string &dialect);

std::string fillPlaceholders(const std::string &text, const Facts &facts,
                             const std::string &dialect);

class SwaError : public std::exception {
  ErrorId id;
  Span span;
  Facts facts;

protected:
  SwaError(ErrorId id, Span span, Facts facts = {});

public:
  const char *what() const noexcept override { return "Swa Error"; }
  Span getSpan() const { return span; }
  Message in(const std::string &dialect) const;
  std::string diagnostic(const SourceManager &sm,
                         const std::string &category) const;
  void emitDiagnostic(const SourceManager &sm,
                      const std::string &category) const;
};
