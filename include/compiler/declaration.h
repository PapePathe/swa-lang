#pragma once

#include <ast/empty_expr_visitor.h>
#include <ast/expr.h>
#include <ast/symboltable.h>
#include <ast/visitor.h>
#include <compiler/driver.h>
#include <compiler/type_lowering.h>
#include <llvm/IR/DIBuilder.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/Type.h>
#include <llvm/IR/Value.h>
#include <utility>
#include <vector>

bool passedByAddress(const Type *type);
llvm::Function *createFunction(SwaCompilerDriver &driver,
                               const ProtoExpr &proto,
                               std::vector<llvm::Type *> argTypes,
                               llvm::Type *returnType);

class DeclarationVisitor : public EmptyExprVisitor, public TypeLoweringVisitor {
private:
  llvm::Function *lastFunc;
  void setLastFunc(llvm::Function *v);

public:
  DeclarationVisitor(std::unique_ptr<SwaCompilerDriver> d)
      : TypeLoweringVisitor(std::move(d)) {}

  void Visit(BlockExpr *expr) override;
  void Visit(FuncExpr *expr) override;
  void Visit(DepExpr *expr) override;
  void Visit(ProtoExpr *expr) override;
  void Visit(StructDefExpr *expr) override;
};
