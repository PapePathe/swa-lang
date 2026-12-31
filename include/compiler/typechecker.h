#pragma once

#include <ast/expr.h>
#include <ast/symboltable.h>
#include <ast/visitor.h>
#include <compiler/driver.h>
#include <compiler/list_ownership.h>
#include <errors/error.h>
#include <iostream>

#include <llvm/IR/DIBuilder.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/Type.h>
#include <llvm/IR/Value.h>

#include <fstream>
#include <map>
#include <set>
#include <stdexcept>
#include <utility>

class TypeCheckVisitorException : public std::exception {
  std::vector<SwaError> errors;

public:
  explicit TypeCheckVisitorException(std::vector<SwaError> errors)
      : errors(std::move(errors)) {}
  void emitDiagnostic(const SourceManager &sm) const;
};

class TypeCheckVisitor : public ASTVisitor {
private:
  std::unique_ptr<SwaCompilerDriver> driver;
  std::vector<SwaError> errors;
  SwaSymbol *lastSymbol;
  const Type *currentReturnType = nullptr;
  SymbolTable *globals = nullptr;
  std::string currentModule;
  std::map<std::string, DeclarationExpr *> uncheckedConstants;
  std::set<std::string> constantsInProgress;
  std::vector<const Expr *> checkedGlobals;
  struct ErrorVariable {
    std::string name;
    Span span;
    bool checked = false;
  };
  std::vector<ErrorVariable> errorVariables;
  std::vector<SwaError> thrownAwayErrors;
  ListOwnership lists;
  ListOwnership listsAtBreak;
  ListOwnership listsAtContinue;
  std::map<size_t, Span> ownedUses;
  size_t listCount = 0;
  bool assigning = false;
  int functionDepth = 0;
  int loopDepth = 0;
  void ValidateInsideLoop(const Span &span, TokenType keyword);
  std::ofstream debugLog;

  void visitOperands(Expr *left, Expr *right);
  void ValidateArithmetic(std::unique_ptr<Expr> &left,
                          std::unique_ptr<Expr> &right, const Span &span,
                          const std::string &opName);
  SwaSymbol *resolve(IdExpr *name);
  void checkGlobals(BlockExpr *program);
  void checkGlobal(DeclarationExpr *global);
  bool checkConstantFirst(const IdExpr *name);
  bool checkNotShared(const Expr *value, Span span);
  bool checkAssignable(const Expr *target);
  void declareStruct(StructDefExpr *definition);
  bool checkNotBorrowed(const Expr *value, Span span);
  void trackList(SwaSymbol &symbol);
  std::optional<size_t> ownedList(const Expr *value) const;
  void giveAway(const Expr *value);
  void receiveList(const SwaSymbol &symbol, const std::string &name, Span span,
                   std::optional<UnavailableList::Reason> borrowed);
  void receiveList(const Expr *target,
                   std::optional<UnavailableList::Reason> borrowed);
  void reportUnavailable(const UnavailableList &list, Span span);
  void checkLoopLists(const ListOwnership &before, size_t firstInnerList);
  const StructDefExpr *findStruct(const std::string &name, Span span);
  const TypeTuple *evaluateTuple(std::unique_ptr<Expr> &value,
                                 const std::vector<const Type *> &expected);
  bool readAny(std::unique_ptr<Expr> &value,
               const std::vector<const Type *> &expected);
  bool convertTo(const Type *expected, std::unique_ptr<Expr> &value);
  bool passTo(const Type *parameter, std::unique_ptr<Expr> &argument);
  bool checkAnyRead(const Expr *value);
  void trackError(SwaSymbol &symbol, const DeclarationExpr &variable);
  void visitTarget(Expr *target);
  void visitMapAccess(Array_Access_Expr *expr);
  bool checkKey(const TypeMap *map, Expr *key);
  std::string mapFunction(const CallExpr *call) const;
  void visitMapCall(CallExpr *call);
  bool checkMapChange(const Expr *target);
  const Expr *writtenElement = nullptr;
  const Expr *checkedRead = nullptr;
  void checkNotThrownAway(const CallExpr *call);
  void checkErrorIsLast(const Type *returned);
  void reportUncheckedErrors();
  void ValidateLogicalOperand(const Expr *operand, const std::string &opName);
  void ValidateBoolAssertion(Expr *assertion, TokenType assertName);
  bool ValidateComparison(std::unique_ptr<Expr> &left,
                          std::unique_ptr<Expr> &right, const Span &span,
                          const std::string &opName, bool allowStrings = false);
  std::unique_ptr<Type> ComparisonType(std::unique_ptr<Expr> &left,
                                       std::unique_ptr<Expr> &right,
                                       const Span &span,
                                       const std::string &opName);

public:
  TypeCheckVisitor(std::unique_ptr<SwaCompilerDriver> d)
      : driver(std::move(d)) {
    if (driver->Debug) {
      debugLog.open("typecheck_debug.log", std::ios::out | std::ios::trunc);
      if (!debugLog.is_open()) {
        throw std::runtime_error("cannot open typecheck_debug.log");
      }
    }
  }

  void checkErrors();
  void visitProgram(BlockExpr *program,
                    const std::vector<std::unique_ptr<Test_Expr>> &tests);
  void setLastSymbol(SwaSymbol *s) { lastSymbol = s; }
  SwaSymbol *getLastSymbol() {
    auto old = lastSymbol;
    lastSymbol = nullptr;
    return old;
  }

  void log(const std::string &msg) {
    if (debugLog.is_open()) {
      debugLog << msg << std::endl;
      debugLog.flush();
    }
  }

  std::unique_ptr<SwaCompilerDriver> finalize() { return std::move(driver); }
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
  void Visit(MainExpr *expr);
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

  virtual void Visit(TypeSlice *expr);
  virtual void Visit(TypeMap *expr);
  virtual void Visit(TypeTuple *expr);
  virtual void Visit(TypeArray *expr);
  virtual void Visit(TypeInt *expr);
  virtual void Visit(TypeInt64 *expr);
  virtual void Visit(TypeFloat *expr);
  virtual void Visit(TypeString *expr);
  virtual void Visit(TypeAny *expr);
  virtual void Visit(TypeError *expr);
  virtual void Visit(TypeVoid *expr);
  virtual void Visit(TypeBool *expr);
  virtual void Visit(TypeByte *expr);
  virtual void Visit(TypeStruct *expr);
  virtual void Visit(TypePointer *expr);
};
