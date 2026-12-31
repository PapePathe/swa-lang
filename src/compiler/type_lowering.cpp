#include <compiler/type_lowering.h>
#include <errors/codegen_errors.h>

#include <llvm/IR/DerivedTypes.h>
#include <llvm/IR/Type.h>

#include <vector>

void TypeLoweringVisitor::setLastType(llvm::Type *t) { lastType = t; }
llvm::Type *TypeLoweringVisitor::getLastType() {
  auto old = lastType;
  lastType = nullptr;
  return old;
}

llvm::Type *TypeLoweringVisitor::evaluate(Type *expr) {
  if (!expr)
    return nullptr;
  expr->Accept(*this);
  return getLastType();
}

llvm::StructType *TypeLoweringVisitor::anyType() {
  auto *int32 = llvm::Type::getInt32Ty(driver->Context);
  return llvm::StructType::get(
      driver->Context, {int32, int32, llvm::Type::getInt64Ty(driver->Context)});
}

void TypeLoweringVisitor::Visit(TypeSlice *expr) {
  setLastType(
      llvm::StructType::get(driver->Context, {driver->Builder.getPtrTy(),
                                              driver->Builder.getInt32Ty()}));
}

void TypeLoweringVisitor::Visit(TypeMap *expr) {
  setLastType(
      llvm::StructType::get(driver->Context, {driver->Builder.getPtrTy(),
                                              driver->Builder.getInt32Ty()}));
}

void TypeLoweringVisitor::Visit(TypeTuple *expr) {
  std::vector<llvm::Type *> types;
  for (auto &type : expr->Types) {
    types.push_back(evaluate(type.get()));
  }
  setLastType(llvm::StructType::get(driver->Context, types));
}

void TypeLoweringVisitor::Visit(TypeArray *expr) {
  auto inner = evaluate(expr->T.get());

  auto t = llvm::ArrayType::get(inner, expr->Size);
  setLastType(t);
}

void TypeLoweringVisitor::Visit(TypeInt *expr) {
  auto t = llvm::Type::getInt32Ty(driver->Context);
  setLastType(t);
}

void TypeLoweringVisitor::Visit(TypeInt64 *expr) {
  setLastType(llvm::Type::getInt64Ty(driver->Context));
}

void TypeLoweringVisitor::Visit(TypeFloat *expr) {
  auto t = llvm::Type::getFloatTy(driver->Context);
  setLastType(t);
}
void TypeLoweringVisitor::Visit(TypeAny *expr) { setLastType(anyType()); }
void TypeLoweringVisitor::Visit(TypeError *expr) {
  setLastType(driver->Builder.getPtrTy());
}

void TypeLoweringVisitor::Visit(TypeString *expr) {
  auto t = llvm::PointerType::get(llvm::Type::getInt8Ty(driver->Context), 0);
  setLastType(t);
}
void TypeLoweringVisitor::Visit(TypeVoid *expr) {
  auto t = llvm::Type::getVoidTy(driver->Context);
  setLastType(t);
}
void TypeLoweringVisitor::Visit(TypeBool *expr) {
  auto t = llvm::Type::getInt1Ty(driver->Context);
  setLastType(t);
}
void TypeLoweringVisitor::Visit(TypeByte *expr) {
  auto t = llvm::Type::getInt8Ty(driver->Context);
  setLastType(t);
}
void TypeLoweringVisitor::Visit(TypeStruct *expr) {
  llvm::StructType *structDef =
      llvm::StructType::getTypeByName(driver->Context, expr->Name);
  if (!structDef) {
    throw UndefinedStruct(expr->span, expr->Name);
  }

  setLastType(structDef);
}

void TypeLoweringVisitor::Visit(TypePointer *expr) {
  setLastType(llvm::PointerType::getUnqual(driver->Context));
}
