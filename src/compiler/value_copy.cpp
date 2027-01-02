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
#include <set>
#include <string>

static bool readsStoredValue(const Expr *value) {
  if (const auto *any = dynamic_cast<const ToAnyExpr *>(value)) {
    return readsStoredValue(any->Value.get());
  }
  return dynamic_cast<const FromAnyExpr *>(value) ||
         dynamic_cast<const IdExpr *>(value) ||
         dynamic_cast<const FieldAccessExpr *>(value) ||
         dynamic_cast<const Array_Access_Expr *>(value);
}

void CodeGenVisitor::ownStoredValue(llvm::Value *storage, const Expr *value) {
  if (readsStoredValue(value) && !handedOver.count(value)) {
    replaceWithCopy(storage, value->datatype.get());
  }
}

void CodeGenVisitor::ownReplacements(llvm::Value *parameter, const Type *type) {
  if (!type->HoldsCollection(driver->Structs)) {
    return;
  }
  auto *lowered = evaluate(const_cast<Type *>(type));
  auto *replacement = createEntryAlloca(lowered, "replacement");
  initializeStorage(replacement, lowered, nullptr);
  registerVariable(replacement, type);
  replacements[parameter] = replacement;
}

void CodeGenVisitor::replaceValue(llvm::Value *storage, llvm::Value *value,
                                  const Type *type) {
  auto *lowered = evaluate(const_cast<Type *>(type));
  if (type->HoldsCollection(driver->Structs)) {
    const auto replacement = replacements.find(storage);
    auto *owned =
        replacement == replacements.end() ? storage : replacement->second;
    auto *old = createExpressionStorage(lowered, "old_value");
    copyInto(old, owned, lowered);
    temporaries.push_back({old, type});
    if (owned != storage) {
      copyInto(owned, value, lowered);
    }
  }
  copyInto(storage, value, lowered);
}

static bool holdsPointer(const Type *type, const StructTable &structs,
                         std::set<std::string> &visited) {
  const auto inside = [&](const auto &part) {
    return holdsPointer(part.get(), structs, visited);
  };

  switch (type->GetKind()) {
  case TypeKind::Pointer:
    return true;
  case TypeKind::Slice:
    return inside(static_cast<const TypeSlice *>(type)->T);
  case TypeKind::Array:
    return inside(static_cast<const TypeArray *>(type)->T);
  case TypeKind::Map:
    return inside(static_cast<const TypeMap *>(type)->Value);
  case TypeKind::Struct: {
    const std::string &name = static_cast<const TypeStruct *>(type)->Name;
    if (!visited.insert(name).second) {
      return false;
    }
    const auto &fields = structs.at(name)->FieldTypes;
    return std::any_of(fields.begin(), fields.end(), inside);
  }
  default:
    return false;
  }
}

static const IdExpr *rootVariable(const Expr *value) {
  while (true) {
    if (const auto *any = dynamic_cast<const ToAnyExpr *>(value)) {
      value = any->Value.get();
    } else if (const auto *field =
                   dynamic_cast<const FieldAccessExpr *>(value)) {
      value = field->Object.get();
    } else if (const auto *element =
                   dynamic_cast<const Array_Access_Expr *>(value)) {
      value = element->Array.get();
    } else {
      return dynamic_cast<const IdExpr *>(value);
    }
  }
}

static bool runsNoCode(const Expr *value) {
  if (const auto *any = dynamic_cast<const ToAnyExpr *>(value)) {
    return runsNoCode(any->Value.get());
  }
  if (const auto *error = dynamic_cast<const ErrorExpr *>(value)) {
    return runsNoCode(error->Message.get());
  }
  if (const auto *text = dynamic_cast<const ToStringExpr *>(value)) {
    return runsNoCode(text->Value.get());
  }
  if (const auto *size = dynamic_cast<const SizeExpr *>(value)) {
    return runsNoCode(size->Value.get());
  }
  if (const auto *address = dynamic_cast<const AddressOfExpr *>(value)) {
    return runsNoCode(address->Target.get());
  }
  if (const auto *field = dynamic_cast<const FieldAccessExpr *>(value)) {
    return runsNoCode(field->Object.get());
  }
  if (const auto *element = dynamic_cast<const Array_Access_Expr *>(value)) {
    return runsNoCode(element->Array.get()) && runsNoCode(element->Index.get());
  }
  if (const auto *maths = dynamic_cast<const ArithmeticExpr *>(value)) {
    return runsNoCode(maths->Left.get()) && runsNoCode(maths->Right.get());
  }
  return dynamic_cast<const IdExpr *>(value) ||
         dynamic_cast<const ZeroExpr *>(value) ||
         dynamic_cast<const NumberExpr *>(value) ||
         dynamic_cast<const FloatExpr *>(value) ||
         dynamic_cast<const BoolExpr *>(value) ||
         dynamic_cast<const ByteExpr *>(value) ||
         dynamic_cast<const StrExpr *>(value);
}

static bool holdsCollections(const Type *list, const StructTable &structs) {
  if (const auto *slice = dynamic_cast<const TypeSlice *>(list)) {
    return slice->T->HoldsCollection(structs);
  }
  const auto *array = dynamic_cast<const TypeArray *>(list);
  return array && array->T->HoldsCollection(structs);
}

bool CodeGenVisitor::callCanChange(const CallExpr *call,
                                   size_t position) const {
  const auto *variable = rootVariable(call->Args[position].get());
  if (variable && llvm::isa_and_nonnull<llvm::GlobalVariable>(
                      driver->currentSymbols->lookup(variable->Name))) {
    return true;
  }
  for (size_t i = 0; i < call->Args.size(); ++i) {
    std::set<std::string> visited;
    const auto *other = call->Args[i].get();
    const auto *otherVariable = rootVariable(other);
    const bool sharesItems =
        i != position && variable && otherVariable &&
        variable->Name == otherVariable->Name &&
        holdsCollections(other->datatype.get(), driver->Structs);
    if (sharesItems ||
        holdsPointer(other->datatype.get(), driver->Structs, visited) ||
        (i > position && !runsNoCode(other))) {
      return true;
    }
  }
  return false;
}

llvm::Value *CodeGenVisitor::copyArgument(llvm::Value *value,
                                          const Expr *argument) {
  const auto kind = argument->datatype->GetKind();
  if (kind != TypeKind::Slice && kind != TypeKind::Map &&
      kind != TypeKind::Any) {
    return value;
  }
  if (!readsStoredValue(argument)) {
    return value;
  }
  auto *storage = createEntryAlloca(value->getType(), "argument");
  driver->Builder.CreateStore(value, storage);
  replaceWithCopy(storage, argument->datatype.get());
  ownTemporary(storage, argument);
  return driver->Builder.CreateLoad(value->getType(), storage);
}

void CodeGenVisitor::markStored(const Expr *value) {
  while (const auto *any = dynamic_cast<const ToAnyExpr *>(value)) {
    value = any->Value.get();
  }
  storedValues.insert(value);
}

void CodeGenVisitor::ownTemporary(llvm::Value *storage, const Expr *value) {
  const Type *type = value->datatype.get();
  if (type->HoldsCollection(driver->Structs) && !storedValues.count(value)) {
    temporaries.push_back({storage, type});
  }
}

void CodeGenVisitor::freeTemporaries(size_t first) {
  while (temporaries.size() > first) {
    const Temporary temporary = temporaries.back();
    temporaries.pop_back();
    freeCollections(temporary.storage, temporary.type);
  }
}

void CodeGenVisitor::handOver(const Expr *returned) {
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
        movedVariables.insert(storage).second) {
      handedOver.insert(value);
    }
  };

  if (const auto *tuple = dynamic_cast<const TupleExpr *>(returned)) {
    if (!std::all_of(
            tuple->Values.begin(), tuple->Values.end(),
            [](const auto &value) { return runsNoCode(value.get()); })) {
      return;
    }
    for (const auto &value : tuple->Values) {
      add(value.get());
    }
  } else {
    add(returned);
  }
}

void CodeGenVisitor::replaceWithCopy(llvm::Value *storage, const Type *type) {
  applyToCollections(CollectionAction::Copy, storage, type);
}

void CodeGenVisitor::freeCollections(llvm::Value *storage, const Type *type) {
  applyToCollections(CollectionAction::Free, storage, type);
}

void CodeGenVisitor::applyToCollections(CollectionAction action,
                                        llvm::Value *storage,
                                        const Type *type) {
  if (type->HoldsCollection(driver->Structs)) {
    driver->Builder.CreateCall(collectionFunction(action, type), {storage});
  }
}

llvm::Function *CodeGenVisitor::collectionFunction(CollectionAction action,
                                                   const Type *type) {
  const std::string name =
      (action == CollectionAction::Copy ? "swa.copy." : "swa.free.") +
      type->GetName();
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
  visitCollections(action, function->getArg(0), type);
  builder.CreateRetVoid();
  return function;
}

void CodeGenVisitor::visitCollections(CollectionAction action,
                                      llvm::Value *storage, const Type *type) {
  auto &builder = driver->Builder;
  auto *lowered = evaluate(const_cast<Type *>(type));
  const auto visitField = [&](unsigned index, const Type *field) {
    applyToCollections(action, builder.CreateStructGEP(lowered, storage, index),
                       field);
  };

  switch (type->GetKind()) {
  case TypeKind::Slice: {
    const auto *element = static_cast<const TypeSlice *>(type)->T.get();
    if (action == CollectionAction::Copy) {
      copyList(storage, element);
    } else {
      freeList(storage, element);
    }
    return;
  }
  case TypeKind::Map: {
    const auto *map = static_cast<const TypeMap *>(type);
    if (action == CollectionAction::Copy) {
      copyMap(storage, map);
    } else {
      freeMap(storage, map);
    }
    return;
  }
  case TypeKind::Any:
    visitAny(action, storage);
    return;
  case TypeKind::Array: {
    const auto *array = static_cast<const TypeArray *>(type);
    emitLoop(array->Size, 1, [&](llvm::Value *index) {
      applyToCollections(
          action,
          builder.CreateGEP(lowered, storage, {builder.getInt64(0), index}),
          array->T.get());
    });
    return;
  }
  case TypeKind::Tuple: {
    const auto &types = static_cast<const TypeTuple *>(type)->Types;
    for (unsigned i = 0; i < types.size(); ++i) {
      visitField(i, types[i].get());
    }
    return;
  }
  case TypeKind::Struct: {
    const auto &fields =
        driver->Structs.at(static_cast<const TypeStruct *>(type)->Name)
            ->FieldTypes;
    for (unsigned i = 0; i < fields.size(); ++i) {
      visitField(i, fields[i].get());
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
  auto *count = collectionSize(list);
  auto *bytes =
      builder.CreateMul(count, builder.getInt64(driver->GetTypeSize(type)));
  auto *data =
      builder.CreateCall(libraryFunction(MEMORY_LIBRARY, "copy_or_stop"),
                         {builder.CreateLoad(builder.getPtrTy(), list), bytes});
  builder.CreateStore(data, list);

  if (element->HoldsCollection(driver->Structs)) {
    emitLoopOver(count, [&](llvm::Value *index) {
      replaceWithCopy(builder.CreateGEP(type, data, index), element);
    });
  }
}

void CodeGenVisitor::copyMap(llvm::Value *map, const TypeMap *type) {
  auto &builder = driver->Builder;
  auto *bytes = builder.CreateZExt(
      builder.CreateCall(libraryFunction(MAP_LIBRARY, "memory_used"),
                         {map, mapShape(type)}),
      builder.getInt64Ty());
  auto *data =
      builder.CreateCall(libraryFunction(MEMORY_LIBRARY, "copy_or_stop"),
                         {builder.CreateLoad(builder.getPtrTy(), map), bytes});
  builder.CreateStore(data, map);

  if (type->Value->HoldsCollection(driver->Structs)) {
    auto *pair = pairType(type);
    emitLoopOver(collectionSize(map), [&](llvm::Value *index) {
      auto *value = builder.CreateGEP(pair, data, {index, builder.getInt32(1)});
      replaceWithCopy(value, type->Value.get());
    });
  }
}

void CodeGenVisitor::freeList(llvm::Value *list, const Type *element) {
  auto &builder = driver->Builder;
  auto *data = builder.CreateLoad(builder.getPtrTy(), list);
  if (element->HoldsCollection(driver->Structs)) {
    auto *type = evaluate(const_cast<Type *>(element));
    emitLoopOver(collectionSize(list), [&](llvm::Value *index) {
      freeCollections(builder.CreateGEP(type, data, index), element);
    });
  }
  builder.CreateFree(data);
}

void CodeGenVisitor::freeMap(llvm::Value *map, const TypeMap *type) {
  auto &builder = driver->Builder;
  auto *data = builder.CreateLoad(builder.getPtrTy(), map);
  if (type->Value->HoldsCollection(driver->Structs)) {
    auto *pair = pairType(type);
    emitLoopOver(collectionSize(map), [&](llvm::Value *index) {
      freeCollections(
          builder.CreateGEP(pair, data, {index, builder.getInt32(1)}),
          type->Value.get());
    });
  }
  builder.CreateFree(data);
}

llvm::Value *CodeGenVisitor::collectionSize(llvm::Value *collection) {
  auto &builder = driver->Builder;
  auto *type = llvm::StructType::get(builder.getPtrTy(), builder.getInt32Ty());
  return builder.CreateZExt(
      builder.CreateLoad(builder.getInt32Ty(),
                         builder.CreateStructGEP(type, collection, 1)),
      builder.getInt64Ty());
}

llvm::StructType *CodeGenVisitor::pairType(const TypeMap *map) {
  return llvm::StructType::get(
      driver->Context, {evaluate(map->Key.get()), evaluate(map->Value.get())});
}

void CodeGenVisitor::visitAny(CollectionAction action, llvm::Value *any) {
  auto &builder = driver->Builder;
  auto *function = builder.GetInsertBlock()->getParent();
  auto *end = llvm::BasicBlock::Create(driver->Context, "any_end", function);
  auto *value = builder.CreateLoad(anyType(), any);
  auto *kinds = builder.CreateSwitch(builder.CreateExtractValue(value, 0), end);

  const auto visitKind = [&](AnyKind kind, const Type &type) {
    auto *block =
        llvm::BasicBlock::Create(driver->Context, "any_collection", function);
    kinds->addCase(builder.getInt32(static_cast<uint32_t>(kind)), block);
    builder.SetInsertPoint(block);
    auto *collection = fromAny(value, kind);
    auto *storage = createEntryAlloca(collection->getType(), "collection");
    builder.CreateStore(collection, storage);
    applyToCollections(action, storage, &type);
    if (action == CollectionAction::Copy) {
      builder.CreateStore(
          toAny(builder.CreateLoad(collection->getType(), storage), &type),
          any);
    }
    builder.CreateBr(end);
  };

  const Span span;
  visitKind(AnyKind::List, TypeSlice(std::make_unique<TypeAny>(span), span));
  if (driver->Module->getFunction(MAP_LIBRARY + "::memory_used")) {
    visitKind(AnyKind::Map, TypeMap(std::make_unique<TypeString>(span),
                                    std::make_unique<TypeAny>(span), span));
  }
  builder.SetInsertPoint(end);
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
