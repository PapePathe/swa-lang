#pragma once

#include <ast/node.h>
#include <lexer/lexer.h>

#include <memory>
#include <string>
#include <vector>

const std::string MAP_LIBRARY = "swa.maps";
const std::string MAP_LIBRARY_FILE = "maps";

struct LoadedProgram {
  std::unique_ptr<BlockExpr> Program;
  std::vector<std::unique_ptr<Test_Expr>> Tests;
};

std::string findStdDirectory();

bool isLibraryPath(const std::string &library);

LoadedProgram loadProgram(const std::string &source,
                          const std::string &sourceName, SourceManager &sm);
