#pragma once

#include <errors/messages.h>
#include <lexer/lexer.h>

#include <exception>
#include <string>
#include <unordered_map>

using Facts = std::unordered_map<std::string, std::string>;

std::string fillPlaceholders(const std::string &text, const Facts &facts);

void printDiagnostic(const SourceManager &sm, const std::string &category,
                     const std::string &helpWord, const Span &span,
                     const Message &message);

class SwaError : public std::exception {
  ErrorId id;
  Span span;
  Facts facts;

protected:
  SwaError(ErrorId id, Span span, Facts facts = {});

public:
  const char *what() const noexcept override { return "Swa Error"; }
  Message in(const std::string &dialect) const;
  void emitDiagnostic(const SourceManager &sm) const;
};
