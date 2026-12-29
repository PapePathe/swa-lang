#include <errors/error.h>
#include <parser/exception.h>

#include <string>

void ParserException::emitDiagnostic(const SourceManager &sm,
                                     std::string error_category) const {
  printDiagnostic(sm, error_category, "help", span,
                  {message, labelText, suggestionText});
}
