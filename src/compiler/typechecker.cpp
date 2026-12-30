#include <ast/any.h>
#include <ast/symboltable.h>
#include <ast/type.h>
#include <ast/visitor.h>
#include <algorithm>
#include <cmath>
#include <compiler/compiler.h>
#include <compiler/typechecker.h>
#include <errors/operator_errors.h>
#include <errors/codegen_errors.h>
#include <errors/type_errors.h>
#include <exception>

#include <llvm/IR/Constant.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/DerivedTypes.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/Instructions.h>
#include <llvm/IR/Type.h>
#include <llvm/IR/Value.h>
#include <llvm/Support/Casting.h>

#include <map>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>

void TypeCheckVisitorException::emitDiagnostic(const SourceManager &sm) const {
  for (auto &err : errors) {
    err.emitDiagnostic(sm, messagesFor(sm.getDialect()).typeErrorWord);
  }
}

void TypeCheckVisitor::trackError(SwaSymbol &symbol,
                                  const DeclarationExpr &variable) {
  if (functionDepth == 0 || variable.Constant ||
      variable.T->GetKind() != TypeKind::Error) {
    return;
  }
  symbol.errorVariable = errorVariables.size();
  errorVariables.push_back(
      {variable.Name, Span(variable.span.start, variable.T->span.end)});
}

void TypeCheckVisitor::visitTarget(Expr *target) {
  assigning = dynamic_cast<IdExpr *>(target);
  target->Accept(*this);
  assigning = false;
}

void TypeCheckVisitor::checkNotThrownAway(const CallExpr *call) {
  auto *function = dynamic_cast<const IdExpr *>(call->Callee.get());
  const Type *type = call->datatype.get();
  if (!function) {
    return;
  }

  if (type->GetKind() == TypeKind::Error) {
    thrownAwayErrors.push_back(ErrorThrownAway(call->span, function->Name));
  } else if (type->GetKind() == TypeKind::Tuple &&
             static_cast<const TypeTuple *>(type)->Types.back()->GetKind() ==
                 TypeKind::Error) {
    thrownAwayErrors.push_back(
        ErrorThrownAwayWithValues(call->span, function->Name));
  }
}

void TypeCheckVisitor::checkErrorIsLast(const Type *returned) {
  if (returned->GetKind() != TypeKind::Tuple) {
    return;
  }

  const auto &types = static_cast<const TypeTuple *>(returned)->Types;
  for (size_t i = 0; i + 1 < types.size(); ++i) {
    if (types[i]->GetKind() == TypeKind::Error) {
      errors.push_back(ErrorNotLast(types[i]->span, i + 1, types.size()));
    }
  }
}

void TypeCheckVisitor::reportUncheckedErrors() {
  for (const auto &variable : errorVariables) {
    if (!variable.checked) {
      errors.push_back(ErrorNeverChecked(variable.span, variable.name));
    }
  }
  errors.insert(errors.end(), thrownAwayErrors.begin(), thrownAwayErrors.end());
  std::stable_sort(errors.begin(), errors.end(),
                   [](const SwaError &left, const SwaError &right) {
                     return left.getSpan().start.offset <
                            right.getSpan().start.offset;
                   });
}

void TypeCheckVisitor::checkErrors() {
  if (errors.empty()) {
    reportUncheckedErrors();
  }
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

static bool canAssign(const Type *expected, const Type *actual) {
  return expected->IsEqual(actual) ||
         (expected->GetKind() == TypeKind::Error && isZero(actual));
}

static std::optional<SwaError>
incompatibleAny(const Type *expected, const Type *actual, Span span) {
  if (expected->GetKind() == TypeKind::Any &&
      actual->GetKind() != TypeKind::Tuple) {
    return AnyCannotHold(span, actual);
  }
  if (actual->GetKind() == TypeKind::Any && anyKind(expected)) {
    return AnyReadWithoutError(span, expected);
  }
  return std::nullopt;
}

static SwaError incompatibleType(const Type *expected, const Type *actual,
                                 Span span) {
  if (auto error = incompatibleAny(expected, actual, span)) {
    return *error;
  }
  if (actual->GetKind() == TypeKind::Tuple) {
    return IncompatibleValues(span, expected, actual);
  }
  return IncompatibleType(span, expected, actual);
}

static bool containsAny(const Type *type) {
  while (elementType(type) != type) {
    type = elementType(type);
  }
  return type->GetKind() == TypeKind::Any;
}

static void expectAnyElements(const Type *expected, Expr *value) {
  auto *literal = dynamic_cast<Array_Init_Expr *>(value);
  const Type *element = elementType(expected);
  if (!literal || element == expected || !containsAny(element)) {
    return;
  }

  literal->ElementType = element->Clone();
  for (auto &nested : literal->Elements) {
    expectAnyElements(element, nested.get());
  }
}

bool TypeCheckVisitor::convertTo(const Type *expected,
                                 std::unique_ptr<Expr> &value) {
  if (expected->GetKind() == TypeKind::Any && anyKind(value->datatype.get())) {
    giveAway(value.get());
    value = std::make_unique<ToAnyExpr>(std::move(value));
    return true;
  }
  if (!canAssign(expected, value->datatype.get())) {
    return false;
  }
  giveAway(value.get());
  return true;
}

bool TypeCheckVisitor::passTo(const Type *parameter,
                              std::unique_ptr<Expr> &argument, bool kept) {
  if (parameter->GetKind() == TypeKind::Slice) {
    return canAssign(parameter, argument->datatype.get());
  }
  if (parameter->GetKind() == TypeKind::Any && !kept) {
    if (anyKind(argument->datatype.get())) {
      argument = std::make_unique<ToAnyExpr>(std::move(argument));
    }
    return canAssign(parameter, argument->datatype.get());
  }
  return convertTo(parameter, argument);
}

bool TypeCheckVisitor::checkAnyRead(const Expr *value) {
  if (value->datatype->GetKind() != TypeKind::Any) {
    return true;
  }
  errors.push_back(AnyNotRead(value->span));
  return false;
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
    if (auto *call = dynamic_cast<CallExpr *>(e.get())) {
      checkNotThrownAway(call);
    }
  }

  driver->currentSymbols = oldTable;
}

void TypeCheckVisitor::visitProgram(
    BlockExpr *program, const std::vector<std::unique_ptr<Test_Expr>> &tests) {
  auto oldTable = driver->currentSymbols;
  driver->currentSymbols = oldTable->CreateChild();
  globals = driver->currentSymbols;
  keptParameters = findKeptParameters(*program);

  for (auto &e : program->Exprs) {
    if (auto *definition = dynamic_cast<StructDefExpr *>(e.get())) {
      declareStruct(definition);
    }
  }
  checkGlobals(program);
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

void TypeCheckVisitor::checkGlobals(BlockExpr *program) {
  std::set<std::string> names;
  for (auto &e : program->Exprs) {
    if (auto *global = dynamic_cast<DeclarationExpr *>(e.get())) {
      if (!names.insert(global->Name).second) {
        errors.push_back(GlobalDefinedTwice(global->span, global->Name));
      } else if (global->Constant) {
        uncheckedConstants[global->Name] = global;
      }
    }
  }

  for (auto &e : program->Exprs) {
    auto *global = dynamic_cast<DeclarationExpr *>(e.get());
    if (global &&
        (!global->Constant || uncheckedConstants.count(global->Name))) {
      checkGlobal(global);
    }
  }

  std::map<const Expr *, size_t> order;
  for (const auto *global : checkedGlobals) {
    order.emplace(global, order.size() + 1);
  }
  std::stable_sort(program->Exprs.begin(), program->Exprs.end(),
                   [&order](const auto &left, const auto &right) {
                     auto first = order.find(left.get());
                     auto second = order.find(right.get());
                     return (first == order.end() ? 0 : first->second) <
                            (second == order.end() ? 0 : second->second);
                   });
}

void TypeCheckVisitor::checkGlobal(DeclarationExpr *global) {
  const std::string enclosingModule = currentModule;
  currentModule = global->Module;
  if (global->Constant) {
    uncheckedConstants.erase(global->Name);
    constantsInProgress.insert(global->Name);
  }
  global->Accept(*this);
  constantsInProgress.erase(global->Name);
  checkedGlobals.push_back(global);
  currentModule = enclosingModule;
}

bool TypeCheckVisitor::checkConstantFirst(const IdExpr *name) {
  if (driver->currentSymbols != globals) {
    return true;
  }

  const bool qualified = name->Name.find("::") != std::string::npos;
  const std::string fullName = currentModule.empty() || qualified
                                   ? name->Name
                                   : currentModule + "::" + name->Name;
  if (constantsInProgress.count(fullName)) {
    errors.push_back(ConstantNeedsItself(name->span, name->Name));
    return false;
  }
  if (auto constant = uncheckedConstants.find(fullName);
      constant != uncheckedConstants.end()) {
    checkGlobal(constant->second);
  }
  return true;
}

static bool canBeConstant(const Type *type) {
  switch (type->GetKind()) {
  case TypeKind::Int:
  case TypeKind::Float:
  case TypeKind::Byte:
  case TypeKind::Bool:
  case TypeKind::String:
  case TypeKind::Error:
    return true;
  case TypeKind::Array:
    return canBeConstant(elementType(type));
  default:
    return false;
  }
}

void TypeCheckVisitor::Visit(DeclarationExpr *expr) {
  log("Visit DeclarationExpr");
  if (expr->Constant && !canBeConstant(expr->T.get())) {
    errors.push_back(UnsupportedConstant(expr->T->span, expr->T.get()));
  } else if (functionDepth == 0 && expr->T->GetKind() == TypeKind::Slice) {
    errors.push_back(UnsupportedGlobal(expr->span, expr->T.get()));
  }

  auto sym =
      std::make_unique<SwaSymbol>(std::move(expr->T.get()->Clone()),
                                  SwaSymbolKind::Variable, expr->Value.get());
  sym->constant = expr->Constant;
  trackError(*sym, *expr);
  trackList(*sym);

  if (expr->Value.get() == nullptr) {
    log("Visit DeclarationExpr value is nil");
    driver->currentSymbols->defineSwaSymbol(expr->Name, std::move(sym));
    return;
  }

  expectAnyElements(expr->T.get(), expr->Value.get());
  expr->Value->Accept(*this);
  const bool dirty = expr->Value->datatype->GetKind() == TypeKind::DirtyType;
  const bool lent = !dirty && lendsTo(expr->T.get(), expr->Value.get());
  const bool converted =
      lent || (!dirty && convertTo(expr->T.get(), expr->Value));
  if (lent) {
    receiveList(*sym, expr->Name, expr->span, true);
  }
  driver->currentSymbols->defineSwaSymbol(expr->Name, std::move(sym));

  if (dirty) {
    log("Visit DeclarationExpr: Value is DirtyType. Aborting further checks.");
    return;
  }

  if (!converted) {
    log("Visit DeclarationExpr types are not equal");
    log("Visit DeclarationExpr Value type = " +
        expr->Value->datatype->GetName());
    log("Visit DeclarationExpr Var   Type = " + expr->T->GetName());
    errors.push_back(incompatibleType(
        expr->T.get(), expr->Value->datatype.get(), expr->Value->span));
    return;
  }

  if (expr->Constant) {
    if (canBeConstant(expr->T.get()) &&
        !IsConstantExpression(expr->Value.get())) {
      errors.push_back(ConstantNotKnown(expr->Value->span));
    }
    return;
  }

  if (functionDepth == 0 && !IsConstantExpression(expr->Value.get())) {
    errors.push_back(GlobalNotConstant(expr->Value->span));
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
SwaSymbol *TypeCheckVisitor::resolve(IdExpr *name) {
  const bool qualified = name->Name.find("::") != std::string::npos;
  if (currentModule.empty() || qualified) {
    return driver->currentSymbols->lookupSwaSymbol(name->Name);
  }

  for (auto *scope = driver->currentSymbols; scope && scope != globals;
       scope = scope->getParent()) {
    if (auto *local = scope->findInScope(name->Name)) {
      return local;
    }
  }

  const std::string moduleName = currentModule + "::" + name->Name;
  if (auto *global = globals->findInScope(moduleName)) {
    name->Name = moduleName;
    return global;
  }

  auto *symbol = driver->currentSymbols->lookupSwaSymbol(name->Name);
  if (symbol->kind == SwaSymbolKind::Variable) {
    throw std::runtime_error(name->Name + " belongs to another file");
  }
  return symbol;
}

void TypeCheckVisitor::Visit(IdExpr *expr) {
  log("Visit IdExpr");
  if (!checkConstantFirst(expr)) {
    expr->datatype = std::make_unique<TypeDirty>(expr->span);
    return;
  }

  try {
    auto sym = resolve(expr);
    setLastSymbol(sym);
    log("Visit IdExpr type " + sym->type->GetName());
    expr->datatype = sym->type.get()->Clone();
    expr->Constant = sym->constant;
    if (sym->errorVariable && !assigning) {
      errorVariables[*sym->errorVariable].checked = true;
    }
  } catch (const std::runtime_error &) {
    errors.push_back(UnknownName(expr->span, expr->Name));
    expr->datatype = std::make_unique<TypeDirty>(expr->span);
  }
}
void TypeCheckVisitor::Visit(ByteExpr *expr) {
  expr->datatype = std::make_unique<TypeByte>(expr->span);
}

void TypeCheckVisitor::Visit(ToAnyExpr *expr) { expr->Value->Accept(*this); }
void TypeCheckVisitor::Visit(FromAnyExpr *expr) { expr->Value->Accept(*this); }

void TypeCheckVisitor::Visit(SizeExpr *expr) {
  expr->Value->Accept(*this);
  const Type *type = expr->Value->datatype.get();
  if (type->GetKind() == TypeKind::Array ||
      type->GetKind() == TypeKind::Slice) {
    expr->datatype = std::make_unique<TypeInt>(expr->span);
    return;
  }

  if (type->GetKind() != TypeKind::DirtyType) {
    errors.push_back(SizeOfNonArray(expr->Value->span, type));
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
    errors.push_back(ErrorMessageNotAString(expr->Message->span, type));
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
    errors.push_back(StringOfNonError(expr->Value->span, type));
  }
  expr->datatype = std::make_unique<TypeDirty>(expr->span);
}

void TypeCheckVisitor::Visit(ZeroExpr *expr) {
  expr->datatype = std::make_unique<TypePointer>(
      std::make_unique<TypeVoid>(expr->span), expr->span);
}

static const Expr *storageRoot(const Expr *target) {
  while (true) {
    if (auto *access = dynamic_cast<const Array_Access_Expr *>(target)) {
      target = access->Array.get();
    } else if (auto *access = dynamic_cast<const FieldAccessExpr *>(target)) {
      if (access->Object->datatype->GetKind() == TypeKind::Pointer) {
        return nullptr;
      }
      target = access->Object.get();
    } else {
      return target;
    }
  }
}

static bool canHoldList(const Type *type) {
  return type->GetKind() == TypeKind::Slice || type->GetKind() == TypeKind::Any;
}

static const IdExpr *listVariable(const Expr *value) {
  auto *variable = dynamic_cast<const IdExpr *>(value);
  return variable && canHoldList(variable->datatype.get()) ? variable : nullptr;
}

static const Expr *firstOperand(const Expr *value) {
  while (true) {
    if (auto *access = dynamic_cast<const Array_Access_Expr *>(value)) {
      value = access->Array.get();
    } else if (auto *access = dynamic_cast<const FieldAccessExpr *>(value)) {
      value = access->Object.get();
    } else {
      return value;
    }
  }
}

struct CopyFunction {
  std::string name;
  TokenType element;
};

static std::optional<CopyFunction> copyFunction(const Type *list) {
  switch (elementType(list)->GetKind()) {
  case TypeKind::Int:
    return CopyFunction{"ints::copy", TokenType::INT};
  case TypeKind::Float:
    return CopyFunction{"floats::copy", TokenType::FLOAT};
  case TypeKind::Byte:
    return CopyFunction{"bytes::copy", TokenType::BYTE};
  case TypeKind::String:
    return CopyFunction{"string_lists::copy", TokenType::STRING};
  case TypeKind::Any:
    return CopyFunction{"lists::copy", TokenType::ANY};
  default:
    return std::nullopt;
  }
}

static SwaError ownershipError(ErrorId forValue, ErrorId forList,
                               ErrorId forListWithoutCopy, const Type *type,
                               Span span, Facts facts) {
  if (type->GetKind() == TypeKind::Any) {
    return OwnershipError(forValue, span, std::move(facts));
  }
  auto copy = copyFunction(type);
  if (!copy) {
    return OwnershipError(forListWithoutCopy, span, std::move(facts));
  }
  facts.emplace("copy", copy->name);
  facts.emplace("element", copy->element);
  return OwnershipError(forList, span, std::move(facts));
}

bool TypeCheckVisitor::checkNotBorrowed(const Expr *value, Span span) {
  auto *variable = listVariable(value);
  if (!variable) {
    return true;
  }

  const auto *symbol = driver->currentSymbols->lookupSwaSymbol(variable->Name);
  if (symbol->borrowed) {
    errors.push_back(BorrowedSlice(span, variable->Name));
    return false;
  }
  if (!symbol->list || !lists.reachable) {
    return true;
  }

  auto unavailable = lists.unavailable.find(*symbol->list);
  if (unavailable != lists.unavailable.end()) {
    reportUnavailable(unavailable->second, span);
    return false;
  }
  if (!lists.renewedInLoop.count(*symbol->list)) {
    ownedUses.emplace(*symbol->list, span);
  }
  return true;
}

void TypeCheckVisitor::reportUnavailable(const UnavailableList &list,
                                         Span span) {
  Facts facts = {{"name", list.name}, {"line", SourceLine{list.span.start}}};
  if (list.reason == UnavailableList::GivenAway) {
    errors.push_back(ownershipError(
        ErrorId::ValueGivenAway, ErrorId::ListGivenAway,
        ErrorId::ListGivenAwayNoCopy, list.type.get(), span, std::move(facts)));
  } else {
    errors.push_back(ownershipError(
        ErrorId::ValueBorrowed, ErrorId::ListBorrowed,
        ErrorId::ListBorrowedNoCopy, list.type.get(), span, std::move(facts)));
  }
}

void TypeCheckVisitor::trackList(SwaSymbol &symbol) {
  if (functionDepth > 0 && canHoldList(symbol.type.get())) {
    symbol.list = listCount++;
  }
}

std::optional<size_t> TypeCheckVisitor::ownedList(const Expr *value) const {
  auto *variable = listVariable(value);
  return variable
             ? driver->currentSymbols->lookupSwaSymbol(variable->Name)->list
             : std::nullopt;
}

bool TypeCheckVisitor::belongsElsewhere(const Expr *value) const {
  if (functionDepth == 0 || !lists.reachable ||
      !canHoldList(value->datatype.get())) {
    return false;
  }
  if (auto *variable = dynamic_cast<const IdExpr *>(value)) {
    const auto *symbol =
        driver->currentSymbols->lookupSwaSymbol(variable->Name);
    return !symbol->list && !symbol->borrowed;
  }
  if (!dynamic_cast<const Array_Access_Expr *>(value) &&
      !dynamic_cast<const FieldAccessExpr *>(value)) {
    return false;
  }
  const Expr *root = storageRoot(value);
  return !root || dynamic_cast<const IdExpr *>(root);
}

bool TypeCheckVisitor::isBorrowed(const Expr *value) const {
  if (belongsElsewhere(value)) {
    return true;
  }
  auto list = ownedList(value);
  if (!list) {
    return false;
  }
  auto entry = lists.unavailable.find(*list);
  return entry != lists.unavailable.end() &&
         entry->second.reason == UnavailableList::Borrowed;
}

bool TypeCheckVisitor::lendsTo(const Type *variable, const Expr *value) const {
  return functionDepth > 0 && variable->IsEqual(value->datatype.get()) &&
         isBorrowed(value);
}

void TypeCheckVisitor::giveAway(const Expr *value) {
  if (belongsElsewhere(value)) {
    const Span owner = firstOperand(value)->span;
    const Span span(owner.start, value->span.end);
    Facts facts = {{"owner", SourceText{owner}}, {"value", SourceText{span}}};
    if (dynamic_cast<const IdExpr *>(value)) {
      errors.push_back(
          OwnershipError(ErrorId::ValueInGlobal, span, std::move(facts)));
    } else {
      errors.push_back(ownershipError(
          ErrorId::ValueInsideAnother, ErrorId::ListInsideAnother,
          ErrorId::ListInsideAnotherNoCopy, value->datatype.get(), span,
          std::move(facts)));
    }
    return;
  }
  if (!checkNotBorrowed(value, value->span)) {
    return;
  }
  if (auto list = ownedList(value)) {
    lists.unavailable.emplace(
        *list,
        UnavailableList{UnavailableList::GivenAway, listVariable(value)->Name,
                        value->datatype->Clone(), value->span,
                        lists.renewedInLoop.count(*list) > 0});
  }
}

void TypeCheckVisitor::receiveList(const SwaSymbol &symbol,
                                   const std::string &name, Span span,
                                   bool borrowed) {
  if (!symbol.list) {
    return;
  }
  lists.renew(*symbol.list);
  if (borrowed) {
    lists.unavailable.emplace(
        *symbol.list, UnavailableList{UnavailableList::Borrowed, name,
                                      symbol.type->Clone(), span, true});
  }
}

void TypeCheckVisitor::receiveList(const Expr *target, bool borrowed) {
  if (auto *variable = dynamic_cast<const IdExpr *>(target)) {
    receiveList(*driver->currentSymbols->lookupSwaSymbol(variable->Name),
                variable->Name, variable->span, borrowed);
  }
}

static bool readsStoredAny(const Expr *value) {
  auto *read = dynamic_cast<const FromAnyExpr *>(value);
  return read && !dynamic_cast<const CallExpr *>(read->Value.get());
}

bool TypeCheckVisitor::checkNotChangedWhileRead(const CallExpr *call) {
  std::set<std::string> read;
  for (const auto &argument : call->Args) {
    if (auto *variable = listVariable(argument.get())) {
      read.insert(variable->Name);
    }
  }
  for (const auto &argument : call->Args) {
    auto *address = dynamic_cast<const AddressOfExpr *>(argument.get());
    auto *variable = address ? listVariable(address->Target.get()) : nullptr;
    if (variable && read.count(variable->Name)) {
      errors.push_back(OwnershipError(ErrorId::ChangedWhileRead, address->span,
                                      {{"name", variable->Name}}));
      return false;
    }
  }
  return true;
}

bool TypeCheckVisitor::checkNotShared(const Expr *value, Span span) {
  auto *variable = dynamic_cast<const IdExpr *>(storageRoot(value));
  if (!variable || !variable->Constant) {
    return true;
  }
  errors.push_back(ConstantShared(span, variable->Name));
  return false;
}

void TypeCheckVisitor::Visit(AddressOfExpr *expr) {
  expr->Target->Accept(*this);
  if (expr->Target->datatype->GetKind() == TypeKind::DirtyType) {
    expr->datatype = std::make_unique<TypeDirty>(expr->span);
    return;
  }

  if (const Expr *root = storageRoot(expr->Target.get())) {
    auto *variable = dynamic_cast<const IdExpr *>(root);
    if (!variable) {
      errors.push_back(NotAddressable(expr->span));
      expr->datatype = std::make_unique<TypeDirty>(expr->span);
      return;
    }

    auto *symbol = driver->currentSymbols->lookupSwaSymbol(variable->Name);
    if (symbol->kind != SwaSymbolKind::Variable) {
      errors.push_back(AddressOfNonVariable(expr->span, variable->Name));
      expr->datatype = std::make_unique<TypeDirty>(expr->span);
      return;
    }
    if (!checkNotShared(root, expr->span) ||
        !checkNotBorrowed(expr->Target.get(), expr->span)) {
      expr->datatype = std::make_unique<TypeDirty>(expr->span);
      return;
    }
    symbol->initExpr = nullptr;
  }

  expr->datatype = std::make_unique<TypePointer>(
      expr->Target->datatype->Clone(), expr->span);
}

static bool isAlwaysTrue(const Expr *condition) {
  auto *value = dynamic_cast<const BoolExpr *>(condition);
  return value && value->Value;
}

void TypeCheckVisitor::Visit(WhileExpr *expr) {
  log("Visit WhileExpr");
  const ListOwnership before = lists;
  const ListOwnership enclosingBreak = std::move(listsAtBreak);
  const ListOwnership enclosingContinue = std::move(listsAtContinue);
  const auto enclosingUses = std::move(ownedUses);
  const size_t firstInnerList = listCount;
  listsAtBreak = listsAtContinue = ListOwnership{{}, {}, false};
  ownedUses.clear();
  lists.renewedInLoop.clear();

  expr->Cond->Accept(*this);
  ListOwnership after = lists;
  const Type *condType = expr->Cond->datatype.get();

  if (condType->GetKind() != TypeKind::DirtyType &&
      condType->GetKind() != TypeKind::Bool) {
    errors.push_back(WhileConditionNotBool(expr->Cond->span, condType));
  }

  ++loopDepth;
  expr->Body->Accept(*this);
  --loopDepth;

  lists.merge(listsAtContinue);
  checkLoopLists(before, firstInnerList);
  listsAtBreak.addPreviousTurn(lists);
  after.merge(lists);
  if (isAlwaysTrue(expr->Cond.get())) {
    after.reachable = false;
  }
  after.merge(listsAtBreak);

  lists = std::move(after);
  lists.renewedInLoop = before.renewedInLoop;
  listsAtBreak = enclosingBreak;
  listsAtContinue = enclosingContinue;
  for (size_t list : before.renewedInLoop) {
    ownedUses.erase(list);
    if (auto entry = lists.unavailable.find(list);
        entry != lists.unavailable.end()) {
      entry->second.renewedInLoop = true;
    }
  }
  ownedUses.insert(enclosingUses.begin(), enclosingUses.end());
}

void TypeCheckVisitor::checkLoopLists(const ListOwnership &before,
                                      size_t firstInnerList) {
  if (!lists.reachable) {
    return;
  }
  for (auto entry = lists.unavailable.begin();
       entry != lists.unavailable.end();) {
    const auto &[list, unavailable] = *entry;
    if (list >= firstInnerList || before.unavailable.count(list)) {
      ++entry;
      continue;
    }

    auto use = ownedUses.find(list);
    if (unavailable.reason == UnavailableList::GivenAway &&
        !unavailable.renewedInLoop) {
      const bool isValue = unavailable.type->GetKind() == TypeKind::Any;
      errors.push_back(OwnershipError(isValue ? ErrorId::ValueGivenInLoop
                                              : ErrorId::ListGivenInLoop,
                                      unavailable.span,
                                      {{"name", unavailable.name}}));
      entry = lists.unavailable.erase(entry);
      continue;
    }
    if (use != ownedUses.end()) {
      reportUnavailable(unavailable, use->second);
    }
    ++entry;
  }
}

void TypeCheckVisitor::ValidateInsideLoop(const Span &span, TokenType keyword) {
  if (loopDepth == 0) {
    errors.push_back(JumpOutsideLoop(span, keyword));
  }
}

void TypeCheckVisitor::Visit(BreakExpr *expr) {
  ValidateInsideLoop(expr->span, TokenType::BREAK);
  listsAtBreak.merge(lists);
  lists.reachable = false;
}

void TypeCheckVisitor::Visit(ContinueExpr *expr) {
  ValidateInsideLoop(expr->span, TokenType::CONTINUE);
  listsAtContinue.merge(lists);
  lists.reachable = false;
}

bool TypeCheckVisitor::checkAssignable(const Expr *target) {
  const Expr *root = storageRoot(target);
  if (!root) {
    return true;
  }

  auto *variable = dynamic_cast<const IdExpr *>(root);
  if (!variable) {
    errors.push_back(NotAssignable(root->span));
    return false;
  }

  auto symbol = driver->currentSymbols->lookupSwaSymbol(variable->Name);
  if (symbol->kind != SwaSymbolKind::Variable) {
    errors.push_back(AssignmentToNonVariable(variable->span, variable->Name));
    return false;
  }
  if (symbol->constant) {
    errors.push_back(ConstantChanged(variable->span, variable->Name));
    return false;
  }
  symbol->initExpr = nullptr;
  return true;
}

void TypeCheckVisitor::Visit(AssignExpr *expr) {
  log("Visit AssignExpr");
  expr->datatype = std::make_unique<TypeVoid>(expr->span);
  visitTarget(expr->Target.get());
  expectAnyElements(expr->Target->datatype.get(), expr->Value.get());
  expr->Value->Accept(*this);

  const Type *expected = expr->Target->datatype.get();
  if (expected->GetKind() == TypeKind::DirtyType ||
      expr->Value->datatype->GetKind() == TypeKind::DirtyType ||
      !checkAssignable(expr->Target.get())) {
    return;
  }

  if (ownedList(expr->Target.get()) && lendsTo(expected, expr->Value.get())) {
    receiveList(expr->Target.get(), true);
    return;
  }

  if (!convertTo(expected, expr->Value)) {
    errors.push_back(incompatibleType(expected, expr->Value->datatype.get(),
                                      expr->Value->span));
    return;
  }
  receiveList(expr->Target.get(), false);
}

bool TypeCheckVisitor::readAny(std::unique_ptr<Expr> &value,
                               const std::vector<const Type *> &expected) {
  if (value->datatype->GetKind() != TypeKind::Any || expected.size() != 2 ||
      expected[0]->GetKind() == TypeKind::Any ||
      expected[1]->GetKind() != TypeKind::Error) {
    return true;
  }
  if (expected[0]->GetKind() == TypeKind::DirtyType) {
    return false;
  }
  if (!anyKind(expected[0])) {
    errors.push_back(AnyCannotHold(value->span, expected[0]));
    return false;
  }

  value =
      std::make_unique<FromAnyExpr>(std::move(value), expected[0]->Clone());
  return true;
}

const TypeTuple *TypeCheckVisitor::evaluateTuple(
    std::unique_ptr<Expr> &value, const std::vector<const Type *> &expected) {
  const size_t count = expected.size();
  value->Accept(*this);
  if (value->datatype->GetKind() == TypeKind::DirtyType ||
      !readAny(value, expected)) {
    return nullptr;
  }
  const Type *type = value->datatype.get();

  if (type->GetKind() != TypeKind::Tuple) {
    errors.push_back(OneValueForSeveralVariables(value->span, count, type));
    return nullptr;
  }

  auto *tuple = static_cast<const TypeTuple *>(type);
  if (tuple->Types.size() != count) {
    errors.push_back(
        WrongValueCount(value->span, count, tuple->Types.size(), tuple));
    return nullptr;
  }
  return tuple;
}

void TypeCheckVisitor::Visit(MultiAssignExpr *expr) {
  log("Visit MultiAssignExpr");
  expr->datatype = std::make_unique<TypeVoid>(expr->span);
  for (auto &target : expr->Targets) {
    visitTarget(target.get());
  }
  std::vector<const Type *> types;
  for (const auto &target : expr->Targets) {
    types.push_back(target->datatype.get());
  }
  auto *tuple = evaluateTuple(expr->Value, types);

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
    receiveList(target, readsStoredAny(expr->Value.get()));
  }
}

void TypeCheckVisitor::Visit(MultiDeclarationExpr *expr) {
  log("Visit MultiDeclarationExpr");
  if (functionDepth == 0) {
    errors.push_back(GlobalNotConstant(expr->Value->span));
  }

  std::vector<const Type *> types;
  for (const auto &variable : expr->Variables) {
    types.push_back(variable->T.get());
  }
  auto *tuple = evaluateTuple(expr->Value, types);
  std::set<std::string> names;

  for (size_t i = 0; i < expr->Variables.size(); ++i) {
    const auto &variable = *expr->Variables[i];
    if (!names.insert(variable.Name).second) {
      errors.push_back(VariableDeclaredTwice(variable.span, variable.Name));
    }

    if (tuple && !canAssign(variable.T.get(), tuple->Types[i].get())) {
      errors.push_back(incompatibleType(variable.T.get(), tuple->Types[i].get(),
                                        variable.span));
    }
    auto symbol = std::make_unique<SwaSymbol>(variable.T->Clone(),
                                              SwaSymbolKind::Variable);
    trackError(*symbol, variable);
    trackList(*symbol);
    if (readsStoredAny(expr->Value.get())) {
      receiveList(*symbol, variable.Name, variable.span, true);
    }
    driver->currentSymbols->defineSwaSymbol(variable.Name, std::move(symbol));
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
    errors.push_back(IfConditionNotBool(expr->Cond->span, condType));
  }

  ListOwnership otherwise = lists;
  expr->Success->Accept(*this);
  std::swap(lists, otherwise);
  if (expr->Failure) {
    expr->Failure->Accept(*this);
  }
  lists.merge(otherwise);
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
    return isAlwaysTrue(loop->Cond.get()) && !canBreak(loop->Body.get());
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
  checkErrorIsLast(expr->Proto->Ret.get());
  if (expr->Proto->Name == "main") {
    auto retval = dynamic_cast<TypeInt *>(expr->Proto->Ret.get());
    if (retval == nullptr) {
      errors.push_back(MainReturnNotInt(expr->Proto->Ret->span));
    }

    if (expr->Proto->ArgsTypes.size() > 2) {
      errors.push_back(TooManyMainArguments(expr->Proto->span));
    }

    if (expr->Proto->ArgsTypes.size() >= 1) {
      auto arg0 = dynamic_cast<TypeInt *>(expr->Proto->ArgsTypes[0].get());

      if (arg0 == nullptr) {
        errors.push_back(
            FirstMainArgumentNotInt(expr->Proto->ArgsTypes[0]->span));
      }
    }

    if (expr->Proto->ArgsTypes.size() >= 2) {
      auto arg1 = dynamic_cast<TypeSlice *>(expr->Proto->ArgsTypes[1].get());

      if (arg1 == nullptr) {
        errors.push_back(
            SecondMainArgumentNotSlice(expr->Proto->ArgsTypes[1]->span));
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
    auto symbol = std::make_unique<SwaSymbol>(proto.ArgsTypes[i]->Clone(),
                                              SwaSymbolKind::Variable);
    symbol->borrowed = proto.ArgsTypes[i]->GetKind() == TypeKind::Slice;
    if (proto.ArgsTypes[i]->GetKind() == TypeKind::Any) {
      symbol->list = listCount++;
    }
    driver->currentSymbols->defineSwaSymbol(proto.Args[i], std::move(symbol));
  }

  const Type *enclosingReturnType = currentReturnType;
  currentReturnType = proto.Ret.get();

  lists = {};
  currentModule = expr->Module;
  ++functionDepth;
  expr->Body->Accept(*this);
  --functionDepth;
  currentModule.clear();

  if (proto.Ret->GetKind() != TypeKind::Void &&
      !alwaysReturns(expr->Body.get())) {
    Span closingBrace = expr->Body->span;
    closingBrace.start.offset = closingBrace.end.offset - 1;
    errors.push_back(MissingReturn(closingBrace, proto.Ret.get()));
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
    case TypeKind::Byte:
    case TypeKind::Any:
    case TypeKind::Float:
    case TypeKind::String:
    case TypeKind::Error:
    case TypeKind::DirtyType:
      break;
    default:
      errors.push_back(UnsupportedPrint(e->span, e->datatype.get()));
    }
  }
}
void TypeCheckVisitor::Visit(Formatted_Print_Expr *expr) {
  log("Visit Formatted_Print_Expr");
  for (auto &value : expr->Values) {
    value->Accept(*this);

    checkAnyRead(value.get());
    const Type *type = value->datatype.get();
    if (type->GetKind() == TypeKind::Error) {
      errors.push_back(FormattedError(value->span, type));
    }
    if (type->GetKind() == TypeKind::Tuple) {
      errors.push_back(FormattedValues(value->span, type));
    }
    if (type->GetKind() == TypeKind::Slice) {
      errors.push_back(FormattedSlice(value->span, type));
    }
    if (type->GetKind() == TypeKind::Array &&
        elementType(type)->GetKind() != TypeKind::Byte) {
      errors.push_back(FormattedArray(value->span, type));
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
    errors.push_back(DepInsideFunction(expr->span));
    return;
  }
  if (expr->Library.empty()) {
    errors.push_back(DepWithoutLibrary(expr->span));
  }

  for (auto &function : expr->Functions) {
    for (auto &argType : function->ArgsTypes) {
      if (!isCType(argType.get())) {
        errors.push_back(DepArgumentType(argType->span, argType.get()));
      }
    }
    if (function->Ret->GetKind() != TypeKind::Void &&
        !isCType(function->Ret.get())) {
      errors.push_back(DepReturnType(function->Ret->span, function->Ret.get()));
    }

    driver->currentSymbols->defineSwaSymbol(
        function->Name,
        std::make_unique<SwaSymbol>(function->Ret->Clone(),
                                    SwaSymbolKind::Function, function.get()));
  }
}
static void expectReturnedAny(const Type *expected, Expr *value) {
  auto *values = dynamic_cast<TupleExpr *>(value);
  if (!values || expected->GetKind() != TypeKind::Tuple) {
    expectAnyElements(expected, value);
    return;
  }

  const auto &types = static_cast<const TypeTuple *>(expected)->Types;
  const size_t count = std::min(types.size(), values->Values.size());
  for (size_t i = 0; i < count; ++i) {
    expectAnyElements(types[i].get(), values->Values[i].get());
  }
}

static SwaError incompatibleReturn(const Type *expected, const Expr *value) {
  const Type *actual = value->datatype.get();
  if (auto error = incompatibleAny(expected, actual, value->span)) {
    return *error;
  }
  return IncompatibleReturnType(value->span, expected, actual);
}

void TypeCheckVisitor::Visit(ReturnExpr *expr) {
  log("Visit ReturnExpr");
  checkReturn(expr);
  lists.reachable = false;
}

void TypeCheckVisitor::checkReturn(ReturnExpr *expr) {
  if (!expr->Value) {
    if (currentReturnType && currentReturnType->GetKind() != TypeKind::Void) {
      errors.push_back(MissingReturnValue(expr->span, currentReturnType));
    }
    return;
  }

  if (currentReturnType) {
    expectReturnedAny(currentReturnType, expr->Value.get());
  }
  expr->Value->Accept(*this);

  if (!currentReturnType ||
      expr->Value->datatype->GetKind() == TypeKind::DirtyType) {
    return;
  }

  if (auto *values = dynamic_cast<TupleExpr *>(expr->Value.get())) {
    auto *tuple = currentReturnType->GetKind() == TypeKind::Tuple
                      ? static_cast<const TypeTuple *>(currentReturnType)
                      : nullptr;
    if (!tuple || tuple->Types.size() != values->Values.size()) {
      errors.push_back(WrongReturnCount(values->span, currentReturnType,
                                        values->Values.size()));
      return;
    }

    const auto &types = tuple->Types;
    for (size_t i = 0; i < types.size(); ++i) {
      auto &value = values->Values[i];
      if (!convertTo(types[i].get(), value)) {
        errors.push_back(incompatibleReturn(types[i].get(), value.get()));
      }
    }
    return;
  }

  if (!convertTo(currentReturnType, expr->Value)) {
    errors.push_back(incompatibleReturn(currentReturnType, expr->Value.get()));
  }
}
void TypeCheckVisitor::Visit(StrExpr *expr) {
  expr->datatype = std::make_unique<TypeString>(expr->span);
}
void TypeCheckVisitor::Visit(NumberExpr *expr) {
  log("Visit NumberExpr");
  expr->datatype = std::make_unique<TypeInt>(expr->span);
}
void TypeCheckVisitor::Visit(StructDefExpr *expr) {
  if (functionDepth > 0) {
    declareStruct(expr);
  }
}

void TypeCheckVisitor::declareStruct(StructDefExpr *definition) {
  if (!driver->Structs.emplace(definition->Name, definition).second) {
    errors.push_back(StructDefinedTwice(definition->span, definition->Name));
  }

  std::set<std::string> names;
  for (size_t i = 0; i < definition->FieldNames.size(); ++i) {
    const std::string &name = definition->FieldNames[i];
    if (!names.insert(name).second) {
      errors.push_back(FieldDefinedTwice(definition->FieldTypes[i]->span, name));
    }
  }
}

const StructDefExpr *TypeCheckVisitor::findStruct(const std::string &name,
                                                  Span span) {
  auto found = driver->Structs.find(name);
  if (found == driver->Structs.end()) {
    errors.push_back(UndefinedStruct(span, name));
    return nullptr;
  }
  return found->second;
}

void TypeCheckVisitor::Visit(FieldAccessExpr *expr) {
  expr->Object->Accept(*this);
  expr->datatype = std::make_unique<TypeDirty>(expr->span);

  const Type *type = expr->Object->datatype.get();
  if (type->GetKind() == TypeKind::DirtyType) {
    return;
  }
  if (type->GetKind() == TypeKind::Pointer) {
    type = static_cast<const TypePointer *>(type)->T.get();
  }
  if (type->GetKind() != TypeKind::Struct) {
    errors.push_back(
        FieldOfNonStruct(expr->Object->span, expr->Object->datatype.get()));
    return;
  }

  const std::string &name = static_cast<const TypeStruct *>(type)->Name;
  auto *definition = findStruct(name, expr->Object->span);
  if (!definition) {
    return;
  }
  auto field = definition->FindField(expr->Field);
  if (!field) {
    errors.push_back(UnknownField(expr->FieldSpan, expr->Field, name));
    return;
  }
  expr->datatype = definition->FieldTypes[*field]->Clone();
}

void TypeCheckVisitor::Visit(StructLiteralExpr *expr) {
  expr->datatype = std::make_unique<TypeStruct>(expr->Name, expr->span);
  auto known = driver->Structs.find(expr->Name);
  for (auto &field : expr->Fields) {
    if (known != driver->Structs.end()) {
      if (auto index = known->second->FindField(field.Name)) {
        expectAnyElements(known->second->FieldTypes[*index].get(),
                          field.Value.get());
      }
    }
    field.Value->Accept(*this);
  }

  auto *definition = findStruct(expr->Name, expr->span);
  if (!definition) {
    expr->datatype = std::make_unique<TypeDirty>(expr->span);
    return;
  }

  std::set<std::string> names;
  for (auto &value : expr->Fields) {
    if (!names.insert(value.Name).second) {
      errors.push_back(FieldDefinedTwice(value.NameSpan, value.Name));
    }
    auto field = definition->FindField(value.Name);
    if (!field) {
      errors.push_back(UnknownField(value.NameSpan, value.Name, expr->Name));
      continue;
    }

    const Type *expected = definition->FieldTypes[*field].get();
    if (value.Value->datatype->GetKind() != TypeKind::DirtyType &&
        !convertTo(expected, value.Value)) {
      errors.push_back(incompatibleType(
          expected, value.Value->datatype.get(), value.Value->span));
    }
  }
}
void TypeCheckVisitor::Visit(SubExpr *expr) {
  ValidateArithmetic(expr->Left, expr->Right, expr->span, "-");

  expr->datatype = arithmeticType(expr->Left.get(), expr->Right.get());
}
void TypeCheckVisitor::Visit(UnaryMinusExpr *expr) {
  log("Visit UnaryMinusExpr");
  expr->Right->Accept(*this);

  if (!checkAnyRead(expr->Right.get())) {
    expr->datatype = std::make_unique<TypeDirty>(expr->span);
    return;
  }

  if (!supportsArrayMaths(expr->Right->datatype.get())) {
    errors.push_back(
        UnsupportedArrayMaths(expr->span, "-", expr->Right->datatype.get()));
    expr->datatype = std::make_unique<TypeDirty>(expr->span);
    return;
  }

  const Type *operandType = expr->Right->datatype.get();
  if (operandType->GetKind() == TypeKind::Error ||
      operandType->GetKind() == TypeKind::Tuple) {
    errors.push_back(UnsupportedMinus(expr->span, operandType));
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
    errors.push_back(NotOfNonBool(expr->span, operandType));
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

  auto *callee = dynamic_cast<IdExpr *>(expr->Callee.get());
  auto *function =
      callee ? driver->currentSymbols->findFunction(callee->Name) : nullptr;
  for (size_t i = 0; i < expr->Args.size(); ++i) {
    if (function && function->proto &&
        i < function->proto->ArgsTypes.size()) {
      expectAnyElements(function->proto->ArgsTypes[i].get(),
                        expr->Args[i].get());
    }
    expr->Args[i]->Accept(*this);
  }

  if (auto id = dynamic_cast<IdExpr *>(expr->Callee.get())) {
    try {
      log("Visit CallExpr lookupSwaFunc with " + id->Name);
      auto sym = driver->currentSymbols->lookupSwaFunc(id->Name);
      expr->datatype = sym->type->Clone();

      if (sym->proto && sym->proto->Args.size() != expr->Args.size()) {
        errors.push_back(WrongArgumentCount(
            expr->span, id->Name, sym->proto->Args.size(), expr->Args.size()));
        expr->datatype = std::make_unique<TypeDirty>(expr->span);
        return;
      }

      if (sym->proto && checkNotChangedWhileRead(expr)) {
        for (size_t i = 0; i < expr->Args.size(); ++i) {
          const Type *expected = sym->proto->ArgsTypes[i].get();
          if (!expr->Args[i]->datatype ||
              expr->Args[i]->datatype->GetKind() == TypeKind::DirtyType ||
              passTo(expected, expr->Args[i],
                     keptParameters.count({id->Name, i}) > 0)) {
            continue;
          }
          const Type *actual = expr->Args[i]->datatype.get();
          if (arrayDecaysTo(expected, actual) ||
              arrayToSlice(expected, actual)) {
            checkNotShared(expr->Args[i].get(), expr->Args[i]->span);
          } else if (auto error = incompatibleAny(expected, actual,
                                                  expr->Args[i]->span)) {
            errors.push_back(*error);
          } else {
            errors.push_back(IncompatibleArgument(expr->Args[i]->span, i + 1,
                                                  id->Name, expected, actual));
          }
        }
      }
      return;
    } catch (const std::runtime_error &) {
      if (id->datatype->GetKind() != TypeKind::DirtyType) {
        errors.push_back(CallOfNonFunction(id->span, id->Name));
      }
      expr->datatype = std::make_unique<TypeDirty>(expr->span);
      return;
    }
  }

  if (expr->Callee->datatype->GetKind() != TypeKind::DirtyType) {
    errors.push_back(NotCallable(expr->Callee->span));
  }
  expr->datatype = std::make_unique<TypeDirty>(expr->span);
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

  errors.push_back(
      LogicalOperandNotBool(operand->span, opName, operand->datatype.get()));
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
  lists = {};
  ++functionDepth;
  expr->Body->Accept(*this);
  --functionDepth;
}

bool TypeCheckVisitor::IsConstantExpression(const Expr *expr) const {
  if (auto *any = dynamic_cast<const ToAnyExpr *>(expr)) {
    return IsConstantExpression(any->Value.get());
  }

  const bool isArray =
      expr->datatype && expr->datatype->GetKind() == TypeKind::Array;
  if (auto *name = dynamic_cast<const IdExpr *>(expr)) {
    return name->Constant;
  }
  if (isArray && !dynamic_cast<const Array_Init_Expr *>(expr)) {
    return false;
  }

  if (auto *error = dynamic_cast<const ErrorExpr *>(expr)) {
    return dynamic_cast<const StrExpr *>(error->Message.get());
  }

  if (dynamic_cast<const NumberExpr *>(expr) ||
      dynamic_cast<const ByteExpr *>(expr) ||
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
                                             TokenType assertName) {
  assertion->Accept(*this);

  const auto kind = assertion->datatype->GetKind();
  if (kind != TypeKind::Bool && kind != TypeKind::DirtyType) {
    errors.push_back(AssertionNotBool(assertion->span, assertName,
                                      assertion->datatype.get()));
  }
}
void TypeCheckVisitor::Visit(Assert_True_Expr *expr) {
  ValidateBoolAssertion(expr->Assertion.get(), TokenType::TEST_ASSERT_TRUE);
}
void TypeCheckVisitor::Visit(Assert_False_Expr *expr) {
  ValidateBoolAssertion(expr->Assertion.get(), TokenType::TEST_ASSERT_FALSE);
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
void TypeCheckVisitor::Visit(TypeAny *expr) {}
void TypeCheckVisitor::Visit(TypeError *expr) {}
void TypeCheckVisitor::Visit(TypeTuple *expr) {}
void TypeCheckVisitor::Visit(TypeVoid *expr) {}
void TypeCheckVisitor::Visit(TypeBool *expr) {}
void TypeCheckVisitor::Visit(TypeByte *expr) {}
void TypeCheckVisitor::Visit(TypeStruct *expr) {}
void TypeCheckVisitor::Visit(TypePointer *expr) {}

static TokenType arithmeticToken(const std::string &opName) {
  if (opName == "+") {
    return TokenType::PLUS;
  }
  if (opName == "-") {
    return TokenType::MINUS;
  }
  if (opName == "*") {
    return TokenType::MULTIPLY;
  }
  return TokenType::DIVIDE;
}

void TypeCheckVisitor::ValidateArithmetic(std::unique_ptr<Expr> &left,
                                          std::unique_ptr<Expr> &right,
                                          const Span &span,
                                          const std::string &opName) {
  left->Accept(*this);
  right->Accept(*this);

  if (!checkAnyRead(left.get()) || !checkAnyRead(right.get())) {
    left->datatype = std::make_unique<TypeDirty>(left->span);
    right->datatype = std::make_unique<TypeDirty>(right->span);
  }

  if (!canCombine(left->datatype.get(), right->datatype.get())) {
    errors.push_back(MismatchedArithmetic(span, arithmeticToken(opName), opName,
                                          left->datatype.get(),
                                          right->datatype.get()));
    left->datatype = std::make_unique<TypeDirty>(left->span);
    right->datatype = std::make_unique<TypeDirty>(right->span);
  }

  const auto kind = left->datatype->GetKind();
  if ((kind == TypeKind::String || kind == TypeKind::Error ||
       kind == TypeKind::Tuple) &&
      right->datatype->GetKind() == kind) {
    errors.push_back(UnsupportedArithmetic(span, opName, left->datatype.get(),
                                           right->datatype.get()));
    left->datatype = std::make_unique<TypeDirty>(left->span);
    right->datatype = std::make_unique<TypeDirty>(right->span);
  }

  auto arrayType = arithmeticType(left.get(), right.get());
  if (!supportsArrayMaths(arrayType.get())) {
    errors.push_back(UnsupportedArrayMaths(span, opName, arrayType.get()));
    left->datatype = std::make_unique<TypeDirty>(left->span);
    right->datatype = std::make_unique<TypeDirty>(right->span);
  }

  if (left->datatype->GetKind() == TypeKind::Bool &&
      right->datatype->GetKind() == TypeKind::Bool) {
    errors.push_back(ArithmeticOnBools(span, opName));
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
  if ((opName == "=" || opName == "!=") &&
      ((leftType->GetKind() == TypeKind::Any && isZero(rightType)) ||
       (rightType->GetKind() == TypeKind::Any && isZero(leftType)))) {
    return true;
  }
  if (!checkAnyRead(left.get()) || !checkAnyRead(right.get())) {
    return false;
  }
  if (leftType->GetKind() == TypeKind::Error ||
      rightType->GetKind() == TypeKind::Error) {
    if ((opName == "=" || opName == "!=") &&
        (isZero(leftType) || isZero(rightType))) {
      return true;
    }
    errors.push_back(ErrorComparison(span, opName, leftType, rightType));
    return false;
  }

  if (!left->datatype->IsEqual(right->datatype.get())) {
    errors.push_back(MismatchedComparison(span, left->datatype.get(),
                                          right->datatype.get()));
    return false;
  }

  const bool isString = left->datatype->GetKind() == TypeKind::String;
  if (!(allowStrings && isString) &&
      !supportsComparison(left->datatype->GetKind(), opName)) {
    errors.push_back(UnsupportedComparison(span, opName, left->datatype.get()));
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

static SwaError outOfBounds(Span span, size_t index, size_t size) {
  if (size == 0) {
    return IndexInEmptyArray(span, index);
  }
  return IndexOutOfBounds(span, index, size);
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
    errors.push_back(
        IndexOfNonArray(expr->Array->span, expr->Array->datatype.get()));
    expr->datatype = std::make_unique<TypeDirty>(expr->span);
    return;
  }

  if (expr->Index->datatype->GetKind() != TypeKind::Int) {
    log("Array_Access_Expr Index is not a number");
    errors.push_back(IndexNotInt(expr->Index->span));
    expr->datatype = std::make_unique<TypeDirty>(expr->span);
    return;
  }

  if (auto v = dynamic_cast<UnaryMinusExpr *>(expr->Index.get())) {
    log("Array_Access_Expr Index is a uminus expr");
    errors.push_back(NegativeIndex(expr->Index->span));
    expr->datatype = std::make_unique<TypeDirty>(expr->span);

    return;
  }

  if (auto num = dynamic_cast<NumberExpr *>(expr->Index.get())) {
    if (num->Value < 0) {
      log("Array_Access_Expr Index is a negative number");
      errors.push_back(NegativeIndex(expr->Index->span));
      expr->datatype = std::make_unique<TypeDirty>(expr->span);
      return;
    }

    auto arr = dynamic_cast<TypeArray *>(expr->Array->datatype.get());

    if (arr && num->Value >= arr->Size) {
      errors.push_back(outOfBounds(expr->Index->span, num->Value, arr->Size));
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
          errors.push_back(
              outOfBounds(expr->Index->span, num->Value, arr->Size));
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
    errors.push_back(EmptyArrayLiteral(expr->span));

    expr->datatype = std::make_unique<TypeDirty>(expr->span);

    return;
  }

  expr->Elements[0]->Accept(*this);

  std::unique_ptr<Type> datatype = expr->ElementType
                                       ? expr->ElementType->Clone()
                                       : expr->Elements[0]->datatype->Clone();

  for (auto &e : expr->Elements) {
    e->Accept(*this);

    if (!convertTo(datatype.get(), e)) {
      if (!expr->ElementType) {
        errors.push_back(MixedArrayLiteral(e->span));
      } else if (e->datatype->GetKind() != TypeKind::DirtyType) {
        errors.push_back(
            incompatibleType(datatype.get(), e->datatype.get(), e->span));
      }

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
