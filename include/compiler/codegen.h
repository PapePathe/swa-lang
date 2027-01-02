#pragma once

#include <ast/any.h>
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

#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

class CodeGenVisitor : public ExprVisitor, public TypeLoweringVisitor {
private:
  llvm::Value *lastValue = nullptr;
  llvm::Function *lastFunc = nullptr;
  std::ofstream debugLog;
  llvm::BasicBlock *currentExitBlock = nullptr;
  llvm::Value *currentReturnStorage = nullptr;
  llvm::Type *currentReturnType = nullptr;
  SymbolTable *currentFunctionSymbols = nullptr;
  struct LoopTargets {
    llvm::BasicBlock *continueBlock;
    llvm::BasicBlock *breakBlock;
    SymbolTable *outerScope;
  };
  std::vector<LoopTargets> loops;
  std::unordered_map<std::string, llvm::Constant *> strings;
  void jumpOutOfLoopBody(llvm::BasicBlock *target);

  void emitScopeCleanup(SymbolTable *scope);
  void emitCleanupUpTo(SymbolTable *outermostScope);
  void setLastFunc(llvm::Function *v);
  void setLastValue(llvm::Value *v);
  llvm::Value *getLastValue();
  llvm::Function *getLastFunc();
  llvm::Value *evaluate(Expr *expr);
  using TypeLoweringVisitor::evaluate;
  llvm::Value *loadIfAddress(llvm::Value *value);
  BlockExpr *functionBody = nullptr;
  llvm::AllocaInst *createEntryAlloca(llvm::Type *type,
                                      const std::string &name);
  llvm::Value *createTemporary(llvm::Type *type, const std::string &name);
  void releaseTemporary(llvm::Value *storage, llvm::Type *type);
  std::vector<llvm::AllocaInst *> expressionStorage;
  llvm::Value *createExpressionStorage(llvm::Type *type,
                                       const std::string &name);
  void releaseExpressionStorage();
  llvm::Value *copyParameter(llvm::Value *address, const std::string &name,
                             const Type *swaType);
  void registerVariable(llvm::Value *storage, const Type *type);
  llvm::Value *emitCall(CallExpr *expr, llvm::Value *result);
  void declareLocal(DeclarationExpr *expr, llvm::Type *type);
  bool declareConstant(DeclarationExpr *expr, llvm::Type *type);
  void declareGlobal(DeclarationExpr *expr, llvm::Type *type);
  void initializeStorage(llvm::Value *storage, llvm::Type *type, Expr *value);
  void copyInto(llvm::Value *storage, llvm::Value *source, llvm::Type *type);
  std::set<const llvm::Value *> parameters;
  std::set<const Expr *> handedOver;
  std::set<const llvm::Value *> movedVariables;
  void handOver(const Expr *returned);
  std::map<const llvm::Value *, llvm::Value *> replacements;
  void ownReplacements(llvm::Value *parameter, const Type *type);
  void replaceValue(llvm::Value *storage, llvm::Value *value, const Type *type);
  void ownStoredValue(llvm::Value *storage, const Expr *value);
  bool callCanChange(const CallExpr *call, size_t position) const;
  llvm::Value *copyArgument(llvm::Value *value, const Expr *argument);
  struct Temporary {
    llvm::Value *storage;
    const Type *type;
  };
  std::vector<Temporary> temporaries;
  std::set<const Expr *> storedValues;
  void markStored(const Expr *value);
  void ownTemporary(llvm::Value *storage, const Expr *value);
  void freeTemporaries(size_t first = 0);
  enum class CollectionAction { Copy, Free };
  void replaceWithCopy(llvm::Value *storage, const Type *type);
  void freeCollections(llvm::Value *storage, const Type *type);
  void applyToCollections(CollectionAction action, llvm::Value *storage,
                          const Type *type);
  llvm::Function *collectionFunction(CollectionAction action, const Type *type);
  void visitCollections(CollectionAction action, llvm::Value *storage,
                        const Type *type);
  void copyList(llvm::Value *list, const Type *element);
  void copyMap(llvm::Value *map, const TypeMap *type);
  void freeList(llvm::Value *list, const Type *element);
  void freeMap(llvm::Value *map, const TypeMap *type);
  llvm::Value *collectionSize(llvm::Value *collection);
  llvm::StructType *pairType(const TypeMap *map);
  void visitAny(CollectionAction action, llvm::Value *any);
  void emitLoopOver(llvm::Value *count,
                    const std::function<void(llvm::Value *)> &emitBody);
  void emitArrayLiteralInto(Array_Init_Expr *literal, llvm::Value *storage,
                            llvm::ArrayType *type);
  llvm::Constant *constantElement(Expr *element, llvm::Type *elementType);
  bool isConstantArrayLiteral(Array_Init_Expr *literal, llvm::ArrayType *type);
  llvm::Constant *constantPartOfArrayLiteral(Array_Init_Expr *literal,
                                             llvm::ArrayType *type);
  void storeNonConstantElements(Array_Init_Expr *literal, llvm::Value *storage,
                                llvm::ArrayType *type);
  llvm::Value *evaluateOperand(Expr *expr);
  void emitStructLiteralInto(StructLiteralExpr *literal, llvm::Value *storage,
                             llvm::Type *type);
  llvm::Value *errorText(llvm::Value *error);
  llvm::Value *toAny(llvm::Value *value, const Type *type);
  llvm::Value *fromAny(llvm::Value *any, AnyKind kind);
  llvm::Value *anyReadError(llvm::Value *kind, AnyKind expected);
  llvm::Value *isZeroAny(Expr *left, Expr *right);
  llvm::Function *printAnyFunction();
  llvm::Function *libraryFunction(const std::string &library,
                                  const std::string &name);
  void checkPointer(llvm::Value *pointer, Span span);
  void checkIndex(llvm::Value *index, llvm::Value *size, Span span);
  llvm::Constant *mapShape(const TypeMap *map);
  llvm::Value *mapAddress(Expr *map);
  llvm::Value *mapKey(Array_Access_Expr *access);
  void storeInMap(Array_Access_Expr *access, llvm::Value *key,
                  llvm::Value *value);
  void readFromMap(Array_Access_Expr *access);
  llvm::Value *makeSlice(llvm::Value *data, llvm::Value *size);
  void emitLoop(uint64_t end, uint64_t step,
                const std::function<void(llvm::Value *)> &emitBody);
  using ArrayOperands = std::unordered_map<const Expr *, llvm::Value *>;
  void evaluateArrayOperands(Expr *expr, ArrayOperands &operands);
  llvm::Value *emitArrayGroup(Expr *expr, const ArrayOperands &operands,
                              llvm::Value *index, unsigned lanes);
  void emitArrayMathsInto(Expr *expr, llvm::Value *storage,
                          llvm::ArrayType *type);
  llvm::Value *emitArrayMaths(Expr *expr);
  llvm::Value *emitShortCircuit(Expr *left, Expr *right, bool isAnd);
  void emitAssertion(llvm::Value *passed, const std::string &failFormat,
                     std::vector<llvm::Value *> failArgs);
  struct AssertedComparison {
    llvm::Value *passed;
    llvm::Value *left;
    llvm::Value *right;
    std::string spec;
  };
  AssertedComparison
  compareForAssertion(Expr *left, Expr *right,
                      llvm::CmpInst::Predicate intPredicate,
                      llvm::CmpInst::Predicate floatPredicate);
  void emitComparisonAssertion(Expr *left, Expr *right,
                               llvm::CmpInst::Predicate intPredicate,
                               llvm::CmpInst::Predicate floatPredicate,
                               const std::string &opName);
  llvm::GlobalVariable *testFailedFlag();
  llvm::Value *emitComparison(Expr *left, Expr *right,
                              llvm::CmpInst::Predicate intPredicate,
                              llvm::CmpInst::Predicate floatPredicate);
  std::pair<llvm::Value *, llvm::Value *> evaluate_bin_expr(Expr *left,
                                                            Expr *right);
  void emitPrintf(const std::string &format, std::vector<llvm::Value *> args);
  llvm::Function *printFloatFunction();
  void emitPrintValue(llvm::Value *value, Type *type, bool insideArray);
  void emitPrintArray(llvm::Value *address, TypeArray *type);

public:
  explicit CodeGenVisitor(std::unique_ptr<SwaCompilerDriver> d)
      : TypeLoweringVisitor(std::move(d)) {
    if (driver->Debug) {
      debugLog.open("codegen_debug.log", std::ios::out | std::ios::trunc);
      if (!debugLog.is_open()) {
        throw std::runtime_error("cannot open codegen_debug.log");
      }
    }
  }

  std::vector<std::string>
  visitProgram(BlockExpr *program,
               const std::vector<std::unique_ptr<Test_Expr>> &tests = {});

  void generateTestEntrypoint(const std::vector<std::string> &testNames);

  void log(const std::string &msg) {
    if (debugLog.is_open()) {
      debugLog << msg << std::endl;
      debugLog.flush();
    }
  }

  void Visit(AddExpr *expr);
  void Visit(BoolExpr *expr);
  void Visit(BlockExpr *expr);
  void Visit(DeclarationExpr *expr);
  void Visit(DivExpr *expr);
  void Visit(EqExpr *expr);
  void Visit(NotEqExpr *expr);
  void Visit(IdExpr *expr);
  void Visit(IfExpr *expr);
  void Visit(WhileExpr *expr);
  void Visit(BreakExpr *expr);
  void Visit(CommentExpr *expr) {}
  void Visit(ContinueExpr *expr);
  void Visit(ZeroExpr *expr);
  void Visit(ByteExpr *expr);
  void Visit(ToAnyExpr *expr);
  void Visit(FromAnyExpr *expr);
  void Visit(SizeExpr *expr);
  void Visit(ErrorExpr *expr);
  void Visit(ToStringExpr *expr);
  void Visit(TupleExpr *expr);
  void Visit(MultiDeclarationExpr *expr);
  void Visit(MultiAssignExpr *expr);
  void Visit(AddressOfExpr *expr);
  void Visit(FieldAccessExpr *expr);
  void Visit(StructLiteralExpr *expr);
  void Visit(AssignExpr *expr);
  void Visit(GTExpr *expr);
  void Visit(GTEExpr *expr);
  void Visit(LTExpr *expr);
  void Visit(LTEExpr *expr);
  void Visit(FuncExpr *expr);
  void Visit(DepExpr *expr);
  void Visit(NumberExpr *expr);
  void Visit(MulExpr *expr);
  void Visit(Formatted_Print_Expr *expr);
  void Visit(PrintExpr *expr);
  void Visit(ProtoExpr *expr);
  void Visit(ReturnExpr *expr);
  void Visit(StrExpr *expr);
  void Visit(StructDefExpr *expr);
  void Visit(SubExpr *expr);
  void Visit(UnaryMinusExpr *expr);
  void Visit(UnaryNotExpr *expr);
  void Visit(CallExpr *expr);
  void Visit(Logical_Or_Expr *expr);
  void Visit(Logical_And_Expr *expr);
  void Visit(Test_Expr *expr);
  void Visit(Assert_Equal_Expr *expr);
  void Visit(Assert_Not_Equal_Expr *expr);
  void Visit(Assert_True_Expr *expr);
  void Visit(Assert_False_Expr *expr);
  void Visit(Assert_Less_Than_Expr *expr);
  void Visit(Assert_Less_Than_Equal_Expr *expr);
  void Visit(Assert_Greater_Than_Expr *expr);
  void Visit(Assert_Greater_Than_Equals_Expr *expr);
  void Visit(Array_Access_Expr *expr);
  void Visit(Array_Init_Expr *expr);
  void Visit(FloatExpr *expr);
};
