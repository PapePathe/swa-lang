#pragma once

#include <string>
#include <unordered_map>

enum class ErrorId {
  MissingDialectLine,
  UnknownDialect,
  WrongDialectKeyword,
  StartInModule,
  UnknownModule,
};

struct Message {
  std::string title;
  std::string label;
  std::string help;
};

struct Messages {
  std::string errorWord;
  std::string helpWord;
  std::unordered_map<ErrorId, Message> errors;
};

extern const std::unordered_map<std::string, Messages> MESSAGES;

const Messages &messagesFor(const std::string &dialect);
const Message &messageFor(ErrorId id, const std::string &dialect);
