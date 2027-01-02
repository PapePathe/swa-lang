#pragma once

#include <ast/node.h>
#include <errors/error.h>
#include <lexer/lexer.h>

#include <functional>
#include <memory>
#include <set>
#include <string>
#include <vector>

class Parser {
  std::vector<Token> tokens;
  std::vector<Token> comments;
  size_t pos = 0;
  size_t nextComment = 0;

  Token current();
  Token previous();
  Token expect(TokenType type);
  Token expect(TokenType type,
               std::function<SwaError(Span errorSpan)> errorHandler);
  bool isAtEnd();

public:
  explicit Parser(std::vector<Token> source);

  std::vector<std::unique_ptr<Test_Expr>> Tests();
  const std::vector<std::pair<std::string, Span>> &ModuleReferences() const {
    return moduleReferences;
  }
  const std::vector<IdExpr *> &CalledNames() const { return calledNames; }
  const std::optional<Span> &FirstMap() const { return firstMap; }
  const std::optional<Span> &FirstAccess() const { return firstAccess; }
  const std::optional<Span> &FirstCollection() const { return firstCollection; }
  std::unique_ptr<BlockExpr> parseProgram();

private:
  std::vector<std::unique_ptr<Test_Expr>> tests;
  std::vector<std::pair<std::string, Span>> moduleReferences;
  std::vector<IdExpr *> calledNames;
  std::optional<Span> firstMap;
  std::optional<Span> firstAccess;
  std::optional<Span> firstCollection;
  std::set<std::string> changedNames;
  std::set<std::string> addressedNames;

  void trace(std::string msg);
  void debug(std::string msg);
  void parseDialect();
  void addComments(std::vector<std::unique_ptr<Expr>> &statements);
  std::unique_ptr<Expr> parseArrayAccess(std::unique_ptr<Expr> sequence);
  std::unique_ptr<Expr> parseFieldAccess(std::unique_ptr<Expr> object);
  bool startsStructLiteral();
  std::unique_ptr<Expr> parseStructLiteral(const Token &name);
  std::unique_ptr<Expr> parseArrayInitExpr();
  std::unique_ptr<Expr> parseStatement();
  std::unique_ptr<Expr> parsePrimary();
  std::unique_ptr<Expr> parseNumber(const std::string &sign, Span span);
  std::unique_ptr<Expr> parseFloat();
  std::unique_ptr<Expr> parseIf();
  std::unique_ptr<Expr> parseWhile();
  void rememberChange(const Expr *target);
  std::unique_ptr<Expr> parseLoopJump();
  std::unique_ptr<Expr> parseAssignment(std::unique_ptr<Expr> target,
                                        Location start);
  std::unique_ptr<Expr> parseMultiAssignment(std::unique_ptr<Expr> first,
                                             Location start);
  std::vector<std::unique_ptr<Expr>> parseValues();
  std::unique_ptr<Expr> parsePrintFormatted();
  std::unique_ptr<Expr> parseSize();
  std::unique_ptr<Expr> parseError();
  std::unique_ptr<Expr> parseToString();
  std::unique_ptr<Expr> parsePrint();
  std::unique_ptr<Expr> parseReturn();
  std::unique_ptr<Expr> parseStruct();
  std::unique_ptr<Type> parseType();
  std::unique_ptr<Type> parseReturnType();
  std::unique_ptr<Expr> parseFunction();
  std::unique_ptr<ProtoExpr> parsePrototype(const std::string &name, Span span);
  std::unique_ptr<Expr> parseDep();
  void refuseFunctionInBlock();
  std::unique_ptr<BlockExpr> parseBlock();
  std::unique_ptr<Expr> parseDeclaration();
  std::unique_ptr<Expr>
  parseMultiDeclaration(std::unique_ptr<DeclarationExpr> first, Span span);
  std::unique_ptr<Expr> createBinaryNode(TokenType op,
                                         std::unique_ptr<Expr> left,
                                         std::unique_ptr<Expr> right);
  std::unique_ptr<Expr> parseEquals(std::unique_ptr<Expr> left);
  std::unique_ptr<Expr> parseLessThan(std::unique_ptr<Expr> left);
  std::unique_ptr<Expr> parseLessThanEquals(std::unique_ptr<Expr> left);
  std::unique_ptr<Expr> parseGreaterThanEquals(std::unique_ptr<Expr> left);
  std::unique_ptr<Expr> parseGreaterThan(std::unique_ptr<Expr> left);
  std::unique_ptr<Expr> parseFunctionCall(std::unique_ptr<Expr> callee);
  bool isCompareOp(TokenType t);
  int getPrecedence(TokenType type);
  std::unique_ptr<Expr> parseExpression(int = 0);
  void parseTest();
  std::unique_ptr<Expr> parseAsserts();
};
