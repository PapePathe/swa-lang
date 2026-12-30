#include "ast/node.h"
#include "compiler/declaration.h"
#include <algorithm>
#include <ast/visitor.h>
#include <compiler/compiler.h>
#include <compiler/declaration.h>
#include <errors/codegen_errors.h>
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

llvm::StructType *anyStorage(llvm::LLVMContext &context) {
  auto *int32 = llvm::Type::getInt32Ty(context);
  return llvm::StructType::get(
      context, {int32, int32, llvm::Type::getInt64Ty(context)});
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
  auto *function = llvm::Function::Create(type, llvm::Function::ExternalLinkage,
                                          proto.Name, driver.Module.get());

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

  auto *F = createFunction(*driver, *expr, std::move(Ints),
                           evaluate(expr->Ret.get()));
  setLastFunc(F);

  driver->currentSymbols->defineSwaSymbol(
      expr->Name, std::make_unique<SwaSymbol>(
                      expr->Ret->Clone(), SwaSymbolKind::Function, expr));
}
// FIXME main expr should be removed at it's not used
void DeclarationVisitor::Visit(MainExpr *expr) {}
void DeclarationVisitor::Visit(FuncExpr *expr) { expr->Proto->Accept(*this); }
void DeclarationVisitor::Visit(DepExpr *expr) {
  driver->DepLibraries.insert(expr->Library);
  for (auto &function : expr->Functions) {
    if (driver->DepFunctions.count(function->Name)) {
      continue;
    }
    function->Accept(*this);
    driver->DepFunctions[function->Name] = expr->Library;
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

void DeclarationVisitor::setLastType(llvm::Type *t) { lastType = t; }
llvm::Type *DeclarationVisitor::getLastType() {
  auto old = lastType;
  lastType = nullptr;
  return old;
}

void DeclarationVisitor::setLastFunc(llvm::Function *v) { lastFunc = v; }

llvm::Type *DeclarationVisitor::evaluate(Type *expr) {
  if (!expr)
    return nullptr;
  expr->Accept(*this);
  return getLastType();
}
//
// Types

void DeclarationVisitor::Visit(TypeSlice *expr) {
  setLastType(
      llvm::StructType::get(driver->Context, {driver->Builder.getPtrTy(),
                                              driver->Builder.getInt32Ty()}));
}

void DeclarationVisitor::Visit(TypeMap *expr) {
  setLastType(
      llvm::StructType::get(driver->Context, {driver->Builder.getPtrTy(),
                                              driver->Builder.getInt32Ty()}));
}

void DeclarationVisitor::Visit(TypeTuple *expr) {
  std::vector<llvm::Type *> types;
  for (auto &type : expr->Types) {
    types.push_back(evaluate(type.get()));
  }
  setLastType(llvm::StructType::get(driver->Context, types));
}

void DeclarationVisitor::Visit(TypeArray *expr) {
  auto inner = evaluate(expr->T.get());

  auto t = llvm::ArrayType::get(inner, expr->Size);
  setLastType(t);
}

void DeclarationVisitor::Visit(TypeInt *expr) {
  auto t = llvm::Type::getInt32Ty(driver->Context);
  setLastType(t);
}

void DeclarationVisitor::Visit(TypeInt64 *expr) {
  setLastType(llvm::Type::getInt64Ty(driver->Context));
}

void DeclarationVisitor::Visit(TypeFloat *expr) {
  auto t = llvm::Type::getFloatTy(driver->Context);
  setLastType(t);
}
void DeclarationVisitor::Visit(TypeAny *expr) {
  setLastType(anyStorage(driver->Context));
}
void DeclarationVisitor::Visit(TypeError *expr) {
  setLastType(driver->Builder.getPtrTy());
}

void DeclarationVisitor::Visit(TypeString *expr) {
  auto t = llvm::PointerType::get(llvm::Type::getInt8Ty(driver->Context), 0);
  setLastType(t);
}
void DeclarationVisitor::Visit(TypeVoid *expr) {
  auto t = llvm::Type::getVoidTy(driver->Context);
  setLastType(t);
}
void DeclarationVisitor::Visit(TypeBool *expr) {
  auto t = llvm::Type::getInt1Ty(driver->Context);
  setLastType(t);
}
void DeclarationVisitor::Visit(TypeByte *expr) {
  auto t = llvm::Type::getInt8Ty(driver->Context);
  setLastType(t);
}
void DeclarationVisitor::Visit(TypeStruct *expr) {
  llvm::StructType *structDef =
      llvm::StructType::getTypeByName(driver->Context, expr->Name);
  if (!structDef) {
    throw UndefinedStruct(expr->span, expr->Name);
  }

  setLastType(structDef);
}

void DeclarationVisitor::Visit(TypePointer *expr) {
  setLastType(llvm::PointerType::getUnqual(driver->Context));
}
