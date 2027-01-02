#include "ast/node.h"
#include "ast/type.h"
#include "lexer/lexer.h"
#include "lexer/tokentype.h"
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <errors/parser_errors.h>
#include <iostream>
#include <lexer/tokentypestring.h>
#include <limits>
#include <memory>
#include <optional>
#include <parser/parser.h>
#include <stdexcept>
#include <utility>
#include <vector>

Parser::Parser(std::vector<Token> source) {
  for (auto &token : source) {
    auto &destination = token.type == TokenType::COMMENT ? comments : tokens;
    destination.push_back(std::move(token));
  }
}

Token Parser::current() {
  if (pos >= tokens.size()) {
    return Token{TokenType::END_OF_FILE, "", {0}, {0}};
  }

  return tokens[pos];
}

Token Parser::previous() { return tokens[pos - 1]; }
Token Parser::expect(TokenType type) {
  if (isAtEnd()) {
    throw UnexpectedEndOfFile(current().span, type);
  }

  if (current().type == type) {
    return tokens[pos++];
  }

  if (type == TokenType::IDENTIFIER && current().type == TokenType::MAP) {
    throw ReservedName(current().span, current().value);
  }

  throw UnexpectedToken(current().span, current().value);
}
Token Parser::expect(TokenType type,
                     std::function<SwaError(Span errorSpan)> errorHandler) {
  if (isAtEnd()) {
    throw UnexpectedEndOfFile(current().span, type);
  }

  if (current().type == type) {
    return tokens[pos++];
  }

  throw errorHandler(previous().span);
}

bool Parser::isAtEnd() {
  return pos >= tokens.size() || current().type == TokenType::END_OF_FILE;
}

void Parser::addComments(std::vector<std::unique_ptr<Expr>> &statements) {
  const size_t end = current().span.start.offset;
  while (nextComment < comments.size() &&
         comments[nextComment].span.start.offset < end) {
    const Token &comment = comments[nextComment++];
    statements.push_back(
        std::make_unique<CommentExpr>(comment.value, comment.span));
  }
}

std::unique_ptr<BlockExpr> Parser::parseProgram() {
  std::vector<std::unique_ptr<Expr>> stmts;
  Span programSpan;
  programSpan.start = tokens.front().span.start;

  addComments(stmts);
  while (!isAtEnd()) {
    auto stmt = parseStatement();

    if (stmt != nullptr) {
      stmts.push_back(std::move(stmt));
    }
    addComments(stmts);
  }
  programSpan.end = pos > 0 ? previous().span.end : programSpan.start;

  return std::make_unique<BlockExpr>(std::move(stmts), programSpan);
}

void Parser::trace(std::string msg) {
  return;
  std::cout << "PARSER TRACE " << msg;
}

std::unique_ptr<Expr> Parser::parseStatement() {
  trace("begin parse statement\n");

  if (current().type == TokenType::FUNCTION ||
      current().type == TokenType::MAIN)
    return parseFunction();
  if (current().type == TokenType::STRUCT)
    return parseStruct();
  if (current().type == TokenType::DEP)
    return parseDep();
  if (current().type == TokenType::PRINT_F)
    return parsePrintFormatted();
  if (current().type == TokenType::PRINT)
    return parsePrint();
  if (current().type == TokenType::LET || current().type == TokenType::CONST)
    return parseDeclaration();
  if (current().type == TokenType::RETURN)
    return parseReturn();
  if (current().type == TokenType::DIALECT) {
    parseDialect();
    return nullptr;
  }
  if (current().type == TokenType::IF) {
    return parseIf();
  }
  if (current().type == TokenType::WHILE) {
    return parseWhile();
  }
  if (current().type == TokenType::BREAK ||
      current().type == TokenType::CONTINUE) {
    return parseLoopJump();
  }
  if (current().type == TokenType::TEST) {
    parseTest();
    return nullptr;
  }
  if (current().type == TokenType::TEST_ASSERT_TRUE ||
      current().type == TokenType::TEST_ASSERT_FALSE ||
      current().type == TokenType::TEST_ASSERT_EQUAL ||
      current().type == TokenType::TEST_ASSERT_NOT_EQUAL ||
      current().type == TokenType::TEST_ASSERT_LESS_THAN ||
      current().type == TokenType::TEST_ASSERT_GREATER_THAN ||
      current().type == TokenType::TEST_ASSERT_LESS_THAN_OR_EQUALS ||
      current().type == TokenType::TEST_ASSERT_GREATER_THAN_OR_EQUALS) {
    return parseAsserts();
  }

  if (current().type == TokenType::OPEN_CURLY) {
    return parseBlock();
  }

  trace("end parse statement\n");

  const Location start = current().span.start;
  auto expr = parseExpression();
  if (!isAtEnd() && current().type == TokenType::ASSIGNMENT) {
    return parseAssignment(std::move(expr), start);
  }
  if (!isAtEnd() && current().type == TokenType::COMMA) {
    return parseMultiAssignment(std::move(expr), start);
  }
  if (!isAtEnd() && current().type == TokenType::SEMICOLON) {
    expect(TokenType::SEMICOLON);
  }
  return expr;
}

const int POSTFIX_PRECEDENCE = 40;

int Parser::getPrecedence(TokenType type) {
  switch (type) {
  case TokenType::OR:
    return 5;
  case TokenType::AND:
    return 7;
  case TokenType::EQUALS:
  case TokenType::NOT_EQUALS:
  case TokenType::LESS_THAN:
  case TokenType::LESS_THAN_EQUALS:
  case TokenType::GREATER_THAN:
  case TokenType::GREATER_THAN_EQUALS:
    return 10;
  case TokenType::PLUS:
  case TokenType::MINUS:
    return 20;
  case TokenType::MULTIPLY:
  case TokenType::DIVIDE:
    return 30;
  case TokenType::OPEN_BRACKET:
  case TokenType::OPEN_PAREN:
  case TokenType::DOT:
    return POSTFIX_PRECEDENCE;
  default:
    return -1;
  }
}

std::unique_ptr<Expr> Parser::parseAsserts() {
  switch (current().type) {
  case TokenType::TEST_ASSERT_TRUE: {
    auto span = expect(TokenType::TEST_ASSERT_TRUE).span;
    auto expr = parseExpression();
    auto lasttok = expect(TokenType::SEMICOLON);
    span.end = lasttok.span.end;

    return std::make_unique<Assert_True_Expr>(std::move(expr), span);
  }
  case TokenType::TEST_ASSERT_FALSE: {
    auto span = expect(TokenType::TEST_ASSERT_FALSE).span;
    auto expr = parseExpression();
    auto lasttok = expect(TokenType::SEMICOLON);
    span.end = lasttok.span.end;

    return std::make_unique<Assert_False_Expr>(std::move(expr), span);
  }

  case TokenType::TEST_ASSERT_EQUAL: {
    auto span = expect(TokenType::TEST_ASSERT_EQUAL).span;
    auto left = parseExpression();
    expect(TokenType::COMMA);
    auto right = parseExpression();
    auto lasttok = expect(TokenType::SEMICOLON);
    span.end = lasttok.span.end;

    return std::make_unique<Assert_Equal_Expr>(std::move(left),
                                               std::move(right), span);
  }

  case TokenType::TEST_ASSERT_NOT_EQUAL: {
    auto span = expect(TokenType::TEST_ASSERT_NOT_EQUAL).span;
    auto left = parseExpression();
    expect(TokenType::COMMA);
    auto right = parseExpression();
    auto lasttok = expect(TokenType::SEMICOLON);
    span.end = lasttok.span.end;

    return std::make_unique<Assert_Not_Equal_Expr>(std::move(left),
                                                   std::move(right), span);
  }

  case TokenType::TEST_ASSERT_GREATER_THAN: {
    auto span = expect(TokenType::TEST_ASSERT_GREATER_THAN).span;
    auto left = parseExpression();
    expect(TokenType::COMMA);
    auto right = parseExpression();
    auto lasttok = expect(TokenType::SEMICOLON);
    span.end = lasttok.span.end;

    return std::make_unique<Assert_Greater_Than_Expr>(std::move(left),
                                                      std::move(right), span);
  }

  case TokenType::TEST_ASSERT_GREATER_THAN_OR_EQUALS: {
    auto span = expect(TokenType::TEST_ASSERT_GREATER_THAN_OR_EQUALS).span;
    auto left = parseExpression();
    expect(TokenType::COMMA);
    auto right = parseExpression();
    auto lasttok = expect(TokenType::SEMICOLON);
    span.end = lasttok.span.end;

    return std::make_unique<Assert_Greater_Than_Equals_Expr>(
        std::move(left), std::move(right), span);
  }

  case TokenType::TEST_ASSERT_LESS_THAN: {
    auto span = expect(TokenType::TEST_ASSERT_LESS_THAN).span;
    auto left = parseExpression();
    expect(TokenType::COMMA);
    auto right = parseExpression();
    auto lasttok = expect(TokenType::SEMICOLON);
    span.end = lasttok.span.end;

    return std::make_unique<Assert_Less_Than_Expr>(std::move(left),
                                                   std::move(right), span);
  }

  case TokenType::TEST_ASSERT_LESS_THAN_OR_EQUALS: {
    auto span = expect(TokenType::TEST_ASSERT_LESS_THAN_OR_EQUALS).span;
    auto left = parseExpression();
    expect(TokenType::COMMA);
    auto right = parseExpression();
    auto lasttok = expect(TokenType::SEMICOLON);
    span.end = lasttok.span.end;

    return std::make_unique<Assert_Less_Than_Equal_Expr>(
        std::move(left), std::move(right), span);
  }

  default:
    throw std::logic_error("unknown assertion " + current().value);
  }
}

void Parser::parseTest() {
  auto span = expect(TokenType::TEST).span;
  auto name = expect(TokenType::STRING_LITERAL).value;
  addressedNames.clear();
  auto body = parseBlock();
  span.end = body->span.end;

  auto t = std::make_unique<Test_Expr>(name, std::move(body), span);
  t->AddressedNames = std::move(addressedNames);

  tests.push_back(std::move(t));
}

std::unique_ptr<Expr> Parser::parseFunctionCall(std::unique_ptr<Expr> callee) {
  auto span = callee->span;
  expect(TokenType::OPEN_PAREN);

  std::vector<std::unique_ptr<Expr>> args;

  while (current().type != TokenType::CLOSE_PAREN && !isAtEnd()) {
    if (current().type == TokenType::SEMICOLON ||
        current().type == TokenType::CLOSE_CURLY) {
      break;
    }
    auto arg = parseExpression(0);
    args.push_back(std::move(arg));

    if (current().type == TokenType::COMMA) {
      expect(TokenType::COMMA);
    }
  }

  auto lasttok =
      expect(TokenType::CLOSE_PAREN, [](Span s) { return UnclosedCall(s); });
  span.end = lasttok.span.end;

  if (auto name = dynamic_cast<IdExpr *>(callee.get())) {
    calledNames.push_back(name);
  }
  return std::make_unique<CallExpr>(std::move(callee), std::move(args), span);
}

static std::optional<int64_t> readInteger(const std::string &digits) {
  int64_t value = 0;
  const char *end = digits.data() + digits.size();
  if (std::from_chars(digits.data(), end, value).ec != std::errc()) {
    return std::nullopt;
  }
  return value;
}

std::unique_ptr<Expr> Parser::parseNumber(const std::string &sign, Span span) {
  auto tok = expect(TokenType::NUMBER);
  span.end = tok.span.end;
  auto value = readInteger(sign + tok.value);
  if (!value) {
    throw Int64OutOfRange(span);
  }
  return std::make_unique<NumberExpr>(*value, span);
}

std::unique_ptr<Expr> Parser::parseFloat() {
  auto tok = expect(TokenType::NUMBER_FLOAT);
  const double value = std::strtod(tok.value.c_str(), nullptr);
  if (std::isinf(static_cast<float>(value))) {
    throw FloatOutOfRange(tok.span);
  }
  return std::make_unique<FloatExpr>(value, FloatPrecision::F32, tok.span);
}

std::unique_ptr<Expr> Parser::parsePrimary() {
  std::unique_ptr<Expr> expr;
  if (current().type == TokenType::TRUE) {
    auto tok = expect(TokenType::TRUE);
    expr = std::make_unique<BoolExpr>(true, tok.span);

  } else if (current().type == TokenType::FALSE) {
    auto tok = expect(TokenType::FALSE);
    expr = std::make_unique<BoolExpr>(false, tok.span);

  } else if (current().type == TokenType::NUMBER) {
    expr = parseNumber("", current().span);

  } else if (current().type == TokenType::NUMBER_FLOAT) {
    expr = parseFloat();
  } else if (current().type == TokenType::IDENTIFIER) {
    auto tok = expect(TokenType::IDENTIFIER);
    if (current().type == TokenType::DOUBLE_COLON) {
      expect(TokenType::DOUBLE_COLON);
      auto member = expect(TokenType::IDENTIFIER);
      moduleReferences.emplace_back(tok.value, tok.span);
      expr = std::make_unique<IdExpr>(tok.value + "::" + member.value,
                                      Span::merge(tok.span, member.span));
    } else if (startsStructLiteral()) {
      expr = parseStructLiteral(tok);
    } else {
      expr = std::make_unique<IdExpr>(tok.value, tok.span);
    }

  } else if (current().type == TokenType::ZERO) {
    expr = std::make_unique<ZeroExpr>(expect(TokenType::ZERO).span);

  } else if (current().type == TokenType::BYTE_LITERAL) {
    auto tok = expect(TokenType::BYTE_LITERAL);
    if (tok.value.size() != 1) {
      throw ByteLiteralSize(tok.span, tok.value.size());
    }
    expr = std::make_unique<ByteExpr>(tok.value[0], tok.span);

  } else if (current().type == TokenType::SIZE) {
    expr = parseSize();

  } else if (current().type == TokenType::AMPERSAND) {
    auto span = expect(TokenType::AMPERSAND).span;
    if (current().type != TokenType::IDENTIFIER) {
      throw UnexpectedToken(current().span, current().value);
    }
    auto target = parseExpression(POSTFIX_PRECEDENCE);
    span.end = target->span.end;
    if (const auto *variable = dynamic_cast<const IdExpr *>(target.get())) {
      addressedNames.insert(variable->Name);
    }
    expr = std::make_unique<AddressOfExpr>(std::move(target), span);

  } else if (current().type == TokenType::ERROR) {
    expr = parseError();

  } else if (current().type == TokenType::STRING) {
    expr = parseToString();

  } else if (current().type == TokenType::STRING_LITERAL) {
    auto tok = expect(TokenType::STRING_LITERAL);
    expr = std::make_unique<StrExpr>(tok.value, tok.span);

  } else if (current().type == TokenType::OPEN_PAREN) {
    auto span = expect(TokenType::OPEN_PAREN).span;
    expr = parseExpression(0);
    span.end = expect(TokenType::CLOSE_PAREN).span.end;
    expr->span = span;

  } else if (current().type == TokenType::OPEN_BRACKET) {
    return parseArrayInitExpr();
  }

  if (!expr) {
    throw ExpectedExpression(current().span, current().value);
  }

  return expr;
}

bool Parser::startsStructLiteral() {
  return pos + 2 < tokens.size() && tokens[pos].type == TokenType::OPEN_CURLY &&
         tokens[pos + 1].type == TokenType::IDENTIFIER &&
         tokens[pos + 2].type == TokenType::COLON;
}

std::unique_ptr<Expr> Parser::parseStructLiteral(const Token &name) {
  expect(TokenType::OPEN_CURLY);
  std::vector<FieldValue> fields;
  while (current().type != TokenType::CLOSE_CURLY) {
    auto field = expect(TokenType::IDENTIFIER);
    expect(TokenType::COLON);
    fields.push_back({field.value, field.span, parseExpression()});
    if (current().type != TokenType::CLOSE_CURLY) {
      expect(TokenType::COMMA);
    }
  }
  auto lasttok = expect(TokenType::CLOSE_CURLY);
  return std::make_unique<StructLiteralExpr>(
      name.value, std::move(fields), Span::merge(name.span, lasttok.span));
}

std::unique_ptr<Expr> Parser::parseFieldAccess(std::unique_ptr<Expr> object) {
  expect(TokenType::DOT);
  auto field = expect(TokenType::IDENTIFIER);
  auto span = Span::merge(object->span, field.span);
  if (!firstAccess) {
    firstAccess = span;
  }
  return std::make_unique<FieldAccessExpr>(std::move(object), field.value,
                                           field.span, span);
}

std::unique_ptr<Expr> Parser::parseArrayAccess(std::unique_ptr<Expr> sequence) {
  auto openTok = expect(TokenType::OPEN_BRACKET);
  Span s = openTok.span;

  auto indexExpr = parseExpression(0);

  auto lasttok =
      expect(TokenType::CLOSE_BRACKET, [](Span s) { return UnclosedIndex(s); });

  s.end = lasttok.span.end;
  if (!firstAccess) {
    firstAccess = s;
  }

  return std::make_unique<Array_Access_Expr>(std::move(sequence),
                                             std::move(indexExpr), s);
}

std::unique_ptr<Expr> Parser::parseArrayInitExpr() {
  auto span = expect(TokenType::OPEN_BRACKET).span;
  std::vector<std::unique_ptr<Expr>> elements;

  while (current().type != TokenType::CLOSE_BRACKET && !isAtEnd()) {
    auto element = parseExpression(0);
    elements.push_back(std::move(element));

    if (current().type == TokenType::COMMA) {
      expect(TokenType::COMMA);
    } else if (current().type != TokenType::CLOSE_BRACKET) {
      throw ArrayElementsNotSeparated(current().span);
    }
  }

  auto lasttok = expect(TokenType::CLOSE_BRACKET);
  span.end = lasttok.span.end;

  return std::make_unique<Array_Init_Expr>(std::move(elements), span);
}

void Parser::parseDialect() {
  expect(TokenType::DIALECT);
  expect(TokenType::COLON);
  expect(TokenType::IDENTIFIER);
  expect(TokenType::SEMICOLON);
}

std::unique_ptr<Expr> Parser::parseWhile() {
  auto span = expect(TokenType::WHILE).span;
  auto cond = parseExpression();
  auto enclosingChanges = std::move(changedNames);
  changedNames.clear();
  auto body = parseBlock();
  span.end = body->span.end;

  auto loop =
      std::make_unique<WhileExpr>(std::move(cond), std::move(body), span);
  loop->ChangedNames = changedNames;
  changedNames.merge(enclosingChanges);
  return loop;
}

void Parser::rememberChange(const Expr *target) {
  if (const auto *variable = dynamic_cast<const IdExpr *>(target)) {
    changedNames.insert(variable->Name);
  }
}

std::unique_ptr<Expr> Parser::parseLoopJump() {
  auto keyword = expect(current().type);
  auto lasttok = expect(TokenType::SEMICOLON, [keyword](Span s) {
    return JumpWithoutSemicolon(s, keyword.value);
  });
  Span span{keyword.span.start, lasttok.span.end};

  if (keyword.type == TokenType::BREAK) {
    return std::make_unique<BreakExpr>(span);
  }
  return std::make_unique<ContinueExpr>(span);
}

std::unique_ptr<Expr> Parser::parseAssignment(std::unique_ptr<Expr> target,
                                              Location start) {
  rememberChange(target.get());
  expect(TokenType::ASSIGNMENT);
  auto value = parseExpression();
  auto lasttok = expect(TokenType::SEMICOLON,
                        [](Span s) { return AssignmentWithoutSemicolon(s); });

  return std::make_unique<AssignExpr>(std::move(target), std::move(value),
                                      Span(start, lasttok.span.end));
}

std::unique_ptr<Expr> Parser::parseMultiAssignment(std::unique_ptr<Expr> first,
                                                   Location start) {
  std::vector<std::unique_ptr<Expr>> targets;
  targets.push_back(std::move(first));
  while (current().type == TokenType::COMMA) {
    expect(TokenType::COMMA);
    targets.push_back(parseExpression());
  }
  for (const auto &target : targets) {
    rememberChange(target.get());
  }

  expect(TokenType::ASSIGNMENT);
  auto value = parseExpression();
  auto lasttok = expect(TokenType::SEMICOLON,
                        [](Span s) { return AssignmentWithoutSemicolon(s); });

  return std::make_unique<MultiAssignExpr>(std::move(targets), std::move(value),
                                           Span(start, lasttok.span.end));
}

std::unique_ptr<Expr> Parser::parseIf() {
  trace("begin parse if\n");
  auto span = expect(TokenType::IF).span;

  trace("begin parse if condition\n");
  auto cond = parseExpression();
  trace("end parse if condition\n");

  auto b = parseBlock();

  trace("end parse if\n");
  span.end = b->span.end;

  std::unique_ptr<BlockExpr> e;
  if (current().type == TokenType::ELSE) {
    trace("begin parse else condition\n");
    expect(TokenType::ELSE);
    e = parseBlock();
    trace("end parse else condition\n");
    span.end = e->span.end;
  }

  return std::make_unique<IfExpr>(std::move(cond), std::move(b), std::move(e),
                                  span);
}

std::unique_ptr<Expr> Parser::parseReturn() {
  auto ret = expect(TokenType::RETURN);
  auto span = ret.span;

  std::unique_ptr<Expr> expr;
  if (current().type != TokenType::SEMICOLON) {
    expr = parseExpression();
  }

  if (current().type == TokenType::COMMA) {
    auto valuesSpan = expr->span;
    std::vector<std::unique_ptr<Expr>> values;
    values.push_back(std::move(expr));
    while (current().type == TokenType::COMMA) {
      expect(TokenType::COMMA);
      values.push_back(parseExpression());
    }
    valuesSpan.end = values.back()->span.end;
    expr = std::make_unique<TupleExpr>(std::move(values), valuesSpan);
  }

  auto lasttok = expect(TokenType::SEMICOLON, [ret](Span s) {
    return StatementWithoutSemicolon(s, ret.value);
  });
  span.end = lasttok.span.end;

  return std::make_unique<ReturnExpr>(std::move(expr), span);
}

std::unique_ptr<Expr> Parser::parseSize() {
  auto span = expect(TokenType::SIZE).span;
  expect(TokenType::OPEN_PAREN);
  auto value = parseExpression();
  span.end = expect(TokenType::CLOSE_PAREN).span.end;
  return std::make_unique<SizeExpr>(std::move(value), span);
}

std::unique_ptr<Expr> Parser::parseError() {
  auto span = expect(TokenType::ERROR).span;
  expect(TokenType::OPEN_PAREN);
  auto value = parseExpression();
  span.end = expect(TokenType::CLOSE_PAREN).span.end;
  return std::make_unique<ErrorExpr>(std::move(value), span);
}

std::unique_ptr<Expr> Parser::parseToString() {
  auto span = expect(TokenType::STRING).span;
  expect(TokenType::OPEN_PAREN);
  auto value = parseExpression();
  span.end = expect(TokenType::CLOSE_PAREN).span.end;
  return std::make_unique<ToStringExpr>(std::move(value), span);
}

std::unique_ptr<Expr> Parser::parsePrintFormatted() {
  auto tok = expect(TokenType::PRINT_F);
  auto span = tok.span;
  expect(TokenType::OPEN_PAREN);
  std::vector<std::unique_ptr<Expr>> values;

  while (current().type != TokenType::CLOSE_PAREN && !isAtEnd()) {
    auto v = parseExpression();
    values.push_back(std::move(v));

    if (current().type == TokenType::COMMA) {
      expect(TokenType::COMMA);
    }
  }

  expect(TokenType::CLOSE_PAREN);
  auto lasttok = expect(TokenType::SEMICOLON, [tok](Span s) {
    return FormattedPrintWithoutSemicolon(s, tok.value);
  });
  span.end = lasttok.span.end;

  if (values.size() == 0) {
    throw EmptyFormattedPrint(span);
  }

  auto format = dynamic_cast<StrExpr *>(values[0].get());
  if (format == nullptr) {
    throw PrintFormatNotAString(span);
  }

  return std::make_unique<Formatted_Print_Expr>(std::move(values), span);
}

std::unique_ptr<Expr> Parser::parsePrint() {
  auto tok = expect(TokenType::PRINT);
  auto span = tok.span;
  expect(TokenType::OPEN_PAREN);
  std::vector<std::unique_ptr<Expr>> values;

  while (current().type != TokenType::CLOSE_PAREN && !isAtEnd()) {
    auto v = parseExpression();
    values.push_back(std::move(v));

    if (current().type == TokenType::COMMA) {
      expect(TokenType::COMMA);
    }
  }

  expect(TokenType::CLOSE_PAREN);
  auto lasttok = expect(TokenType::SEMICOLON, [tok](Span s) {
    return StatementWithoutSemicolon(s, tok.value);
  });
  span.end = lasttok.span.end;

  if (values.size() == 0) {
    throw EmptyPrint(span);
  }

  return std::make_unique<PrintExpr>(std::move(values), span);
}

std::unique_ptr<Expr> Parser::parseStruct() {
  auto span = expect(TokenType::STRUCT).span;
  auto tok = expect(TokenType::IDENTIFIER);
  std::string name = tok.value;
  auto args = std::vector<std::string>();
  auto argstypes = std::vector<std::unique_ptr<Type>>();

  expect(TokenType::OPEN_CURLY);
  while (current().type != TokenType::CLOSE_CURLY && !isAtEnd()) {
    auto idtok = expect(TokenType::IDENTIFIER);
    args.push_back(idtok.value);

    auto typ = parseType();
    argstypes.push_back(std::move(typ));

    if (current().type == TokenType::COMMA) {
      expect(TokenType::COMMA);
    }
  }
  auto lasttok = expect(TokenType::CLOSE_CURLY);
  span.end = lasttok.span.end;

  return std::make_unique<StructDefExpr>(name, std::move(args),
                                         std::move(argstypes), span);
}

static bool canBeKey(const Type *type) {
  switch (type->GetKind()) {
  case TypeKind::Bool:
  case TypeKind::Byte:
  case TypeKind::Int:
  case TypeKind::Int64:
  case TypeKind::String:
    return true;
  default:
    return false;
  }
}

std::unique_ptr<Type> Parser::parseType() {
  auto tok = current();

  if (tok.type == TokenType::INT) {
    auto span = expect(TokenType::INT).span;
    return std::make_unique<TypeInt>(span);
  }

  if (tok.type == TokenType::INT64) {
    return std::make_unique<TypeInt64>(expect(TokenType::INT64).span);
  }

  if (tok.type == TokenType::FLOAT) {
    auto span = expect(TokenType::FLOAT).span;
    return std::make_unique<TypeFloat>(span);
  }

  if (tok.type == TokenType::STRING) {
    auto span = expect(TokenType::STRING).span;
    return std::make_unique<TypeString>(span);
  }

  if (tok.type == TokenType::ERROR) {
    auto span = expect(TokenType::ERROR).span;
    return std::make_unique<TypeError>(span);
  }

  if (tok.type == TokenType::BOOL) {
    auto span = expect(TokenType::BOOL).span;
    return std::make_unique<TypeBool>(span);
  }

  if (tok.type == TokenType::BYTE) {
    auto span = expect(TokenType::BYTE).span;
    return std::make_unique<TypeByte>(span);
  }

  if (tok.type == TokenType::ANY) {
    auto span = expect(TokenType::ANY).span;
    firstCollection = firstCollection.value_or(span);
    return std::make_unique<TypeAny>(span);
  }

  if (tok.type == TokenType::MAP) {
    auto span = expect(TokenType::MAP).span;
    if (current().type != TokenType::OPEN_BRACKET) {
      throw IncompleteMap(span);
    }
    expect(TokenType::OPEN_BRACKET);
    auto key = parseType();
    expect(TokenType::CLOSE_BRACKET);
    auto value = parseType();
    span.end = value->span.end;
    if (!canBeKey(key.get())) {
      throw UnsupportedMapKey(key->span, key.get());
    }
    if (!firstMap) {
      firstMap = span;
    }
    firstCollection = firstCollection.value_or(span);
    return std::make_unique<TypeMap>(std::move(key), std::move(value), span);
  }

  if (tok.type == TokenType::OPEN_BRACKET) {
    auto slice = true;
    auto span = expect(TokenType::OPEN_BRACKET).span;
    int64_t size = 0;
    if (current().type == TokenType::NUMBER) {
      auto tok = expect(TokenType::NUMBER);
      auto value = readInteger(tok.value);
      if (!value || *value > std::numeric_limits<int32_t>::max()) {
        throw ArraySizeOutOfRange(tok.span);
      }
      size = *value;
      slice = false;
    }
    expect(TokenType::CLOSE_BRACKET,
           [](Span s) { return UnclosedArrayType(s); });
    auto typ = parseType();

    span.end = typ->span.end;

    if (slice) {
      firstCollection = firstCollection.value_or(span);
      return std::make_unique<TypeSlice>(std::move(typ), span);
    }

    return std::make_unique<TypeArray>(size, std::move(typ), span);
  }

  if (tok.type == TokenType::IDENTIFIER) {
    expect(TokenType::IDENTIFIER);
    return std::make_unique<TypeStruct>(tok.value, tok.span);
  }

  if (tok.type == TokenType::MULTIPLY) {
    auto span = expect(TokenType::MULTIPLY).span;
    auto t = parseType();
    span.end = t->span.end;

    return std::make_unique<TypePointer>(std::move(t), span);
  }

  if (tok.type == TokenType::DOUBLE_STAR) {
    auto span = expect(TokenType::DOUBLE_STAR).span;
    auto t = parseType();
    span.end = t->span.end;

    return std::make_unique<TypePointer>(
        std::make_unique<TypePointer>(std::move(t), span), span);
  }

  throw UnexpectedType(tok.span, tok.value);
}

std::unique_ptr<Type> Parser::parseReturnType() {
  if (current().type != TokenType::OPEN_PAREN) {
    return parseType();
  }

  auto span = expect(TokenType::OPEN_PAREN).span;
  std::vector<std::unique_ptr<Type>> types;
  types.push_back(parseType());
  while (current().type == TokenType::COMMA) {
    expect(TokenType::COMMA);
    types.push_back(parseType());
  }
  span.end = expect(TokenType::CLOSE_PAREN).span.end;

  if (types.size() < 2) {
    throw SingleReturnType(span);
  }
  return std::make_unique<TypeTuple>(std::move(types), span);
}

std::unique_ptr<Expr> Parser::parseFunction() {
  trace("begin parse function, current token: " + current().value + "\n");

  std::string name;
  bool is_main = false;
  Span span;

  if (current().type == TokenType::MAIN) {
    span = expect(TokenType::MAIN).span;
    name = "main";
    is_main = true;
  } else {
    span = expect(TokenType::FUNCTION).span;
    name = expect(TokenType::IDENTIFIER).value;
  }

  auto proto = parsePrototype(name, span);
  auto enclosingAddresses = std::move(addressedNames);
  addressedNames.clear();
  auto enclosingChanges = std::move(changedNames);
  changedNames.clear();
  auto body = parseBlock();
  span.end = body->span.end;

  auto function =
      std::make_unique<FuncExpr>(std::move(proto), std::move(body), span);
  function->AddressedNames = std::move(addressedNames);
  addressedNames = std::move(enclosingAddresses);
  function->ChangedNames = std::move(changedNames);
  changedNames = std::move(enclosingChanges);
  return function;
}

std::unique_ptr<ProtoExpr> Parser::parsePrototype(const std::string &name,
                                                  Span span) {
  expect(TokenType::OPEN_PAREN);
  std::vector<std::string> args;
  std::vector<std::unique_ptr<Type>> argsTypes;
  if (current().type != TokenType::CLOSE_PAREN) {
    do {
      args.push_back(expect(TokenType::IDENTIFIER).value);
      auto typ = parseType();
      argsTypes.push_back(std::move(typ));

      if (current().type == TokenType::COMMA)
        expect(TokenType::COMMA);
      else
        break;
    } while (true);
  }
  auto lasttok = expect(TokenType::CLOSE_PAREN);
  std::unique_ptr<Type> ret;
  if (current().type == TokenType::OPEN_CURLY ||
      current().type == TokenType::SEMICOLON) {
    ret = std::make_unique<TypeVoid>(lasttok.span);
  } else {
    ret = parseReturnType();
  }
  span.end = ret->span.end;

  return std::make_unique<ProtoExpr>(name, args, std::move(argsTypes),
                                     std::move(ret), span);
}

std::unique_ptr<Expr> Parser::parseDep() {
  auto span = expect(TokenType::DEP).span;
  auto library = expect(TokenType::STRING_LITERAL);
  expect(TokenType::OPEN_CURLY);

  std::vector<std::unique_ptr<ProtoExpr>> functions;
  while (!isAtEnd() && current().type != TokenType::CLOSE_CURLY) {
    auto functionSpan = expect(TokenType::FUNCTION).span;
    auto name = expect(TokenType::IDENTIFIER).value;
    functions.push_back(parsePrototype(name, functionSpan));
    functions.back()->CName = name;
    expect(TokenType::SEMICOLON);
  }

  auto lasttok = expect(TokenType::CLOSE_CURLY);
  span.end = lasttok.span.end;
  return std::make_unique<DepExpr>(library.value, library.span,
                                   std::move(functions), span);
}

void Parser::refuseFunctionInBlock() {
  const Token keyword = current();
  if (keyword.type == TokenType::MAIN) {
    throw FunctionInBlock(keyword.span, keyword.value);
  }
  if (keyword.type == TokenType::FUNCTION &&
      tokens[pos + 1].type == TokenType::IDENTIFIER) {
    const Token &name = tokens[pos + 1];
    throw FunctionInBlock(Span::merge(keyword.span, name.span), name.value);
  }
}

std::unique_ptr<BlockExpr> Parser::parseBlock() {
  auto span = expect(TokenType::OPEN_CURLY).span;
  std::vector<std::unique_ptr<Expr>> stmts;
  addComments(stmts);
  while (current().type != TokenType::CLOSE_CURLY && !isAtEnd()) {
    refuseFunctionInBlock();
    auto stmt = parseStatement();
    if (stmt != nullptr) {
      stmts.push_back(std::move(stmt));
    }
    addComments(stmts);
  }
  // FIXME handle missing close curly
  auto lasttok = expect(TokenType::CLOSE_CURLY);
  span.end = lasttok.span.end;

  return std::make_unique<BlockExpr>(std::move(stmts), span);
}

std::unique_ptr<Expr> Parser::parseDeclaration() {
  const bool constant = current().type == TokenType::CONST;
  auto span = expect(constant ? TokenType::CONST : TokenType::LET).span;
  auto name = expect(TokenType::IDENTIFIER);
  auto typ = parseType();
  std::unique_ptr<Expr> value;

  if (constant && current().type != TokenType::ASSIGNMENT) {
    throw ConstantWithoutValue(Span::merge(span, typ->span), name.value);
  }

  if (current().type == TokenType::COMMA) {
    Span variableSpan(name.span.start, typ->span.end);
    return parseMultiDeclaration(
        std::make_unique<DeclarationExpr>(name.value, nullptr, std::move(typ),
                                          variableSpan),
        span);
  }

  if (current().type != TokenType::SEMICOLON) {
    expect(TokenType::ASSIGNMENT);
    value = parseExpression();
  }

  auto lasttok = expect(TokenType::SEMICOLON,
                        [](Span s) { return DeclarationWithoutSemicolon(s); });
  span.end = lasttok.span.end;

  auto declaration = std::make_unique<DeclarationExpr>(
      name.value, std::move(value), std::move(typ), span);
  declaration->Constant = constant;
  return declaration;
}

std::unique_ptr<Expr>
Parser::parseMultiDeclaration(std::unique_ptr<DeclarationExpr> first,
                              Span span) {
  std::vector<std::unique_ptr<DeclarationExpr>> variables;
  variables.push_back(std::move(first));
  while (current().type == TokenType::COMMA) {
    expect(TokenType::COMMA);
    auto name = expect(TokenType::IDENTIFIER);
    auto typ = parseType();
    Span variableSpan(name.span.start, typ->span.end);
    variables.push_back(std::make_unique<DeclarationExpr>(
        name.value, nullptr, std::move(typ), variableSpan));
  }

  expect(TokenType::ASSIGNMENT);
  auto value = parseExpression();
  auto lasttok = expect(TokenType::SEMICOLON,
                        [](Span s) { return DeclarationWithoutSemicolon(s); });
  span.end = lasttok.span.end;

  return std::make_unique<MultiDeclarationExpr>(std::move(variables),
                                                std::move(value), span);
}

std::unique_ptr<Expr> Parser::createBinaryNode(TokenType op,
                                               std::unique_ptr<Expr> left,
                                               std::unique_ptr<Expr> right) {
  Span span;
  span.start = left->span.start;
  span.end = right->span.end;

  switch (op) {
  case TokenType::PLUS:
    return std::make_unique<AddExpr>(std::move(left), std::move(right), span);
  case TokenType::MINUS:
    return std::make_unique<SubExpr>(std::move(left), std::move(right), span);
  case TokenType::MULTIPLY:
    return std::make_unique<MulExpr>(std::move(left), std::move(right), span);
  case TokenType::DIVIDE:
    return std::make_unique<DivExpr>(std::move(left), std::move(right), span);
  case TokenType::EQUALS:
    return std::make_unique<EqExpr>(std::move(left), std::move(right), span);
  case TokenType::NOT_EQUALS:
    return std::make_unique<NotEqExpr>(std::move(left), std::move(right), span);
  case TokenType::LESS_THAN:
    return std::make_unique<LTExpr>(std::move(left), std::move(right), span);
  case TokenType::LESS_THAN_EQUALS:
    return std::make_unique<LTEExpr>(std::move(left), std::move(right), span);
  case TokenType::GREATER_THAN:
    return std::make_unique<GTExpr>(std::move(left), std::move(right), span);
  case TokenType::GREATER_THAN_EQUALS:
    return std::make_unique<GTEExpr>(std::move(left), std::move(right), span);
  case TokenType::AND:
    return std::make_unique<Logical_And_Expr>(std::move(left), std::move(right),
                                              span);
  case TokenType::OR:
    return std::make_unique<Logical_Or_Expr>(std::move(left), std::move(right),
                                             span);
  default:
    throw std::logic_error("unknown operator " + tokenTypeToString(op));
  }
}

std::unique_ptr<Expr> Parser::parseExpression(int minPrecedence) {
  trace("begin parse expression, current token: " + current().value + "\n");
  std::unique_ptr<Expr> left;
  std::unique_ptr<Expr> right;

  switch (current().type) {
  case TokenType::MINUS: {
    auto span = expect(TokenType::MINUS).span;
    if (current().type == TokenType::NUMBER) {
      left = parseNumber("-", span);
      break;
    }
    right = parseExpression(40);
    span.end = right->span.end;

    left = std::make_unique<UnaryMinusExpr>(std::move(right), span);
    break;
  }
  case TokenType::NOT: {
    auto span = expect(TokenType::NOT).span;
    right = parseExpression(40);
    span.end = right->span.end;
    left = std::make_unique<UnaryNotExpr>(std::move(right), span);
    break;
  }
  default:
    left = parsePrimary();
  }

  while (true) {
    TokenType opType = current().type;

    if (opType == TokenType::SEMICOLON || opType == TokenType::OPEN_CURLY ||
        opType == TokenType::CLOSE_PAREN || opType == TokenType::COMMA) {
      break;
    }

    int precedence = getPrecedence(opType);

    if (precedence < minPrecedence) {
      break;
    }

    if (opType == TokenType::OPEN_PAREN) {
      left = parseFunctionCall(std::move(left));
      continue;
    }

    if (opType == TokenType::DOT) {
      left = parseFieldAccess(std::move(left));
      continue;
    }

    if (opType == TokenType::OPEN_BRACKET) {
      left = parseArrayAccess(std::move(left));
      continue;
    }

    expect(opType);

    auto right = parseExpression(precedence + 1);

    left = createBinaryNode(opType, std::move(left), std::move(right));
    if (right) {
      left->span.end.offset = right->span.end.offset;
    }
  }

  if (!left) {
    throw std::logic_error("expression without a left side");
  }

  return left;
}

std::vector<std::unique_ptr<Test_Expr>> Parser::Tests() {
  return std::move(tests);
}
