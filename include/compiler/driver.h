#pragma once

#include <ast/expr.h>
#include <ast/symboltable.h>
#include <ast/visitor.h>
#include <compiler/debuginfo.h>

#include <llvm/IR/DIBuilder.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/Type.h>
#include <llvm/IR/Value.h>

#include <map>
#include <memory>
#include <set>
#include <string>

struct DepFunction {
  std::string CName;
  std::string Library;
};

class SwaCompilerDriver {
public:
  llvm::LLVMContext Context;
  llvm::IRBuilder<> Builder;
  std::unique_ptr<llvm::Module> Module;
  std::unique_ptr<SymbolTable> Symbols;
  SymbolTable *currentSymbols;
  std::unique_ptr<DebugInfoEmitter> DebugInfo;
  const SourceManager *Sources = nullptr;
  bool TestMode;
  bool InsideFunction = false;
  bool Debug = false;
  std::map<std::string, DepFunction> DepFunctions;
  std::set<std::string> DepLibraries;

  StructTable Structs;

  explicit SwaCompilerDriver(std::string moduleName)
      : Builder(Context),
        Module(std::make_unique<llvm::Module>(moduleName, Context)),
        TestMode(false) {
    Symbols = std::make_unique<SymbolTable>();
    currentSymbols = Symbols.get();
  }
  SwaCompilerDriver(std::string moduleName, bool testMode)
      : Builder(Context),
        Module(std::make_unique<llvm::Module>(moduleName, Context)),
        TestMode(testMode) {
    Symbols = std::make_unique<SymbolTable>();
    currentSymbols = Symbols.get();
  }

  size_t GetTypeSize(llvm::Type *llvmType) {
    return Module->getDataLayout().getTypeAllocSize(llvmType);
  }
};
