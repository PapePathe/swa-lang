#include "ast/node.h"
#include "compiler/declaration.h"
#include <algorithm>
#include <ast/visitor.h>
#include <compiler/compiler.h>
#include <compiler/declaration.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/DerivedTypes.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/Instructions.h>
#include <llvm/IR/Type.h>
#include <llvm/IR/Value.h>
#include <llvm/Support/Casting.h>

bool passedByAddress(const Type *type) {
  if (type->GetKind() == TypeKind::Tuple) {
    const auto &types = static_cast<const TypeTuple *>(type)->Types;
    return std::any_of(types.begin(), types.end(), [](const auto &element) {
      return passedByAddress(element.get());
    });
  }
  return type->GetKind() == TypeKind::Array ||
         type->GetKind() == TypeKind::Struct;
}

std::string symbolName(const std::string &name) {
  const bool isInModule = name.find("::") != std::string::npos;
  return name == "main" || isInModule ? name : "main." + name;
}

llvm::Function *createFunction(SwaCompilerDriver &driver,
                               const ProtoExpr &proto,
                               std::vector<llvm::Type *> argTypes,
                               llvm::Type *returnType) {
  auto *pointer = driver.Builder.getPtrTy();
  for (size_t i = 0; i < argTypes.size(); ++i) {
    if (passedByAddress(proto.ArgsTypes[i].get())) {
      argTypes[i] = pointer;
    }
  }

  const bool returnsByAddress = passedByAddress(proto.Ret.get());
  if (returnsByAddress) {
    argTypes.insert(argTypes.begin(), pointer);
  }

  auto *type = llvm::FunctionType::get(
      returnsByAddress ? driver.Builder.getVoidTy() : returnType, argTypes,
      false);
  auto *function = llvm::Function::Create(
      type, llvm::Function::ExternalLinkage,
      proto.CName.empty() ? symbolName(proto.Name) : proto.CName,
      driver.Module.get());

  auto *argument = function->arg_begin();
  if (returnsByAddress) {
    argument->setName("result");
    argument->addAttr(
        llvm::Attribute::getWithStructRetType(driver.Context, returnType));
    argument->addAttr(llvm::Attribute::NoAlias);
    ++argument;
  }
  for (const auto &name : proto.Args) {
    argument->setName(name);
    ++argument;
  }
  return function;
}

void DeclarationVisitor::Visit(ProtoExpr *expr) {
  std::vector<llvm::Type *> Ints;

  for (auto &typ : expr->ArgsTypes) {
    const bool fromC =
        expr->Name == "main" && typ->GetKind() == TypeKind::Slice;
    Ints.push_back(fromC ? driver->Builder.getPtrTy() : evaluate(typ.get()));
  }

  if (expr->CName.empty() || !driver->Module->getFunction(expr->CName)) {
    createFunction(*driver, *expr, std::move(Ints), evaluate(expr->Ret.get()));
  }

  driver->currentSymbols->defineSwaSymbol(
      expr->Name, std::make_unique<SwaSymbol>(
                      expr->Ret->Clone(), SwaSymbolKind::Function, expr));
}
void DeclarationVisitor::Visit(FuncExpr *expr) { expr->Proto->Accept(*this); }
void DeclarationVisitor::Visit(DepExpr *expr) {
  driver->DepLibraries.insert(expr->Library);
  for (auto &function : expr->Functions) {
    if (driver->DepFunctions.count(function->Name)) {
      continue;
    }
    function->Accept(*this);
    driver->DepFunctions[function->Name] = {function->CName, expr->Library};
  }
}
void DeclarationVisitor::Visit(StructDefExpr *expr) {
  llvm::StructType *structDef =
      llvm::StructType::getTypeByName(driver->Context, expr->Name);
  if (!structDef) {
    // Only create a fresh entry if the context doesn't track this name yet
    structDef = llvm::StructType::create(driver->Context, expr->Name);
  }
}
void DeclarationVisitor::Visit(BlockExpr *expr) {
  auto oldTable = driver->currentSymbols;
  auto localTable = oldTable->CreateChild();
  driver->currentSymbols = localTable;

  for (auto &e : expr->Exprs) {
    if (dynamic_cast<StructDefExpr *>(e.get())) {
      e->Accept(*this);
    }
  }
  for (auto &e : expr->Exprs) {
    if (!e || dynamic_cast<StructDefExpr *>(e.get())) {
      continue;
    }

    e->Accept(*this);
  }

  driver->currentSymbols = oldTable;
}
