#include <ast/visitor.h>
#include <compiler/kept_parameters.h>

namespace {

class ParameterUse : public ASTVisitor {
  const std::string &parameter;
  const std::set<Parameter> &kept;
  bool storing = false;
  bool found = false;

  void visit(Expr *expr, bool stores) {
    if (!expr) {
      return;
    }
    const bool enclosing = storing;
    storing = stores;
    expr->Accept(*this);
    storing = enclosing;
  }

  void read(const std::unique_ptr<Expr> &expr) { visit(expr.get(), false); }
  void store(const std::unique_ptr<Expr> &expr) { visit(expr.get(), true); }

  template <typename Values> void readAll(const Values &values) {
    for (const auto &value : values) {
      read(value);
    }
  }

  template <typename Values> void storeAll(const Values &values) {
    for (const auto &value : values) {
      store(value);
    }
  }

  template <typename Operation> void readOperands(Operation *expr) {
    read(expr->Left);
    read(expr->Right);
  }

public:
  ParameterUse(const std::string &parameter, const std::set<Parameter> &kept)
      : parameter(parameter), kept(kept) {}

  bool keeps(BlockExpr *body) {
    body->Accept(*this);
    return found;
  }

  void Visit(IdExpr *expr) override {
    found = found || (storing && expr->Name == parameter);
  }

  void Visit(CallExpr *expr) override {
    auto *function = dynamic_cast<IdExpr *>(expr->Callee.get());
    for (size_t i = 0; i < expr->Args.size(); ++i) {
      visit(expr->Args[i].get(), function && kept.count({function->Name, i}));
    }
  }

  void Visit(BlockExpr *expr) override { readAll(expr->Exprs); }
  void Visit(PrintExpr *expr) override { readAll(expr->Values); }
  void Visit(Formatted_Print_Expr *expr) override { readAll(expr->Values); }
  void Visit(TupleExpr *expr) override { storeAll(expr->Values); }
  void Visit(Array_Init_Expr *expr) override { storeAll(expr->Elements); }

  void Visit(StructLiteralExpr *expr) override {
    for (const auto &field : expr->Fields) {
      store(field.Value);
    }
  }

  void Visit(IfExpr *expr) override {
    read(expr->Cond);
    visit(expr->Success.get(), false);
    visit(expr->Failure.get(), false);
  }

  void Visit(WhileExpr *expr) override {
    read(expr->Cond);
    visit(expr->Body.get(), false);
  }

  void Visit(AssignExpr *expr) override {
    read(expr->Target);
    store(expr->Value);
  }

  void Visit(MultiAssignExpr *expr) override {
    readAll(expr->Targets);
    read(expr->Value);
  }

  void Visit(Array_Access_Expr *expr) override {
    read(expr->Array);
    read(expr->Index);
  }

  void Visit(DeclarationExpr *expr) override { store(expr->Value); }
  void Visit(ReturnExpr *expr) override { store(expr->Value); }
  void Visit(AddressOfExpr *expr) override { store(expr->Target); }
  void Visit(ToAnyExpr *expr) override { store(expr->Value); }

  void Visit(UnaryMinusExpr *expr) override { read(expr->Right); }
  void Visit(UnaryNotExpr *expr) override { read(expr->Right); }
  void Visit(SizeExpr *expr) override { read(expr->Value); }
  void Visit(ErrorExpr *expr) override { read(expr->Message); }
  void Visit(ToStringExpr *expr) override { read(expr->Value); }
  void Visit(Assert_True_Expr *expr) override { read(expr->Assertion); }
  void Visit(Assert_False_Expr *expr) override { read(expr->Assertion); }
  void Visit(FieldAccessExpr *expr) override { read(expr->Object); }
  void Visit(FromAnyExpr *expr) override { read(expr->Value); }
  void Visit(MultiDeclarationExpr *expr) override { read(expr->Value); }

  void Visit(AddExpr *expr) override { readOperands(expr); }
  void Visit(SubExpr *expr) override { readOperands(expr); }
  void Visit(MulExpr *expr) override { readOperands(expr); }
  void Visit(DivExpr *expr) override { readOperands(expr); }
  void Visit(EqExpr *expr) override { readOperands(expr); }
  void Visit(NotEqExpr *expr) override { readOperands(expr); }
  void Visit(GTExpr *expr) override { readOperands(expr); }
  void Visit(GTEExpr *expr) override { readOperands(expr); }
  void Visit(LTExpr *expr) override { readOperands(expr); }
  void Visit(LTEExpr *expr) override { readOperands(expr); }
  void Visit(Logical_And_Expr *expr) override { readOperands(expr); }
  void Visit(Logical_Or_Expr *expr) override { readOperands(expr); }
  void Visit(Assert_Equal_Expr *expr) override { readOperands(expr); }
  void Visit(Assert_Not_Equal_Expr *expr) override { readOperands(expr); }
  void Visit(Assert_Less_Than_Expr *expr) override { readOperands(expr); }
  void Visit(Assert_Less_Than_Equal_Expr *expr) override { readOperands(expr); }
  void Visit(Assert_Greater_Than_Expr *expr) override { readOperands(expr); }
  void Visit(Assert_Greater_Than_Equals_Expr *expr) override { readOperands(expr); }

  void Visit(BoolExpr *) override {}
  void Visit(DepExpr *) override {}
  void Visit(BreakExpr *) override {}
  void Visit(ContinueExpr *) override {}
  void Visit(ZeroExpr *) override {}
  void Visit(ByteExpr *) override {}
  void Visit(NumberExpr *) override {}
  void Visit(ProtoExpr *) override {}
  void Visit(StrExpr *) override {}
  void Visit(StructDefExpr *) override {}
  void Visit(FloatExpr *) override {}
  void Visit(FuncExpr *) override {}
  void Visit(MainExpr *) override {}
  void Visit(Test_Expr *) override {}
  void Visit(TypeSlice *) override {}
  void Visit(TypeTuple *) override {}
  void Visit(TypeArray *) override {}
  void Visit(TypeInt *) override {}
  void Visit(TypeFloat *) override {}
  void Visit(TypeString *) override {}
  void Visit(TypeAny *) override {}
  void Visit(TypeError *) override {}
  void Visit(TypeVoid *) override {}
  void Visit(TypeBool *) override {}
  void Visit(TypeByte *) override {}
  void Visit(TypeStruct *) override {}
  void Visit(TypePointer *) override {}
};

} // namespace

std::set<Parameter> findKeptParameters(const BlockExpr &program) {
  std::set<Parameter> kept;
  size_t known;
  do {
    known = kept.size();
    for (const auto &statement : program.Exprs) {
      auto *function = dynamic_cast<FuncExpr *>(statement.get());
      if (!function) {
        continue;
      }
      const ProtoExpr &proto = *function->Proto;
      for (size_t i = 0; i < proto.Args.size(); ++i) {
        if (proto.ArgsTypes[i]->GetKind() == TypeKind::Any &&
            ParameterUse(proto.Args[i], kept).keeps(function->Body.get())) {
          kept.insert({proto.Name, i});
        }
      }
    }
  } while (kept.size() != known);
  return kept;
}
