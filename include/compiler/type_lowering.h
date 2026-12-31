#pragma once

#include <ast/type.h>
#include <ast/visitor.h>
#include <compiler/driver.h>

#include <llvm/IR/DerivedTypes.h>
#include <llvm/IR/Type.h>

#include <memory>
#include <utility>

class TypeLoweringVisitor : public ASTVisitor {
private:
  llvm::Type *lastType = nullptr;
  void setLastType(llvm::Type *t);
  llvm::Type *getLastType();

protected:
  std::unique_ptr<SwaCompilerDriver> driver;

  explicit TypeLoweringVisitor(std::unique_ptr<SwaCompilerDriver> d)
      : driver(std::move(d)) {}

  llvm::Type *evaluate(Type *expr);
  llvm::StructType *anyType();

public:
  std::unique_ptr<SwaCompilerDriver> finalize() { return std::move(driver); }

  using ASTVisitor::Visit;
  void Visit(TypeSlice *expr) override;
  void Visit(TypeMap *expr) override;
  void Visit(TypeTuple *expr) override;
  void Visit(TypeArray *expr) override;
  void Visit(TypeInt *expr) override;
  void Visit(TypeInt64 *expr) override;
  void Visit(TypeFloat *expr) override;
  void Visit(TypeString *expr) override;
  void Visit(TypeAny *expr) override;
  void Visit(TypeError *expr) override;
  void Visit(TypeVoid *expr) override;
  void Visit(TypeBool *expr) override;
  void Visit(TypeByte *expr) override;
  void Visit(TypeStruct *expr) override;
  void Visit(TypePointer *expr) override;
};
