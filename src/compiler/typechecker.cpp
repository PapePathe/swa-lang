#include <ast/symboltable.h>
#include <ast/type.h>
#include <ast/visitor.h>
#include <cmath>
#include <compiler/codegen.h>
#include <compiler/compiler.h>
#include <compiler/typechecker.h>
#include <exception>
#include <parser/exception.h>

#include <llvm/IR/Constant.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/DerivedTypes.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/Instructions.h>
#include <llvm/IR/Type.h>
#include <llvm/IR/Value.h>
#include <llvm/Support/Casting.h>

#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>

void TypeCheckVisitorException::emitDiagnostic(
    const SourceManager &sm, std::string error_category) const {
  for (auto &err : errors) {
    err.emitDiagnostic(sm, error_category);
  }
}

void TypeCheckVisitor::checkErrors() {
  if (errors.size() == 0) {
    return;
  }

  throw TypeCheckVisitorException(std::move(errors));
}

static const Type *elementType(const Type *type) {
  switch (type->GetKind()) {
  case TypeKind::Array:
    return static_cast<const TypeArray *>(type)->T.get();
  case TypeKind::Slice:
    return static_cast<const TypeSlice *>(type)->T.get();
  default:
    return type;
  }
}

static bool isZero(const Type *type) {
  return type->GetKind() == TypeKind::Pointer &&
         static_cast<const TypePointer *>(type)->T->GetKind() == TypeKind::Void;
}

static bool canAssign(const Type *expected, const Type *actual) {
  return expected->IsEqual(actual) ||
         (expected->GetKind() == TypeKind::Error && isZero(actual));
}

const char *const ONE_VARIABLE_PER_VALUE =
    "Write one variable for each value, separated by commas.";

static CodeGenException incompatibleType(const Type *expected,
                                         const Type *actual, Span span) {
  return CodeGenException(
      "Incompatible type", span,
      "Expected " + expected->GetName() + " but got " + actual->GetName(),
      actual->GetKind() == TypeKind::Tuple ? ONE_VARIABLE_PER_VALUE : "");
}

static bool canCombine(const Type *left, const Type *right) {
  if (left->IsEqual(right)) {
    return true;
  }
  const bool bothArrays =
      left->GetKind() == TypeKind::Array && right->GetKind() == TypeKind::Array;
  return !bothArrays && elementType(left)->IsEqual(elementType(right));
}

static std::unique_ptr<Type> arithmeticType(const Expr *left,
                                            const Expr *right) {
  const auto kind = right->datatype->GetKind();
  return kind == TypeKind::Array || kind == TypeKind::Slice
             ? right->datatype->Clone()
             : left->datatype->Clone();
}

static bool supportsArrayMaths(const Type *type) {
  const auto element = elementType(type)->GetKind();
  if (type->GetKind() == TypeKind::Slice) {
    return false;
  }
  return type->GetKind() != TypeKind::Array || element == TypeKind::Int ||
         element == TypeKind::Float || element == TypeKind::Byte;
}

static CodeGenException unsupportedArrayMaths(const std::string &opName,
                                              const Type *type, Span span) {
  return CodeGenException("Invalid Operation", span,
                          "Operator '" + opName +
                              "' is not supported for type '" +
                              type->GetName() + "'",
                          "Array maths works on arrays of Int, Float or Byte.");
}

void TypeCheckVisitor::Visit(AddExpr *expr) {
  log("Visit AddExpr");
  ValidateArithmetic(expr->Left, expr->Right, expr->span, "+");

  if (expr->Left->datatype->GetKind() == TypeKind::DirtyType ||
      expr->Right->datatype->GetKind() == TypeKind::DirtyType) {
    log("Visit AddExpr left or right is dirty");
    expr->datatype = std::make_unique<TypeDirty>(expr->span);
    return;
  }

  expr->datatype = arithmeticType(expr->Left.get(), expr->Right.get());
}

void TypeCheckVisitor::Visit(BoolExpr *expr) {
  expr->datatype = std::make_unique<TypeBool>(expr->span);
}

void TypeCheckVisitor::Visit(BlockExpr *expr) {
  auto oldTable = driver->currentSymbols;
  auto localTable = oldTable->CreateChild();
  driver->currentSymbols = localTable;

  for (auto &e : expr->Exprs) {
    if (!e) {
      continue;
    }

    e->Accept(*this);
  }

  driver->currentSymbols = oldTable;
}

void TypeCheckVisitor::visitProgram(
    BlockExpr *program, const std::vector<std::unique_ptr<Test_Expr>> &tests) {
  auto oldTable = driver->currentSymbols;
  driver->currentSymbols = oldTable->CreateChild();

  for (auto &e : program->Exprs) {
    if (dynamic_cast<DeclarationExpr *>(e.get())) {
      e->Accept(*this);
    }
  }
  for (auto &e : program->Exprs) {
    if (e && !dynamic_cast<DeclarationExpr *>(e.get())) {
      e->Accept(*this);
    }
  }
  for (auto &test : tests) {
    test->Accept(*this);
  }

  driver->currentSymbols = oldTable;
}

void TypeCheckVisitor::Visit(DeclarationExpr *expr) {
  log("Visit DeclarationExpr");
  if (functionDepth == 0 && expr->T->GetKind() == TypeKind::Slice) {
    errors.push_back(CodeGenException(
        "Unsupported global variable", expr->span,
        "a global variable cannot be of type " + expr->T->GetName(),
        "give the array a size, for example [10]int"));
  }

  auto sym =
      std::make_unique<SwaSymbol>(std::move(expr->T.get()->Clone()),
                                  SwaSymbolKind::Variable, expr->Value.get());

  if (expr->Value.get() == nullptr) {
    log("Visit DeclarationExpr value is nil");
    driver->currentSymbols->defineSwaSymbol(expr->Name, std::move(sym));
    return;
  }

  expr->Value->Accept(*this);
  driver->currentSymbols->defineSwaSymbol(expr->Name, std::move(sym));

  if (expr->Value->datatype->GetKind() == TypeKind::DirtyType) {
    log("Visit DeclarationExpr: Value is DirtyType. Aborting further checks.");
    return;
  }

  if (!canAssign(expr->T.get(), expr->Value->datatype.get())) {
    log("Visit DeclarationExpr types are not equal");
    log("Visit DeclarationExpr Value type = " +
        expr->Value->datatype->GetName());
    log("Visit DeclarationExpr Var   Type = " + expr->T->GetName());
    errors.push_back(incompatibleType(
        expr->T.get(), expr->Value->datatype.get(), expr->Value->span));
    return;
  }

  if (functionDepth == 0 && !IsConstantExpression(expr->Value.get())) {
    errors.push_back(CodeGenException(
        "Global variable initializers must be constant", expr->Value->span,
        "use a literal or arithmetic on literals", ""));
  }
}

void TypeCheckVisitor::Visit(DivExpr *expr) {
  ValidateArithmetic(expr->Left, expr->Right, expr->span, "/");

  if (expr->Left->datatype->GetKind() == TypeKind::DirtyType ||
      expr->Right->datatype->GetKind() == TypeKind::DirtyType) {
    log("Visit DivExpr left or right is dirty");
    expr->datatype = std::make_unique<TypeDirty>(expr->span);
    return;
  }

  expr->datatype = arithmeticType(expr->Left.get(), expr->Right.get());
}
void TypeCheckVisitor::Visit(EqExpr *expr) {
  expr->datatype = ComparisonType(expr->Left, expr->Right, expr->span, "=");
}
void TypeCheckVisitor::Visit(NotEqExpr *expr) {
  expr->datatype = ComparisonType(expr->Left, expr->Right, expr->span, "!=");
}
void TypeCheckVisitor::Visit(IdExpr *expr) {
  log("Visit IdExpr");
  try {
    auto sym = driver->currentSymbols->lookupSwaSymbol(expr->Name);
    setLastSymbol(sym);
    log("Visit IdExpr type " + sym->type->GetName());
    expr->datatype = sym->type.get()->Clone();
  } catch (std::runtime_error e) {
    auto err = ParserException(e.what(), expr->span, "", "");
    errors.push_back(err);
    expr->datatype = std::make_unique<TypeDirty>(expr->span);
  }
}
void TypeCheckVisitor::Visit(SizeExpr *expr) {
  expr->Value->Accept(*this);
  const Type *type = expr->Value->datatype.get();
  if (type->GetKind() == TypeKind::Array ||
      type->GetKind() == TypeKind::Slice) {
    expr->datatype = std::make_unique<TypeInt>(expr->span);
    return;
  }

  if (type->GetKind() != TypeKind::DirtyType) {
    errors.push_back(CodeGenException(
        "Incompatible argument type", expr->Value->span,
        "size works on arrays but got " + type->GetName(), ""));
  }
  expr->datatype = std::make_unique<TypeDirty>(expr->span);
}

void TypeCheckVisitor::Visit(ErrorExpr *expr) {
  expr->Message->Accept(*this);
  const Type *type = expr->Message->datatype.get();
  if (type->GetKind() == TypeKind::String) {
    expr->datatype = std::make_unique<TypeError>(expr->span);
    return;
  }

  if (type->GetKind() != TypeKind::DirtyType) {
    errors.push_back(CodeGenException(
        "Incompatible argument type", expr->Message->span,
        "the message of an error must be a String but got " + type->GetName(),
        ""));
  }
  expr->datatype = std::make_unique<TypeDirty>(expr->span);
}

void TypeCheckVisitor::Visit(ToStringExpr *expr) {
  expr->Value->Accept(*this);
  const Type *type = expr->Value->datatype.get();
  if (type->GetKind() == TypeKind::Error) {
    expr->datatype = std::make_unique<TypeString>(expr->span);
    return;
  }

  if (type->GetKind() != TypeKind::DirtyType) {
    errors.push_back(CodeGenException(
        "Incompatible argument type", expr->Value->span,
        "string works on errors but got " + type->GetName(), ""));
  }
  expr->datatype = std::make_unique<TypeDirty>(expr->span);
}

void TypeCheckVisitor::Visit(ZeroExpr *expr) {
  expr->datatype = std::make_unique<TypePointer>(
      std::make_unique<TypeVoid>(expr->span), expr->span);
}

void TypeCheckVisitor::Visit(AddressOfExpr *expr) {
  expr->Target->Accept(*this);
  if (expr->Target->datatype->GetKind() == TypeKind::DirtyType) {
    expr->datatype = std::make_unique<TypeDirty>(expr->span);
    return;
  }

  if (driver->currentSymbols->lookupSwaSymbol(expr->Target->Name)->kind !=
      SwaSymbolKind::Variable) {
    errors.push_back(
        CodeGenException("Cannot take the address of " + expr->Target->Name,
                         expr->span, "only variables have an address", ""));
    expr->datatype = std::make_unique<TypeDirty>(expr->span);
    return;
  }

  expr->datatype = std::make_unique<TypePointer>(
      expr->Target->datatype->Clone(), expr->span);
}

void TypeCheckVisitor::Visit(WhileExpr *expr) {
  log("Visit WhileExpr");
  expr->Cond->Accept(*this);
  const Type *condType = expr->Cond->datatype.get();

  if (condType->GetKind() != TypeKind::DirtyType &&
      condType->GetKind() != TypeKind::Bool) {
    errors.push_back(CodeGenException(
        "Type Error", expr->Cond->span,
        "The condition of a 'while' must be of type 'Bool' but got '" +
            condType->GetName() + "'.",
        ""));
  }

  ++loopDepth;
  expr->Body->Accept(*this);
  --loopDepth;
}

void TypeCheckVisitor::ValidateInsideLoop(const Span &span,
                                          const std::string &keyword) {
  if (loopDepth == 0) {
    errors.push_back(CodeGenException(
        "Invalid " + keyword, span,
        "'" + keyword + "' can only be used inside a 'while' loop", ""));
  }
}

void TypeCheckVisitor::Visit(BreakExpr *expr) {
  ValidateInsideLoop(expr->span, "break");
}

void TypeCheckVisitor::Visit(ContinueExpr *expr) {
  ValidateInsideLoop(expr->span, "continue");
}

bool TypeCheckVisitor::checkAssignable(const Expr *target) {
  const Expr *root = target;
  while (auto *access = dynamic_cast<const Array_Access_Expr *>(root)) {
    root = access->Array.get();
  }

  auto *variable = dynamic_cast<const IdExpr *>(root);
  if (!variable) {
    errors.push_back(CodeGenException(
        "Cannot assign to this expression", root->span,
        "only variables and array elements can be assigned", ""));
    return false;
  }

  auto symbol = driver->currentSymbols->lookupSwaSymbol(variable->Name);
  if (symbol->kind != SwaSymbolKind::Variable) {
    errors.push_back(CodeGenException("Cannot assign to " + variable->Name,
                                      variable->span,
                                      "only variables can be assigned", ""));
    return false;
  }
  symbol->initExpr = nullptr;
  return true;
}

void TypeCheckVisitor::Visit(AssignExpr *expr) {
  log("Visit AssignExpr");
  expr->datatype = std::make_unique<TypeVoid>(expr->span);
  expr->Target->Accept(*this);
  expr->Value->Accept(*this);

  const Type *expected = expr->Target->datatype.get();
  const Type *actual = expr->Value->datatype.get();
  if (expected->GetKind() == TypeKind::DirtyType ||
      actual->GetKind() == TypeKind::DirtyType ||
      !checkAssignable(expr->Target.get())) {
    return;
  }

  if (!canAssign(expected, actual)) {
    errors.push_back(incompatibleType(expected, actual, expr->Value->span));
  }
}

const TypeTuple *TypeCheckVisitor::evaluateTuple(Expr *value, size_t count) {
  value->Accept(*this);
  const Type *type = value->datatype.get();
  if (type->GetKind() == TypeKind::DirtyType) {
    return nullptr;
  }

  const std::string expected =
      "Expected " + std::to_string(count) + " values but got ";
  if (type->GetKind() != TypeKind::Tuple) {
    errors.push_back(CodeGenException("Wrong number of values", value->span,
                                      expected + type->GetName(), ""));
    return nullptr;
  }

  auto *tuple = static_cast<const TypeTuple *>(type);
  if (tuple->Types.size() != count) {
    errors.push_back(CodeGenException("Wrong number of values", value->span,
                                      expected +
                                          std::to_string(tuple->Types.size()) +
                                          ": " + tuple->GetName(),
                                      ONE_VARIABLE_PER_VALUE));
    return nullptr;
  }
  return tuple;
}

void TypeCheckVisitor::Visit(MultiAssignExpr *expr) {
  log("Visit MultiAssignExpr");
  expr->datatype = std::make_unique<TypeVoid>(expr->span);
  for (auto &target : expr->Targets) {
    target->Accept(*this);
  }
  auto *tuple = evaluateTuple(expr->Value.get(), expr->Targets.size());

  for (size_t i = 0; i < expr->Targets.size(); ++i) {
    const Expr *target = expr->Targets[i].get();
    const Type *expected = target->datatype.get();
    if (expected->GetKind() == TypeKind::DirtyType ||
        !checkAssignable(target) || !tuple) {
      continue;
    }

    if (!canAssign(expected, tuple->Types[i].get())) {
      errors.push_back(
          incompatibleType(expected, tuple->Types[i].get(), target->span));
    }
  }
}

void TypeCheckVisitor::Visit(MultiDeclarationExpr *expr) {
  log("Visit MultiDeclarationExpr");
  if (functionDepth == 0) {
    errors.push_back(CodeGenException(
        "Global variable initializers must be constant", expr->Value->span,
        "use a literal or arithmetic on literals", ""));
  }

  auto *tuple = evaluateTuple(expr->Value.get(), expr->Variables.size());
  std::set<std::string> names;

  for (size_t i = 0; i < expr->Variables.size(); ++i) {
    const auto &variable = *expr->Variables[i];
    if (!names.insert(variable.Name).second) {
      errors.push_back(CodeGenException(
          "Variable declared twice", variable.span,
          "'" + variable.Name + "' is already in this declaration", ""));
    }

    if (tuple && !canAssign(variable.T.get(), tuple->Types[i].get())) {
      errors.push_back(incompatibleType(variable.T.get(), tuple->Types[i].get(),
                                        variable.span));
    }
    driver->currentSymbols->defineSwaSymbol(
        variable.Name, std::make_unique<SwaSymbol>(variable.T->Clone(),
                                                   SwaSymbolKind::Variable));
  }
}

void TypeCheckVisitor::Visit(TupleExpr *expr) {
  log("Visit TupleExpr");
  std::vector<std::unique_ptr<Type>> types;
  bool dirty = false;
  for (auto &value : expr->Values) {
    value->Accept(*this);
    dirty = dirty || value->datatype->GetKind() == TypeKind::DirtyType;
    types.push_back(value->datatype->Clone());
  }

  if (dirty) {
    expr->datatype = std::make_unique<TypeDirty>(expr->span);
    return;
  }
  expr->datatype = std::make_unique<TypeTuple>(std::move(types), expr->span);
}

void TypeCheckVisitor::Visit(IfExpr *expr) {
  log("Visit IfExpr");
  expr->Cond->Accept(*this);
  const Type *condType = expr->Cond->datatype.get();

  if (condType->GetKind() != TypeKind::DirtyType &&
      condType->GetKind() != TypeKind::Bool) {
    errors.push_back(CodeGenException(
        "Type Error", expr->Cond->span,
        "The condition of an 'if' must be of type 'Bool' but got '" +
            condType->GetName() + "'.",
        ""));
  }

  expr->Success->Accept(*this);
  if (expr->Failure) {
    expr->Failure->Accept(*this);
  }
}
void TypeCheckVisitor::Visit(GTExpr *expr) {
  expr->datatype = ComparisonType(expr->Left, expr->Right, expr->span, ">");
}
void TypeCheckVisitor::Visit(GTEExpr *expr) {
  expr->datatype = ComparisonType(expr->Left, expr->Right, expr->span, ">=");
}
void TypeCheckVisitor::Visit(LTExpr *expr) {
  expr->datatype = ComparisonType(expr->Left, expr->Right, expr->span, "<");
}
void TypeCheckVisitor::Visit(LTEExpr *expr) {
  expr->datatype = ComparisonType(expr->Left, expr->Right, expr->span, "<=");
}

static bool canBreak(const BlockExpr *block) {
  for (const auto &statement : block->Exprs) {
    if (dynamic_cast<const BreakExpr *>(statement.get())) {
      return true;
    }
    if (auto *nested = dynamic_cast<const BlockExpr *>(statement.get());
        nested && canBreak(nested)) {
      return true;
    }
    if (auto *branch = dynamic_cast<const IfExpr *>(statement.get());
        branch && (canBreak(branch->Success.get()) ||
                   (branch->Failure && canBreak(branch->Failure.get())))) {
      return true;
    }
  }
  return false;
}

static bool alwaysReturns(const BlockExpr *block);

static bool alwaysReturns(const Expr *statement) {
  if (dynamic_cast<const ReturnExpr *>(statement)) {
    return true;
  }
  if (auto *block = dynamic_cast<const BlockExpr *>(statement)) {
    return alwaysReturns(block);
  }
  if (auto *branch = dynamic_cast<const IfExpr *>(statement)) {
    return branch->Failure && alwaysReturns(branch->Success.get()) &&
           alwaysReturns(branch->Failure.get());
  }
  if (auto *loop = dynamic_cast<const WhileExpr *>(statement)) {
    auto *condition = dynamic_cast<const BoolExpr *>(loop->Cond.get());
    return condition && condition->Value && !canBreak(loop->Body.get());
  }
  return false;
}

static bool alwaysReturns(const BlockExpr *block) {
  for (const auto &statement : block->Exprs) {
    if (alwaysReturns(statement.get())) {
      return true;
    }
  }
  return false;
}

void TypeCheckVisitor::Visit(FuncExpr *expr) {
  if (expr->Proto->Name == "main") {
    auto retval = dynamic_cast<TypeInt *>(expr->Proto->Ret.get());
    if (retval == nullptr) {
      auto err = CodeGenException("return value of main should be TypeInt",
                                  expr->Proto->Ret->span);
      errors.push_back(err);
    }

    if (expr->Proto->ArgsTypes.size() > 2) {
      auto err = CodeGenException("main should have at most 2 arguments",
                                  expr->Proto->span);
      errors.push_back(err);
    }

    if (expr->Proto->ArgsTypes.size() >= 1) {
      auto arg0 = dynamic_cast<TypeInt *>(expr->Proto->ArgsTypes[0].get());

      if (arg0 == nullptr) {
        auto err =
            CodeGenException("first argument of main should be of TypeInt",
                             expr->Proto->ArgsTypes[0]->span);
        errors.push_back(err);
      }
    }

    if (expr->Proto->ArgsTypes.size() >= 2) {
      auto arg1 = dynamic_cast<TypeSlice *>(expr->Proto->ArgsTypes[1].get());

      if (arg1 == nullptr) {
        auto err = CodeGenException(
            "second argument of main should be a slice of strings",
            expr->Proto->ArgsTypes[1]->span);
        errors.push_back(err);
      }
    }
  }

  driver->currentSymbols->defineSwaSymbol(
      expr->Proto->Name,
      std::make_unique<SwaSymbol>(expr->Proto->Ret.get()->Clone(),
                                  SwaSymbolKind::Function, expr->Proto.get()));

  auto *enclosingSymbols = driver->currentSymbols;
  driver->currentSymbols = enclosingSymbols->CreateChild();

  const auto &proto = *expr->Proto;
  for (size_t i = 0; i < proto.Args.size(); ++i) {
    driver->currentSymbols->defineSwaSymbol(
        proto.Args[i], std::make_unique<SwaSymbol>(proto.ArgsTypes[i]->Clone(),
                                                   SwaSymbolKind::Variable));
  }

  const Type *enclosingReturnType = currentReturnType;
  currentReturnType = proto.Ret.get();

  ++functionDepth;
  expr->Body->Accept(*this);
  --functionDepth;

  if (proto.Ret->GetKind() != TypeKind::Void &&
      !alwaysReturns(expr->Body.get())) {
    Span closingBrace = expr->Body->span;
    closingBrace.start.offset = closingBrace.end.offset - 1;
    errors.push_back(
        CodeGenException("Missing return", closingBrace,
                         "Every path must return " + proto.Ret->GetName(), ""));
  }

  currentReturnType = enclosingReturnType;
  driver->currentSymbols = enclosingSymbols;
}
void TypeCheckVisitor::Visit(MainExpr *expr) {}
void TypeCheckVisitor::Visit(MulExpr *expr) {
  log("Visit MulExpr");
  ValidateArithmetic(expr->Left, expr->Right, expr->span, "*");

  if (expr->Left->datatype->GetKind() == TypeKind::DirtyType ||
      expr->Right->datatype->GetKind() == TypeKind::DirtyType) {
    log("Visit MulExpr left or right is dirty");

    expr->datatype = std::make_unique<TypeDirty>(expr->span);
    return;
  }

  expr->datatype = arithmeticType(expr->Left.get(), expr->Right.get());
}
void TypeCheckVisitor::Visit(PrintExpr *expr) {
  log("Visit PrintExpr");
  for (auto &e : expr->Values) {
    e->Accept(*this);

    const Type *printed = e->datatype.get();
    while (printed->GetKind() == TypeKind::Array) {
      printed = elementType(printed);
    }

    switch (printed->GetKind()) {
    case TypeKind::Bool:
    case TypeKind::Int:
    case TypeKind::Float:
    case TypeKind::String:
    case TypeKind::Error:
    case TypeKind::DirtyType:
      break;
    default:
      errors.push_back(CodeGenException(
          "Unsupported print argument", e->span,
          "Cannot print a value of type " + e->datatype->GetName(), ""));
    }
  }
}
void TypeCheckVisitor::Visit(Formatted_Print_Expr *expr) {
  log("Visit Formatted_Print_Expr");
  for (auto &value : expr->Values) {
    value->Accept(*this);

    const Type *type = value->datatype.get();
    if (type->GetKind() == TypeKind::Error) {
      errors.push_back(
          CodeGenException("Unsupported print_f argument", value->span,
                           "Cannot format a value of type " + type->GetName(),
                           "Use string to get the message of an error."));
    }
    if (type->GetKind() == TypeKind::Tuple) {
      errors.push_back(
          CodeGenException("Unsupported print_f argument", value->span,
                           "Cannot format a value of type " + type->GetName(),
                           ONE_VARIABLE_PER_VALUE));
    }
    if (type->GetKind() == TypeKind::Slice ||
        (type->GetKind() == TypeKind::Array &&
         elementType(type)->GetKind() != TypeKind::Byte)) {
      errors.push_back(CodeGenException(
          "Unsupported print_f argument", value->span,
          "Cannot format a value of type " + type->GetName(),
          type->GetKind() == TypeKind::Slice
              ? "Use print_f with one element."
              : "Use print to show an array, or print_f with one element."));
    }
  }
}
void TypeCheckVisitor::Visit(ProtoExpr *expr) {}

static bool isCType(const Type *type) {
  switch (type->GetKind()) {
  case TypeKind::Int:
  case TypeKind::Float:
  case TypeKind::String:
  case TypeKind::Byte:
  case TypeKind::Bool:
  case TypeKind::Pointer:
    return true;
  default:
    return false;
  }
}

void TypeCheckVisitor::Visit(DepExpr *expr) {
  if (functionDepth > 0) {
    errors.push_back(
        CodeGenException("dep blocks must be at the top level", expr->span));
    return;
  }
  if (expr->Library.empty()) {
    errors.push_back(
        CodeGenException("dep needs a library name", expr->span,
                         "for example dep \"m\" for the C math library"));
  }

  for (auto &function : expr->Functions) {
    for (auto &argType : function->ArgsTypes) {
      if (!isCType(argType.get())) {
        errors.push_back(CodeGenException(
            "Unsupported type in a dep function", argType->span,
            "a C function cannot take a " + argType->GetName()));
      }
    }
    if (function->Ret->GetKind() != TypeKind::Void &&
        !isCType(function->Ret.get())) {
      errors.push_back(CodeGenException(
          "Unsupported type in a dep function", function->Ret->span,
          "a C function cannot return a " + function->Ret->GetName()));
    }

    driver->currentSymbols->defineSwaSymbol(
        function->Name,
        std::make_unique<SwaSymbol>(function->Ret->Clone(),
                                    SwaSymbolKind::Function, function.get()));
  }
}
void TypeCheckVisitor::Visit(ReturnExpr *expr) {
  log("Visit ReturnExpr");
  if (!expr->Value) {
    if (currentReturnType && currentReturnType->GetKind() != TypeKind::Void) {
      errors.push_back(CodeGenException(
          "Missing return value", expr->span,
          "Expected " + currentReturnType->GetName(), ""));
    }
    return;
  }

  expr->Value->Accept(*this);
  const Type *valueType = expr->Value->datatype.get();

  if (!currentReturnType || valueType->GetKind() == TypeKind::DirtyType) {
    return;
  }

  if (auto *values = dynamic_cast<TupleExpr *>(expr->Value.get())) {
    auto *tuple = currentReturnType->GetKind() == TypeKind::Tuple
                      ? static_cast<const TypeTuple *>(currentReturnType)
                      : nullptr;
    if (!tuple || tuple->Types.size() != values->Values.size()) {
      errors.push_back(CodeGenException(
          "Wrong number of return values", values->span,
          "Expected " + currentReturnType->GetName() + " but got " +
              std::to_string(values->Values.size()) + " values",
          ""));
      return;
    }

    const auto &types = tuple->Types;
    for (size_t i = 0; i < types.size(); ++i) {
      const Expr *value = values->Values[i].get();
      if (!canAssign(types[i].get(), value->datatype.get())) {
        errors.push_back(
            CodeGenException("Incompatible return type", value->span,
                             "Expected " + types[i]->GetName() + " but got " +
                                 value->datatype->GetName(),
                             ""));
      }
    }
    return;
  }

  if (!canAssign(currentReturnType, valueType)) {
    errors.push_back(CodeGenException(
        "Incompatible return type", expr->Value->span,
        "Expected " + currentReturnType->GetName() + " but got " +
            valueType->GetName(),
        ""));
  }
}
void TypeCheckVisitor::Visit(StrExpr *expr) {
  expr->datatype = std::make_unique<TypeString>(expr->span);
}
void TypeCheckVisitor::Visit(NumberExpr *expr) {
  log("Visit NumberExpr");
  expr->datatype = std::make_unique<TypeInt>(expr->span);
}
void TypeCheckVisitor::Visit(StructDefExpr *expr) {}
void TypeCheckVisitor::Visit(SubExpr *expr) {
  ValidateArithmetic(expr->Left, expr->Right, expr->span, "-");

  expr->datatype = arithmeticType(expr->Left.get(), expr->Right.get());
}
void TypeCheckVisitor::Visit(UnaryMinusExpr *expr) {
  log("Visit UnaryMinusExpr");
  expr->Right->Accept(*this);

  if (!supportsArrayMaths(expr->Right->datatype.get())) {
    errors.push_back(
        unsupportedArrayMaths("-", expr->Right->datatype.get(), expr->span));
    expr->datatype = std::make_unique<TypeDirty>(expr->span);
    return;
  }

  const Type *operandType = expr->Right->datatype.get();
  if (operandType->GetKind() == TypeKind::Error ||
      operandType->GetKind() == TypeKind::Tuple) {
    errors.push_back(
        CodeGenException("Type Error", expr->span,
                         "The '-' operator cannot be applied to type '" +
                             operandType->GetName() + "'.",
                         ""));
    expr->datatype = std::make_unique<TypeDirty>(expr->span);
    return;
  }

  expr->datatype = expr->Right->datatype->Clone();
}
void TypeCheckVisitor::Visit(UnaryNotExpr *expr) {
  log("Visit UnaryNotExpr");
  expr->Right->Accept(*this);
  const Type *operandType = expr->Right->datatype.get();

  if (operandType->GetKind() == TypeKind::DirtyType) {
    expr->datatype = std::make_unique<TypeDirty>(expr->span);
    return;
  }

  if (operandType->GetKind() != TypeKind::Bool) {
    errors.push_back(CodeGenException(
        "Type Error", expr->span,
        "The '!' operator cannot be applied to type '" +
            operandType->GetName() + "'.",
        "The '!' operator only works on Bool values."));
    expr->datatype = std::make_unique<TypeDirty>(expr->span);
    return;
  }

  expr->datatype = std::make_unique<TypeBool>(expr->span);
}

static bool arrayDecaysTo(const Type *expected, const Type *actual) {
  if (expected->GetKind() != TypeKind::Pointer ||
      actual->GetKind() != TypeKind::Array) {
    return false;
  }

  const Type *pointee = static_cast<const TypePointer *>(expected)->T.get();
  const Type *element = static_cast<const TypeArray *>(actual)->T.get();
  return pointee->GetKind() == TypeKind::Void || pointee->IsEqual(element);
}

static bool arrayToSlice(const Type *expected, const Type *actual) {
  return expected->GetKind() == TypeKind::Slice &&
         actual->GetKind() == TypeKind::Array &&
         elementType(expected)->IsEqual(elementType(actual));
}

void TypeCheckVisitor::Visit(CallExpr *expr) {
  log("Visit CallExpr");
  expr->Callee->Accept(*this);

  for (auto &arg : expr->Args) {
    arg->Accept(*this);
  }

  if (auto id = dynamic_cast<IdExpr *>(expr->Callee.get())) {
    try {
      log("Visit CallExpr lookupSwaFunc with " + id->Name);
      auto sym = driver->currentSymbols->lookupSwaFunc(id->Name);
      expr->datatype = sym->type->Clone();

      if (sym->proto && sym->proto->Args.size() != expr->Args.size()) {
        errors.push_back(CodeGenException(
            "Wrong number of arguments", expr->span,
            "Function '" + id->Name + "' expects " +
                std::to_string(sym->proto->Args.size()) +
                " argument(s) but got " + std::to_string(expr->Args.size()),
            ""));
        expr->datatype = std::make_unique<TypeDirty>(expr->span);
        return;
      }

      if (sym->proto) {
        for (size_t i = 0; i < expr->Args.size(); ++i) {
          const Type *expected = sym->proto->ArgsTypes[i].get();
          const Type *actual = expr->Args[i]->datatype.get();
          if (!actual || actual->GetKind() == TypeKind::DirtyType) {
            continue;
          }
          if (!canAssign(expected, actual) &&
              !arrayDecaysTo(expected, actual) &&
              !arrayToSlice(expected, actual)) {
            errors.push_back(CodeGenException(
                "Incompatible argument type", expr->Args[i]->span,
                "Argument " + std::to_string(i + 1) + " of '" + id->Name +
                    "' expects " + expected->GetName() + " but got " +
                    actual->GetName(),
                ""));
          }
        }
      }
      return;
    } catch (...) {
      expr->datatype = std::make_unique<TypeDirty>(expr->span);
      return;
    }
  }

  expr->datatype = expr->Callee->datatype->Clone();
}

void TypeCheckVisitor::Visit(Logical_Or_Expr *expr) {
  expr->Left->Accept(*this);
  expr->Right->Accept(*this);
  ValidateLogicalOperand(expr->Left.get(), "||");
  ValidateLogicalOperand(expr->Right.get(), "||");

  expr->datatype = std::make_unique<TypeBool>(expr->span);
}
void TypeCheckVisitor::ValidateLogicalOperand(const Expr *operand,
                                              const std::string &opName) {
  const auto kind = operand->datatype->GetKind();
  if (kind == TypeKind::DirtyType || kind == TypeKind::Bool) {
    return;
  }

  errors.push_back(CodeGenException(
      "Type Error", operand->span,
      "The operands of '" + opName + "' must be of type 'Bool' but got '" +
          operand->datatype->GetName() + "'.",
      ""));
}

void TypeCheckVisitor::Visit(Logical_And_Expr *expr) {
  expr->Left->Accept(*this);
  expr->Right->Accept(*this);
  ValidateLogicalOperand(expr->Left.get(), "&&");
  ValidateLogicalOperand(expr->Right.get(), "&&");

  expr->datatype = std::make_unique<TypeBool>(expr->span);
}
void TypeCheckVisitor::Visit(Test_Expr *expr) {
  log("Visit Test_Expr " + expr->Name);
  ++functionDepth;
  expr->Body->Accept(*this);
  --functionDepth;
}

bool TypeCheckVisitor::IsConstantExpression(const Expr *expr) const {
  const bool isArray =
      expr->datatype && expr->datatype->GetKind() == TypeKind::Array;
  if (isArray && !dynamic_cast<const Array_Init_Expr *>(expr)) {
    return false;
  }

  if (auto *error = dynamic_cast<const ErrorExpr *>(expr)) {
    return dynamic_cast<const StrExpr *>(error->Message.get());
  }

  if (dynamic_cast<const NumberExpr *>(expr) ||
      dynamic_cast<const ZeroExpr *>(expr) ||
      dynamic_cast<const FloatExpr *>(expr) ||
      dynamic_cast<const StrExpr *>(expr) ||
      dynamic_cast<const BoolExpr *>(expr)) {
    return true;
  }

  if (auto *minus = dynamic_cast<const UnaryMinusExpr *>(expr)) {
    return IsConstantExpression(minus->Right.get());
  }

  if (auto *add = dynamic_cast<const AddExpr *>(expr)) {
    return IsConstantExpression(add->Left.get()) &&
           IsConstantExpression(add->Right.get());
  }
  if (auto *sub = dynamic_cast<const SubExpr *>(expr)) {
    return IsConstantExpression(sub->Left.get()) &&
           IsConstantExpression(sub->Right.get());
  }
  if (auto *mul = dynamic_cast<const MulExpr *>(expr)) {
    return IsConstantExpression(mul->Left.get()) &&
           IsConstantExpression(mul->Right.get());
  }
  if (auto *div = dynamic_cast<const DivExpr *>(expr)) {
    return IsConstantExpression(div->Left.get()) &&
           IsConstantExpression(div->Right.get());
  }

  if (auto *array = dynamic_cast<const Array_Init_Expr *>(expr)) {
    for (const auto &element : array->Elements) {
      if (!IsConstantExpression(element.get())) {
        return false;
      }
    }
    return true;
  }

  return false;
}
void TypeCheckVisitor::Visit(Assert_Equal_Expr *expr) {
  ValidateComparison(expr->Left, expr->Right, expr->span, "=", true);
}
void TypeCheckVisitor::Visit(Assert_Not_Equal_Expr *expr) {
  ValidateComparison(expr->Left, expr->Right, expr->span, "!=", true);
}
void TypeCheckVisitor::ValidateBoolAssertion(Expr *assertion,
                                             const std::string &assertName) {
  assertion->Accept(*this);

  const auto kind = assertion->datatype->GetKind();
  if (kind != TypeKind::Bool && kind != TypeKind::DirtyType) {
    errors.push_back(CodeGenException("Incompatible type", assertion->span,
                                      assertName + " expects Bool but got " +
                                          assertion->datatype->GetName(),
                                      ""));
  }
}
void TypeCheckVisitor::Visit(Assert_True_Expr *expr) {
  ValidateBoolAssertion(expr->Assertion.get(), "assert_true");
}
void TypeCheckVisitor::Visit(Assert_False_Expr *expr) {
  ValidateBoolAssertion(expr->Assertion.get(), "assert_false");
}
void TypeCheckVisitor::Visit(Assert_Less_Than_Expr *expr) {
  ValidateComparison(expr->Left, expr->Right, expr->span, "<");
}
void TypeCheckVisitor::Visit(Assert_Less_Than_Equal_Expr *expr) {
  ValidateComparison(expr->Left, expr->Right, expr->span, "<=");
}
void TypeCheckVisitor::Visit(Assert_Greater_Than_Expr *expr) {
  ValidateComparison(expr->Left, expr->Right, expr->span, ">");
}
void TypeCheckVisitor::Visit(Assert_Greater_Than_Equals_Expr *expr) {
  ValidateComparison(expr->Left, expr->Right, expr->span, ">=");
}

// Types

void TypeCheckVisitor::Visit(TypeSlice *expr) {}
void TypeCheckVisitor::Visit(TypeArray *expr) {}
void TypeCheckVisitor::Visit(TypeInt *expr) {}
void TypeCheckVisitor::Visit(TypeFloat *expr) {}
void TypeCheckVisitor::Visit(TypeString *expr) {}
void TypeCheckVisitor::Visit(TypeError *expr) {}
void TypeCheckVisitor::Visit(TypeTuple *expr) {}
void TypeCheckVisitor::Visit(TypeVoid *expr) {}
void TypeCheckVisitor::Visit(TypeBool *expr) {}
void TypeCheckVisitor::Visit(TypeByte *expr) {}
void TypeCheckVisitor::Visit(TypeStruct *expr) {}
void TypeCheckVisitor::Visit(TypePointer *expr) {}

void TypeCheckVisitor::ValidateArithmetic(std::unique_ptr<Expr> &left,
                                          std::unique_ptr<Expr> &right,
                                          const Span &span,
                                          const std::string &opName) {
  left->Accept(*this);
  right->Accept(*this);

  std::string opTitle;

  if (opName == "+") {
    opTitle = "addition";
  } else if (opName == "-") {
    opTitle = "subtraction";
  } else if (opName == "*") {
    opTitle = "multiplication";
  } else if (opName == "/") {
    opTitle = "division";
  }

  if (!canCombine(left->datatype.get(), right->datatype.get())) {
    auto err = CodeGenException("Type mismatch in " + opTitle + " ", span,
                                "Cannot '" + opName + "' variable of type " +
                                    left->datatype->GetName() +
                                    " with a value of type " +
                                    right->datatype->GetName(),
                                "");
    errors.push_back(err);
    left->datatype = std::make_unique<TypeDirty>(left->span);
    right->datatype = std::make_unique<TypeDirty>(right->span);
  }

  const auto kind = left->datatype->GetKind();
  if ((kind == TypeKind::String || kind == TypeKind::Error ||
       kind == TypeKind::Tuple) &&
      right->datatype->GetKind() == kind) {
    std::string msg = "Operator '" + opName + "' is not supported for types '" +
                      left->datatype->GetName() + "' and '" +
                      right->datatype->GetName() + "'.";

    auto err = CodeGenException("Invalid Operation", span, msg,
                                "Check your types or use the appropriate "
                                "library function for this operation.");
    errors.push_back(err);
    left->datatype = std::make_unique<TypeDirty>(left->span);
    right->datatype = std::make_unique<TypeDirty>(right->span);
  }

  auto arrayType = arithmeticType(left.get(), right.get());
  if (!supportsArrayMaths(arrayType.get())) {
    errors.push_back(unsupportedArrayMaths(opName, arrayType.get(), span));
    left->datatype = std::make_unique<TypeDirty>(left->span);
    right->datatype = std::make_unique<TypeDirty>(right->span);
  }

  if (left->datatype->GetKind() == TypeKind::Bool &&
      right->datatype->GetKind() == TypeKind::Bool) {
    auto err = CodeGenException(
        "Type Error", span,
        "The '" + opName + "'  operator cannot be applied to type 'Bool'.",
        "Consider using logical operators like '&&' or '||' "
        "if you intended to perform a logical operation.");
    errors.push_back(err);
    left->datatype = std::make_unique<TypeDirty>(left->span);
    right->datatype = std::make_unique<TypeDirty>(right->span);
  }
}

static bool supportsComparison(TypeKind kind, const std::string &opName) {
  switch (kind) {
  case TypeKind::Int:
  case TypeKind::Float:
  case TypeKind::Byte:
    return true;
  case TypeKind::Bool:
  case TypeKind::Pointer:
    return opName == "=" || opName == "!=";
  default:
    return false;
  }
}

bool TypeCheckVisitor::ValidateComparison(std::unique_ptr<Expr> &left,
                                          std::unique_ptr<Expr> &right,
                                          const Span &span,
                                          const std::string &opName,
                                          bool allowStrings) {
  left->Accept(*this);
  right->Accept(*this);

  if (left->datatype->GetKind() == TypeKind::DirtyType ||
      right->datatype->GetKind() == TypeKind::DirtyType) {
    return false;
  }

  const Type *leftType = left->datatype.get();
  const Type *rightType = right->datatype.get();
  if (leftType->GetKind() == TypeKind::Error ||
      rightType->GetKind() == TypeKind::Error) {
    if ((opName == "=" || opName == "!=") &&
        (isZero(leftType) || isZero(rightType))) {
      return true;
    }
    errors.push_back(CodeGenException(
        "Invalid Comparison", span,
        "Cannot compare " + leftType->GetName() + " with " +
            rightType->GetName() + " using '" + opName + "'",
        "An error can only be equal (=) or not equal (!=) to zero."));
    return false;
  }

  if (!left->datatype->IsEqual(right->datatype.get())) {
    errors.push_back(CodeGenException("Type mismatch in comparison", span,
                                      "Cannot compare " +
                                          left->datatype->GetName() + " with " +
                                          right->datatype->GetName()));
    return false;
  }

  const bool isString = left->datatype->GetKind() == TypeKind::String;
  if (!(allowStrings && isString) &&
      !supportsComparison(left->datatype->GetKind(), opName)) {
    errors.push_back(CodeGenException(
        "Invalid Comparison", span,
        "The '" + opName + "' operator is not supported for type '" +
            left->datatype->GetName() + "'"));
    return false;
  }

  return true;
}

std::unique_ptr<Type> TypeCheckVisitor::ComparisonType(
    std::unique_ptr<Expr> &left, std::unique_ptr<Expr> &right,
    const Span &span, const std::string &opName) {
  if (ValidateComparison(left, right, span, opName)) {
    return std::make_unique<TypeBool>(span);
  }
  return std::make_unique<TypeDirty>(span);
}

static std::string validIndexesHint(size_t size) {
  if (size == 0) {
    return "Array is empty and has no valid indexes";
  }
  return "Array contains " + std::to_string(size) +
         " values and valid indexes go from 0 to " + std::to_string(size - 1);
}

void TypeCheckVisitor::Visit(Array_Access_Expr *expr) {
  log("Array_Access_Expr visiting Index");
  expr->Index->Accept(*this);

  log("Array_Access_Expr visiting Array");
  expr->Array->Accept(*this);

  if (expr->Index->datatype->GetKind() == TypeKind::DirtyType ||
      expr->Array->datatype->GetKind() == TypeKind::DirtyType) {
    log("Array_Access_Expr Array or Index is dirty");
    expr->datatype = std::make_unique<TypeDirty>(expr->span);
    return;
  }

  log("Visit Array_Access_Expr datatype " + expr->Array->datatype->GetName());

  if (expr->Array->datatype->GetKind() != TypeKind::Array &&
      expr->Array->datatype->GetKind() != TypeKind::Slice) {
    log("Array_Access_Expr Valuee is not an array");
    errors.push_back(CodeGenException(
        "Cannot index a non-array value", expr->Array->span,
        "the expression  has type '" + expr->Array->datatype->GetName() +
            "', but an 'Array' is required",
        "Ensure the expression is declared as an "
        "array before attempting to index it"));
    expr->datatype = std::make_unique<TypeDirty>(expr->span);
    return;
  }

  if (expr->Index->datatype->GetKind() != TypeKind::Int) {
    log("Array_Access_Expr Index is not a number");
    errors.push_back(
        CodeGenException("Array index must be of type int", expr->Index->span));
    expr->datatype = std::make_unique<TypeDirty>(expr->span);
    return;
  }

  if (auto v = dynamic_cast<UnaryMinusExpr *>(expr->Index.get())) {
    log("Array_Access_Expr Index is a uminus expr");
    errors.push_back(
        CodeGenException("Array index must be positive", expr->Index->span));
    expr->datatype = std::make_unique<TypeDirty>(expr->span);

    return;
  }

  if (auto num = dynamic_cast<NumberExpr *>(expr->Index.get())) {
    if (num->Value < 0) {
      log("Array_Access_Expr Index is a negative number");
      errors.push_back(
          CodeGenException("Array index must be positive", expr->Index->span));
      expr->datatype = std::make_unique<TypeDirty>(expr->span);
      return;
    }

    auto arr = dynamic_cast<TypeArray *>(expr->Array->datatype.get());

    if (arr && num->Value >= arr->Size) {
      errors.push_back(CodeGenException(
          "Out of bounds array access", expr->Index->span,
          "Index " + std::to_string(num->Value) + " is out of bounds",
          validIndexesHint(arr->Size)));
      expr->datatype = std::make_unique<TypeDirty>(expr->span);
      return;
    }
  }

  if (auto id = dynamic_cast<IdExpr *>(expr->Index.get())) {
    try {
      auto sym = driver->currentSymbols->lookupSwaSymbol(id->Name);

      if (auto num = dynamic_cast<NumberExpr *>(sym->initExpr)) {
        auto arr = dynamic_cast<TypeArray *>(expr->Array->datatype.get());

        if (arr && num->Value >= arr->Size) {
          errors.push_back(CodeGenException(
              "Out of bounds array access", expr->Index->span,
              "Index " + std::to_string(num->Value) + " is out of bounds",
              validIndexesHint(arr->Size)));
          expr->datatype = std::make_unique<TypeDirty>(expr->span);
          return;
        }
      }
    } catch (std::exception err) {
    }
  }

  expr->datatype = elementType(expr->Array->datatype.get())->Clone();
}

void TypeCheckVisitor::Visit(Array_Init_Expr *expr) {
  log("Visit Array_Init_Expr ");

  if (expr->Elements.size() == 0) {
    log("Visit Array_Init_Expr array is empty");
    auto err = CodeGenException("Array initialization must have values",
                                expr->span, "", "Add values to the array");
    errors.push_back(err);

    expr->datatype = std::make_unique<TypeDirty>(expr->span);

    return;
  }

  expr->Elements[0]->Accept(*this);

  std::unique_ptr<Type> datatype = expr->Elements[0]->datatype->Clone();

  for (auto &e : expr->Elements) {
    e->Accept(*this);

    if (!canAssign(datatype.get(), e->datatype.get())) {
      auto err = CodeGenException("Mixed datatatypes in array initialization",
                                  e->span, "", "Use only one datatype");
      errors.push_back(err);

      expr->datatype = std::make_unique<TypeDirty>(expr->span);
      return;
    }
  }

  expr->datatype = std::make_unique<TypeArray>(expr->Elements.size(),
                                               datatype->Clone(), expr->span);
}
void TypeCheckVisitor::Visit(FloatExpr *expr) {
  expr->datatype = std::make_unique<TypeFloat>(expr->span);
}
