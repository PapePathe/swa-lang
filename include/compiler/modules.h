#pragma once

#include <ast/node.h>
#include <lexer/lexer.h>

#include <memory>
#include <string>
#include <vector>

const std::string INTERNAL_PREFIX = "swa.";
const std::string MAP_LIBRARY = INTERNAL_PREFIX + "maps";
const std::string CHECK_LIBRARY = INTERNAL_PREFIX + "checks";
const std::string MEMORY_LIBRARY = INTERNAL_PREFIX + "memory";

struct LoadedProgram {
  std::unique_ptr<BlockExpr> Program;
  std::vector<std::unique_ptr<Test_Expr>> Tests;
};

std::string findStdDirectory();

bool isLibraryPath(const std::string &library);

LoadedProgram loadProgram(const std::string &source,
                          const std::string &sourceName, SourceManager &sm);
