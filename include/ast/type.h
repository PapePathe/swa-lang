#pragma once

#include <algorithm>
#include <ast/visitor.h>
#include <lexer/lexer.h>
#include <vector>

#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>

#include <cstddef>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

enum class TypeKind {
  Int,
  Int64,
  Float,
  Bool,
  Byte,
  Any,
  String,
  Error,
  Void,
  Struct,
  Pointer,
  Array,
  Slice,
  Map,
  Tuple,
  DirtyType
};

using StructTable = std::map<std::string, const StructDefExpr *>;

class Type {
public:
  Span span;
  explicit Type(Span s) : span(s) {}
  virtual ~Type() = default;
  virtual void Accept(TypeVisitor &v) = 0;
  virtual TypeKind GetKind() const = 0;
  virtual std::string GetName() const = 0;
  virtual bool IsEqual(const Type *other) const = 0;
  virtual bool HoldsCollection(const StructTable &structs) const = 0;
  virtual std::unique_ptr<Type> Clone() const = 0;
};

class TypeInt : public Type {
public:
  explicit TypeInt(Span s) : Type(s) {}
  void Accept(TypeVisitor &v) override { v.Visit(this); };
  TypeKind GetKind() const override { return TypeKind::Int; }
  std::string GetName() const override { return "Int"; };
  bool IsEqual(const Type *other) const override {
    if (other->GetKind() != TypeKind::Int) {
      return false;
    }

    return true;
  }
  bool HoldsCollection(const StructTable &structs) const override {
    return false;
  }
  std::unique_ptr<Type> Clone() const override {
    return std::move(std::make_unique<TypeInt>(span));
  };
};

class TypeInt64 : public Type {
public:
  explicit TypeInt64(Span s) : Type(s) {}
  void Accept(TypeVisitor &v) override { v.Visit(this); };
  TypeKind GetKind() const override { return TypeKind::Int64; }
  std::string GetName() const override { return "Int64"; };
  bool IsEqual(const Type *other) const override {
    if (other->GetKind() != TypeKind::Int64) {
      return false;
    }

    return true;
  }
  bool HoldsCollection(const StructTable &structs) const override {
    return false;
  }
  std::unique_ptr<Type> Clone() const override {
    return std::move(std::make_unique<TypeInt64>(span));
  };
};

class TypeFloat : public Type {
public:
  explicit TypeFloat(Span s) : Type(s) {}
  void Accept(TypeVisitor &v) override { v.Visit(this); };
  TypeKind GetKind() const override { return TypeKind::Float; }
  std::string GetName() const override { return "Float"; };
  bool IsEqual(const Type *other) const override {
    if (other->GetKind() == GetKind()) {
      return true;
    }

    return false;
  }
  bool HoldsCollection(const StructTable &structs) const override {
    return false;
  }
  std::unique_ptr<Type> Clone() const override {
    return std::move(std::make_unique<TypeFloat>(span));
  };
};

class TypeBool : public Type {
public:
  explicit TypeBool(Span s) : Type(s) {}
  void Accept(TypeVisitor &v) override { v.Visit(this); };
  TypeKind GetKind() const override { return TypeKind::Bool; }
  std::string GetName() const override { return "Bool"; };
  bool IsEqual(const Type *other) const override {
    if (GetKind() == other->GetKind()) {
      return true;
    }
    return false;
  }
  bool HoldsCollection(const StructTable &structs) const override {
    return false;
  }
  std::unique_ptr<Type> Clone() const override {
    return std::move(std::make_unique<TypeBool>(span));
  };
};

class TypeByte : public Type {

public:
  explicit TypeByte(Span s) : Type(s) {}
  void Accept(TypeVisitor &v) override { v.Visit(this); };
  TypeKind GetKind() const override { return TypeKind::Byte; }
  std::string GetName() const override { return "Byte"; };
  bool IsEqual(const Type *other) const override {
    if (GetKind() == other->GetKind()) {
      return true;
    }
    return false;
  }
  bool HoldsCollection(const StructTable &structs) const override {
    return false;
  }
  std::unique_ptr<Type> Clone() const override {
    return std::move(std::make_unique<TypeByte>(span));
  };
};

class TypeAny : public Type {
public:
  explicit TypeAny(Span s) : Type(s) {}
  void Accept(TypeVisitor &v) override { v.Visit(this); };
  TypeKind GetKind() const override { return TypeKind::Any; }
  std::string GetName() const override { return "Any"; };
  bool IsEqual(const Type *other) const override {
    return other->GetKind() == TypeKind::Any;
  }

  bool HoldsCollection(const StructTable &structs) const override {
    return true;
  }
  std::unique_ptr<Type> Clone() const override {
    return std::make_unique<TypeAny>(span);
  };
};

class TypeError : public Type {
public:
  explicit TypeError(Span s) : Type(s) {}
  void Accept(TypeVisitor &v) override { v.Visit(this); };
  TypeKind GetKind() const override { return TypeKind::Error; }
  std::string GetName() const override { return "Error"; };
  bool IsEqual(const Type *other) const override {
    return other->GetKind() == TypeKind::Error;
  }

  bool HoldsCollection(const StructTable &structs) const override {
    return false;
  }
  std::unique_ptr<Type> Clone() const override {
    return std::make_unique<TypeError>(span);
  };
};

class TypeString : public Type {
public:
  explicit TypeString(Span s) : Type(s) {}
  void Accept(TypeVisitor &v) override { v.Visit(this); };
  TypeKind GetKind() const override { return TypeKind::String; }
  std::string GetName() const override { return "String"; };
  bool IsEqual(const Type *other) const override {
    if (GetKind() == other->GetKind()) {
      return true;
    }
    return false;
  }

  bool HoldsCollection(const StructTable &structs) const override {
    return false;
  }
  std::unique_ptr<Type> Clone() const override {
    return std::move(std::make_unique<TypeString>(span));
  };
};

class TypeVoid : public Type {
public:
  explicit TypeVoid(Span s) : Type(s) {}
  void Accept(TypeVisitor &v) override { v.Visit(this); };
  TypeKind GetKind() const override { return TypeKind::Void; }
  std::string GetName() const override { return "Void"; };
  bool IsEqual(const Type *other) const override {
    if (GetKind() == other->GetKind()) {
      return true;
    }
    return false;
  }

  bool HoldsCollection(const StructTable &structs) const override {
    return false;
  }
  std::unique_ptr<Type> Clone() const override {
    return std::move(std::make_unique<TypeVoid>(span));
  };
};

class TypeDirty : public Type {
public:
  explicit TypeDirty(Span s) : Type(s) {}
  void Accept(TypeVisitor &v) override {
    throw std::runtime_error("why would you visit type dirty");
  };
  TypeKind GetKind() const override { return TypeKind::DirtyType; }
  std::string GetName() const override { return "Dirty(TypeChecking failed)"; };
  bool IsEqual(const Type *other) const override {
    if (GetKind() == other->GetKind()) {
      return true;
    }
    return false;
  }

  bool HoldsCollection(const StructTable &structs) const override {
    return false;
  }
  std::unique_ptr<Type> Clone() const override {
    return std::move(std::make_unique<TypeDirty>(span));
  };
};

class TypeStruct : public Type {
public:
  std::string Name;
  TypeStruct(std::string name, Span s) : Type(s), Name(name) {}
  void Accept(TypeVisitor &v) override { v.Visit(this); };
  TypeKind GetKind() const override { return TypeKind::Struct; }
  std::string GetName() const override { return "Struct " + Name; };
  bool IsEqual(const Type *other) const override {
    if (other->GetKind() != TypeKind::Struct) {
      return false;
    }

    return Name == static_cast<const TypeStruct *>(other)->Name;
  }

  bool HoldsCollection(const StructTable &structs) const override;
  std::unique_ptr<Type> Clone() const override {
    return std::move(std::make_unique<TypeStruct>(Name, span));
  };
};

class TypePointer : public Type {
public:
  std::unique_ptr<Type> T;
  TypePointer(std::unique_ptr<Type> t, Span s) : Type(s), T(std::move(t)) {}
  void Accept(TypeVisitor &v) override { v.Visit(this); };
  TypeKind GetKind() const override { return TypeKind::Pointer; }
  std::string GetName() const override {
    return "Pointer[" + T->GetName() + "]";
  };
  bool IsEqual(const Type *other) const override {
    if (GetKind() != other->GetKind()) {
      return false;
    }

    const auto *otherPointer = static_cast<const TypePointer *>(other);
    if (T->GetKind() == TypeKind::Void ||
        otherPointer->T->GetKind() == TypeKind::Void) {
      return true;
    }
    return T->IsEqual(otherPointer->T.get());
  }

  bool HoldsCollection(const StructTable &structs) const override {
    return false;
  }
  std::unique_ptr<Type> Clone() const override {
    return std::move(std::make_unique<TypePointer>(T->Clone(), span));
  };
};

class TypeArray : public Type {
public:
  size_t Size;
  std::unique_ptr<Type> T;
  TypeArray(size_t size, std::unique_ptr<Type> t, Span s)
      : Size(size), Type(s), T(std::move(t)) {}
  void Accept(TypeVisitor &v) override { v.Visit(this); };
  TypeKind GetKind() const override { return TypeKind::Array; }
  std::string GetName() const override {
    return "Array[" + std::to_string(Size) + " * " + T->GetName() + "]";
  };
  bool IsEqual(const Type *other) const override {
    if (GetKind() != other->GetKind()) {
      return false;
    }

    const auto *otherArray = static_cast<const TypeArray *>(other);

    if (Size != otherArray->Size) {
      return false;
    }

    return T->IsEqual(otherArray->T.get());
  }

  bool HoldsCollection(const StructTable &structs) const override {
    return T->HoldsCollection(structs);
  }
  std::unique_ptr<Type> Clone() const override {
    return std::move(std::make_unique<TypeArray>(Size, T->Clone(), span));
  };
};

class TypeTuple : public Type {
public:
  std::vector<std::unique_ptr<Type>> Types;
  TypeTuple(std::vector<std::unique_ptr<Type>> types, Span s)
      : Type(s), Types(std::move(types)) {}
  void Accept(TypeVisitor &v) override { v.Visit(this); };
  TypeKind GetKind() const override { return TypeKind::Tuple; }
  std::string GetName() const override {
    std::string name;
    for (const auto &type : Types) {
      name += (name.empty() ? "" : ", ") + type->GetName();
    }
    return "(" + name + ")";
  };
  bool IsEqual(const Type *other) const override {
    if (other->GetKind() != TypeKind::Tuple) {
      return false;
    }

    const auto &otherTypes = static_cast<const TypeTuple *>(other)->Types;
    return std::equal(Types.begin(), Types.end(), otherTypes.begin(),
                      otherTypes.end(),
                      [](const auto &left, const auto &right) {
                        return left->IsEqual(right.get());
                      });
  }

  bool HoldsCollection(const StructTable &structs) const override {
    return std::any_of(Types.begin(), Types.end(), [&](const auto &type) {
      return type->HoldsCollection(structs);
    });
  }
  std::unique_ptr<Type> Clone() const override {
    std::vector<std::unique_ptr<Type>> types;
    for (const auto &type : Types) {
      types.push_back(type->Clone());
    }
    return std::make_unique<TypeTuple>(std::move(types), span);
  };
};

class TypeSlice : public Type {
public:
  std::unique_ptr<Type> T;
  TypeSlice(std::unique_ptr<Type> t, Span s) : Type(s), T(std::move(t)) {}
  void Accept(TypeVisitor &v) override { v.Visit(this); };
  TypeKind GetKind() const override { return TypeKind::Slice; }
  std::string GetName() const override {
    return "Slice[" + T->GetName() + "]";
  };
  bool IsEqual(const Type *other) const override {
    if (GetKind() != other->GetKind()) {
      return false;
    }

    const auto *otherSlice = static_cast<const TypeSlice *>(other);
    return T->IsEqual(otherSlice->T.get());
  }
  bool HoldsCollection(const StructTable &structs) const override {
    return true;
  }
  std::unique_ptr<Type> Clone() const override {
    return std::move(std::make_unique<TypeSlice>(T->Clone(), span));
  };
};

class TypeMap : public Type {
public:
  std::unique_ptr<Type> Key;
  std::unique_ptr<Type> Value;
  TypeMap(std::unique_ptr<Type> key, std::unique_ptr<Type> value, Span s)
      : Type(s), Key(std::move(key)), Value(std::move(value)) {}
  void Accept(TypeVisitor &v) override { v.Visit(this); };
  TypeKind GetKind() const override { return TypeKind::Map; }
  std::string GetName() const override {
    return "Map[" + Key->GetName() + ", " + Value->GetName() + "]";
  };
  bool IsEqual(const Type *other) const override {
    if (other->GetKind() != TypeKind::Map) {
      return false;
    }

    const auto *otherMap = static_cast<const TypeMap *>(other);
    return Key->IsEqual(otherMap->Key.get()) &&
           Value->IsEqual(otherMap->Value.get());
  }

  bool HoldsCollection(const StructTable &structs) const override {
    return true;
  }
  std::unique_ptr<Type> Clone() const override {
    return std::make_unique<TypeMap>(Key->Clone(), Value->Clone(), span);
  };
};
