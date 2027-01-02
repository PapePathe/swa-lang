#include "ast/type.h"
#include <ast/constant.h>
#include <ast/map.h>
#include <ast/symboltable.h>
#include <ast/visitor.h>
#include <compiler/codegen.h>
#include <compiler/compiler.h>
#include <compiler/declaration.h>
#include <compiler/modules.h>
#include <cstddef>
#include <errors/codegen_errors.h>
#include <errors/operator_errors.h>
#include <filesystem>
#include <iostream>
#include <limits>
#include <llvm/IR/Constant.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/DerivedTypes.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/Instructions.h>
#include <llvm/IR/Operator.h>
#include <llvm/IR/Type.h>
#include <llvm/IR/Value.h>
#include <llvm/Support/Casting.h>
#include <llvm/Support/raw_ostream.h>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// Uncomment to enable tracing
// #define SWA_CODEGEN_TRACE ;

void codegenvisittrace(std::string s) {
#ifdef SWA_CODEGEN_TRACE
  std::cout << "[TRACE] " << s << "\n";
#endif // SWA_CODEGEN_TRACE
}

void CodeGenVisitor::emitPrintf(const std::string &format,
                                std::vector<llvm::Value *> args) {
  auto &builder = driver->Builder;
  auto printfn = driver->Module->getOrInsertFunction(
      "printf",
      llvm::FunctionType::get(builder.getInt32Ty(), builder.getPtrTy(), true));
  args.insert(args.begin(), builder.CreateGlobalString(format, "print_fmt"));
  builder.CreateCall(printfn, args);
}

const size_t STACK_LIMIT_BYTES = 64 * 1024;

llvm::Function *CodeGenVisitor::printFloatFunction() {
  const std::string name = "swa.print_float";
  if (auto *existing = driver->Module->getFunction(name)) {
    return existing;
  }

  const uint64_t bufferSize = 128;
  const double tolerance = 5e-7;

  auto &context = driver->Context;
  auto *module = driver->Module.get();
  llvm::IRBuilder<> builder(context);
  auto *int32 = builder.getInt32Ty();
  auto *int64 = builder.getInt64Ty();
  auto *number = builder.getDoubleTy();
  auto *pointer = builder.getPtrTy();

  auto *function = llvm::Function::Create(
      llvm::FunctionType::get(builder.getVoidTy(), {number}, false),
      llvm::Function::InternalLinkage, name, module);
  auto *entry = llvm::BasicBlock::Create(context, "entry", function);
  auto *tryDecimals =
      llvm::BasicBlock::Create(context, "try_decimals", function);
  auto *print = llvm::BasicBlock::Create(context, "print", function);

  auto snprintfn = module->getOrInsertFunction(
      "snprintf",
      llvm::FunctionType::get(int32, {pointer, int64, pointer}, true));
  auto strtodfn = module->getOrInsertFunction(
      "strtod", llvm::FunctionType::get(number, {pointer, pointer}, false));
  auto printfn = module->getOrInsertFunction(
      "printf", llvm::FunctionType::get(int32, pointer, true));

  auto *value = function->getArg(0);
  auto absolute = [&](llvm::Value *operand) {
    return builder.CreateUnaryIntrinsic(llvm::Intrinsic::fabs, operand);
  };

  builder.SetInsertPoint(entry);
  auto *buffer =
      builder.CreateAlloca(builder.getInt8Ty(), builder.getInt64(bufferSize));
  auto *format = builder.CreateGlobalString("%.*f", "float_fmt");
  auto *allowed = builder.CreateFMul(absolute(value),
                                     llvm::ConstantFP::get(number, tolerance));
  builder.CreateBr(tryDecimals);

  builder.SetInsertPoint(tryDecimals);
  auto *decimals = builder.CreatePHI(int32, 2, "decimals");
  decimals->addIncoming(builder.getInt32(1), entry);
  builder.CreateCall(snprintfn, {buffer, builder.getInt64(bufferSize), format,
                                 decimals, value});
  auto *shown = builder.CreateCall(
      strtodfn, {buffer, llvm::ConstantPointerNull::get(pointer)});
  auto *error = absolute(builder.CreateFSub(shown, value));
  decimals->addIncoming(builder.CreateAdd(decimals, builder.getInt32(1)),
                        tryDecimals);
  builder.CreateCondBr(builder.CreateFCmpOGT(error, allowed), tryDecimals,
                       print);

  builder.SetInsertPoint(print);
  builder.CreateCall(printfn,
                     {builder.CreateGlobalString("%s", "print_fmt"), buffer});
  builder.CreateRetVoid();
  return function;
}

void CodeGenVisitor::emitPrintValue(llvm::Value *value, Type *type,
                                    bool insideArray) {
  auto &builder = driver->Builder;

  switch (type->GetKind()) {
  case TypeKind::Bool:
    emitPrintf("%s", {builder.CreateSelect(
                         value, builder.CreateGlobalString("true", "str_true"),
                         builder.CreateGlobalString("false", "str_false"))});
    return;
  case TypeKind::Int:
    emitPrintf("%d", {value});
    return;
  case TypeKind::Int64:
    emitPrintf("%lld", {value});
    return;
  case TypeKind::Byte:
    emitPrintf("%d", {builder.CreateZExt(value, builder.getInt32Ty())});
    return;
  case TypeKind::Float:
    builder.CreateCall(printFloatFunction(),
                       {builder.CreateFPExt(value, builder.getDoubleTy())});
    return;
  case TypeKind::String:
    emitPrintf(insideArray ? "\"%s\"" : "%s", {value});
    return;
  case TypeKind::Error:
    emitPrintf("%s", {errorText(value)});
    return;
  case TypeKind::Array:
    emitPrintArray(value, static_cast<TypeArray *>(type));
    return;
  case TypeKind::Any:
    builder.CreateCall(printAnyFunction(),
                       {value, builder.getInt1(insideArray)});
    return;
  default:
    throw std::runtime_error("Unsupported base type " + type->GetName());
  }
}

llvm::Function *CodeGenVisitor::printAnyFunction() {
  const std::string name = "swa.print_any";
  if (auto *existing = driver->Module->getFunction(name)) {
    return existing;
  }

  auto &builder = driver->Builder;
  llvm::IRBuilder<>::InsertPointGuard guard(builder);
  builder.SetCurrentDebugLocation(llvm::DebugLoc());

  auto *function = llvm::Function::Create(
      llvm::FunctionType::get(builder.getVoidTy(),
                              {anyType(), builder.getInt1Ty()}, false),
      llvm::Function::InternalLinkage, name, driver->Module.get());
  auto *any = function->getArg(0);
  auto *insideArray = function->getArg(1);
  auto newBlock = [&](const std::string &label) {
    return llvm::BasicBlock::Create(driver->Context, label, function);
  };

  builder.SetInsertPoint(newBlock("entry"));
  auto *print = builder.CreateSwitch(builder.CreateExtractValue(any, 0),
                                     newBlock("unknown"));
  builder.SetInsertPoint(print->getDefaultDest());
  builder.CreateUnreachable();

  auto beginCase = [&](AnyKind kind, const std::string &label) {
    auto *block = newBlock(label);
    print->addCase(builder.getInt32(static_cast<uint32_t>(kind)), block);
    builder.SetInsertPoint(block);
  };

  beginCase(AnyKind::Zero, "zero");
  emitPrintf("zero", {});
  builder.CreateRetVoid();

  auto printScalar = [&](Type &&type, const std::string &label) {
    const AnyKind kind = *anyKind(&type);
    beginCase(kind, label);
    emitPrintValue(fromAny(any, kind), &type, false);
    builder.CreateRetVoid();
  };
  printScalar(TypeBool(Span{}), "bool");
  printScalar(TypeByte(Span{}), "byte");
  printScalar(TypeInt(Span{}), "int");
  printScalar(TypeInt64(Span{}), "int64");
  printScalar(TypeFloat(Span{}), "float");

  beginCase(AnyKind::String, "string");
  auto *quote = builder.CreateSelect(insideArray,
                                     builder.CreateGlobalString("\"", "quote"),
                                     builder.CreateGlobalString("", "no_quote"));
  emitPrintf("%s%s%s", {quote, fromAny(any, AnyKind::String), quote});
  builder.CreateRetVoid();

  auto *first = builder.CreateGlobalString("", "print_first");
  auto *next = builder.CreateGlobalString(", ", "print_next");
  auto printElements = [&](AnyKind kind, const std::string &label,
                           const std::string &open, const std::string &close,
                           llvm::Type *element,
                           const std::function<void(llvm::Value *)> &print) {
    beginCase(kind, label);
    auto *collection = fromAny(any, kind);
    auto *data = builder.CreateExtractValue(collection, 0);
    auto *size = builder.CreateExtractValue(collection, 1);
    emitPrintf(open, {});
    auto *before = builder.GetInsertBlock();
    auto *condition = newBlock("condition");
    auto *body = newBlock("body");
    auto *end = newBlock("end");
    builder.CreateBr(condition);

    builder.SetInsertPoint(condition);
    auto *index = builder.CreatePHI(builder.getInt32Ty(), 2, "index");
    index->addIncoming(builder.getInt32(0), before);
    builder.CreateCondBr(builder.CreateICmpSLT(index, size), body, end);

    builder.SetInsertPoint(body);
    auto *isFirst = builder.CreateICmpEQ(index, builder.getInt32(0));
    emitPrintf("%s", {builder.CreateSelect(isFirst, first, next)});
    print(builder.CreateLoad(element, builder.CreateGEP(element, data, index)));
    index->addIncoming(builder.CreateAdd(index, builder.getInt32(1)), body);
    builder.CreateBr(condition);

    builder.SetInsertPoint(end);
    emitPrintf(close, {});
    builder.CreateRetVoid();
  };

  printElements(AnyKind::List, "list", "[", "]", anyType(),
                [&](llvm::Value *element) {
                  builder.CreateCall(function, {element, builder.getTrue()});
                });

  auto *pair =
      llvm::StructType::get(driver->Context, {builder.getPtrTy(), anyType()});
  printElements(AnyKind::Map, "map", "{", "}", pair, [&](llvm::Value *element) {
    emitPrintf("\"%s\": ", {builder.CreateExtractValue(element, 0)});
    builder.CreateCall(
        function, {builder.CreateExtractValue(element, 1), builder.getTrue()});
  });
  return function;
}

void CodeGenVisitor::emitPrintArray(llvm::Value *address, TypeArray *type) {
  auto &builder = driver->Builder;
  auto *element = evaluate(type->T.get());
  auto *first = builder.CreateGlobalString("", "print_first");
  auto *next = builder.CreateGlobalString(", ", "print_next");

  emitPrintf("[", {});
  emitLoop(type->Size, 1, [&](llvm::Value *index) {
    auto *isFirst = builder.CreateICmpEQ(index, builder.getInt64(0));
    emitPrintf("%s", {builder.CreateSelect(isFirst, first, next)});

    llvm::Value *value = builder.CreateGEP(element, address, index);
    if (type->T->GetKind() != TypeKind::Array) {
      value = builder.CreateLoad(element, value);
    }
    emitPrintValue(value, type->T.get(), true);
  });
  emitPrintf("]", {});
}

void CodeGenVisitor::setLastFunc(llvm::Function *v) { lastFunc = v; }
void CodeGenVisitor::setLastValue(llvm::Value *v) { lastValue = v; }
llvm::Value *CodeGenVisitor::getLastValue() {
  auto old = lastValue;
  lastValue = nullptr;
  return old;
}
llvm::Function *CodeGenVisitor::getLastFunc() {
  auto old = lastFunc;
  lastFunc = nullptr;
  return old;
}
llvm::Value *CodeGenVisitor::evaluate(Expr *expr) {
  if (!expr)
    return nullptr;
  expr->Accept(*this);
  return getLastValue();
}

llvm::Value *CodeGenVisitor::loadIfAddress(llvm::Value *value) {
  if (auto *alloca = llvm::dyn_cast_or_null<llvm::AllocaInst>(value)) {
    return driver->Builder.CreateLoad(alloca->getAllocatedType(), alloca);
  }

  if (auto *gep = llvm::dyn_cast_or_null<llvm::GEPOperator>(value)) {
    return driver->Builder.CreateLoad(gep->getResultElementType(), gep);
  }

  if (auto *global = llvm::dyn_cast_or_null<llvm::GlobalVariable>(value);
      global && !global->isConstant()) {
    return driver->Builder.CreateLoad(global->getValueType(), global);
  }

  return value;
}

std::pair<llvm::Value *, llvm::Value *>
CodeGenVisitor::evaluate_bin_expr(Expr *left, Expr *right) {
  auto l = loadIfAddress(evaluate(left));
  auto r = loadIfAddress(evaluate(right));

  return {l, r};
}

struct ArrayOperation {
  Expr *left;
  Expr *right;
  llvm::Instruction::BinaryOps intOp;
  llvm::Instruction::BinaryOps floatOp;
};

static std::optional<ArrayOperation> arrayOperation(Expr *expr) {
  if (!expr || !expr->datatype ||
      expr->datatype->GetKind() != TypeKind::Array) {
    return std::nullopt;
  }

  using llvm::Instruction;
  if (auto *add = dynamic_cast<AddExpr *>(expr)) {
    return ArrayOperation{add->Left.get(), add->Right.get(), Instruction::Add,
                          Instruction::FAdd};
  }
  if (auto *sub = dynamic_cast<SubExpr *>(expr)) {
    return ArrayOperation{sub->Left.get(), sub->Right.get(), Instruction::Sub,
                          Instruction::FSub};
  }
  if (auto *mul = dynamic_cast<MulExpr *>(expr)) {
    return ArrayOperation{mul->Left.get(), mul->Right.get(), Instruction::Mul,
                          Instruction::FMul};
  }
  if (auto *div = dynamic_cast<DivExpr *>(expr)) {
    return ArrayOperation{div->Left.get(), div->Right.get(), Instruction::SDiv,
                          Instruction::FDiv};
  }
  if (auto *minus = dynamic_cast<UnaryMinusExpr *>(expr)) {
    return ArrayOperation{nullptr, minus->Right.get(), Instruction::Sub,
                          Instruction::FSub};
  }
  return std::nullopt;
}

llvm::Value *CodeGenVisitor::evaluateOperand(Expr *expr) {
  auto *value = evaluate(expr);
  return passedByAddress(expr->datatype.get()) ? value : loadIfAddress(value);
}

llvm::Value *CodeGenVisitor::errorText(llvm::Value *error) {
  auto &builder = driver->Builder;
  return builder.CreateSelect(
      builder.CreateIsNull(error),
      builder.CreateGlobalString("no error", "no_error"), error);
}

static bool isByte(llvm::Value *value) {
  return value->getType()->getScalarType()->isIntegerTy(8);
}

static llvm::Instruction::BinaryOps
divisionFor(llvm::Value *operand, llvm::Instruction::BinaryOps division) {
  return isByte(operand) && division == llvm::Instruction::SDiv
             ? llvm::Instruction::UDiv
             : division;
}

static llvm::CmpInst::Predicate
integerPredicate(llvm::CmpInst::Predicate predicate, llvm::Value *operand) {
  return isByte(operand) ? llvm::ICmpInst::getUnsignedPredicate(predicate)
                         : predicate;
}

llvm::Value *CodeGenVisitor::toAny(llvm::Value *value, const Type *type) {
  auto &builder = driver->Builder;
  auto *int64 = builder.getInt64Ty();
  const AnyKind kind = *anyKind(type);
  llvm::Value *size = builder.getInt32(0);
  llvm::Value *data = value;

  if (kind == AnyKind::List || kind == AnyKind::Map) {
    data = builder.CreateExtractValue(value, 0);
    size = builder.CreateExtractValue(value, 1);
  }
  if (kind == AnyKind::Float) {
    data = builder.CreateBitCast(value, builder.getInt32Ty());
  }
  data = data->getType()->isPointerTy() ? builder.CreatePtrToInt(data, int64)
                                        : builder.CreateZExt(data, int64);

  llvm::Value *any = llvm::PoisonValue::get(anyType());
  any = builder.CreateInsertValue(
      any, builder.getInt32(static_cast<uint32_t>(kind)), 0);
  any = builder.CreateInsertValue(any, size, 1);
  return builder.CreateInsertValue(any, data, 2);
}

llvm::Value *CodeGenVisitor::fromAny(llvm::Value *any, AnyKind kind) {
  auto &builder = driver->Builder;
  auto *data = builder.CreateExtractValue(any, 2);

  switch (kind) {
  case AnyKind::Bool:
    return builder.CreateTrunc(data, builder.getInt1Ty());
  case AnyKind::Byte:
    return builder.CreateTrunc(data, builder.getInt8Ty());
  case AnyKind::Int:
    return builder.CreateTrunc(data, builder.getInt32Ty());
  case AnyKind::Int64:
    return data;
  case AnyKind::Float:
    return builder.CreateBitCast(
        builder.CreateTrunc(data, builder.getInt32Ty()), builder.getFloatTy());
  case AnyKind::List:
  case AnyKind::Map:
    return makeSlice(builder.CreateIntToPtr(data, builder.getPtrTy()),
                     builder.CreateExtractValue(any, 1));
  case AnyKind::String:
  case AnyKind::Zero:
    return builder.CreateIntToPtr(data, builder.getPtrTy());
  }
  throw std::logic_error("unknown kind of any");
}

llvm::Value *CodeGenVisitor::anyReadError(llvm::Value *kind,
                                          AnyKind expected) {
  auto &builder = driver->Builder;
  const size_t wanted = static_cast<size_t>(expected);
  const std::string name = "any_read_errors_" + std::to_string(wanted);
  auto *type =
      llvm::ArrayType::get(builder.getPtrTy(), ANY_KIND_NAMES.size());

  auto *errors = driver->Module->getNamedGlobal(name);
  if (!errors) {
    std::vector<llvm::Constant *> texts;
    for (size_t i = 0; i < ANY_KIND_NAMES.size(); ++i) {
      if (i == wanted) {
        texts.push_back(llvm::ConstantPointerNull::get(builder.getPtrTy()));
        continue;
      }
      texts.push_back(
          builder.CreateGlobalString("the value is " + ANY_KIND_NAMES[i] +
                                     ", not " + ANY_KIND_NAMES[wanted]));
    }
    errors = new llvm::GlobalVariable(*driver->Module, type, true,
                                      llvm::GlobalValue::PrivateLinkage,
                                      llvm::ConstantArray::get(type, texts),
                                      name);
  }
  return builder.CreateLoad(
      builder.getPtrTy(),
      builder.CreateInBoundsGEP(type, errors, {builder.getInt32(0), kind}));
}

llvm::Function *CodeGenVisitor::libraryFunction(const std::string &library,
                                                const std::string &name) {
  auto *function = driver->Module->getFunction(library + "::" + name);
  if (!function) {
    throw std::logic_error("function " + name + " of " + library +
                           " was not declared");
  }
  return function;
}

void CodeGenVisitor::checkPointer(llvm::Value *pointer, Span span) {
  auto &builder = driver->Builder;
  auto *function = builder.GetInsertBlock()->getParent();
  auto *stop =
      llvm::BasicBlock::Create(driver->Context, "pointer_empty", function);
  auto *valid =
      llvm::BasicBlock::Create(driver->Context, "pointer_valid", function);
  builder.CreateCondBr(builder.CreateIsNull(pointer), stop, valid);

  builder.SetInsertPoint(stop);
  const auto &sources = *driver->Sources;
  const std::string text = EmptyPointer(span).diagnostic(
      sources, messagesFor(sources.getDialect()).errorWord);
  const std::string file = sources.getName(span.start);
  const size_t placeStart = text.find(file) + file.size();
  const size_t placeEnd = text.rfind('^') + 1;
  const auto literal = [&builder](const std::string &part) {
    return builder.CreateGlobalString(part, "pointer_message");
  };

  auto *stopFunction = libraryFunction(CHECK_LIBRARY, "stop_at_pointer");
  stopFunction->addFnAttr(llvm::Attribute::Cold);
  stopFunction->addFnAttr(llvm::Attribute::NoInline);
  builder.CreateCall(stopFunction,
                     {literal(text.substr(0, placeStart)),
                      literal(text.substr(placeStart, placeEnd - placeStart)),
                      literal(text.substr(placeEnd))});
  builder.CreateUnreachable();

  builder.SetInsertPoint(valid);
}

void CodeGenVisitor::checkIndex(llvm::Value *index, llvm::Value *size,
                                Span span) {
  auto &builder = driver->Builder;
  auto *int64 = builder.getInt64Ty();
  index = builder.CreateSExt(index, int64);
  size = builder.CreateSExt(size, int64);

  auto *function = builder.GetInsertBlock()->getParent();
  auto *stop =
      llvm::BasicBlock::Create(driver->Context, "index_outside", function);
  auto *inside =
      llvm::BasicBlock::Create(driver->Context, "index_inside", function);
  builder.CreateCondBr(builder.CreateICmpULT(index, size), inside, stop);

  builder.SetInsertPoint(stop);
  const auto &sources = *driver->Sources;
  const std::string text = IndexOutsideList(span).diagnostic(
      sources, messagesFor(sources.getDialect()).errorWord);
  const std::string indexMark = "{index}";
  const std::string sizeMark = "{size}";
  const size_t indexStart = text.rfind(indexMark);
  const size_t sizeStart = text.rfind(sizeMark);
  const size_t indexEnd = indexStart + indexMark.size();
  const auto literal = [&builder](const std::string &part) {
    return builder.CreateGlobalString(part, "index_message");
  };

  auto *stopFunction = libraryFunction(CHECK_LIBRARY, "stop_at_index");
  stopFunction->addFnAttr(llvm::Attribute::Cold);
  stopFunction->addFnAttr(llvm::Attribute::NoInline);
  builder.CreateCall(stopFunction,
                     {literal(text.substr(0, indexStart)), index,
                      literal(text.substr(indexEnd, sizeStart - indexEnd)),
                      size, literal(text.substr(sizeStart + sizeMark.size()))});
  builder.CreateUnreachable();

  builder.SetInsertPoint(inside);
}

llvm::Constant *CodeGenVisitor::mapShape(const TypeMap *map) {
  auto &builder = driver->Builder;
  const std::string name = "swa.map_shape." + map->GetName();
  if (auto *existing = driver->Module->getNamedGlobal(name)) {
    return existing;
  }

  auto *key = evaluate(map->Key.get());
  auto *value = evaluate(map->Value.get());
  auto *pair = llvm::StructType::get(driver->Context, {key, value});
  const auto &layout = driver->Module->getDataLayout();
  const auto length = [&](uint64_t bytes) {
    const uint64_t longest = std::numeric_limits<int32_t>::max() - 8;
    return builder.getInt32(std::min(bytes, longest));
  };
  auto *shape = llvm::ConstantStruct::getAnon(
      {length(driver->GetTypeSize(key)),
       builder.getInt1(map->Key->GetKind() == TypeKind::String),
       length(layout.getStructLayout(pair)->getElementOffset(1)),
       length(driver->GetTypeSize(value)), length(driver->GetTypeSize(pair))});
  return new llvm::GlobalVariable(*driver->Module, shape->getType(), true,
                                  llvm::GlobalValue::PrivateLinkage, shape,
                                  name);
}

llvm::Value *CodeGenVisitor::mapAddress(Expr *map) {
  auto *address = evaluate(map);
  if (map->datatype->GetKind() == TypeKind::Pointer) {
    auto *pointer = loadIfAddress(address);
    checkPointer(pointer, map->span);
    return pointer;
  }
  if (address->getType()->isPointerTy()) {
    return address;
  }
  auto *storage = createEntryAlloca(address->getType(), "map");
  driver->Builder.CreateStore(address, storage);
  return storage;
}

llvm::Value *CodeGenVisitor::mapKey(Array_Access_Expr *access) {
  auto *type = evaluate(access->Index->datatype.get());
  auto *storage = createEntryAlloca(type, "map_key");
  initializeStorage(storage, type, access->Index.get());
  return storage;
}

void CodeGenVisitor::storeInMap(Array_Access_Expr *access, llvm::Value *key,
                                llvm::Value *value) {
  auto &builder = driver->Builder;
  const auto *type = indexedMap(access->Array.get());
  auto *map = mapAddress(access->Array.get());
  auto *shape = mapShape(type);

  if (type->Value->HoldsCollection(driver->Structs)) {
    auto *place = builder.CreateCall(libraryFunction(MAP_LIBRARY, "find"),
                                     {map, shape, key});
    auto *function = builder.GetInsertBlock()->getParent();
    auto *found =
        llvm::BasicBlock::Create(driver->Context, "old_value", function);
    auto *store =
        llvm::BasicBlock::Create(driver->Context, "store_value", function);
    builder.CreateCondBr(builder.CreateIsNull(place), store, found);
    builder.SetInsertPoint(found);
    freeCollections(place, type->Value.get());
    builder.CreateBr(store);
    builder.SetInsertPoint(store);
  }
  builder.CreateCall(libraryFunction(MAP_LIBRARY, "store"),
                     {map, shape, key, value});
}

void CodeGenVisitor::readFromMap(Array_Access_Expr *access) {
  auto &builder = driver->Builder;
  const auto *map = indexedMap(access->Array.get());
  auto *valueType = evaluate(map->Value.get());
  auto *type = evaluate(access->datatype.get());
  auto *result = createExpressionStorage(type, "map_read");
  auto *key = mapKey(access);
  auto *place =
      builder.CreateCall(libraryFunction(MAP_LIBRARY, "find"),
                         {mapAddress(access->Array.get()), mapShape(map), key});

  auto *function = builder.GetInsertBlock()->getParent();
  auto *found =
      llvm::BasicBlock::Create(driver->Context, "key_found", function);
  auto *missing =
      llvm::BasicBlock::Create(driver->Context, "key_missing", function);
  auto *end = llvm::BasicBlock::Create(driver->Context, "key_end", function);
  auto *value = builder.CreateStructGEP(type, result, 0);
  auto *error = builder.CreateStructGEP(type, result, 1);
  builder.CreateCondBr(builder.CreateIsNull(place), missing, found);

  builder.SetInsertPoint(found);
  copyInto(value, place, valueType);
  builder.CreateStore(llvm::ConstantPointerNull::get(builder.getPtrTy()),
                      error);
  builder.CreateBr(end);

  builder.SetInsertPoint(missing);
  if (map->Value->GetKind() == TypeKind::String) {
    builder.CreateStore(builder.CreateGlobalString("", "empty"), value);
  } else {
    initializeStorage(value, valueType, nullptr);
  }
  builder.CreateStore(builder.CreateGlobalString(
                          "the map does not have this key", "missing_key"),
                      error);
  builder.CreateBr(end);

  builder.SetInsertPoint(end);
  setLastValue(result);
}

void CodeGenVisitor::Visit(ToAnyExpr *expr) {
  setLastValue(toAny(evaluateOperand(expr->Value.get()),
                     expr->Value->datatype.get()));
}

void CodeGenVisitor::Visit(FromAnyExpr *expr) {
  auto &builder = driver->Builder;
  const AnyKind expected = *anyKind(expr->T.get());
  auto *any = evaluateOperand(expr->Value.get());
  llvm::Value *missingKey = nullptr;
  if (mapAccess(expr->Value.get())) {
    missingKey = builder.CreateExtractValue(any, 1);
    any = builder.CreateExtractValue(any, 0);
  }
  auto *kind = builder.CreateExtractValue(any, 0);
  auto *matches = builder.CreateICmpEQ(
      kind, builder.getInt32(static_cast<uint32_t>(expected)));

  auto *found = fromAny(any, expected);
  llvm::Value *missing =
      expected == AnyKind::String
          ? static_cast<llvm::Value *>(builder.CreateGlobalString("", "empty"))
          : llvm::Constant::getNullValue(found->getType());
  llvm::Value *result =
      llvm::PoisonValue::get(evaluate(expr->datatype.get()));
  result = builder.CreateInsertValue(
      result, builder.CreateSelect(matches, found, missing), 0);
  auto *error = anyReadError(kind, expected);
  if (missingKey) {
    error = builder.CreateSelect(builder.CreateIsNull(missingKey), error,
                                 missingKey);
  }
  setLastValue(builder.CreateInsertValue(result, error, 1));
}

llvm::Value *CodeGenVisitor::isZeroAny(Expr *left, Expr *right) {
  Expr *any = left->datatype->GetKind() == TypeKind::Any ? left : right;
  auto &builder = driver->Builder;
  return builder.CreateICmpEQ(
      builder.CreateExtractValue(evaluateOperand(any), 0),
      builder.getInt32(static_cast<uint32_t>(AnyKind::Zero)));
}

static bool comparesAny(const Expr *left, const Expr *right) {
  return left->datatype->GetKind() == TypeKind::Any ||
         right->datatype->GetKind() == TypeKind::Any;
}

llvm::Value *CodeGenVisitor::makeSlice(llvm::Value *data, llvm::Value *size) {
  auto &builder = driver->Builder;
  auto *type = llvm::StructType::get(data->getType(), size->getType());
  auto *slice =
      builder.CreateInsertValue(llvm::PoisonValue::get(type), data, 0);
  return builder.CreateInsertValue(slice, size, 1);
}

void CodeGenVisitor::emitLoop(
    uint64_t end, uint64_t step,
    const std::function<void(llvm::Value *)> &emitBody) {
  if (end == 0) {
    return;
  }

  auto &builder = driver->Builder;
  auto *before = builder.GetInsertBlock();
  auto *function = before->getParent();
  auto *body = llvm::BasicBlock::Create(driver->Context, "loop_body", function);
  auto *after =
      llvm::BasicBlock::Create(driver->Context, "loop_after", function);

  builder.CreateBr(body);
  builder.SetInsertPoint(body);
  auto *index = builder.CreatePHI(builder.getInt64Ty(), 2, "loop_index");
  index->addIncoming(builder.getInt64(0), before);
  emitBody(index);
  auto *next = builder.CreateAdd(index, builder.getInt64(step));
  index->addIncoming(next, builder.GetInsertBlock());
  builder.CreateCondBr(builder.CreateICmpULT(next, builder.getInt64(end)), body,
                       after);
  builder.SetInsertPoint(after);
}

void CodeGenVisitor::evaluateArrayOperands(Expr *expr,
                                           ArrayOperands &operands) {
  if (auto operation = arrayOperation(expr)) {
    if (operation->left) {
      evaluateArrayOperands(operation->left, operands);
    }
    evaluateArrayOperands(operation->right, operands);
    return;
  }

  operands[expr] = evaluateOperand(expr);
}

llvm::Value *CodeGenVisitor::emitArrayGroup(Expr *expr,
                                            const ArrayOperands &operands,
                                            llvm::Value *index,
                                            unsigned lanes) {
  auto &builder = driver->Builder;

  if (auto operation = arrayOperation(expr)) {
    auto *right = emitArrayGroup(operation->right, operands, index, lanes);
    const bool isFloat = right->getType()->isFPOrFPVectorTy();
    if (!operation->left) {
      return isFloat ? builder.CreateFNeg(right) : builder.CreateNeg(right);
    }
    auto *left = emitArrayGroup(operation->left, operands, index, lanes);
    return builder.CreateBinOp(
        divisionFor(left, isFloat ? operation->floatOp : operation->intOp),
        left, right);
  }

  auto *value = operands.at(expr);
  if (expr->datatype->GetKind() != TypeKind::Array) {
    return builder.CreateVectorSplat(lanes, value);
  }

  auto *element = llvm::cast<llvm::ArrayType>(evaluate(expr->datatype.get()))
                      ->getElementType();
  return builder.CreateAlignedLoad(
      llvm::FixedVectorType::get(element, lanes),
      builder.CreateGEP(element, value, index),
      driver->Module->getDataLayout().getABITypeAlign(element));
}

const uint64_t VECTOR_BYTES = 32;

void CodeGenVisitor::emitArrayMathsInto(Expr *expr, llvm::Value *storage,
                                        llvm::ArrayType *type) {
  ArrayOperands operands;
  evaluateArrayOperands(expr, operands);

  auto &builder = driver->Builder;
  auto *element = type->getElementType();
  const auto alignment =
      driver->Module->getDataLayout().getABITypeAlign(element);
  auto emitGroup = [&](llvm::Value *index, unsigned lanes) {
    auto *result = emitArrayGroup(expr, operands, index, lanes);
    builder.CreateAlignedStore(
        result, builder.CreateGEP(element, storage, index), alignment);
  };

  const uint64_t count = type->getNumElements();
  const uint64_t lanes = VECTOR_BYTES / driver->GetTypeSize(element);
  const uint64_t leftover = count % lanes;
  const uint64_t grouped = count - leftover;

  if (grouped == lanes) {
    emitGroup(builder.getInt64(0), lanes);
  } else {
    emitLoop(grouped, lanes,
             [&](llvm::Value *index) { emitGroup(index, lanes); });
  }

  if (leftover > 0) {
    emitGroup(builder.getInt64(grouped), leftover);
  }
}

llvm::Value *CodeGenVisitor::emitArrayMaths(Expr *expr) {
  auto *type = llvm::cast<llvm::ArrayType>(evaluate(expr->datatype.get()));
  auto *storage = createExpressionStorage(type, "array_result");
  emitArrayMathsInto(expr, storage, type);
  return storage;
}

void CodeGenVisitor::Visit(AddExpr *expr) {
  if (arrayOperation(expr)) {
    setLastValue(emitArrayMaths(expr));
    return;
  }

  auto [l, r] = evaluate_bin_expr(expr->Left.get(), expr->Right.get());
  auto res = l->getType()->isFloatingPointTy()
                 ? driver->Builder.CreateFAdd(l, r)
                 : driver->Builder.CreateAdd(l, r);

  setLastValue(res);
}

void CodeGenVisitor::Visit(BoolExpr *expr) {
  auto btyp = llvm::Type::getInt1Ty(driver->Context);
  if (expr->Value) {
    setLastValue(llvm::ConstantInt::get(btyp, 1));

    return;
  }

  setLastValue(llvm::ConstantInt::get(btyp, 0));
}

void CodeGenVisitor::Visit(BlockExpr *expr) {
  auto oldTable = driver->currentSymbols;
  auto localTable = oldTable->CreateChild();
  driver->currentSymbols = localTable;

  auto *debug = driver->InsideFunction ? driver->DebugInfo.get() : nullptr;
  const bool lexicalBlock = debug && expr != functionBody;
  llvm::DIScope *outerScope =
      lexicalBlock ? debug->beginBlock(expr->span) : nullptr;

  codegenvisittrace("start block expr");
  for (auto &e : expr->Exprs) {
    if (!e || dynamic_cast<CommentExpr *>(e.get())) {
      continue;
    }

    auto *current = driver->Builder.GetInsertBlock();
    if (driver->InsideFunction && current && current->getTerminator()) {
      break;
    }

    if (debug) {
      debug->setLocation(driver->Builder, e->span);
    }
    e->Accept(*this);
    freeTemporaries();
  }
  codegenvisittrace("finish block expr");

  auto *insertBlock = driver->Builder.GetInsertBlock();
  if (insertBlock && !insertBlock->getTerminator()) {
    emitScopeCleanup(localTable);
  }

  if (lexicalBlock) {
    debug->endBlock(outerScope);
  }
  driver->currentSymbols = oldTable;
}

std::vector<std::string> CodeGenVisitor::visitProgram(
    BlockExpr *program, const std::vector<std::unique_ptr<Test_Expr>> &tests) {
  auto oldTable = driver->currentSymbols;
  driver->currentSymbols = oldTable->CreateChild();

  for (auto &e : program->Exprs) {
    if (dynamic_cast<StructDefExpr *>(e.get())) {
      e->Accept(*this);
    }
  }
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

  std::vector<std::string> testNames;
  for (auto &test : tests) {
    test->Accept(*this);
    std::string name = "swa_test_" + test->Name;
    std::replace(name.begin(), name.end(), ' ', '_');
    testNames.push_back(name);
  }

  driver->currentSymbols = oldTable;
  return testNames;
}

void CodeGenVisitor::Visit(DeclarationExpr *expr) {
  log("Visit DeclarationExpr");
  auto typ = evaluate(expr->T.get());

  if (expr->Constant && declareConstant(expr, typ)) {
    return;
  }

  if (driver->InsideFunction) {
    declareLocal(expr, typ);
  } else {
    declareGlobal(expr, typ);
  }
}

void CodeGenVisitor::copyInto(llvm::Value *storage, llvm::Value *source,
                              llvm::Type *type) {
  auto &builder = driver->Builder;
  if (type->isAggregateType()) {
    builder.CreateMemCpy(storage, llvm::MaybeAlign(), source,
                         llvm::MaybeAlign(), driver->GetTypeSize(type));
    return;
  }
  builder.CreateStore(builder.CreateLoad(type, source), storage);
}

llvm::Value *CodeGenVisitor::createTemporary(llvm::Type *type,
                                             const std::string &name) {
  const size_t sizeInBytes = driver->GetTypeSize(type);
  if (sizeInBytes <= STACK_LIMIT_BYTES) {
    return createEntryAlloca(type, name);
  }
  return driver->Builder.CreateMalloc(driver->Builder.getInt64Ty(), type,
                                      driver->Builder.getInt64(sizeInBytes),
                                      nullptr);
}

void CodeGenVisitor::releaseTemporary(llvm::Value *storage, llvm::Type *type) {
  if (driver->GetTypeSize(type) > STACK_LIMIT_BYTES) {
    driver->Builder.CreateFree(storage);
  }
}

llvm::Value *CodeGenVisitor::createExpressionStorage(llvm::Type *type,
                                                     const std::string &name) {
  if (driver->GetTypeSize(type) <= STACK_LIMIT_BYTES) {
    return createEntryAlloca(type, name);
  }

  auto &builder = driver->Builder;
  auto *pointer = builder.getPtrTy();
  auto *slot = createEntryAlloca(pointer, name + "_address");
  llvm::IRBuilder<>(slot->getParent(), std::next(slot->getIterator()))
      .CreateStore(llvm::ConstantPointerNull::get(pointer), slot);
  expressionStorage.push_back(slot);

  builder.CreateFree(builder.CreateLoad(pointer, slot));
  auto *storage = createTemporary(type, name);
  builder.CreateStore(storage, slot);
  return storage;
}

void CodeGenVisitor::releaseExpressionStorage() {
  auto &builder = driver->Builder;
  for (auto *slot : expressionStorage) {
    builder.CreateFree(builder.CreateLoad(builder.getPtrTy(), slot));
  }
  expressionStorage.clear();
}

void CodeGenVisitor::Visit(MultiDeclarationExpr *expr) {
  auto *type =
      llvm::cast<llvm::StructType>(evaluate(expr->Value->datatype.get()));
  auto *values = createTemporary(type, "values");
  initializeStorage(values, type, expr->Value.get());

  for (unsigned i = 0; i < expr->Variables.size(); ++i) {
    auto *storage = evaluate(expr->Variables[i].get());
    copyInto(storage, driver->Builder.CreateStructGEP(type, values, i),
             type->getElementType(i));
  }
  releaseTemporary(values, type);
}

void CodeGenVisitor::Visit(MultiAssignExpr *expr) {
  auto *type =
      llvm::cast<llvm::StructType>(evaluate(expr->Value->datatype.get()));
  auto *values = createTemporary(type, "values");
  initializeStorage(values, type, expr->Value.get());

  std::vector<llvm::Value *> storages;
  for (auto &target : expr->Targets) {
    auto *access = mapAccess(target.get());
    storages.push_back(access ? mapKey(access) : evaluate(target.get()));
  }

  for (unsigned i = 0; i < storages.size(); ++i) {
    auto *value = driver->Builder.CreateStructGEP(type, values, i);
    if (auto *access = mapAccess(expr->Targets[i].get())) {
      storeInMap(access, storages[i], value);
    } else {
      replaceValue(storages[i], value, expr->Targets[i]->datatype.get());
    }
  }
  releaseTemporary(values, type);
}

void CodeGenVisitor::Visit(TupleExpr *expr) {
  auto *type = evaluate(expr->datatype.get());
  auto *storage = createEntryAlloca(type, "tuple");
  initializeStorage(storage, type, expr);
  setLastValue(storage);
}

bool CodeGenVisitor::declareConstant(DeclarationExpr *expr, llvm::Type *type) {
  auto *value = type->isArrayTy() ? nullptr
                                  : constantElement(expr->Value.get(), type);
  if (!value) {
    return false;
  }

  if (driver->DebugInfo && driver->InsideFunction) {
    declareLocal(expr, type);
  } else if (driver->DebugInfo) {
    declareGlobal(expr, type);
  }
  driver->currentSymbols->define(expr->Name, value, type);
  return true;
}

void CodeGenVisitor::declareLocal(DeclarationExpr *expr, llvm::Type *type) {
  const size_t sizeInBytes = driver->GetTypeSize(type);
  const bool onHeap = sizeInBytes > STACK_LIMIT_BYTES;

  auto *int64 = driver->Builder.getInt64Ty();
  llvm::Value *storage = nullptr;

  if (!onHeap) {
    storage = createEntryAlloca(type, "alloc-" + expr->Name);
    initializeStorage(storage, type, expr->Value.get());
  } else if (expr->Value) {
    storage = driver->Builder.CreateMalloc(
        int64, type, driver->Builder.getInt64(sizeInBytes), nullptr);
    initializeStorage(storage, type, expr->Value.get());
  } else {
    auto calloc = driver->Module->getOrInsertFunction(
        "calloc", llvm::FunctionType::get(driver->Builder.getPtrTy(),
                                          {int64, int64}, false));
    storage = driver->Builder.CreateCall(
        calloc,
        {driver->Builder.getInt64(1), driver->Builder.getInt64(sizeInBytes)});
  }

  driver->currentSymbols->define(expr->Name, storage, type);
  if (driver->DebugInfo) {
    driver->DebugInfo->declareLocal(storage, expr->Name, expr->T.get(),
                                    expr->span,
                                    driver->Builder.GetInsertBlock());
  }
  registerVariable(storage, expr->T.get());
  setLastValue(storage);
}

void CodeGenVisitor::registerVariable(llvm::Value *storage, const Type *type) {
  const bool onHeap = driver->GetTypeSize(evaluate(const_cast<Type *>(type))) >
                      STACK_LIMIT_BYTES;
  const bool holdsCollections = type->HoldsCollection(driver->Structs);
  if (onHeap || holdsCollections) {
    driver->currentSymbols->registerForCleanup(
        {storage, holdsCollections ? type : nullptr, onHeap});
  }
}

void CodeGenVisitor::initializeStorage(llvm::Value *storage, llvm::Type *type,
                                       Expr *value) {
  auto &builder = driver->Builder;
  if (!value) {
    if (type->isAggregateType()) {
      builder.CreateMemSet(storage, builder.getInt8(0),
                           driver->GetTypeSize(type), llvm::MaybeAlign());
    } else {
      builder.CreateStore(llvm::Constant::getNullValue(type), storage);
    }
    return;
  }

  auto *arrayType = llvm::dyn_cast<llvm::ArrayType>(type);
  if (auto *literal = dynamic_cast<Array_Init_Expr *>(value);
      literal && arrayType) {
    emitArrayLiteralInto(literal, storage, arrayType);
    return;
  }

  if (auto *literal = dynamic_cast<StructLiteralExpr *>(value)) {
    emitStructLiteralInto(literal, storage, type);
    return;
  }

  if (arrayOperation(value)) {
    emitArrayMathsInto(value, storage, arrayType);
    return;
  }

  if (auto *tuple = dynamic_cast<TupleExpr *>(value)) {
    for (unsigned i = 0; i < tuple->Values.size(); ++i) {
      initializeStorage(builder.CreateStructGEP(type, storage, i),
                        type->getStructElementType(i), tuple->Values[i].get());
    }
    return;
  }

  if (auto *call = dynamic_cast<CallExpr *>(value);
      call && passedByAddress(call->datatype.get())) {
    emitCall(call, storage);
    return;
  }

  markStored(value);
  auto *source = evaluate(value);
  if (type->isAggregateType() && source->getType()->isPointerTy()) {
    copyInto(storage, source, type);
  } else {
    builder.CreateStore(loadIfAddress(source), storage);
  }
  ownStoredValue(storage, value);
}

llvm::Constant *CodeGenVisitor::constantElement(Expr *element,
                                                llvm::Type *elementType) {
  if (dynamic_cast<Array_Init_Expr *>(element) || !isConstant(element)) {
    return nullptr;
  }

  auto *constant = llvm::dyn_cast<llvm::Constant>(evaluate(element));
  if (auto *global = llvm::dyn_cast_or_null<llvm::GlobalVariable>(constant);
      global && global->getValueType() == elementType) {
    return global->getInitializer();
  }
  if (!constant || constant->getType() != elementType) {
    return nullptr;
  }
  return constant;
}

llvm::Constant *
CodeGenVisitor::constantPartOfArrayLiteral(Array_Init_Expr *literal,
                                           llvm::ArrayType *type) {
  auto *elementType = type->getElementType();
  auto *nestedType = llvm::dyn_cast<llvm::ArrayType>(elementType);
  std::vector<llvm::Constant *> elements;
  elements.reserve(literal->Elements.size());

  for (auto &element : literal->Elements) {
    llvm::Constant *constant = nullptr;

    auto *nested = dynamic_cast<Array_Init_Expr *>(element.get());
    if (nested && nestedType) {
      constant = constantPartOfArrayLiteral(nested, nestedType);
    } else {
      constant = constantElement(element.get(), elementType);
    }

    elements.push_back(constant ? constant
                                : llvm::Constant::getNullValue(elementType));
  }

  return llvm::ConstantArray::get(type, elements);
}

void CodeGenVisitor::storeNonConstantElements(Array_Init_Expr *literal,
                                              llvm::Value *storage,
                                              llvm::ArrayType *type) {
  auto *elementType = type->getElementType();
  auto *nestedType = llvm::dyn_cast<llvm::ArrayType>(elementType);
  auto *zero = driver->Builder.getInt32(0);

  for (size_t i = 0; i < literal->Elements.size(); ++i) {
    auto *element = literal->Elements[i].get();
    auto *nested = dynamic_cast<Array_Init_Expr *>(element);

    if (!nested && constantElement(element, elementType)) {
      continue;
    }

    auto *elementPtr = driver->Builder.CreateGEP(
        type, storage, {zero, driver->Builder.getInt32(i)}, "array_elem_ptr");

    if (nested && nestedType) {
      storeNonConstantElements(nested, elementPtr, nestedType);
    } else {
      initializeStorage(elementPtr, elementType, element);
    }
  }
}

void CodeGenVisitor::emitArrayLiteralInto(Array_Init_Expr *literal,
                                          llvm::Value *storage,
                                          llvm::ArrayType *type) {
  auto *constantPart = constantPartOfArrayLiteral(literal, type);
  const size_t sizeInBytes = driver->GetTypeSize(type);

  if (constantPart->isNullValue()) {
    driver->Builder.CreateMemSet(storage, driver->Builder.getInt8(0),
                                 sizeInBytes, llvm::MaybeAlign());
  } else {
    auto *global = new llvm::GlobalVariable(
        *driver->Module, type, true, llvm::GlobalValue::PrivateLinkage,
        constantPart, "array_literal");
    global->setUnnamedAddr(llvm::GlobalValue::UnnamedAddr::Global);
    driver->Builder.CreateMemCpy(storage, llvm::MaybeAlign(), global,
                                 llvm::MaybeAlign(), sizeInBytes);
  }

  storeNonConstantElements(literal, storage, type);
}

bool CodeGenVisitor::isConstantArrayLiteral(Array_Init_Expr *literal,
                                            llvm::ArrayType *type) {
  auto *elementType = type->getElementType();
  auto *nestedType = llvm::dyn_cast<llvm::ArrayType>(elementType);

  for (auto &element : literal->Elements) {
    auto *nested = dynamic_cast<Array_Init_Expr *>(element.get());
    const bool constant =
        nested && nestedType
            ? isConstantArrayLiteral(nested, nestedType)
            : constantElement(element.get(), elementType) != nullptr;
    if (!constant) {
      return false;
    }
  }
  return true;
}

void CodeGenVisitor::declareGlobal(DeclarationExpr *expr, llvm::Type *type) {
  llvm::Constant *initializer = nullptr;

  auto *literal = dynamic_cast<Array_Init_Expr *>(expr->Value.get());
  auto *arrayType = llvm::dyn_cast<llvm::ArrayType>(type);

  if (literal && arrayType) {
    if (!isConstantArrayLiteral(literal, arrayType)) {
      throw std::logic_error("global array without constant values");
    }
    initializer = constantPartOfArrayLiteral(literal, arrayType);
  } else if (expr->Value) {
    initializer = constantElement(expr->Value.get(), type);
    if (!initializer) {
      throw std::logic_error("global variable without a constant value");
    }
  }

  if (!initializer) {
    initializer = llvm::Constant::getNullValue(type);
  }

  auto *glob = new llvm::GlobalVariable(*driver->Module, type, false,
                                        llvm::GlobalValue::ExternalLinkage,
                                        initializer, symbolName(expr->Name));

  driver->currentSymbols->define(expr->Name, glob, type);
  if (driver->DebugInfo) {
    driver->DebugInfo->declareGlobal(glob, expr->Name, expr->T.get(),
                                     expr->span);
  }
  setLastValue(glob);
}

void CodeGenVisitor::Visit(DivExpr *expr) {
  if (arrayOperation(expr)) {
    setLastValue(emitArrayMaths(expr));
    return;
  }

  auto [l, r] = evaluate_bin_expr(expr->Left.get(), expr->Right.get());
  auto *res = driver->Builder.CreateBinOp(
      divisionFor(l, l->getType()->isFloatingPointTy()
                         ? llvm::Instruction::FDiv
                         : llvm::Instruction::SDiv),
      l, r);

  setLastValue(res);
}

void CodeGenVisitor::Visit(EqExpr *expr) {
  setLastValue(emitComparison(expr->Left.get(), expr->Right.get(),
                              llvm::CmpInst::ICMP_EQ,
                              llvm::CmpInst::FCMP_OEQ));
}

void CodeGenVisitor::Visit(NotEqExpr *expr) {
  setLastValue(emitComparison(expr->Left.get(), expr->Right.get(),
                              llvm::CmpInst::ICMP_NE,
                              llvm::CmpInst::FCMP_UNE));
}

void CodeGenVisitor::Visit(IdExpr *expr) {
  auto v = driver->currentSymbols->lookup(expr->Name);
  if (!v) {
    throw std::runtime_error("Undefined variable: " + expr->Name + "\n");
  }

  // FIXME why not use setLastValue ?
  lastValue = v;
}
llvm::AllocaInst *CodeGenVisitor::createEntryAlloca(llvm::Type *type,
                                                    const std::string &name) {
  auto &entry = driver->Builder.GetInsertBlock()->getParent()->getEntryBlock();
  llvm::IRBuilder<> builder(&entry, entry.getFirstInsertionPt());
  return builder.CreateAlloca(type, nullptr, name);
}

void CodeGenVisitor::Visit(ByteExpr *expr) {
  setLastValue(driver->Builder.getInt8(expr->Value));
}

void CodeGenVisitor::Visit(SizeExpr *expr) {
  auto *value = evaluateOperand(expr->Value.get());
  if (expr->Value->datatype->GetKind() == TypeKind::Array) {
    auto *array = static_cast<const TypeArray *>(expr->Value->datatype.get());
    setLastValue(driver->Builder.getInt32(array->Size));
    return;
  }
  setLastValue(driver->Builder.CreateExtractValue(value, 1));
}

void CodeGenVisitor::Visit(ErrorExpr *expr) {
  auto *message = evaluateOperand(expr->Message.get());
  if (dynamic_cast<StrExpr *>(expr->Message.get())) {
    setLastValue(message);
    return;
  }

  auto &builder = driver->Builder;
  auto copy = driver->Module->getOrInsertFunction(
      "strdup",
      llvm::FunctionType::get(builder.getPtrTy(), {builder.getPtrTy()}, false));
  setLastValue(builder.CreateCall(copy, {message}));
}

void CodeGenVisitor::Visit(ToStringExpr *expr) {
  setLastValue(errorText(evaluateOperand(expr->Value.get())));
}

void CodeGenVisitor::Visit(ZeroExpr *expr) {
  setLastValue(llvm::ConstantPointerNull::get(driver->Builder.getPtrTy()));
}

void CodeGenVisitor::Visit(AddressOfExpr *expr) {
  auto *storage = evaluate(expr->Target.get());
  auto *address = createEntryAlloca(driver->Builder.getPtrTy(), "address");
  driver->Builder.CreateStore(storage, address);
  setLastValue(address);
}

void CodeGenVisitor::Visit(FieldAccessExpr *expr) {
  auto &builder = driver->Builder;
  const Type *objectType = expr->Object->datatype.get();
  auto *object = evaluate(expr->Object.get());

  if (objectType->GetKind() == TypeKind::Pointer) {
    object = loadIfAddress(object);
    checkPointer(object, expr->Object->span);
    objectType = static_cast<const TypePointer *>(objectType)->T.get();
  }

  const std::string &name = static_cast<const TypeStruct *>(objectType)->Name;
  const auto field = driver->Structs.at(name)->FindField(expr->Field);
  auto *type = llvm::StructType::getTypeByName(driver->Context, name);
  setLastValue(builder.Insert(
      llvm::GetElementPtrInst::Create(
          type, object, {builder.getInt32(0), builder.getInt32(*field)}),
      "field_ptr"));
}

void CodeGenVisitor::Visit(StructLiteralExpr *expr) {
  auto *type = evaluate(expr->datatype.get());
  auto *storage = createExpressionStorage(type, "struct_literal");
  emitStructLiteralInto(expr, storage, type);
  ownTemporary(storage, expr);
  setLastValue(storage);
}

void CodeGenVisitor::emitStructLiteralInto(StructLiteralExpr *literal,
                                           llvm::Value *storage,
                                           llvm::Type *type) {
  const StructDefExpr *definition = driver->Structs.at(literal->Name);
  if (literal->Fields.size() < definition->FieldNames.size()) {
    initializeStorage(storage, type, nullptr);
  }

  for (auto &value : literal->Fields) {
    const unsigned field = *definition->FindField(value.Name);
    initializeStorage(driver->Builder.CreateStructGEP(type, storage, field),
                      type->getStructElementType(field), value.Value.get());
  }
}

void CodeGenVisitor::Visit(WhileExpr *expr) {
  auto *function = driver->Builder.GetInsertBlock()->getParent();
  auto *condBlock =
      llvm::BasicBlock::Create(driver->Context, "while_cond", function);
  auto *bodyBlock =
      llvm::BasicBlock::Create(driver->Context, "while_body", function);
  auto *endBlock =
      llvm::BasicBlock::Create(driver->Context, "while_end", function);

  driver->Builder.CreateBr(condBlock);
  driver->Builder.SetInsertPoint(condBlock);
  auto *cond = loadIfAddress(evaluate(expr->Cond.get()));
  freeTemporaries();
  driver->Builder.CreateCondBr(cond, bodyBlock, endBlock);

  driver->Builder.SetInsertPoint(bodyBlock);
  loops.push_back({condBlock, endBlock, driver->currentSymbols});
  expr->Body->Accept(*this);
  loops.pop_back();
  if (!driver->Builder.GetInsertBlock()->getTerminator()) {
    driver->Builder.CreateBr(condBlock);
  }

  endBlock->moveAfter(driver->Builder.GetInsertBlock());
  driver->Builder.SetInsertPoint(endBlock);
}

void CodeGenVisitor::jumpOutOfLoopBody(llvm::BasicBlock *target) {
  for (auto *scope = driver->currentSymbols;
       scope && scope != loops.back().outerScope; scope = scope->getParent()) {
    emitScopeCleanup(scope);
  }
  driver->Builder.CreateBr(target);
}

void CodeGenVisitor::Visit(BreakExpr *expr) {
  jumpOutOfLoopBody(loops.back().breakBlock);
}

void CodeGenVisitor::Visit(ContinueExpr *expr) {
  jumpOutOfLoopBody(loops.back().continueBlock);
}

void CodeGenVisitor::Visit(AssignExpr *expr) {
  if (auto *access = mapAccess(expr->Target.get())) {
    auto *valueType = evaluate(expr->Target->datatype.get());
    auto *key = mapKey(access);
    auto *value = createExpressionStorage(valueType, "map_value");
    initializeStorage(value, valueType, expr->Value.get());
    storeInMap(access, key, value);
    return;
  }

  const Type *targetType = expr->Target->datatype.get();
  auto *type = evaluate(expr->Target->datatype.get());

  if (arrayOperation(expr->Value.get())) {
    emitArrayMathsInto(expr->Value.get(), evaluate(expr->Target.get()),
                       llvm::cast<llvm::ArrayType>(type));
    return;
  }

  if (targetType->HoldsCollection(driver->Structs) ||
      (passedByAddress(targetType) &&
       dynamic_cast<CallExpr *>(expr->Value.get()))) {
    auto *value = createTemporary(type, "new_value");
    initializeStorage(value, type, expr->Value.get());
    replaceValue(evaluate(expr->Target.get()), value, targetType);
    releaseTemporary(value, type);
    return;
  }

  auto *value = evaluate(expr->Value.get());
  if (type->isAggregateType() && value->getType()->isPointerTy()) {
    driver->Builder.CreateMemMove(evaluate(expr->Target.get()),
                                  llvm::MaybeAlign(), value, llvm::MaybeAlign(),
                                  driver->GetTypeSize(type));
  } else {
    value = loadIfAddress(value);
    driver->Builder.CreateStore(value, evaluate(expr->Target.get()));
  }
}

void CodeGenVisitor::Visit(IfExpr *expr) {
  auto *cond = loadIfAddress(evaluate(expr->Cond.get()));
  freeTemporaries();
  auto *function = driver->Builder.GetInsertBlock()->getParent();

  auto *thenBlock =
      llvm::BasicBlock::Create(driver->Context, "if_then", function);
  auto *mergeBlock =
      llvm::BasicBlock::Create(driver->Context, "if_end", function);
  auto *elseBlock =
      expr->Failure
          ? llvm::BasicBlock::Create(driver->Context, "if_else", function)
          : mergeBlock;

  driver->Builder.CreateCondBr(cond, thenBlock, elseBlock);

  auto emitBranch = [&](llvm::BasicBlock *block, BlockExpr *body) {
    driver->Builder.SetInsertPoint(block);
    body->Accept(*this);
    if (!driver->Builder.GetInsertBlock()->getTerminator()) {
      driver->Builder.CreateBr(mergeBlock);
    }
  };

  emitBranch(thenBlock, expr->Success.get());
  if (expr->Failure) {
    emitBranch(elseBlock, expr->Failure.get());
  }

  mergeBlock->moveAfter(driver->Builder.GetInsertBlock());
  driver->Builder.SetInsertPoint(mergeBlock);
}

llvm::Value *
CodeGenVisitor::emitComparison(Expr *left, Expr *right,
                               llvm::CmpInst::Predicate intPredicate,
                               llvm::CmpInst::Predicate floatPredicate) {
  if (comparesAny(left, right)) {
    auto *zero = isZeroAny(left, right);
    return intPredicate == llvm::CmpInst::ICMP_EQ
               ? zero
               : driver->Builder.CreateNot(zero);
  }

  auto [l, r] = evaluate_bin_expr(left, right);
  auto predicate = l->getType()->isFloatingPointTy()
                       ? floatPredicate
                       : integerPredicate(intPredicate, l);
  return driver->Builder.CreateCmp(predicate, l, r);
}

void CodeGenVisitor::Visit(GTExpr *expr) {
  setLastValue(emitComparison(expr->Left.get(), expr->Right.get(),
                              llvm::CmpInst::ICMP_SGT,
                              llvm::CmpInst::FCMP_OGT));
}

void CodeGenVisitor::Visit(GTEExpr *expr) {
  setLastValue(emitComparison(expr->Left.get(), expr->Right.get(),
                              llvm::CmpInst::ICMP_SGE,
                              llvm::CmpInst::FCMP_OGE));
}

void CodeGenVisitor::Visit(LTExpr *expr) {
  setLastValue(emitComparison(expr->Left.get(), expr->Right.get(),
                              llvm::CmpInst::ICMP_SLT,
                              llvm::CmpInst::FCMP_OLT));
}

void CodeGenVisitor::Visit(LTEExpr *expr) {
  setLastValue(emitComparison(expr->Left.get(), expr->Right.get(),
                              llvm::CmpInst::ICMP_SLE,
                              llvm::CmpInst::FCMP_OLE));
}
void CodeGenVisitor::Visit(DepExpr *expr) {}

llvm::Value *CodeGenVisitor::copyParameter(llvm::Value *address,
                                           const std::string &name,
                                           const Type *swaType) {
  auto *type = evaluate(const_cast<Type *>(swaType));
  auto *storage = createTemporary(type, name);
  copyInto(storage, address, type);
  replaceWithCopy(storage, swaType);
  registerVariable(storage, swaType);
  return storage;
}

void CodeGenVisitor::Visit(FuncExpr *expr) {
  log("Visit FuncExpr " + expr->Proto->Name);

  auto old = driver->currentSymbols;
  auto localTable = old->CreateChild();
  driver->currentSymbols = localTable;
  currentFunctionSymbols = localTable;
  driver->InsideFunction = true;
  llvm::Function *TheFunction =
      driver->Module->getFunction(symbolName(expr->Proto->getName()));

  if (!TheFunction) {
    expr->Proto->Accept(*this);
    TheFunction = getLastFunc();
  }

  if (!TheFunction) {
    throw std::runtime_error("Func not defined");
  }

  llvm::BasicBlock *BB =
      llvm::BasicBlock::Create(driver->Context, "entry", TheFunction);
  driver->Builder.SetInsertPoint(BB);
  currentExitBlock =
      llvm::BasicBlock::Create(driver->Context, "exit", TheFunction);

  auto *debug = driver->DebugInfo.get();
  if (debug) {
    debug->beginFunction(TheFunction, expr->Proto->Name, expr->Proto.get(),
                         expr->span);
    driver->Builder.SetCurrentDebugLocation(llvm::DebugLoc());
  }

  const bool returnsByAddress = TheFunction->hasStructRetAttr();
  currentReturnType = evaluate(expr->Proto->Ret.get());
  if (returnsByAddress) {
    currentReturnStorage = TheFunction->getArg(0);
  } else if (!currentReturnType->isVoidTy()) {
    currentReturnStorage = driver->Builder.CreateAlloca(currentReturnType);
  }

  unsigned Idx = 0;
  for (auto &Arg :
       llvm::drop_begin(TheFunction->args(), returnsByAddress ? 1 : 0)) {
    std::string ArgName = expr->Proto->Args[Idx++];
    llvm::Value *value = &Arg;
    if (value->getType()->isPointerTy() &&
        expr->Proto->ArgsTypes[Idx - 1]->GetKind() == TypeKind::Slice) {
      value = makeSlice(value, TheFunction->getArg(0));
    }

    const Type *argType = expr->Proto->ArgsTypes[Idx - 1].get();
    auto *type = value->getType();
    llvm::Value *storage = nullptr;
    if (passedByAddress(argType)) {
      type = evaluate(expr->Proto->ArgsTypes[Idx - 1].get());
      storage = copyParameter(value, ArgName, argType);
    } else {
      storage = driver->Builder.CreateAlloca(type, nullptr, ArgName);
      driver->Builder.CreateStore(value, storage);
    }
    driver->currentSymbols->define(ArgName, storage, type);
    parameters.insert(storage);
    if (expr->ChangedNames.count(ArgName) && !passedByAddress(argType)) {
      ownReplacements(storage, argType);
    }
    if (debug) {
      debug->declareParameter(storage, ArgName, Idx,
                              expr->Proto->ArgsTypes[Idx - 1].get(),
                              expr->Proto->span, BB);
    }
  }

  if (expr->Body) {
    functionBody = expr->Body.get();
    expr->Body->Accept(*this);
  }

  // jump to exit (if not already jumped)
  if (!driver->Builder.GetInsertBlock()->getTerminator()) {
    emitScopeCleanup(localTable);
    driver->Builder.CreateBr(currentExitBlock);
  }

  driver->Builder.SetInsertPoint(currentExitBlock);
  if (debug) {
    debug->setLocation(driver->Builder, Location{expr->span.end.offset > 0
                                                     ? expr->span.end.offset - 1
                                                     : expr->span.end.offset});
  }

  releaseExpressionStorage();
  if (currentReturnStorage && !returnsByAddress) {
    llvm::Value *finalRetVal =
        driver->Builder.CreateLoad(currentReturnType, currentReturnStorage);
    driver->Builder.CreateRet(finalRetVal);
  } else {
    driver->Builder.CreateRetVoid();
  }

  currentExitBlock = nullptr;
  currentReturnStorage = nullptr;
  currentReturnType = nullptr;
  currentFunctionSymbols = nullptr;
  parameters.clear();
  replacements.clear();
  functionBody = nullptr;
  if (debug) {
    debug->endFunction(driver->Builder);
  }

  driver->currentSymbols = old;
  driver->InsideFunction = false;
}

void CodeGenVisitor::Visit(MulExpr *expr) {
  if (arrayOperation(expr)) {
    setLastValue(emitArrayMaths(expr));
    return;
  }

  auto [l, r] = evaluate_bin_expr(expr->Left.get(), expr->Right.get());
  auto res = l->getType()->isFloatingPointTy()
                 ? driver->Builder.CreateFMul(l, r)
                 : driver->Builder.CreateMul(l, r);

  setLastValue(res);
}

void CodeGenVisitor::Visit(NumberExpr *expr) {
  lastValue = expr->IsInt64 ? driver->Builder.getInt64(expr->Value)
                            : driver->Builder.getInt32(expr->Value);
}

void CodeGenVisitor::Visit(PrintExpr *expr) {
  log("Visit PrintExpr");
  std::vector<llvm::Value *> values;
  for (auto &value : expr->Values) {
    values.push_back(evaluateOperand(value.get()));
  }

  for (size_t i = 0; i < values.size(); ++i) {
    if (i > 0) {
      emitPrintf(" ", {});
    }
    emitPrintValue(values[i], expr->Values[i]->datatype.get(), false);
  }
}

void CodeGenVisitor::Visit(Formatted_Print_Expr *expr) {
  auto printfTy = llvm::FunctionType::get(driver->Builder.getInt32Ty(),
                                          driver->Builder.getPtrTy(), true);
  auto printfn = driver->Module->getOrInsertFunction("printf", printfTy);

  std::vector<llvm::Value *> vals;

  for (auto &v : expr->Values) {
    auto value = evaluateOperand(v.get());

    if (!value) {
      throw std::runtime_error("CodeGen failed\n");
    }

    if (value->getType()->isFloatTy()) {
      value = driver->Builder.CreateFPExt(value, driver->Builder.getDoubleTy());
    } else if (isByte(value)) {
      value = driver->Builder.CreateZExt(value, driver->Builder.getInt32Ty());
    }
    vals.push_back(value);
  }

  auto val = driver->Builder.CreateCall(printfn, vals);
  setLastValue(val);
}

void CodeGenVisitor::Visit(ProtoExpr *expr) {
  codegenvisittrace("start proto expr " + expr->Name);

  std::vector<llvm::Type *> Ints;

  for (auto &typ : expr->ArgsTypes) {
    auto lltyp = evaluate(typ.get());
    Ints.push_back(lltyp);
  }

  auto *F = createFunction(*driver, *expr, std::move(Ints),
                           evaluate(expr->Ret.get()));
  setLastFunc(F);

  codegenvisittrace("finish proto expr");
}
void CodeGenVisitor::Visit(ReturnExpr *expr) {
  if (currentReturnStorage) {
    handOver(expr->Value.get());
    initializeStorage(currentReturnStorage, currentReturnType,
                      expr->Value.get());
    freeTemporaries();
  }
  emitCleanupUpTo(currentFunctionSymbols);
  handedOver.clear();
  movedVariables.clear();
  driver->Builder.CreateBr(currentExitBlock);
}
void CodeGenVisitor::Visit(StrExpr *expr) {
  auto &text = strings[expr->Name];
  if (!text) {
    text = driver->Builder.CreateGlobalString(expr->Name, "", 0,
                                              driver->Module.get());
  }
  setLastValue(text);
}

static bool
containsStruct(const Type *type, const std::string &name,
               const std::map<std::string, const StructDefExpr *> &structs,
               std::set<std::string> &visited) {
  if (type->GetKind() == TypeKind::Array) {
    return containsStruct(static_cast<const TypeArray *>(type)->T.get(), name,
                          structs, visited);
  }
  if (type->GetKind() != TypeKind::Struct) {
    return false;
  }

  const std::string &contained = static_cast<const TypeStruct *>(type)->Name;
  if (contained == name) {
    return true;
  }
  auto definition = structs.find(contained);
  if (definition == structs.end() || !visited.insert(contained).second) {
    return false;
  }
  const auto &fields = definition->second->FieldTypes;
  return std::any_of(fields.begin(), fields.end(), [&](const auto &field) {
    return containsStruct(field.get(), name, structs, visited);
  });
}

void CodeGenVisitor::Visit(StructDefExpr *expr) {
  llvm::StructType *structDef =
      llvm::StructType::getTypeByName(driver->Context, expr->Name);
  if (!structDef) {
    // Only create a fresh entry if the context doesn't track this name yet
    // FIXME struct should be defined by DeclarationVisitor
    structDef = llvm::StructType::create(driver->Context, expr->Name);
  }

  // Prevent redefining the layout if it has already been processed
  if (!structDef->isOpaque()) {
    return;
  }

  std::vector<llvm::Type *> types;
  std::set<std::string> visited;

  for (auto &fieldType : expr->FieldTypes) {
    if (containsStruct(fieldType.get(), expr->Name, driver->Structs, visited)) {
      throw RecursiveStruct(expr->span, expr->Name);
    }
    types.push_back(evaluate(fieldType.get()));
  }

  structDef->setBody(types);
}
void CodeGenVisitor::Visit(SubExpr *expr) {
  if (arrayOperation(expr)) {
    setLastValue(emitArrayMaths(expr));
    return;
  }

  auto [l, r] = evaluate_bin_expr(expr->Left.get(), expr->Right.get());
  auto res = l->getType()->isFloatingPointTy()
                 ? driver->Builder.CreateFSub(l, r)
                 : driver->Builder.CreateSub(l, r);

  setLastValue(res);
}

void CodeGenVisitor::Visit(UnaryMinusExpr *expr) {
  if (arrayOperation(expr)) {
    setLastValue(emitArrayMaths(expr));
    return;
  }

  auto val = loadIfAddress(evaluate(expr->Right.get()));
  auto res = val->getType()->isFloatingPointTy()
                 ? driver->Builder.CreateFNeg(val)
                 : driver->Builder.CreateNeg(val);

  setLastValue(res);
}

void CodeGenVisitor::Visit(UnaryNotExpr *expr) {
  auto val = loadIfAddress(evaluate(expr->Right.get()));
  auto res = driver->Builder.CreateNot(val);

  setLastValue(res);
}

void CodeGenVisitor::Visit(CallExpr *expr) {
  if (!passedByAddress(expr->datatype.get())) {
    auto *value = emitCall(expr, nullptr);
    if (expr->datatype->HoldsCollection(driver->Structs)) {
      auto *storage = createEntryAlloca(value->getType(), "call_result");
      driver->Builder.CreateStore(value, storage);
      ownTemporary(storage, expr);
    }
    setLastValue(value);
    return;
  }

  auto *result =
      createExpressionStorage(evaluate(expr->datatype.get()), "call_result");
  emitCall(expr, result);
  ownTemporary(result, expr);
  setLastValue(result);
}

llvm::Value *CodeGenVisitor::emitCall(CallExpr *expr, llvm::Value *result) {
  if (auto s = dynamic_cast<IdExpr *>(expr->Callee.get()); s != nullptr) {
    auto *ft = driver->Module->getFunction(symbolName(s->Name));
    const auto dep = driver->DepFunctions.find(s->Name);
    const bool isCFunction = !ft && dep != driver->DepFunctions.end();
    if (isCFunction) {
      ft = driver->Module->getFunction(dep->second.CName);
    }

    if (ft == nullptr) {
      throw std::logic_error("function " + s->Name + " was not declared");
    }

    std::vector<llvm::Value *> args;
    if (result) {
      args.push_back(result);
    }

    for (size_t i = 0; i < expr->Args.size(); ++i) {
      auto *argument = expr->Args[i].get();
      const size_t position = args.size();
      if (argument->datatype->GetKind() == TypeKind::Array &&
          position < ft->arg_size() &&
          ft->getArg(position)->getType()->isStructTy()) {
        auto *data = evaluateOperand(argument);
        auto *array = static_cast<const TypeArray *>(argument->datatype.get());
        args.push_back(makeSlice(data, driver->Builder.getInt32(array->Size)));
        continue;
      }

      auto *value = evaluateOperand(argument);
      args.push_back(callCanChange(expr, i) ? copyArgument(value, argument)
                                            : value);
    }

    auto *type = ft->getFunctionType();
    if (isCFunction) {
      std::vector<llvm::Type *> types;
      for (const auto *argument : args) {
        types.push_back(argument->getType());
      }
      type =
          llvm::FunctionType::get(evaluate(expr->datatype.get()), types, false);
    }

    auto *call = driver->Builder.CreateCall(type, ft, args);
    if (result) {
      call->addParamAttr(0,
                         ft->getParamAttribute(0, llvm::Attribute::StructRet));
    }
    return call;
  }

  throw std::runtime_error("Callee not supported for CallExpr");
}

llvm::Value *CodeGenVisitor::emitShortCircuit(Expr *leftExpr, Expr *rightExpr,
                                              bool isAnd) {
  auto *left = loadIfAddress(evaluate(leftExpr));

  if (auto *constant = llvm::dyn_cast<llvm::ConstantInt>(left)) {
    const bool decided = isAnd ? constant->isZero() : constant->isOne();
    return decided ? left : loadIfAddress(evaluate(rightExpr));
  }

  auto *function = driver->Builder.GetInsertBlock()->getParent();
  auto *leftBlock = driver->Builder.GetInsertBlock();
  auto *rightBlock = llvm::BasicBlock::Create(
      driver->Context, isAnd ? "and_rhs" : "or_rhs", function);
  auto *endBlock = llvm::BasicBlock::Create(
      driver->Context, isAnd ? "and_end" : "or_end", function);

  if (isAnd) {
    driver->Builder.CreateCondBr(left, rightBlock, endBlock);
  } else {
    driver->Builder.CreateCondBr(left, endBlock, rightBlock);
  }

  driver->Builder.SetInsertPoint(rightBlock);
  const size_t firstTemporary = temporaries.size();
  auto *right = loadIfAddress(evaluate(rightExpr));
  freeTemporaries(firstTemporary);
  auto *rightEndBlock = driver->Builder.GetInsertBlock();
  driver->Builder.CreateBr(endBlock);

  driver->Builder.SetInsertPoint(endBlock);
  auto *result = driver->Builder.CreatePHI(driver->Builder.getInt1Ty(), 2);
  result->addIncoming(driver->Builder.getInt1(!isAnd), leftBlock);
  result->addIncoming(right, rightEndBlock);
  return result;
}

void CodeGenVisitor::Visit(Logical_Or_Expr *expr) {
  setLastValue(emitShortCircuit(expr->Left.get(), expr->Right.get(), false));
}

void CodeGenVisitor::Visit(Logical_And_Expr *expr) {
  setLastValue(emitShortCircuit(expr->Left.get(), expr->Right.get(), true));
}

void CodeGenVisitor::Visit(Test_Expr *expr) {
  std::string mangledName = "swa_test_" + expr->Name;
  std::replace(mangledName.begin(), mangledName.end(), ' ', '_');

  codegenvisittrace("Visit Test_Expr " + mangledName);
  llvm::FunctionType *testType =
      llvm::FunctionType::get(driver->Builder.getVoidTy(), false);
  llvm::Function *testFunc =
      llvm::Function::Create(testType, llvm::Function::ExternalLinkage,
                             mangledName, driver->Module.get());

  auto *oldInsertPoint = driver->Builder.GetInsertBlock();
  llvm::BasicBlock *entry =
      llvm::BasicBlock::Create(driver->Context, "entry", testFunc);
  driver->Builder.SetInsertPoint(entry);

  const bool wasInsideFunction = driver->InsideFunction;
  driver->InsideFunction = true;
  auto *debug = driver->DebugInfo.get();
  if (debug) {
    debug->beginFunction(testFunc, expr->Name, nullptr, expr->span);
  }
  functionBody = expr->Body.get();
  expr->Body->Accept(*this);
  functionBody = nullptr;
  driver->InsideFunction = wasInsideFunction;
  releaseExpressionStorage();
  driver->Builder.CreateRetVoid();
  if (debug) {
    debug->endFunction(driver->Builder);
  }
  if (oldInsertPoint) {
    driver->Builder.SetInsertPoint(oldInsertPoint);
  }

  codegenvisittrace("Visit Test_Expr");
}

void CodeGenVisitor::Visit(Assert_Equal_Expr *expr) {
  auto c = compareForAssertion(expr->Left.get(), expr->Right.get(),
                               llvm::CmpInst::ICMP_EQ, llvm::CmpInst::FCMP_OEQ);
  emitAssertion(c.passed, "Expected " + c.spec + ", but got " + c.spec,
                {c.right, c.left});
}

CodeGenVisitor::AssertedComparison
CodeGenVisitor::compareForAssertion(Expr *left, Expr *right,
                                    llvm::CmpInst::Predicate intPredicate,
                                    llvm::CmpInst::Predicate floatPredicate) {
  auto &b = driver->Builder;
  if (comparesAny(left, right)) {
    auto *zero = isZeroAny(left, right);
    auto *isZeroText = b.CreateGlobalString("zero");
    auto *text =
        b.CreateSelect(zero, isZeroText, b.CreateGlobalString("another value"));
    const bool anyFirst = left->datatype->GetKind() == TypeKind::Any;
    return {intPredicate == llvm::CmpInst::ICMP_EQ ? zero : b.CreateNot(zero),
            anyFirst ? text : isZeroText, anyFirst ? isZeroText : text, "%s"};
  }

  auto [l, r] = evaluate_bin_expr(left, right);

  if (left->datatype->GetKind() == TypeKind::String) {
    auto strcmpTy = llvm::FunctionType::get(
        b.getInt32Ty(), {b.getPtrTy(), b.getPtrTy()}, false);
    auto strcmpFn = driver->Module->getOrInsertFunction("strcmp", strcmpTy);
    auto order = b.CreateCall(strcmpFn, {l, r});
    return {b.CreateICmp(intPredicate, order, b.getInt32(0)), l, r, "\"%s\""};
  }
  if (l->getType()->isFloatingPointTy()) {
    return {b.CreateFCmp(floatPredicate, l, r),
            b.CreateFPExt(l, b.getDoubleTy()),
            b.CreateFPExt(r, b.getDoubleTy()), "%f"};
  }
  if (left->datatype->GetKind() == TypeKind::Error ||
      right->datatype->GetKind() == TypeKind::Error) {
    return {b.CreateICmp(intPredicate, l, r), errorText(l), errorText(r), "%s"};
  }
  if (l->getType()->isPointerTy()) {
    return {b.CreateICmp(intPredicate, l, r), l, r, "%p"};
  }
  auto passed = b.CreateICmp(integerPredicate(intPredicate, l), l, r);
  if (l->getType()->isIntegerTy(1)) {
    auto name = [&](llvm::Value *value) {
      return b.CreateSelect(value, b.CreateGlobalString("true"),
                            b.CreateGlobalString("false"));
    };
    return {passed, name(l), name(r), "%s"};
  }
  if (l->getType()->isIntegerTy(64)) {
    return {passed, l, r, "%lld"};
  }
  return {passed, b.CreateIntCast(l, b.getInt32Ty(), !isByte(l)),
          b.CreateIntCast(r, b.getInt32Ty(), !isByte(r)), "%d"};
}

void CodeGenVisitor::emitComparisonAssertion(
    Expr *left, Expr *right, llvm::CmpInst::Predicate intPredicate,
    llvm::CmpInst::Predicate floatPredicate, const std::string &opName) {
  auto c = compareForAssertion(left, right, intPredicate, floatPredicate);
  emitAssertion(c.passed, "Expected " + c.spec + " " + opName + " " + c.spec,
                {c.left, c.right});
}

void CodeGenVisitor::emitAssertion(llvm::Value *passed,
                                   const std::string &failFormat,
                                   std::vector<llvm::Value *> failArgs) {
  llvm::Function *parent = driver->Builder.GetInsertBlock()->getParent();
  llvm::BasicBlock *failBB =
      llvm::BasicBlock::Create(driver->Context, "assert_fail", parent);
  llvm::BasicBlock *continueBB =
      llvm::BasicBlock::Create(driver->Context, "assert_cont", parent);

  driver->Builder.CreateCondBr(passed, continueBB, failBB);
  driver->Builder.SetInsertPoint(failBB);
  auto printfTy = llvm::FunctionType::get(driver->Builder.getInt32Ty(),
                                          driver->Builder.getPtrTy(), true);
  auto printfunc = driver->Module->getOrInsertFunction("printf", printfTy);

  llvm::Value *formatStr = driver->Builder.CreateGlobalString(
      "  -> \033[31m[FAIL]\033[0m " + failFormat + "\n");
  failArgs.insert(failArgs.begin(), formatStr);

  driver->Builder.CreateCall(printfunc, failArgs);
  driver->Builder.CreateStore(driver->Builder.getTrue(), testFailedFlag());
  driver->Builder.CreateBr(continueBB);

  driver->Builder.SetInsertPoint(continueBB);
}

void CodeGenVisitor::Visit(Assert_Not_Equal_Expr *expr) {
  emitComparisonAssertion(expr->Left.get(), expr->Right.get(),
                          llvm::CmpInst::ICMP_NE, llvm::CmpInst::FCMP_UNE,
                          "!=");
}
void CodeGenVisitor::Visit(Assert_True_Expr *expr) {
  auto value = loadIfAddress(evaluate(expr->Assertion.get()));
  emitAssertion(value, "Expected true, but got false", {});
}
void CodeGenVisitor::Visit(Assert_False_Expr *expr) {
  auto value = loadIfAddress(evaluate(expr->Assertion.get()));
  emitAssertion(driver->Builder.CreateNot(value),
                "Expected false, but got true", {});
}
void CodeGenVisitor::Visit(Assert_Less_Than_Expr *expr) {
  emitComparisonAssertion(expr->Left.get(), expr->Right.get(),
                          llvm::CmpInst::ICMP_SLT, llvm::CmpInst::FCMP_OLT,
                          "<");
}
void CodeGenVisitor::Visit(Assert_Less_Than_Equal_Expr *expr) {
  emitComparisonAssertion(expr->Left.get(), expr->Right.get(),
                          llvm::CmpInst::ICMP_SLE, llvm::CmpInst::FCMP_OLE,
                          "<=");
}
void CodeGenVisitor::Visit(Assert_Greater_Than_Expr *expr) {
  emitComparisonAssertion(expr->Left.get(), expr->Right.get(),
                          llvm::CmpInst::ICMP_SGT, llvm::CmpInst::FCMP_OGT,
                          ">");
}
void CodeGenVisitor::Visit(Assert_Greater_Than_Equals_Expr *expr) {
  emitComparisonAssertion(expr->Left.get(), expr->Right.get(),
                          llvm::CmpInst::ICMP_SGE, llvm::CmpInst::FCMP_OGE,
                          ">=");
}
llvm::GlobalVariable *CodeGenVisitor::testFailedFlag() {
  if (auto *flag = driver->Module->getNamedGlobal("swa_test_failed")) {
    return flag;
  }

  return new llvm::GlobalVariable(*driver->Module, driver->Builder.getInt1Ty(),
                                  false, llvm::GlobalValue::InternalLinkage,
                                  driver->Builder.getFalse(),
                                  "swa_test_failed");
}

void CodeGenVisitor::generateTestEntrypoint(
    const std::vector<std::string> &testNames) {
  if (auto *userMain = driver->Module->getFunction("main")) {
    userMain->setName("swa_user_main");
  }

  llvm::FunctionType *mainType =
      llvm::FunctionType::get(driver->Builder.getInt32Ty(), false);
  llvm::Function *mainFunc = llvm::Function::Create(
      mainType, llvm::Function::ExternalLinkage, "main", driver->Module.get());

  llvm::BasicBlock *entry =
      llvm::BasicBlock::Create(driver->Context, "test-entry", mainFunc);
  driver->Builder.SetInsertPoint(entry);

  auto printfTy = llvm::FunctionType::get(driver->Builder.getInt32Ty(),
                                          driver->Builder.getPtrTy(), true);
  auto printfunc = driver->Module->getOrInsertFunction("printf", printfTy);
  auto flush = driver->Module->getOrInsertFunction(
      "fflush", driver->Builder.getInt32Ty(), driver->Builder.getPtrTy());

  auto *anyFailed =
      driver->Builder.CreateAlloca(driver->Builder.getInt1Ty(), nullptr);
  driver->Builder.CreateStore(driver->Builder.getFalse(), anyFailed);

  for (const auto &testMangledName : testNames) {
    llvm::Function *targetTest = driver->Module->getFunction(testMangledName);
    if (targetTest) {
      std::string runMsg = "[RUN] " + testMangledName + "\n";
      driver->Builder.CreateCall(printfunc,
                                 {driver->Builder.CreateGlobalString(runMsg)});
      driver->Builder.CreateCall(
          flush, {llvm::ConstantPointerNull::get(driver->Builder.getPtrTy())});

      auto *flag = testFailedFlag();
      driver->Builder.CreateStore(driver->Builder.getFalse(), flag);
      driver->Builder.CreateCall(targetTest);

      auto *failed =
          driver->Builder.CreateLoad(driver->Builder.getInt1Ty(), flag);
      llvm::BasicBlock *passBB =
          llvm::BasicBlock::Create(driver->Context, "test-pass", mainFunc);
      llvm::BasicBlock *nextBB =
          llvm::BasicBlock::Create(driver->Context, "test-next", mainFunc);
      driver->Builder.CreateStore(
          driver->Builder.CreateOr(driver->Builder.CreateLoad(
                                       driver->Builder.getInt1Ty(), anyFailed),
                                   failed),
          anyFailed);
      driver->Builder.CreateCondBr(failed, nextBB, passBB);

      driver->Builder.SetInsertPoint(passBB);
      std::string passMsg = "  -> \033[32m[PASS]\033[0m\n";
      driver->Builder.CreateCall(printfunc,
                                 {driver->Builder.CreateGlobalString(passMsg)});
      driver->Builder.CreateBr(nextBB);

      driver->Builder.SetInsertPoint(nextBB);
    } else {
      driver->Builder.CreateCall(printfunc, {driver->Builder.CreateGlobalString(
                                                "Function " + testMangledName +
                                                " does not exist \n")});
    }
  }

  auto *status = driver->Builder.CreateZExt(
      driver->Builder.CreateLoad(driver->Builder.getInt1Ty(), anyFailed),
      driver->Builder.getInt32Ty());
  driver->Builder.CreateRet(status);
}

void CodeGenVisitor::Visit(Array_Access_Expr *expr) {
  if (mapAccess(expr)) {
    readFromMap(expr);
    return;
  }

  llvm::Value *seqPtr = evaluate(expr->Array.get());
  llvm::Value *idxVal = loadIfAddress(evaluate(expr->Index.get()));

  if (expr->Array->datatype->GetKind() == TypeKind::Slice) {
    auto *list = loadIfAddress(seqPtr);
    checkIndex(idxVal, driver->Builder.CreateExtractValue(list, 1),
               expr->Index->span);
    auto *data = driver->Builder.CreateExtractValue(list, 0);
    setLastValue(driver->Builder.Insert(
        llvm::GetElementPtrInst::Create(evaluate(expr->datatype.get()), data,
                                        {idxVal}),
        "access_ptr"));
    return;
  }

  auto *t = evaluate(expr->Array->datatype.get());
  auto *length = driver->Builder.getInt64(
      llvm::cast<llvm::ArrayType>(t)->getNumElements());
  const auto *known = llvm::dyn_cast<llvm::ConstantInt>(idxVal);
  if (!known || known->isNegative() ||
      known->getZExtValue() >= length->getZExtValue()) {
    checkIndex(idxVal, length, expr->Index->span);
  }

  llvm::Value *zero = llvm::ConstantInt::get(driver->Builder.getInt32Ty(), 0);
  auto *elemPtr = driver->Builder.Insert(
      llvm::GetElementPtrInst::Create(t, seqPtr, {zero, idxVal}), "access_ptr");

  setLastValue(elemPtr);
}

void CodeGenVisitor::Visit(Array_Init_Expr *expr) {
  auto *type = llvm::cast<llvm::ArrayType>(evaluate(expr->datatype.get()));
  auto *storage = createExpressionStorage(type, "array_literal");
  emitArrayLiteralInto(expr, storage, type);
  ownTemporary(storage, expr);
  setLastValue(storage);
}

void CodeGenVisitor::Visit(FloatExpr *expr) {
  auto val = llvm::ConstantFP::get(driver->Builder.getFloatTy(), expr->Value);
  setLastValue(val);
}

void CodeGenVisitor::emitScopeCleanup(SymbolTable *scope) {
  const auto &resources = scope->getResourcesToFree();
  for (auto it = resources.rbegin(); it != resources.rend(); ++it) {
    if (it->collections && !movedVariables.count(it->storage)) {
      freeCollections(it->storage, it->collections);
    }
    if (it->onHeap) {
      driver->Builder.CreateFree(it->storage);
    }
  }
}

void CodeGenVisitor::emitCleanupUpTo(SymbolTable *outermostScope) {
  for (auto *scope = driver->currentSymbols; scope;
       scope = scope->getParent()) {
    emitScopeCleanup(scope);
    if (scope == outermostScope) {
      break;
    }
  }
}
