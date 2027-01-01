#include <ast/type.h>
#include <errors/error.h>

#include <iostream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <utility>

std::shared_ptr<const Type> typeCopy(const Type *type) {
  return std::shared_ptr<const Type>(type->Clone());
}

Fact typeFact(const Type *type) { return typeCopy(type); }

std::string typeName(const Type *type, const std::string &dialect) {
  if (auto *tuple = dynamic_cast<const TypeTuple *>(type)) {
    std::string names;
    for (const auto &element : tuple->Types) {
      names += (names.empty() ? "" : ", ") + typeName(element.get(), dialect);
    }
    return "(" + names + ")";
  }

  const std::string word = typeWord(type->GetKind(), dialect);
  if (auto *structure = dynamic_cast<const TypeStruct *>(type)) {
    return word + " " + structure->Name;
  }
  if (auto *pointer = dynamic_cast<const TypePointer *>(type)) {
    return word + "[" + typeName(pointer->T.get(), dialect) + "]";
  }
  if (auto *slice = dynamic_cast<const TypeSlice *>(type)) {
    return word + "[" + typeName(slice->T.get(), dialect) + "]";
  }
  if (const auto *map = dynamic_cast<const TypeMap *>(type)) {
    return word + "[" + typeName(map->Key.get(), dialect) + ", " +
           typeName(map->Value.get(), dialect) + "]";
  }
  if (auto *array = dynamic_cast<const TypeArray *>(type)) {
    return word + "[" + std::to_string(array->Size) + " * " +
           typeName(array->T.get(), dialect) + "]";
  }
  return word;
}

static TokenType typeKeyword(TypeKind kind) {
  switch (kind) {
  case TypeKind::Int:
    return TokenType::INT;
  case TypeKind::Int64:
    return TokenType::INT64;
  case TypeKind::Float:
    return TokenType::FLOAT;
  case TypeKind::Bool:
    return TokenType::BOOL;
  case TypeKind::Byte:
    return TokenType::BYTE;
  case TypeKind::Any:
    return TokenType::ANY;
  case TypeKind::String:
    return TokenType::STRING;
  case TypeKind::Error:
    return TokenType::ERROR;
  case TypeKind::Map:
    return TokenType::MAP;
  default:
    throw std::logic_error("this type has no keyword");
  }
}

std::string typeInCode(const Type *type, const std::string &dialect) {
  if (const auto *structure = dynamic_cast<const TypeStruct *>(type)) {
    return structure->Name;
  }
  if (const auto *pointer = dynamic_cast<const TypePointer *>(type)) {
    return "*" + typeInCode(pointer->T.get(), dialect);
  }
  if (const auto *slice = dynamic_cast<const TypeSlice *>(type)) {
    return "[]" + typeInCode(slice->T.get(), dialect);
  }
  if (const auto *array = dynamic_cast<const TypeArray *>(type)) {
    return "[" + std::to_string(array->Size) + "]" +
           typeInCode(array->T.get(), dialect);
  }

  const std::string keyword = tokenName(typeKeyword(type->GetKind()), dialect);
  if (const auto *map = dynamic_cast<const TypeMap *>(type)) {
    return keyword + "[" + typeInCode(map->Key.get(), dialect) + "]" +
           typeInCode(map->Value.get(), dialect);
  }
  return keyword;
}

static std::string factText(const Fact &fact, const std::string &dialect) {
  if (auto *type = std::get_if<TokenType>(&fact)) {
    return tokenName(*type, dialect);
  }
  if (const auto *kind = std::get_if<TypeKind>(&fact)) {
    return collectionWord(*kind, dialect);
  }
  if (auto *type = std::get_if<std::shared_ptr<const Type>>(&fact)) {
    return typeName(type->get(), dialect);
  }
  if (const auto *written = std::get_if<TypeInCode>(&fact)) {
    return typeInCode(written->type.get(), dialect);
  }
  return std::get<std::string>(fact);
}

std::string fillPlaceholders(const std::string &text, const Facts &facts,
                             const std::string &dialect) {
  std::string filled;
  size_t position = 0;
  while (position < text.size()) {
    const size_t open = text.find('{', position);
    const size_t close = text.find('}', open);
    if (close == std::string::npos) {
      break;
    }

    filled += text.substr(position, open - position);
    auto fact = facts.find(text.substr(open + 1, close - open - 1));
    filled += fact == facts.end() ? text.substr(open, close - open + 1)
                                  : factText(fact->second, dialect);
    position = close + 1;
  }
  return filled + text.substr(position);
}

static std::string formatDiagnostic(const SourceManager &sm,
                                    const std::string &category,
                                    const std::string &helpWord,
                                    const Span &span, const Message &message) {
  auto [line, col] = sm.getLineCol(span.start);
  auto [endLine, endCol] = sm.getLineCol(span.end);
  const std::string snippet = sm.getLineSnippet(line, span.start);

  std::ostringstream text;
  text << "\033[1;31m" << category << "\033[0m: " << message.title << "\n";
  text << "  --> " << sm.getName(span.start) << ":" << line << ":" << col
       << "\n";

  text << "   |\n";
  text << " " << line << " | " << snippet << "\n";

  text << "   | ";
  for (size_t i = 1; i < col; ++i)
    text << " ";
  const size_t stop = endLine == line ? endCol : snippet.length() + 1;
  const size_t width = stop > col ? stop - col : 1;
  for (size_t i = 0; i < width; ++i)
    text << "\033[1;31m^\033[0m";

  if (!message.label.empty()) {
    text << " " << message.label;
  }
  text << "\n";

  if (!message.help.empty()) {
    text << "   | \033[1;36m" << helpWord << "\033[0m: " << message.help
         << "\n";
  }
  text << "\n";
  return text.str();
}

SwaError::SwaError(ErrorId id, Span span, Facts facts)
    : id(id), span(span), facts(std::move(facts)) {}

static std::optional<TypeKind> factKind(const Facts &facts,
                                        const std::string &name) {
  auto fact = facts.find(name);
  if (fact == facts.end()) {
    return std::nullopt;
  }
  auto *type = std::get_if<std::shared_ptr<const Type>>(&fact->second);
  return type ? std::optional((*type)->GetKind()) : std::nullopt;
}

static std::string conversionHelp(const Facts &facts,
                                  const std::string &dialect) {
  const auto expected = factKind(facts, "expected");
  const auto actual = factKind(facts, "actual");
  const auto left = factKind(facts, "left");
  const auto right = factKind(facts, "right");
  if ((expected == TypeKind::Int64 && actual == TypeKind::Int) ||
      (left == TypeKind::Int64 && right == TypeKind::Int) ||
      (left == TypeKind::Int && right == TypeKind::Int64)) {
    return messagesFor(dialect).intToInt64Help;
  }
  if (expected == TypeKind::Int && actual == TypeKind::Int64) {
    return messagesFor(dialect).int64ToIntHelp;
  }
  return "";
}

Message SwaError::in(const std::string &dialect) const {
  const Message &message = messageFor(id, dialect);
  const std::string help = message.help.empty()
                               ? conversionHelp(facts, dialect)
                               : fillPlaceholders(message.help, facts, dialect);
  return {fillPlaceholders(message.title, facts, dialect),
          fillPlaceholders(message.label, facts, dialect), help};
}

std::string SwaError::diagnostic(const SourceManager &sm,
                                 const std::string &category) const {
  return formatDiagnostic(sm, category, messagesFor(sm.getDialect()).helpWord,
                          span, in(sm.getDialect()));
}

void SwaError::emitDiagnostic(const SourceManager &sm,
                              const std::string &category) const {
  std::cout << diagnostic(sm, category);
}
