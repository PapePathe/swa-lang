#pragma once

#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/Instructions.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/Value.h>
#include <llvm/Support/Casting.h>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <ast/expr.h>
#include <ast/type.h>
#include <lexer/lexer.h>

class NumberExpr : public Expr {
public:
  int64_t Value;
  bool IsInt64 = false;
  NumberExpr(int64_t value, Span s) : Value(value), Expr(s) {}

  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class StructDefExpr : public Expr {
public:
  std::string Name = "";
  std::vector<std::string> FieldNames = {};
  std::vector<std::unique_ptr<Type>> FieldTypes = {};
  StructDefExpr(std::string n, std::vector<std::string> fnames,
                std::vector<std::unique_ptr<Type>> ftypes, Span s)
      : Name(std::move(n)), FieldTypes(std::move(ftypes)),
        FieldNames(std::move(fnames)), Expr(s) {}

  std::optional<size_t> FindField(const std::string &name) const {
    auto found = std::find(FieldNames.begin(), FieldNames.end(), name);
    if (found == FieldNames.end()) {
      return std::nullopt;
    }
    return found - FieldNames.begin();
  }

  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class IdExpr : public Expr {
public:
  std::string Name = "";
  bool Constant = false;
  IdExpr(std::string n, Span s) : Name(std::move(n)), Expr(s) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class PrintExpr : public Expr {
public:
  std::vector<std::unique_ptr<Expr>> Values = {};
  PrintExpr(std::vector<std::unique_ptr<Expr>> values, Span s)
      : Values(std::move(values)), Expr(s) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class Formatted_Print_Expr : public Expr {
public:
  std::vector<std::unique_ptr<Expr>> Values;
  Formatted_Print_Expr(std::vector<std::unique_ptr<Expr>> values, Span s)
      : Values(std::move(values)), Expr(s) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class BlockExpr : public Expr {
public:
  std::vector<std::unique_ptr<Expr>> Exprs;
  BlockExpr(std::vector<std::unique_ptr<Expr>> exprs, Span s)
      : Exprs(std::move(exprs)), Expr(s) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class DivExpr : public Expr {
public:
  std::unique_ptr<Expr> Left;
  std::unique_ptr<Expr> Right;
  DivExpr(std::unique_ptr<Expr> left, std::unique_ptr<Expr> right, Span s)
      : Left(std::move(left)), Right(std::move(right)), Expr(s) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class EqExpr : public Expr {
public:
  std::unique_ptr<Expr> Left;
  std::unique_ptr<Expr> Right;
  EqExpr(std::unique_ptr<Expr> left, std::unique_ptr<Expr> right, Span s)
      : Left(std::move(left)), Right(std::move(right)), Expr(s) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class NotEqExpr : public Expr {
public:
  std::unique_ptr<Expr> Left;
  std::unique_ptr<Expr> Right;
  NotEqExpr(std::unique_ptr<Expr> left, std::unique_ptr<Expr> right, Span s)
      : Left(std::move(left)), Right(std::move(right)), Expr(s) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class MulExpr : public Expr {
public:
  std::unique_ptr<Expr> Left;
  std::unique_ptr<Expr> Right;
  MulExpr(std::unique_ptr<Expr> left, std::unique_ptr<Expr> right, Span s)
      : Left(std::move(left)), Right(std::move(right)), Expr(s) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class SubExpr : public Expr {
public:
  std::unique_ptr<Expr> Left;
  std::unique_ptr<Expr> Right;
  SubExpr(std::unique_ptr<Expr> left, std::unique_ptr<Expr> right, Span s)
      : Left(std::move(left)), Right(std::move(right)), Expr(s) {}

  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class AddExpr : public Expr {
public:
  std::unique_ptr<Expr> Left;
  std::unique_ptr<Expr> Right;
  AddExpr(std::unique_ptr<Expr> left, std::unique_ptr<Expr> right, Span s)
      : Left(std::move(left)), Right(std::move(right)), Expr(s) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class GTExpr : public Expr {
public:
  std::unique_ptr<Expr> Left;
  std::unique_ptr<Expr> Right;
  GTExpr(std::unique_ptr<Expr> left, std::unique_ptr<Expr> right, Span s)
      : Left(std::move(left)), Right(std::move(right)), Expr(s) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class GTEExpr : public Expr {
public:
  std::unique_ptr<Expr> Left;
  std::unique_ptr<Expr> Right;
  GTEExpr(std::unique_ptr<Expr> left, std::unique_ptr<Expr> right, Span s)
      : Left(std::move(left)), Right(std::move(right)), Expr(s) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class LTExpr : public Expr {
public:
  std::unique_ptr<Expr> Left;
  std::unique_ptr<Expr> Right;
  LTExpr(std::unique_ptr<Expr> left, std::unique_ptr<Expr> right, Span s)
      : Left(std::move(left)), Right(std::move(right)), Expr(s) {
    this->span = s;
  }
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class LTEExpr : public Expr {
public:
  std::unique_ptr<Expr> Left;
  std::unique_ptr<Expr> Right;
  LTEExpr(std::unique_ptr<Expr> left, std::unique_ptr<Expr> right, Span s)
      : Left(std::move(left)), Right(std::move(right)), Expr(s) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class IfExpr : public Expr {
public:
  std::unique_ptr<Expr> Cond;
  std::unique_ptr<BlockExpr> Success;
  std::unique_ptr<BlockExpr> Failure;
  IfExpr(std::unique_ptr<Expr> cond, std::unique_ptr<BlockExpr> success,
         std::unique_ptr<BlockExpr> failure, Span s)
      : Cond(std::move(cond)), Success(std::move(success)),
        Failure(std::move(failure)), Expr(s) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class ZeroExpr : public Expr {
public:
  explicit ZeroExpr(Span s) : Expr(s) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class ByteExpr : public Expr {
public:
  unsigned char Value;
  ByteExpr(unsigned char value, Span s) : Expr(s), Value(value) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class ToAnyExpr : public Expr {
public:
  std::unique_ptr<Expr> Value;
  explicit ToAnyExpr(std::unique_ptr<Expr> value)
      : Expr(value->span), Value(std::move(value)) {
    datatype = std::make_unique<TypeAny>(span);
  }
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class FromAnyExpr : public Expr {
public:
  std::unique_ptr<Expr> Value;
  std::unique_ptr<Type> T;
  FromAnyExpr(std::unique_ptr<Expr> value, std::unique_ptr<Type> type)
      : Expr(value->span), Value(std::move(value)), T(std::move(type)) {
    std::vector<std::unique_ptr<Type>> types;
    types.push_back(T->Clone());
    types.push_back(std::make_unique<TypeError>(span));
    datatype = std::make_unique<TypeTuple>(std::move(types), span);
  }
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class SizeExpr : public Expr {
public:
  std::unique_ptr<Expr> Value;
  SizeExpr(std::unique_ptr<Expr> value, Span s)
      : Expr(s), Value(std::move(value)) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class ErrorExpr : public Expr {
public:
  std::unique_ptr<Expr> Message;
  ErrorExpr(std::unique_ptr<Expr> message, Span s)
      : Expr(s), Message(std::move(message)) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class ToStringExpr : public Expr {
public:
  std::unique_ptr<Expr> Value;
  ToStringExpr(std::unique_ptr<Expr> value, Span s)
      : Expr(s), Value(std::move(value)) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class AddressOfExpr : public Expr {
public:
  std::unique_ptr<Expr> Target;
  AddressOfExpr(std::unique_ptr<Expr> target, Span s)
      : Target(std::move(target)), Expr(s) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class FieldAccessExpr : public Expr {
public:
  std::unique_ptr<Expr> Object;
  std::string Field;
  Span FieldSpan;
  FieldAccessExpr(std::unique_ptr<Expr> object, std::string field,
                  Span fieldSpan, Span s)
      : Expr(s), Object(std::move(object)), Field(std::move(field)),
        FieldSpan(fieldSpan) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

struct FieldValue {
  std::string Name;
  Span NameSpan;
  std::unique_ptr<Expr> Value;
};

class StructLiteralExpr : public Expr {
public:
  std::string Name;
  std::vector<FieldValue> Fields;
  StructLiteralExpr(std::string name, std::vector<FieldValue> fields, Span s)
      : Expr(s), Name(std::move(name)), Fields(std::move(fields)) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class WhileExpr : public Expr {
public:
  std::unique_ptr<Expr> Cond;
  std::unique_ptr<BlockExpr> Body;
  WhileExpr(std::unique_ptr<Expr> cond, std::unique_ptr<BlockExpr> body, Span s)
      : Cond(std::move(cond)), Body(std::move(body)), Expr(s) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class BreakExpr : public Expr {
public:
  explicit BreakExpr(Span s) : Expr(s) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class ContinueExpr : public Expr {
public:
  explicit ContinueExpr(Span s) : Expr(s) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class AssignExpr : public Expr {
public:
  std::unique_ptr<Expr> Target;
  std::unique_ptr<Expr> Value;
  AssignExpr(std::unique_ptr<Expr> target, std::unique_ptr<Expr> value, Span s)
      : Target(std::move(target)), Value(std::move(value)), Expr(s) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class MultiAssignExpr : public Expr {
public:
  std::vector<std::unique_ptr<Expr>> Targets;
  std::unique_ptr<Expr> Value;
  MultiAssignExpr(std::vector<std::unique_ptr<Expr>> targets,
                  std::unique_ptr<Expr> value, Span s)
      : Targets(std::move(targets)), Value(std::move(value)), Expr(s) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class ProtoExpr : public Expr {
public:
  std::string Name;
  std::vector<std::string> Args;
  std::vector<std::unique_ptr<Type>> ArgsTypes;
  std::unique_ptr<Type> Ret;

  ProtoExpr(std::string name, std::vector<std::string> args,
            std::vector<std::unique_ptr<Type>> argsTypes,
            std::unique_ptr<Type> ret, Span s)
      : Name(std::move(name)), Args(std::move(args)),
        ArgsTypes(std::move(argsTypes)), Ret(std::move(ret)), Expr(s) {}

  const std::string &getName() const { return Name; }

  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class DepExpr : public Expr {
public:
  std::string Library;
  Span LibrarySpan;
  std::vector<std::unique_ptr<ProtoExpr>> Functions;
  DepExpr(std::string library, Span librarySpan,
          std::vector<std::unique_ptr<ProtoExpr>> functions, Span s)
      : Library(std::move(library)), LibrarySpan(librarySpan),
        Functions(std::move(functions)), Expr(s) {}

  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class FuncExpr : public Expr {
public:
  std::unique_ptr<ProtoExpr> Proto;
  std::unique_ptr<BlockExpr> Body;
  std::string Module = "";
  FuncExpr(std::unique_ptr<ProtoExpr> p, std::unique_ptr<BlockExpr> b, Span s)
      : Proto(std::move(p)), Body(std::move(b)), Expr(s) {}

  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class MainExpr : public Expr {
public:
  std::unique_ptr<BlockExpr> Body = {};
  std::unique_ptr<ProtoExpr> Proto = {};
  MainExpr(std::unique_ptr<BlockExpr> b, Span s)
      : Body(std::move(b)), Expr(s) {}

  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class DeclarationExpr : public Expr {
public:
  std::string Name;
  std::unique_ptr<Type> T;
  std::unique_ptr<Expr> Value;
  std::string Module = "";
  bool Constant = false;
  DeclarationExpr(std::string name, std::unique_ptr<Expr> value,
                  std::unique_ptr<Type> typ, Span s)
      : Name(std::move(name)), Value(std::move(value)), T(std::move(typ)),
        Expr(s) {}

  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class MultiDeclarationExpr : public Expr {
public:
  std::vector<std::unique_ptr<DeclarationExpr>> Variables;
  std::unique_ptr<Expr> Value;
  MultiDeclarationExpr(std::vector<std::unique_ptr<DeclarationExpr>> variables,
                       std::unique_ptr<Expr> value, Span s)
      : Variables(std::move(variables)), Value(std::move(value)), Expr(s) {}

  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class StrExpr : public Expr {
public:
  std::string Name;
  StrExpr(std::string n, Span s) : Name(std::move(n)), Expr(s) {}

  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class UnaryMinusExpr : public Expr {
public:
  std::unique_ptr<Expr> Right = {};
  UnaryMinusExpr(std::unique_ptr<Expr> right, Span s)
      : Right(std::move(right)), Expr(s) {}

  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class UnaryNotExpr : public Expr {
public:
  std::unique_ptr<Expr> Right;
  UnaryNotExpr(std::unique_ptr<Expr> right, Span s)
      : Right(std::move(right)), Expr(s) {}

  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class TupleExpr : public Expr {
public:
  std::vector<std::unique_ptr<Expr>> Values;
  TupleExpr(std::vector<std::unique_ptr<Expr>> values, Span s)
      : Values(std::move(values)), Expr(s) {}

  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class ReturnExpr : public Expr {
public:
  std::unique_ptr<Expr> Value;
  ReturnExpr(std::unique_ptr<Expr> value, Span s)
      : Value(std::move(value)), Expr(s) {}

  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class BoolExpr : public Expr {
public:
  bool Value;
  BoolExpr(bool value, Span s) : Value(value), Expr(s) {}

  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class CallExpr : public Expr {
public:
  std::unique_ptr<Expr> Callee;
  std::vector<std::unique_ptr<Expr>> Args;

  CallExpr(std::unique_ptr<Expr> callee,
           std::vector<std::unique_ptr<Expr>> args, Span s)
      : Callee(std::move(callee)), Args(std::move(args)), Expr(s) {}

  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class Logical_And_Expr : public Expr {
public:
  std::unique_ptr<Expr> Left;
  std::unique_ptr<Expr> Right;
  Logical_And_Expr(std::unique_ptr<Expr> left, std::unique_ptr<Expr> right,
                   Span s)
      : Left(std::move(left)), Right(std::move(right)), Expr(s) {}

  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class Logical_Or_Expr : public Expr {
public:
  std::unique_ptr<Expr> Left;
  std::unique_ptr<Expr> Right;
  Logical_Or_Expr(std::unique_ptr<Expr> left, std::unique_ptr<Expr> right,
                  Span s)
      : Left(std::move(left)), Right(std::move(right)), Expr(s) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class Test_Expr : public Expr {
public:
  std::string Name;
  std::unique_ptr<BlockExpr> Body;
  Test_Expr(std::string name, std::unique_ptr<BlockExpr> body, Span s)
      : Name(name), Body(std::move(body)), Expr(s) {}

  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class Assert_True_Expr : public Expr {
public:
  std::unique_ptr<Expr> Assertion;
  Assert_True_Expr(std::unique_ptr<Expr> assertion, Span s)
      : Assertion(std::move(assertion)), Expr(s) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class Assert_False_Expr : public Expr {
public:
  std::unique_ptr<Expr> Assertion;
  Assert_False_Expr(std::unique_ptr<Expr> assertion, Span s)
      : Assertion(std::move(assertion)), Expr(s) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class Assert_Equal_Expr : public Expr {
public:
  std::unique_ptr<Expr> Left;
  std::unique_ptr<Expr> Right;
  Assert_Equal_Expr(std::unique_ptr<Expr> left, std::unique_ptr<Expr> right,
                    Span s)
      : Left(std::move(left)), Right(std::move(right)), Expr(s) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class Assert_Not_Equal_Expr : public Expr {
public:
  std::unique_ptr<Expr> Left;
  std::unique_ptr<Expr> Right;
  Assert_Not_Equal_Expr(std::unique_ptr<Expr> left, std::unique_ptr<Expr> right,
                        Span s)
      : Left(std::move(left)), Right(std::move(right)), Expr(s) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class Assert_Less_Than_Expr : public Expr {
public:
  std::unique_ptr<Expr> Left;
  std::unique_ptr<Expr> Right;
  Assert_Less_Than_Expr(std::unique_ptr<Expr> left, std::unique_ptr<Expr> right,
                        Span s)
      : Left(std::move(left)), Right(std::move(right)), Expr(s) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class Assert_Less_Than_Equal_Expr : public Expr {
public:
  std::unique_ptr<Expr> Left;
  std::unique_ptr<Expr> Right;
  Assert_Less_Than_Equal_Expr(std::unique_ptr<Expr> left,
                              std::unique_ptr<Expr> right, Span s)
      : Left(std::move(left)), Right(std::move(right)), Expr(s) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class Assert_Greater_Than_Expr : public Expr {
public:
  std::unique_ptr<Expr> Left;
  std::unique_ptr<Expr> Right;
  Assert_Greater_Than_Expr(std::unique_ptr<Expr> left,
                           std::unique_ptr<Expr> right, Span s)
      : Left(std::move(left)), Right(std::move(right)), Expr(s) {}
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

class Assert_Greater_Than_Equals_Expr : public Expr {
public:
  std::unique_ptr<Expr> Left;
  std::unique_ptr<Expr> Right;
  Assert_Greater_Than_Equals_Expr(std::unique_ptr<Expr> left,
                                  std::unique_ptr<Expr> right, Span s)
      : Left(std::move(left)), Right(std::move(right)), Expr(s) {}

  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
};

struct Array_Init_Expr : public Expr {
  std::vector<std::unique_ptr<Expr>> Elements;
  std::unique_ptr<Type> ElementType;
  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }
  Array_Init_Expr(std::vector<std::unique_ptr<Expr>> e, Span s)
      : Elements(std::move(e)), Expr(s) {}
};

enum class FloatPrecision { F16, F32, F64 };

struct FloatExpr : public Expr {
  double Value;
  FloatPrecision Precision;

  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }

  FloatExpr(double value, FloatPrecision p, Span s)
      : Value(value), Precision(p), Expr(s) {}
};

struct Array_Access_Expr : public Expr {
  std::unique_ptr<Expr> Array;
  std::unique_ptr<Expr> Index;

  void Accept(ASTVisitor &visitor) override { visitor.Visit(this); }

  Array_Access_Expr(std::unique_ptr<Expr> arr, std::unique_ptr<Expr> idx,
                    Span s)
      : Array(std::move(arr)), Index(std::move(idx)), Expr(s) {}
};
