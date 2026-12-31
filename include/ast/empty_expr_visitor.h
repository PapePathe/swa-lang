#pragma once

#include <ast/visitor.h>

class EmptyExprVisitor : public ExprVisitor {
public:
  void Visit(AddExpr *expr) override {}
  void Visit(BoolExpr *expr) override {}
  void Visit(BlockExpr *expr) override {}
  void Visit(DeclarationExpr *expr) override {}
  void Visit(DivExpr *expr) override {}
  void Visit(EqExpr *expr) override {}
  void Visit(NotEqExpr *expr) override {}
  void Visit(IdExpr *expr) override {}
  void Visit(IfExpr *expr) override {}
  void Visit(GTExpr *expr) override {}
  void Visit(GTEExpr *expr) override {}
  void Visit(LTExpr *expr) override {}
  void Visit(LTEExpr *expr) override {}
  void Visit(FuncExpr *expr) override {}
  void Visit(DepExpr *expr) override {}
  void Visit(WhileExpr *expr) override {}
  void Visit(BreakExpr *expr) override {}
  void Visit(ContinueExpr *expr) override {}
  void Visit(ZeroExpr *expr) override {}
  void Visit(ByteExpr *expr) override {}
  void Visit(ToAnyExpr *expr) override {}
  void Visit(FromAnyExpr *expr) override {}
  void Visit(SizeExpr *expr) override {}
  void Visit(ErrorExpr *expr) override {}
  void Visit(ToStringExpr *expr) override {}
  void Visit(TupleExpr *expr) override {}
  void Visit(MultiDeclarationExpr *expr) override {}
  void Visit(MultiAssignExpr *expr) override {}
  void Visit(AddressOfExpr *expr) override {}
  void Visit(FieldAccessExpr *expr) override {}
  void Visit(StructLiteralExpr *expr) override {}
  void Visit(AssignExpr *expr) override {}
  void Visit(NumberExpr *expr) override {}
  void Visit(MulExpr *expr) override {}
  void Visit(Formatted_Print_Expr *expr) override {}
  void Visit(PrintExpr *expr) override {}
  void Visit(ProtoExpr *expr) override {}
  void Visit(ReturnExpr *expr) override {}
  void Visit(StrExpr *expr) override {}
  void Visit(StructDefExpr *expr) override {}
  void Visit(SubExpr *expr) override {}
  void Visit(UnaryMinusExpr *expr) override {}
  void Visit(UnaryNotExpr *expr) override {}
  void Visit(CallExpr *expr) override {}
  void Visit(Logical_And_Expr *expr) override {}
  void Visit(Logical_Or_Expr *expr) override {}
  void Visit(Test_Expr *expr) override {}
  void Visit(Assert_Equal_Expr *expr) override {}
  void Visit(Assert_Not_Equal_Expr *expr) override {}
  void Visit(Assert_True_Expr *expr) override {}
  void Visit(Assert_False_Expr *expr) override {}
  void Visit(Assert_Less_Than_Expr *expr) override {}
  void Visit(Assert_Less_Than_Equal_Expr *expr) override {}
  void Visit(Assert_Greater_Than_Expr *expr) override {}
  void Visit(Assert_Greater_Than_Equals_Expr *expr) override {}
  void Visit(Array_Access_Expr *expr) override {}
  void Visit(Array_Init_Expr *expr) override {}
  void Visit(FloatExpr *expr) override {}
  void Visit(CommentExpr *expr) override {}
};
