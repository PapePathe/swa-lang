#include "parser/exception.h"
#include <lexer/lexer.h>

#include <iostream>
#include <string>

void ParserException::emitDiagnostic(const SourceManager &sm,
                                     std::string error_category) const {
  auto [line, col] = sm.getLineCol(span.start);
  auto [endLine, endCol] = sm.getLineCol(span.end);
  const std::string snippet = sm.getLineSnippet(line, span.start);

  // 1. Core Header Block (Bold Red formatting)
  std::cout << "\033[1;31m" << error_category << "\033[0m: " << message << "\n";
  std::cout << "  --> " << sm.getName(span.start) << ":" << line << ":" << col
            << "\n";

  // 2. Code Frame Context Line
  std::cout << "   |\n";
  std::cout << " " << line << " | " << snippet << "\n";

  // 3. Highlight Carets (^^^^) underneath the exact bytes
  std::cout << "   | ";
  for (size_t i = 1; i < col; ++i)
    std::cout << " ";
  const size_t stop = endLine == line ? endCol : snippet.length() + 1;
  const size_t width = stop > col ? stop - col : 1;
  for (size_t i = 0; i < width; ++i)
    std::cout << "\033[1;31m^\033[0m";

  if (!labelText.empty()) {
    std::cout << " " << labelText;
  }
  std::cout << "\n";

  // 4. Cyan Help / Suggestion Block
  if (!suggestionText.empty()) {
    std::cout << "   | \033[1;36mhelp\033[0m: " << suggestionText << "\n";
  }
  std::cout << "\n";
}
