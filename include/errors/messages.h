#pragma once

#include <lexer/tokentype.h>

#include <string>
#include <unordered_map>

enum class ErrorId {
  MissingDialectLine,
  UnknownDialect,
  WrongDialectKeyword,
  StartInModule,
  UnknownModule,
  UnexpectedEndOfFile,
  UnexpectedToken,
  UnexpectedType,
  ExpectedExpression,
  UnclosedCall,
  UnclosedIndex,
  UnclosedArrayType,
  ArrayElementsNotSeparated,
  JumpWithoutSemicolon,
  StatementWithoutSemicolon,
  FormattedPrintWithoutSemicolon,
  AssignmentWithoutSemicolon,
  DeclarationWithoutSemicolon,
  EmptyPrint,
  EmptyFormattedPrint,
  PrintFormatNotAString,
  SingleReturnType,
};

struct Message {
  std::string title;
  std::string label;
  std::string help;
};

struct Messages {
  std::string errorWord;
  std::string helpWord;
  std::unordered_map<TokenType, std::string> tokens;
  std::unordered_map<ErrorId, Message> errors;
};

extern const std::unordered_map<std::string, Messages> MESSAGES;

const Messages &messagesFor(const std::string &dialect);
const Message &messageFor(ErrorId id, const std::string &dialect);
std::string tokenName(TokenType type, const std::string &dialect);
