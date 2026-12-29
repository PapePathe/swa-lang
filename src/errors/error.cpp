#include <errors/error.h>

#include <iostream>
#include <utility>

static std::string factText(const Fact &fact, const std::string &dialect) {
  if (auto *type = std::get_if<TokenType>(&fact)) {
    return tokenName(*type, dialect);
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

void printDiagnostic(const SourceManager &sm, const std::string &category,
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
    std::cout << "   | \033[1;36m" << helpWord << "\033[0m: " << message.help
              << "\n";
  }
  std::cout << "\n";
}

SwaError::SwaError(ErrorId id, Span span, Facts facts)
    : id(id), span(span), facts(std::move(facts)) {}

Message SwaError::in(const std::string &dialect) const {
  const Message &message = messageFor(id, dialect);
  return {fillPlaceholders(message.title, facts, dialect),
          fillPlaceholders(message.label, facts, dialect),
          fillPlaceholders(message.help, facts, dialect)};
}

void SwaError::emitDiagnostic(const SourceManager &sm) const {
  const Messages &messages = messagesFor(sm.getDialect());
  printDiagnostic(sm, messages.errorWord, messages.helpWord, span,
                  in(sm.getDialect()));
}
