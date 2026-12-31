#include <ast/any.h>
#include <compiler/codegen.h>
#include <compiler/modules.h>

#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/DerivedTypes.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/GlobalVariable.h>
#include <llvm/IR/IRBuilder.h>

#include <algorithm>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>

bool CodeGenVisitor::holdsCollection(const Type *type) const {
  switch (type->GetKind()) {
  case TypeKind::Slice:
  case TypeKind::Map:
  case TypeKind::Any:
    return true;
  case TypeKind::Array:
    return holdsCollection(static_cast<const TypeArray *>(type)->T.get());
  case TypeKind::Tuple: {
    const auto &types = static_cast<const TypeTuple *>(type)->Types;
    return std::any_of(types.begin(), types.end(), [this](const auto &element) {
      return holdsCollection(element.get());
    });
  }
  case TypeKind::Struct: {
    const auto &fields =
        driver->Structs.at(static_cast<const TypeStruct *>(type)->Name)
            ->FieldTypes;
    return std::any_of(fields.begin(), fields.end(), [this](const auto &field) {
      return holdsCollection(field.get());
    });
  }
  default:
    return false;
  }
}

static bool readsStoredValue(const Expr *value) {
  if (const auto *any = dynamic_cast<const ToAnyExpr *>(value)) {
    return readsStoredValue(any->Value.get());
  }
  if (const auto *any = dynamic_cast<const FromAnyExpr *>(value)) {
    return readsStoredValue(any->Value.get());
  }
  return dynamic_cast<const IdExpr *>(value) ||
         dynamic_cast<const FieldAccessExpr *>(value) ||
         dynamic_cast<const Array_Access_Expr *>(value);
}

void CodeGenVisitor::ownStoredValue(llvm::Value *storage, const Expr *value) {
  if (readsStoredValue(value) && !handedOver.count(value)) {
    replaceWithCopy(storage, value->datatype.get());
  }
}

void CodeGenVisitor::handOver(const Expr *returned) {
  handedOver.clear();
  std::set<const llvm::Value *> variables;
  const auto add = [&](const Expr *value) {
    const auto *any = dynamic_cast<const ToAnyExpr *>(value);
    const auto *variable =
        dynamic_cast<const IdExpr *>(any ? any->Value.get() : value);
    if (!variable) {
      return;
    }
    const auto *storage = driver->currentSymbols->lookup(variable->Name);
    if (!parameters.count(storage) &&
        !llvm::isa<llvm::GlobalVariable>(storage) &&
        variables.insert(storage).second) {
      handedOver.insert(value);
    }
  };

  if (const auto *tuple = dynamic_cast<const TupleExpr *>(returned)) {
    for (const auto &value : tuple->Values) {
      add(value.get());
    }
  } else {
    add(returned);
  }
}

void CodeGenVisitor::replaceWithCopy(llvm::Value *storage, const Type *type) {
  if (holdsCollection(type)) {
    driver->Builder.CreateCall(copyFunction(type), {storage});
  }
}

llvm::Function *CodeGenVisitor::copyFunction(const Type *type) {
  const std::string name = "swa.copy." + type->GetName();
  if (auto *existing = driver->Module->getFunction(name)) {
    return existing;
  }

  auto &builder = driver->Builder;
  const llvm::IRBuilder<>::InsertPointGuard guard(builder);
  builder.SetCurrentDebugLocation(llvm::DebugLoc());

  auto *function = llvm::Function::Create(
      llvm::FunctionType::get(builder.getVoidTy(), {builder.getPtrTy()}, false),
      llvm::Function::InternalLinkage, name, driver->Module.get());
  builder.SetInsertPoint(
      llvm::BasicBlock::Create(driver->Context, "entry", function));
  emitCopy(function->getArg(0), type);
  builder.CreateRetVoid();
  return function;
}

void CodeGenVisitor::emitCopy(llvm::Value *storage, const Type *type) {
  auto &builder = driver->Builder;
  auto *lowered = evaluate(const_cast<Type *>(type));
  const auto copyField = [&](unsigned index, const Type *field) {
    replaceWithCopy(builder.CreateStructGEP(lowered, storage, index), field);
  };

  switch (type->GetKind()) {
  case TypeKind::Slice:
    copyList(storage, static_cast<const TypeSlice *>(type)->T.get());
    return;
  case TypeKind::Map:
    copyMap(storage, static_cast<const TypeMap *>(type));
    return;
  case TypeKind::Any:
    copyAny(storage);
    return;
  case TypeKind::Array: {
    const auto *array = static_cast<const TypeArray *>(type);
    emitLoop(array->Size, 1, [&](llvm::Value *index) {
      replaceWithCopy(
          builder.CreateGEP(lowered, storage, {builder.getInt64(0), index}),
          array->T.get());
    });
    return;
  }
  case TypeKind::Tuple: {
    const auto &types = static_cast<const TypeTuple *>(type)->Types;
    for (unsigned i = 0; i < types.size(); ++i) {
      copyField(i, types[i].get());
    }
    return;
  }
  case TypeKind::Struct: {
    const auto &fields =
        driver->Structs.at(static_cast<const TypeStruct *>(type)->Name)
            ->FieldTypes;
    for (unsigned i = 0; i < fields.size(); ++i) {
      copyField(i, fields[i].get());
    }
    return;
  }
  default:
    return;
  }
}

void CodeGenVisitor::copyList(llvm::Value *list, const Type *element) {
  auto &builder = driver->Builder;
  auto *type = evaluate(const_cast<Type *>(element));
  auto *listType =
      llvm::StructType::get(builder.getPtrTy(), builder.getInt32Ty());
  auto *count = builder.CreateZExt(
      builder.CreateLoad(builder.getInt32Ty(),
                         builder.CreateStructGEP(listType, list, 1)),
      builder.getInt64Ty());
  auto *bytes =
      builder.CreateMul(count, builder.getInt64(driver->GetTypeSize(type)));
  auto *data =
      builder.CreateCall(copyMemoryFunction(),
                         {builder.CreateLoad(builder.getPtrTy(), list), bytes});
  builder.CreateStore(data, list);

  if (holdsCollection(element)) {
    emitLoopOver(count, [&](llvm::Value *index) {
      replaceWithCopy(builder.CreateGEP(type, data, index), element);
    });
  }
}

void CodeGenVisitor::copyMap(llvm::Value *map, const TypeMap *type) {
  auto &builder = driver->Builder;
  auto *pair =
      llvm::StructType::get(driver->Context, {evaluate(type->Key.get()),
                                              evaluate(type->Value.get())});
  auto *mapType =
      llvm::StructType::get(builder.getPtrTy(), builder.getInt32Ty());
  auto *bytes = builder.CreateZExt(
      builder.CreateCall(mapFunction("memory_used"), {map, mapShape(type)}),
      builder.getInt64Ty());
  auto *data =
      builder.CreateCall(copyMemoryFunction(),
                         {builder.CreateLoad(builder.getPtrTy(), map), bytes});
  builder.CreateStore(data, map);

  if (holdsCollection(type->Value.get())) {
    auto *count = builder.CreateZExt(
        builder.CreateLoad(builder.getInt32Ty(),
                           builder.CreateStructGEP(mapType, map, 1)),
        builder.getInt64Ty());
    emitLoopOver(count, [&](llvm::Value *index) {
      auto *value = builder.CreateGEP(pair, data, {index, builder.getInt32(1)});
      replaceWithCopy(value, type->Value.get());
    });
  }
}

void CodeGenVisitor::copyAny(llvm::Value *any) {
  auto &builder = driver->Builder;
  auto *function = builder.GetInsertBlock()->getParent();
  auto *end = llvm::BasicBlock::Create(driver->Context, "any_end", function);
  auto *value = builder.CreateLoad(anyType(), any);
  auto *kinds = builder.CreateSwitch(builder.CreateExtractValue(value, 0), end);

  const auto copyCollection = [&](AnyKind kind, const Type &type) {
    auto *block =
        llvm::BasicBlock::Create(driver->Context, "any_collection", function);
    kinds->addCase(builder.getInt32(static_cast<uint32_t>(kind)), block);
    builder.SetInsertPoint(block);
    auto *collection = fromAny(value, kind);
    auto *storage = createEntryAlloca(collection->getType(), "collection");
    builder.CreateStore(collection, storage);
    replaceWithCopy(storage, &type);
    builder.CreateStore(
        toAny(builder.CreateLoad(collection->getType(), storage), &type), any);
    builder.CreateBr(end);
  };

  const Span span;
  copyCollection(AnyKind::List,
                 TypeSlice(std::make_unique<TypeAny>(span), span));
  if (driver->Module->getFunction(MAP_LIBRARY + "::memory_used")) {
    copyCollection(AnyKind::Map,
                   TypeMap(std::make_unique<TypeString>(span),
                           std::make_unique<TypeAny>(span), span));
  }
  builder.SetInsertPoint(end);
}

llvm::Function *CodeGenVisitor::copyMemoryFunction() {
  const std::string name = "swa.copy_memory";
  if (auto *existing = driver->Module->getFunction(name)) {
    return existing;
  }

  auto &builder = driver->Builder;
  const llvm::IRBuilder<>::InsertPointGuard guard(builder);
  builder.SetCurrentDebugLocation(llvm::DebugLoc());

  auto *pointer = builder.getPtrTy();
  auto *int32 = builder.getInt32Ty();
  auto *int64 = builder.getInt64Ty();
  auto *function = llvm::Function::Create(
      llvm::FunctionType::get(pointer, {pointer, int64}, false),
      llvm::Function::InternalLinkage, name, driver->Module.get());
  auto *source = function->getArg(0);
  auto *bytes = function->getArg(1);
  const auto newBlock = [&](const std::string &label) {
    return llvm::BasicBlock::Create(driver->Context, label, function);
  };
  auto *entry = newBlock("entry");
  auto *empty = newBlock("empty");
  auto *allocate = newBlock("allocate");
  auto *noMemory = newBlock("no_memory");
  auto *copy = newBlock("copy");

  builder.SetInsertPoint(entry);
  builder.CreateCondBr(builder.CreateIsNull(bytes), empty, allocate);

  builder.SetInsertPoint(empty);
  builder.CreateRet(llvm::ConstantPointerNull::get(pointer));

  builder.SetInsertPoint(allocate);
  auto *data = builder.CreateMalloc(int64, builder.getInt8Ty(), bytes, nullptr);
  builder.CreateCondBr(builder.CreateIsNull(data), noMemory, copy);

  builder.SetInsertPoint(noMemory);
  auto &module = *driver->Module;
  builder.CreateCall(
      module.getOrInsertFunction(
          "dprintf", llvm::FunctionType::get(int32, {int32, pointer}, true)),
      {builder.getInt32(2),
       builder.CreateGlobalString("there is no memory left\n", "no_memory")});
  builder.CreateCall(
      module.getOrInsertFunction(
          "exit", llvm::FunctionType::get(builder.getVoidTy(), {int32}, false)),
      {builder.getInt32(1)});
  builder.CreateUnreachable();

  builder.SetInsertPoint(copy);
  builder.CreateMemCpy(data, llvm::MaybeAlign(), source, llvm::MaybeAlign(),
                       bytes);
  builder.CreateRet(data);
  return function;
}

void CodeGenVisitor::emitLoopOver(
    llvm::Value *count, const std::function<void(llvm::Value *)> &emitBody) {
  auto &builder = driver->Builder;
  auto *before = builder.GetInsertBlock();
  auto *function = before->getParent();
  auto *condition =
      llvm::BasicBlock::Create(driver->Context, "each_condition", function);
  auto *body = llvm::BasicBlock::Create(driver->Context, "each_body", function);
  auto *after =
      llvm::BasicBlock::Create(driver->Context, "each_after", function);

  builder.CreateBr(condition);
  builder.SetInsertPoint(condition);
  auto *index = builder.CreatePHI(builder.getInt64Ty(), 2, "each_index");
  index->addIncoming(builder.getInt64(0), before);
  builder.CreateCondBr(builder.CreateICmpULT(index, count), body, after);

  builder.SetInsertPoint(body);
  emitBody(index);
  index->addIncoming(builder.CreateAdd(index, builder.getInt64(1)),
                     builder.GetInsertBlock());
  builder.CreateBr(condition);
  builder.SetInsertPoint(after);
}
