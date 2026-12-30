#include <ast/type.h>
#include <errors/error.h>

#include <iostream>
#include <sstream>
#include <utility>

Fact typeFact(const Type *type) {
  return std::shared_ptr<const Type>(type->Clone());
}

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
  if (auto *array = dynamic_cast<const TypeArray *>(type)) {
    return word + "[" + std::to_string(array->Size) + " * " +
           typeName(array->T.get(), dialect) + "]";
  }
  return word;
}

static std::string factText(const Fact &fact, const std::string &dialect) {
  if (auto *type = std::get_if<TokenType>(&fact)) {
    return tokenName(*type, dialect);
  }
  if (auto *type = std::get_if<std::shared_ptr<const Type>>(&fact)) {
    return typeName(type->get(), dialect);
  }
  auto *text = std::get_if<std::string>(&fact);
  return text ? *text : "";
}

static Facts readSource(Facts facts, const SourceManager &sm) {
  for (auto &[name, fact] : facts) {
    if (auto *line = std::get_if<SourceLine>(&fact)) {
      fact = std::to_string(sm.getLineCol(line->position).line);
    } else if (auto *text = std::get_if<SourceText>(&fact)) {
      fact = sm.getText(text->span);
    }
  }
  return facts;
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

static void printDiagnostic(const SourceManager &sm,
                            const std::string &category,
                            const std::string &helpWord, const Span &span,
                            const Message &message) {
  auto [line, col] = sm.getLineCol(span.start);
  auto [endLine, endCol] = sm.getLineCol(span.end);
  const std::string snippet = sm.getLineSnippet(line, span.start);

  std::cout << "\033[1;31m" << category << "\033[0m: " << message.title << "\n";
  std::cout << "  --> " << sm.getName(span.start) << ":" << line << ":" << col
            << "\n";

  std::cout << "   |\n";
  std::cout << " " << line << " | " << snippet << "\n";

  std::cout << "   | ";
  for (size_t i = 1; i < col; ++i)
    std::cout << " ";
  const size_t stop = endLine == line ? endCol : snippet.length() + 1;
  const size_t width = stop > col ? stop - col : 1;
  for (size_t i = 0; i < width; ++i)
    std::cout << "\033[1;31m^\033[0m";

  if (!message.label.empty()) {
    std::cout << " " << message.label;
  }
  std::cout << "\n";

  if (!message.help.empty()) {
    std::istringstream lines(message.help);
    std::string line;
    std::getline(lines, line);
    std::cout << "   | \033[1;36m" << helpWord << "\033[0m: " << line << "\n";
    while (std::getline(lines, line)) {
      std::cout << "   |   " << line << "\n";
    }
  }
  std::cout << "\n";
}

SwaError::SwaError(ErrorId id, Span span, Facts facts)
    : id(id), span(span), facts(std::move(facts)) {}

static Message fillMessage(ErrorId id, const Facts &facts,
                           const std::string &dialect) {
  const Message &message = messageFor(id, dialect);
  return {fillPlaceholders(message.title, facts, dialect),
          fillPlaceholders(message.label, facts, dialect),
          fillPlaceholders(message.help, facts, dialect)};
}

Message SwaError::in(const std::string &dialect) const {
  return fillMessage(id, facts, dialect);
}

void SwaError::emitDiagnostic(const SourceManager &sm,
                              const std::string &category) const {
  printDiagnostic(sm, category, messagesFor(sm.getDialect()).helpWord, span,
                  fillMessage(id, readSource(facts, sm), sm.getDialect()));
}
