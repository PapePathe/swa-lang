#include <compiler/modules.h>
#include <lexer/keywords.h>
#include <parser/exception.h>
#include <parser/parser.h>

#include <llvm/Support/FileSystem.h>

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <utility>

namespace {

struct ParsedFile {
  std::unique_ptr<BlockExpr> program;
  std::vector<std::unique_ptr<Test_Expr>> tests;
  std::vector<std::pair<std::string, Span>> references;
  std::vector<IdExpr *> calledNames;
};

struct ModuleReference {
  std::string name;
  Span span;
  std::filesystem::path directory;
};

const Keywords &detectDialect(const std::string &source, size_t base) {
  const size_t end = source.find(';');
  auto header = Lexer(source.substr(0, end), {}).tokenize();
  for (auto &token : header) {
    token.span.start.offset += base;
    token.span.end.offset += base;
  }

  if (end == std::string::npos || header.size() != 4 ||
      header[0].type != TokenType::IDENTIFIER ||
      header[1].type != TokenType::COLON ||
      header[2].type != TokenType::IDENTIFIER) {
    throw ParserException("missing dialect line", header[0].span, "",
                          "start the file with a line such as "
                          "dialect:english;");
  }

  const Token &word = header[0];
  const Token &name = header[2];
  auto dialect = DIALECTS.find(name.value);
  if (dialect == DIALECTS.end()) {
    throw ParserException("unknown dialect '" + name.value + "'", name.span);
  }

  const Keywords &keywords = *dialect->second;
  auto expected =
      std::find_if(keywords.begin(), keywords.end(), [](const auto &keyword) {
        return keyword.second == TokenType::DIALECT;
      });
  if (word.value != expected->first) {
    throw ParserException("wrong keyword for the " + name.value + " dialect",
                          word.span, "",
                          "write " + expected->first + ":" + name.value + ";");
  }

  return keywords;
}

ParsedFile parseFile(const std::string &source, size_t base) {
  Lexer lexer(source, detectDialect(source, base));
  auto tokens = lexer.tokenize();
  for (auto &token : tokens) {
    token.span.start.offset += base;
    token.span.end.offset += base;
  }

  Parser parser(tokens);
  ParsedFile file;
  file.program = parser.parseProgram();
  file.tests = parser.Tests();
  file.references = parser.ModuleReferences();
  file.calledNames = parser.CalledNames();
  return file;
}

bool readFile(const std::filesystem::path &path, std::string &contents) {
  if (!std::filesystem::is_regular_file(path)) {
    return false;
  }

  std::ifstream file(path, std::ios::binary);
  std::ostringstream buffer;
  buffer << file.rdbuf();
  if (!file) {
    return false;
  }

  contents = buffer.str();
  return true;
}

void qualifyNames(ParsedFile &file, const std::string &module) {
  std::set<std::string> functions;
  for (auto &stmt : file.program->Exprs) {
    if (auto function = dynamic_cast<FuncExpr *>(stmt.get())) {
      if (function->Proto->Name == "main") {
        throw ParserException("a module cannot define start",
                              function->Proto->span,
                              "only the program's own file has start");
      }
      functions.insert(function->Proto->Name);
      function->Proto->Name = module + "::" + function->Proto->Name;
    }
  }

  for (auto *name : file.calledNames) {
    if (functions.count(name->Name)) {
      name->Name = module + "::" + name->Name;
    }
  }
}

void addReferences(std::vector<ModuleReference> &pending,
                   const ParsedFile &file,
                   const std::filesystem::path &directory) {
  for (const auto &[name, span] : file.references) {
    pending.push_back({name, span, directory});
  }
}

} // namespace

std::string findStdDirectory() {
  if (const char *root = std::getenv("SWA_ROOT")) {
    return (std::filesystem::path(root) / "std").string();
  }

  static int anchor;
  std::filesystem::path executable =
      llvm::sys::fs::getMainExecutable(nullptr, &anchor);
  auto prefix = executable.parent_path().parent_path();
  for (const auto &candidate :
       {prefix / "share" / "swa" / "std", prefix / "std"}) {
    if (std::filesystem::is_directory(candidate)) {
      return candidate.string();
    }
  }
  return "";
}

LoadedProgram loadProgram(const std::string &source,
                          const std::string &sourceName, SourceManager &sm) {
  auto main = parseFile(source, 0);
  std::vector<ModuleReference> pending;
  addReferences(pending, main, std::filesystem::path(sourceName).parent_path());

  LoadedProgram loaded{std::move(main.program), std::move(main.tests)};
  std::set<std::string> loadedModules;
  const std::filesystem::path stdDirectory = findStdDirectory();

  for (size_t i = 0; i < pending.size(); ++i) {
    const ModuleReference module = pending[i];
    if (!loadedModules.insert(module.name).second) {
      continue;
    }

    const std::string fileName = module.name + ".swa";
    auto path = module.directory / fileName;
    if (!std::filesystem::is_regular_file(path) && !stdDirectory.empty()) {
      path = stdDirectory / fileName;
    }

    std::string contents;
    if (!readFile(path, contents)) {
      throw ParserException("unknown module '" + module.name + "'", module.span,
                            "no " + fileName +
                                " next to this file or in the standard "
                                "library");
    }

    size_t base = sm.addFile(contents, path.string());
    auto file = parseFile(contents, base);
    qualifyNames(file, module.name);
    addReferences(pending, file, path.parent_path());

    for (auto &stmt : file.program->Exprs) {
      loaded.Program->Exprs.push_back(std::move(stmt));
    }
  }

  return loaded;
}
