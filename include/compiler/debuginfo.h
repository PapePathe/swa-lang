#pragma once

#include <ast/node.h>
#include <ast/type.h>
#include <lexer/lexer.h>

#include <llvm/IR/DIBuilder.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/Module.h>

#include <map>
#include <memory>
#include <string>
#include <vector>

class DebugInfoEmitter {
public:
  DebugInfoEmitter(llvm::Module &module, const SourceManager &sources);

  void addStruct(const StructDefExpr *definition);

  void beginFunction(llvm::Function *function, const std::string &name,
                     const ProtoExpr *proto, Span span);
  void endFunction(llvm::IRBuilder<> &builder);

  llvm::DIScope *beginBlock(Span span);
  void endBlock(llvm::DIScope *previous);

  void setLocation(llvm::IRBuilder<> &builder, Span span);
  void setLocation(llvm::IRBuilder<> &builder, Location location);

  void declareParameter(llvm::Value *storage, const std::string &name,
                        unsigned number, const Type *type, Span span,
                        llvm::BasicBlock *block);
  void declareLocal(llvm::Value *storage, const std::string &name,
                    const Type *type, Span span, llvm::BasicBlock *block);
  void declareGlobal(llvm::GlobalVariable *global, const std::string &name,
                     const Type *type, Span span);

  void finalize();

private:
  llvm::Module &module;
  const SourceManager &sources;
  llvm::DIBuilder builder;
  llvm::DICompileUnit *compileUnit = nullptr;
  llvm::DIScope *scope = nullptr;
  std::map<std::string, llvm::DIFile *> files;
  std::map<std::string, llvm::DIType *> types;
  std::map<std::string, const StructDefExpr *> structs;

  llvm::DIFile *file(Location location);
  unsigned line(Location location) const;
  unsigned column(Location location) const;
  llvm::DIType *type(const Type *type);
  llvm::DIType *structType(const TypeStruct *type);
  llvm::DIType *pairType(const Type *key, const Type *value);
  uint64_t alignment(const Type *type) const;
  llvm::DISubroutineType *functionType(const ProtoExpr *proto);
};
