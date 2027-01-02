#include <compiler/modules.h>
#include <errors/module_errors.h>
#include <lexer/keywords.h>
#include <parser/parser.h>

#include <llvm/Support/FileSystem.h>

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <utility>

namespace {

#ifdef __APPLE__
const std::string SHARED_LIBRARY_EXTENSION = ".dylib";
const std::string SYSTEM_DIRECTORY = "macos";
#else
const std::string SHARED_LIBRARY_EXTENSION = ".so";
const std::string SYSTEM_DIRECTORY = "linux";
#endif

const std::string MAP_LIBRARY_FILE = "maps";

struct ParsedFile {
  std::unique_ptr<BlockExpr> program;
  std::vector<std::unique_ptr<Test_Expr>> tests;
  std::vector<std::pair<std::string, Span>> references;
  std::vector<IdExpr *> calledNames;
  std::optional<Span> firstMap;
  std::optional<Span> firstAccess;
  std::optional<Span> firstCollection;
};

struct ModuleReference {
  std::string name;
  Span span;
  std::filesystem::path directory;
};

struct DialectLine {
  Token word;
  Token name;
  const Keywords &keywords;
};

DialectLine readDialectLine(const std::string &source, size_t base) {
  auto header = Lexer(source, {}).tokenize();
  header.erase(std::remove_if(header.begin(), header.end(),
                              [](const Token &token) {
                                return token.type == TokenType::COMMENT;
                              }),
               header.end());
  for (auto &token : header) {
    token.span.start.offset += base;
    token.span.end.offset += base;
  }

  if (header.size() < 4 || header[0].type != TokenType::IDENTIFIER ||
      header[1].type != TokenType::COLON ||
      header[2].type != TokenType::IDENTIFIER ||
      header[3].type != TokenType::SEMICOLON) {
    throw MissingDialectLine(header[0].span);
  }

  const Token &name = header[2];
  auto dialect = DIALECTS.find(name.value);
  if (dialect == DIALECTS.end()) {
    throw UnknownDialect(name.span, name.value);
  }

  return {header[0], name, *dialect->second};
}

void checkDialectKeyword(const DialectLine &line) {
  const Keywords &keywords = line.keywords;
  auto expected =
      std::find_if(keywords.begin(), keywords.end(), [](const auto &keyword) {
        return keyword.second == TokenType::DIALECT;
      });
  if (line.word.value != expected->first) {
    throw WrongDialectKeyword(line.word.span, line.name.value, expected->first);
  }
}

ParsedFile parseFile(const std::string &source, size_t base,
                     const DialectLine &dialect) {
  checkDialectKeyword(dialect);
  Lexer lexer(source, dialect.keywords);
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
  file.firstMap = parser.FirstMap();
  file.firstAccess = parser.FirstAccess();
  file.firstCollection = parser.FirstCollection();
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

std::string writtenName(const ProtoExpr &function, const SourceManager &sm) {
  if (function.Name != "main") {
    return function.Name;
  }

  const Location start = function.span.start;
  const auto [line, column] = sm.getLineCol(start);
  const std::string code = sm.getLineSnippet(line, start).substr(column - 1);
  return code.substr(0, code.find_first_of(" \t("));
}

void checkFunctionNames(const ParsedFile &file, const SourceManager &sm) {
  std::map<std::string, Span> functions;
  auto check = [&](const ProtoExpr &function) {
    auto [first, added] = functions.emplace(function.Name, function.span);
    if (!added) {
      throw FunctionDefinedTwice(function.span, writtenName(function, sm),
                                 sm.getLineCol(first->second.start).line);
    }
  };

  for (const auto &stmt : file.program->Exprs) {
    if (const auto *function = dynamic_cast<FuncExpr *>(stmt.get())) {
      check(*function->Proto);
    } else if (const auto *dep = dynamic_cast<DepExpr *>(stmt.get())) {
      for (const auto &function : dep->Functions) {
        check(*function);
      }
    }
  }
}

void qualifyNames(ParsedFile &file, const std::string &module) {
  std::map<std::string, std::string> functions;
  for (auto &stmt : file.program->Exprs) {
    if (auto function = dynamic_cast<FuncExpr *>(stmt.get())) {
      if (function->Proto->Name == "main") {
        throw StartInModule(function->Proto->span);
      }
      function->Module = module;
      const std::string name = module + "::" + function->Proto->Name;
      functions[function->Proto->Name] = name;
      function->Proto->Name = name;
    } else if (auto dep = dynamic_cast<DepExpr *>(stmt.get())) {
      for (auto &function : dep->Functions) {
        function->Name = module + "." + function->CName;
        functions.emplace(function->CName, function->Name);
      }
    } else if (auto global = dynamic_cast<DeclarationExpr *>(stmt.get())) {
      global->Module = module;
      global->Name = module + "::" + global->Name;
    }
  }

  for (auto *name : file.calledNames) {
    if (auto function = functions.find(name->Name);
        function != functions.end()) {
      name->Name = function->second;
    }
  }
}

void addReferences(std::vector<ModuleReference> &pending,
                   const ParsedFile &file,
                   const std::filesystem::path &directory) {
  for (const auto &[name, span] : file.references) {
    pending.push_back({name, span, directory});
  }
  if (file.firstMap) {
    pending.push_back({MAP_LIBRARY, *file.firstMap, directory});
  }
  if (file.firstAccess) {
    pending.push_back({CHECK_LIBRARY, *file.firstAccess, directory});
  }
  if (file.firstCollection) {
    pending.push_back({MEMORY_LIBRARY, *file.firstCollection, directory});
  }
}

void resolveLibraries(ParsedFile &file,
                      const std::filesystem::path &directory) {
  for (auto &stmt : file.program->Exprs) {
    auto *dep = dynamic_cast<DepExpr *>(stmt.get());
    if (!dep || !isLibraryPath(dep->Library)) {
      continue;
    }

    const auto library = directory / dep->Library;
    const std::string fileName =
        "lib" + library.filename().string() + SHARED_LIBRARY_EXTENSION;
    const auto path = library.parent_path() / fileName;
    if (!std::filesystem::is_regular_file(path)) {
      throw UnknownLibrary(dep->LibrarySpan, dep->Library,
                           path.lexically_normal().string());
    }
    dep->Library =
        (std::filesystem::canonical(path.parent_path()) / fileName).string();
  }
}

} // namespace

bool isLibraryPath(const std::string &library) {
  return library.find('/') != std::string::npos;
}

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
  const auto dialect = readDialectLine(source, 0);
  sm.setDialect(dialect.name.value);
  auto main = parseFile(source, 0, dialect);
  checkFunctionNames(main, sm);
  const auto mainDirectory = std::filesystem::path(sourceName).parent_path();
  resolveLibraries(main, mainDirectory);
  std::vector<ModuleReference> pending;
  addReferences(pending, main, mainDirectory);

  LoadedProgram loaded{std::move(main.program), std::move(main.tests)};
  std::set<std::string> loadedModules;
  const std::filesystem::path stdDirectory = findStdDirectory();

  for (size_t i = 0; i < pending.size(); ++i) {
    ModuleReference module = pending[i];
    if (module.name == MAP_LIBRARY_FILE &&
        !std::filesystem::is_regular_file(module.directory /
                                          (MAP_LIBRARY_FILE + ".swa"))) {
      module.name = MAP_LIBRARY;
    }
    if (!loadedModules.insert(module.name).second) {
      continue;
    }

    const bool isInternal = module.name.rfind(INTERNAL_PREFIX, 0) == 0;
    const std::string fileName =
        (isInternal ? module.name.substr(INTERNAL_PREFIX.size())
                    : module.name) +
        ".swa";
    auto path = module.directory / fileName;
    if (!stdDirectory.empty() &&
        (isInternal || !std::filesystem::is_regular_file(path))) {
      path = stdDirectory / SYSTEM_DIRECTORY / fileName;
      if (!std::filesystem::is_regular_file(path)) {
        path = stdDirectory / fileName;
      }
    }

    std::string contents;
    if (!readFile(path, contents)) {
      throw UnknownModule(module.span, module.name, fileName);
    }

    size_t base = sm.addFile(contents, path.string());
    auto file = parseFile(contents, base, readDialectLine(contents, base));
    checkFunctionNames(file, sm);
    resolveLibraries(file, path.parent_path());
    qualifyNames(file, module.name);
    addReferences(pending, file, path.parent_path());

    for (auto &stmt : file.program->Exprs) {
      loaded.Program->Exprs.push_back(std::move(stmt));
    }
  }

  return loaded;
}
