#include <compiler/debuginfo.h>

#include <llvm/BinaryFormat/Dwarf.h>
#include <llvm/IR/DebugInfoMetadata.h>

#include <algorithm>
#include <filesystem>

DebugInfoEmitter::DebugInfoEmitter(llvm::Module &module,
                                   const SourceManager &sources)
    : module(module), sources(sources), builder(module) {
  module.addModuleFlag(llvm::Module::Warning, "Debug Info Version",
                       llvm::DEBUG_METADATA_VERSION);
  module.addModuleFlag(llvm::Module::Warning, "Dwarf Version", 5);
  compileUnit = builder.createCompileUnit(
      llvm::dwarf::DW_LANG_C, file({}), "swa", false, "", 0, "",
      llvm::DICompileUnit::FullDebug, 0, true, false,
      llvm::DICompileUnit::DebugNameTableKind::None);
}

void DebugInfoEmitter::addStruct(const StructDefExpr *definition) {
  structs[definition->Name] = definition;
}

llvm::DIFile *DebugInfoEmitter::file(Location location) {
  const std::string &name = sources.getName(location);
  auto found = files.find(name);
  if (found != files.end()) {
    return found->second;
  }

  std::filesystem::path path(name);
  std::error_code error;
  auto absolute = std::filesystem::absolute(path, error);
  std::string directory =
      error ? std::string(".") : absolute.parent_path().string();
  auto *created = builder.createFile(path.filename().string(), directory);
  files[name] = created;
  return created;
}

unsigned DebugInfoEmitter::line(Location location) const {
  return sources.getLineCol(location).line;
}

unsigned DebugInfoEmitter::column(Location location) const {
  return sources.getLineCol(location).col;
}

llvm::DIType *DebugInfoEmitter::type(const Type *swaType) {
  const std::string key = swaType->GetName();
  auto found = types.find(key);
  if (found != types.end()) {
    return found->second;
  }

  llvm::DIType *created = nullptr;
  const unsigned pointerBits = module.getDataLayout().getPointerSizeInBits();
  switch (swaType->GetKind()) {
  case TypeKind::Int:
    created = builder.createBasicType("int", 32, llvm::dwarf::DW_ATE_signed);
    break;
  case TypeKind::Int64:
    created = builder.createBasicType("int64", 64, llvm::dwarf::DW_ATE_signed);
    break;
  case TypeKind::Float:
    created = builder.createBasicType("float", 32, llvm::dwarf::DW_ATE_float);
    break;
  case TypeKind::Bool:
    created = builder.createBasicType("bool", 8, llvm::dwarf::DW_ATE_boolean);
    break;
  case TypeKind::Byte:
    created =
        builder.createBasicType("byte", 8, llvm::dwarf::DW_ATE_unsigned_char);
    break;
  case TypeKind::String: {
    TypeByte byte(swaType->span);
    created = builder.createPointerType(type(&byte), pointerBits, 0,
                                        std::nullopt, "string");
    break;
  }
  case TypeKind::Error: {
    TypeByte byte(swaType->span);
    created = builder.createPointerType(type(&byte), pointerBits, 0,
                                        std::nullopt, "error");
    break;
  }
  case TypeKind::Pointer: {
    const Type *pointee = static_cast<const TypePointer *>(swaType)->T.get();
    llvm::DIType *pointeeType =
        pointee->GetKind() == TypeKind::Void ? nullptr : type(pointee);
    created = builder.createPointerType(pointeeType, pointerBits);
    break;
  }
  case TypeKind::Slice:
  case TypeKind::Map: {
    TypeInt size(swaType->span);
    auto member = [&](const char *name, llvm::DIType *memberType,
                      uint64_t offset) {
      return builder.createMemberType(compileUnit, name, nullptr, 0,
                                      memberType->getSizeInBits(), 0, offset,
                                      llvm::DINode::FlagZero, memberType);
    };
    llvm::DIType *element = nullptr;
    if (swaType->GetKind() == TypeKind::Slice) {
      element = type(static_cast<const TypeSlice *>(swaType)->T.get());
    } else {
      const auto *map = static_cast<const TypeMap *>(swaType);
      element = pairType(map->Key.get(), map->Value.get());
    }
    created = builder.createStructType(
        compileUnit, key, nullptr, 0, 2 * pointerBits, 0,
        llvm::DINode::FlagZero, nullptr,
        builder.getOrCreateArray(
            {member("data", builder.createPointerType(element, pointerBits), 0),
             member("size", type(&size), pointerBits)}));
    break;
  }
  case TypeKind::Any: {
    const uint64_t halfWord = pointerBits / 2;
    auto *number = builder.createBasicType("int", halfWord,
                                           llvm::dwarf::DW_ATE_signed);
    auto *data = builder.createBasicType("data", pointerBits,
                                         llvm::dwarf::DW_ATE_unsigned);
    auto member = [&](const char *name, llvm::DIType *memberType,
                      uint64_t offset) {
      return builder.createMemberType(compileUnit, name, nullptr, 0,
                                      memberType->getSizeInBits(), 0, offset,
                                      llvm::DINode::FlagZero, memberType);
    };
    created = builder.createStructType(
        compileUnit, "any", nullptr, 0, 2 * pointerBits, 0,
        llvm::DINode::FlagZero, nullptr,
        builder.getOrCreateArray({member("kind", number, 0),
                                  member("size", number, halfWord),
                                  member("data", data, pointerBits)}));
    break;
  }
  case TypeKind::Tuple:
    created = builder.createUnspecifiedType(key);
    break;
  case TypeKind::Array: {
    const auto *array = static_cast<const TypeArray *>(swaType);
    llvm::DIType *element = type(array->T.get());
    llvm::Metadata *range = builder.getOrCreateSubrange(0, array->Size);
    created =
        builder.createArrayType(array->Size * element->getSizeInBits(), 0,
                                element, builder.getOrCreateArray({range}));
    break;
  }
  case TypeKind::Struct:
    return structType(static_cast<const TypeStruct *>(swaType));
  case TypeKind::Void:
  case TypeKind::DirtyType:
    return nullptr;
  }

  types[key] = created;
  return created;
}

uint64_t DebugInfoEmitter::alignment(const Type *swaType) const {
  switch (swaType->GetKind()) {
  case TypeKind::Bool:
  case TypeKind::Byte:
    return 8;
  case TypeKind::Int:
  case TypeKind::Float:
    return 32;
  case TypeKind::Array:
    return alignment(static_cast<const TypeArray *>(swaType)->T.get());
  case TypeKind::Struct: {
    auto *layout = llvm::StructType::getTypeByName(
        module.getContext(), static_cast<const TypeStruct *>(swaType)->Name);
    return module.getDataLayout().getABITypeAlign(layout).value() * 8;
  }
  default:
    return module.getDataLayout().getPointerSizeInBits();
  }
}

llvm::DIType *DebugInfoEmitter::pairType(const Type *key, const Type *value) {
  llvm::DIType *keyType = type(key);
  llvm::DIType *valueType = type(value);
  if (!valueType || valueType->getSizeInBits() == 0) {
    return nullptr;
  }

  const uint64_t valueAlignment = alignment(value);
  const uint64_t valueOffset =
      llvm::alignTo(keyType->getSizeInBits(), valueAlignment);
  const uint64_t size = llvm::alignTo(valueOffset + valueType->getSizeInBits(),
                                      std::max(alignment(key), valueAlignment));
  auto member = [&](const char *name, llvm::DIType *memberType,
                    uint64_t offset) {
    return builder.createMemberType(compileUnit, name, nullptr, 0,
                                    memberType->getSizeInBits(), 0, offset,
                                    llvm::DINode::FlagZero, memberType);
  };
  return builder.createStructType(
      compileUnit, "pair", nullptr, 0, size, 0, llvm::DINode::FlagZero, nullptr,
      builder.getOrCreateArray({member("key", keyType, 0),
                                member("value", valueType, valueOffset)}));
}

llvm::DIType *DebugInfoEmitter::structType(const TypeStruct *swaType) {
  const std::string key = swaType->GetName();
  auto definition = structs.find(swaType->Name);
  auto *layout =
      llvm::StructType::getTypeByName(module.getContext(), swaType->Name);
  if (definition == structs.end() || !layout || layout->isOpaque()) {
    return nullptr;
  }

  const StructDefExpr *def = definition->second;
  llvm::DIFile *defFile = file(def->span.start);
  const unsigned defLine = line(def->span.start);
  const auto &dataLayout = module.getDataLayout();
  const auto *structLayout = dataLayout.getStructLayout(layout);

  auto *forward = builder.createReplaceableCompositeType(
      llvm::dwarf::DW_TAG_structure_type, swaType->Name, compileUnit, defFile,
      defLine);
  types[key] = forward;

  std::vector<llvm::Metadata *> members;
  for (size_t i = 0; i < def->FieldNames.size(); ++i) {
    llvm::DIType *fieldType = type(def->FieldTypes[i].get());
    members.push_back(builder.createMemberType(
        forward, def->FieldNames[i], defFile, defLine,
        dataLayout.getTypeAllocSizeInBits(layout->getElementType(i)), 0,
        structLayout->getElementOffsetInBits(i), llvm::DINode::FlagZero,
        fieldType));
  }

  auto *complete = builder.createStructType(
      compileUnit, swaType->Name, defFile, defLine,
      structLayout->getSizeInBits(), structLayout->getAlignment().value() * 8,
      llvm::DINode::FlagZero, nullptr, builder.getOrCreateArray(members));
  types[key] = complete;
  builder.replaceTemporary(llvm::TempMDNode(forward), complete);
  return complete;
}

llvm::DISubroutineType *DebugInfoEmitter::functionType(const ProtoExpr *proto) {
  std::vector<llvm::Metadata *> signature = {nullptr};
  if (proto) {
    signature = {type(proto->Ret.get())};
    for (const auto &argType : proto->ArgsTypes) {
      signature.push_back(type(argType.get()));
    }
  }
  return builder.createSubroutineType(builder.getOrCreateTypeArray(signature));
}

void DebugInfoEmitter::beginFunction(llvm::Function *function,
                                     const std::string &name,
                                     const ProtoExpr *proto, Span span) {
  llvm::DIFile *functionFile = file(span.start);
  const unsigned functionLine = line(span.start);
  auto *subprogram = builder.createFunction(
      functionFile, name, "", functionFile, functionLine, functionType(proto),
      functionLine, llvm::DINode::FlagPrototyped,
      llvm::DISubprogram::SPFlagDefinition);
  function->setSubprogram(subprogram);
  function->addFnAttr("frame-pointer", "all");
  scope = subprogram;
}

void DebugInfoEmitter::endFunction(llvm::IRBuilder<> &irBuilder) {
  scope = nullptr;
  irBuilder.SetCurrentDebugLocation(llvm::DebugLoc());
}

llvm::DIScope *DebugInfoEmitter::beginBlock(Span span) {
  llvm::DIScope *previous = scope;
  if (scope) {
    scope = builder.createLexicalBlock(scope, file(span.start),
                                       line(span.start), column(span.start));
  }
  return previous;
}

void DebugInfoEmitter::endBlock(llvm::DIScope *previous) { scope = previous; }

void DebugInfoEmitter::setLocation(llvm::IRBuilder<> &irBuilder, Span span) {
  setLocation(irBuilder, span.start);
}

void DebugInfoEmitter::setLocation(llvm::IRBuilder<> &irBuilder,
                                   Location location) {
  if (!scope) {
    irBuilder.SetCurrentDebugLocation(llvm::DebugLoc());
    return;
  }
  irBuilder.SetCurrentDebugLocation(llvm::DILocation::get(
      module.getContext(), line(location), column(location), scope));
}

void DebugInfoEmitter::declareParameter(llvm::Value *storage,
                                        const std::string &name,
                                        unsigned number, const Type *swaType,
                                        Span span, llvm::BasicBlock *block) {
  if (!scope) {
    return;
  }
  auto *variable =
      builder.createParameterVariable(scope, name, number, file(span.start),
                                      line(span.start), type(swaType), true);
  builder.insertDeclare(storage, variable, builder.createExpression(),
                        llvm::DILocation::get(module.getContext(),
                                              line(span.start),
                                              column(span.start), scope),
                        block);
}

void DebugInfoEmitter::declareLocal(llvm::Value *storage,
                                    const std::string &name,
                                    const Type *swaType, Span span,
                                    llvm::BasicBlock *block) {
  if (!scope) {
    return;
  }
  auto *variable = builder.createAutoVariable(
      scope, name, file(span.start), line(span.start), type(swaType), true);
  builder.insertDeclare(storage, variable, builder.createExpression(),
                        llvm::DILocation::get(module.getContext(),
                                              line(span.start),
                                              column(span.start), scope),
                        block);
}

void DebugInfoEmitter::declareGlobal(llvm::GlobalVariable *global,
                                     const std::string &name,
                                     const Type *swaType, Span span) {
  auto *expression = builder.createGlobalVariableExpression(
      compileUnit, name, "", file(span.start), line(span.start), type(swaType),
      false);
  global->addDebugInfo(expression);
}

void DebugInfoEmitter::finalize() { builder.finalize(); }
