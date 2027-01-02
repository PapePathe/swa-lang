#include <gtest/gtest.h>
#include <lexer/keywords.h>
#include <lexer/lexer.h>
#include <lexer/tokentypestring.h>
#include <string>
#include <vector>

class LexerTest : public ::testing::Test {
protected:
  std::vector<Token>
  getTokens(const std::string &input,
            const std::unordered_map<std::string, TokenType> keywords) {
    Lexer lexer(input, keywords);
    return lexer.tokenize();
  }
};

void AssertToken(const Token &t, TokenType expectedType,
                 const std::string &expectedValue) {
  EXPECT_EQ(t.type, expectedType)
      << tokenTypeToString(expectedType) << " do not match "
      << tokenTypeToString(t.type);
  EXPECT_EQ(t.value, expectedValue);
}

void AssertTokenSpan(const Token &token, TokenType expectedType,
                     const std::string &expectedLexeme, size_t expectedStart,
                     size_t expectedEnd) {
  EXPECT_EQ(token.type, expectedType)
      << "Mismatched token types " << tokenTypeToString(expectedType) << " "
      << tokenTypeToString(token.type);
  EXPECT_EQ(token.value, expectedLexeme)
      << "Mismatched value " << token.value << " " << expectedLexeme;
  EXPECT_EQ(token.span.start.offset, expectedStart)
      << "Mismatched start offset for lexeme: " << expectedLexeme;
  EXPECT_EQ(token.span.end.offset, expectedEnd)
      << "Mismatched end offset for lexeme: " << expectedLexeme;
}

TEST_F(LexerTest, UnicodeIdentifiers) {
  auto tokens = getTokens("total_é π_var", KEYWORDS_ENGLISH);

  ASSERT_EQ(tokens.size(), 3);
  AssertTokenSpan(tokens[0], TokenType::IDENTIFIER, "total_é", 0, 8);
  AssertTokenSpan(tokens[1], TokenType::IDENTIFIER, "π_var", 9, 15);
  AssertTokenSpan(tokens[2], TokenType::END_OF_FILE, "", 15, 15);
}

TEST_F(LexerTest, UnaryMinus) {
  auto tokens = getTokens("- 5", KEYWORDS_ENGLISH);

  ASSERT_EQ(tokens.size(), 3);
  AssertTokenSpan(tokens[0], TokenType::MINUS, "-", 0, 1);
  AssertTokenSpan(tokens[1], TokenType::NUMBER, "5", 2, 3);
  AssertTokenSpan(tokens[2], TokenType::END_OF_FILE, "", 3, 3);
}

TEST_F(LexerTest, Not) {
  auto tokens = getTokens("!5", KEYWORDS_ENGLISH);

  ASSERT_EQ(tokens.size(), 3);
  AssertTokenSpan(tokens[0], TokenType::NOT, "!", 0, 1);
  AssertTokenSpan(tokens[1], TokenType::NUMBER, "5", 1, 2);
  AssertTokenSpan(tokens[2], TokenType::END_OF_FILE, "", 2, 2);
}

TEST_F(LexerTest, KeywordsVsIdentifiers) {
  auto tokens =
      getTokens("let letter let123 return returning", KEYWORDS_ENGLISH);

  ASSERT_EQ(tokens.size(), 6);
  AssertTokenSpan(tokens[0], TokenType::LET, "let", 0, 3);
  AssertTokenSpan(tokens[1], TokenType::IDENTIFIER, "letter", 4, 10);
  AssertTokenSpan(tokens[2], TokenType::IDENTIFIER, "let123", 11, 17);
  AssertTokenSpan(tokens[3], TokenType::RETURN, "return", 18, 24);
  AssertTokenSpan(tokens[4], TokenType::IDENTIFIER, "returning", 25, 34);
  AssertTokenSpan(tokens[5], TokenType::END_OF_FILE, "", 34, 34);
}

TEST_F(LexerTest, LoopJumpKeywords) {
  auto english = getTokens("break continue breaker", KEYWORDS_ENGLISH);

  ASSERT_EQ(english.size(), 4);
  AssertTokenSpan(english[0], TokenType::BREAK, "break", 0, 5);
  AssertTokenSpan(english[1], TokenType::CONTINUE, "continue", 6, 14);
  AssertTokenSpan(english[2], TokenType::IDENTIFIER, "breaker", 15, 22);

  auto french = getTokens("arreter continuer", KEYWORDS_FRENCH);

  ASSERT_EQ(french.size(), 3);
  AssertTokenSpan(french[0], TokenType::BREAK, "arreter", 0, 7);
  AssertTokenSpan(french[1], TokenType::CONTINUE, "continuer", 8, 17);
}

TEST_F(LexerTest, NumberLiterals) {
  auto tokens = getTokens("123 45.67 0.001", KEYWORDS_ENGLISH);

  ASSERT_EQ(tokens.size(), 4);
  AssertTokenSpan(tokens[0], TokenType::NUMBER, "123", 0, 3);
  AssertTokenSpan(tokens[1], TokenType::NUMBER_FLOAT, "45.67", 4, 9);
  AssertTokenSpan(tokens[2], TokenType::NUMBER_FLOAT, "0.001", 10, 15);
  AssertTokenSpan(tokens[3], TokenType::END_OF_FILE, "", 15, 15);
}

TEST_F(LexerTest, HandlesBasicArithmetic) {
  auto tokens = getTokens("123 + 456", KEYWORDS_ENGLISH);

  ASSERT_EQ(tokens.size(), 4);
  AssertTokenSpan(tokens[0], TokenType::NUMBER, "123", 0, 3);
  AssertTokenSpan(tokens[1], TokenType::PLUS, "+", 4, 5);
  AssertTokenSpan(tokens[2], TokenType::NUMBER, "456", 6, 9);
  AssertTokenSpan(tokens[3], TokenType::END_OF_FILE, "", 9, 9);
}

TEST_F(LexerTest, HandlesConditionalGt) {
  auto tokens = getTokens("x > 0", KEYWORDS_ENGLISH);

  ASSERT_EQ(tokens.size(), 4);
  AssertTokenSpan(tokens[0], TokenType::IDENTIFIER, "x", 0, 1);
  AssertTokenSpan(tokens[1], TokenType::GREATER_THAN, ">", 2, 3);
  AssertTokenSpan(tokens[2], TokenType::NUMBER, "0", 4, 5);
  AssertTokenSpan(tokens[3], TokenType::END_OF_FILE, "", 5, 5);
}

TEST_F(LexerTest, HandlesAccentedIdentifiers) {
  auto tokens = getTokens("piñata + caffè * élite", KEYWORDS_ENGLISH);

  ASSERT_EQ(tokens.size(), 6);
  AssertTokenSpan(tokens[0], TokenType::IDENTIFIER, "piñata", 0, 7);
  AssertTokenSpan(tokens[1], TokenType::PLUS, "+", 8, 9);
  AssertTokenSpan(tokens[2], TokenType::IDENTIFIER, "caffè", 10, 16);
  AssertTokenSpan(tokens[3], TokenType::MULTIPLY, "*", 17, 18);
  AssertTokenSpan(tokens[4], TokenType::IDENTIFIER, "élite", 19, 25);
  AssertTokenSpan(tokens[5], TokenType::END_OF_FILE, "", 25, 25);
}

TEST_F(LexerTest, HandlesComplexIdentifiers) {
  auto tokens = getTokens("_var123_tempé", KEYWORDS_ENGLISH);

  ASSERT_EQ(tokens.size(), 2);
  AssertTokenSpan(tokens[0], TokenType::IDENTIFIER, "_var123_tempé", 0, 14);
  AssertTokenSpan(tokens[1], TokenType::END_OF_FILE, "", 14, 14);
}

TEST_F(LexerTest, IgnoresExtraneousWhitespace) {
  auto tokens = getTokens("  89   \n \t  +  \r  variable  ", KEYWORDS_ENGLISH);

  ASSERT_EQ(tokens.size(), 4);
  AssertTokenSpan(tokens[0], TokenType::NUMBER, "89", 2, 4);
  AssertTokenSpan(tokens[1], TokenType::PLUS, "+", 12, 13);
  AssertTokenSpan(tokens[2], TokenType::IDENTIFIER, "variable", 18, 26);
  AssertTokenSpan(tokens[3], TokenType::END_OF_FILE, "", 28, 28);
}

TEST_F(LexerTest, HandlesCompoundOperators) {
  auto tokens = getTokens("x += 5 = y && z || a *= 2", KEYWORDS_ENGLISH);

  ASSERT_EQ(tokens.size(), 12);
  AssertTokenSpan(tokens[0], TokenType::IDENTIFIER, "x", 0, 1);
  AssertTokenSpan(tokens[1], TokenType::PLUS_EQUALS, "+=", 2, 4);
  AssertTokenSpan(tokens[2], TokenType::NUMBER, "5", 5, 6);
  AssertTokenSpan(tokens[3], TokenType::EQUALS, "=", 7, 8);
  AssertTokenSpan(tokens[4], TokenType::IDENTIFIER, "y", 9, 10);
  AssertTokenSpan(tokens[5], TokenType::AND, "&&", 11, 13);
  AssertTokenSpan(tokens[6], TokenType::IDENTIFIER, "z", 14, 15);
  AssertTokenSpan(tokens[7], TokenType::OR, "||", 16, 18);
  AssertTokenSpan(tokens[8], TokenType::IDENTIFIER, "a", 19, 20);
  AssertTokenSpan(tokens[9], TokenType::STAR_EQUALS, "*=", 21, 23);
  AssertTokenSpan(tokens[10], TokenType::NUMBER, "2", 24, 25);
  AssertTokenSpan(tokens[11], TokenType::END_OF_FILE, "", 25, 25);
}

TEST_F(LexerTest, DistinguishesSingleFromDouble) {
  auto tokens = getTokens("+ += := =", KEYWORDS_ENGLISH);

  ASSERT_EQ(tokens.size(), 5);
  AssertTokenSpan(tokens[0], TokenType::PLUS, "+", 0, 1);
  AssertTokenSpan(tokens[1], TokenType::PLUS_EQUALS, "+=", 2, 4);
  AssertTokenSpan(tokens[2], TokenType::ASSIGNMENT, ":=", 5, 7);
  AssertTokenSpan(tokens[3], TokenType::EQUALS, "=", 8, 9);
  AssertTokenSpan(tokens[4], TokenType::END_OF_FILE, "", 9, 9);
}

TEST_F(LexerTest, Bars) {
  auto tokens = getTokens("| || |||", KEYWORDS_ENGLISH);

  ASSERT_EQ(tokens.size(), 5);
  AssertTokenSpan(tokens[0], TokenType::BAR, "|", 0, 1);
  AssertTokenSpan(tokens[1], TokenType::OR, "||", 2, 4);
  AssertTokenSpan(tokens[2], TokenType::OR, "||", 5, 7);
  AssertTokenSpan(tokens[3], TokenType::BAR, "|", 7, 8);
  AssertTokenSpan(tokens[4], TokenType::END_OF_FILE, "", 8, 8);
}

TEST_F(LexerTest, Dots) {
  auto tokens = getTokens(". .. ...", KEYWORDS_ENGLISH);

  ASSERT_EQ(tokens.size(), 4);
  AssertTokenSpan(tokens[0], TokenType::DOT, ".", 0, 1);
  AssertTokenSpan(tokens[1], TokenType::UNKNOWN, "..", 2, 4);
  AssertTokenSpan(tokens[2], TokenType::VARIADIC, "...", 5, 8);
  AssertTokenSpan(tokens[3], TokenType::END_OF_FILE, "", 8, 8);
}

TEST_F(LexerTest, EmptyString) {
  auto tokens = getTokens("", KEYWORDS_ENGLISH);

  ASSERT_EQ(tokens.size(), 1);
  AssertTokenSpan(tokens[0], TokenType::END_OF_FILE, "", 0, 0);
}

TEST_F(LexerTest, LetStatement) {
  auto tokens = getTokens("let x := 42;", KEYWORDS_ENGLISH);

  ASSERT_EQ(tokens.size(), 6);
  AssertTokenSpan(tokens[0], TokenType::LET, "let", 0, 3);
  AssertTokenSpan(tokens[1], TokenType::IDENTIFIER, "x", 4, 5);
  AssertTokenSpan(tokens[2], TokenType::ASSIGNMENT, ":=", 6, 8);
  AssertTokenSpan(tokens[3], TokenType::NUMBER, "42", 9, 11);
  AssertTokenSpan(tokens[4], TokenType::SEMICOLON, ";", 11, 12);
  AssertTokenSpan(tokens[5], TokenType::END_OF_FILE, "", 12, 12);
}

TEST_F(LexerTest, StringExpression) {
  auto tokens = getTokens("\"Salam\"", KEYWORDS_ENGLISH);

  ASSERT_EQ(tokens.size(), 2);
  AssertTokenSpan(tokens[0], TokenType::STRING_LITERAL, "Salam", 0, 7);
  AssertTokenSpan(tokens[1], TokenType::END_OF_FILE, "", 7, 7);
}

TEST_F(LexerTest, StructDeclaration) {
  auto tokens = getTokens("struct Point { x int }", KEYWORDS_ENGLISH);

  ASSERT_EQ(tokens.size(), 7);
  AssertTokenSpan(tokens[0], TokenType::STRUCT, "struct", 0, 6);
  AssertTokenSpan(tokens[1], TokenType::IDENTIFIER, "Point", 7, 12);
  AssertTokenSpan(tokens[2], TokenType::OPEN_CURLY, "{", 13, 14);
  AssertTokenSpan(tokens[3], TokenType::IDENTIFIER, "x", 15, 16);
  AssertTokenSpan(tokens[4], TokenType::INT, "int", 17, 20);
  AssertTokenSpan(tokens[5], TokenType::CLOSE_CURLY, "}", 21, 22);
  AssertTokenSpan(tokens[6], TokenType::END_OF_FILE, "", 22, 22);
}

TEST_F(LexerTest, StructDeclarationFloat) {
  auto tokens = getTokens("struct Point { x float }", KEYWORDS_ENGLISH);

  ASSERT_EQ(tokens.size(), 7);
  AssertTokenSpan(tokens[0], TokenType::STRUCT, "struct", 0, 6);
  AssertTokenSpan(tokens[1], TokenType::IDENTIFIER, "Point", 7, 12);
  AssertTokenSpan(tokens[2], TokenType::OPEN_CURLY, "{", 13, 14);
  AssertTokenSpan(tokens[3], TokenType::IDENTIFIER, "x", 15, 16);
  AssertTokenSpan(tokens[4], TokenType::FLOAT, "float", 17, 22);
  AssertTokenSpan(tokens[5], TokenType::CLOSE_CURLY, "}", 23, 24);
  AssertTokenSpan(tokens[6], TokenType::END_OF_FILE, "", 24, 24);
}

TEST_F(LexerTest, StringExpressionWithNumbers) {
  auto tokens = getTokens("\"Age: 123\"", KEYWORDS_ENGLISH);

  ASSERT_EQ(tokens.size(), 2);
  AssertTokenSpan(tokens[0], TokenType::STRING_LITERAL, "Age: 123", 0, 10);
  AssertTokenSpan(tokens[1], TokenType::END_OF_FILE, "", 10, 10);
}

TEST_F(LexerTest, PrintAndPrintF) {
  auto tokens = getTokens("print print_f", KEYWORDS_ENGLISH);

  ASSERT_EQ(tokens.size(), 3);
  AssertTokenSpan(tokens[0], TokenType::PRINT, "print", 0, 5);
  AssertTokenSpan(tokens[1], TokenType::PRINT_F, "print_f", 6, 13);
  AssertTokenSpan(tokens[2], TokenType::END_OF_FILE, "", 13, 13);
}

TEST_F(LexerTest, BlankString) {
  auto tokens = getTokens(" ", KEYWORDS_ENGLISH);

  ASSERT_EQ(tokens.size(), 1);
  AssertTokenSpan(tokens[0], TokenType::END_OF_FILE, "", 1, 1);
}

TEST_F(LexerTest, Dialect) {
  auto tokens = getTokens("dialect:english;", KEYWORDS_ENGLISH);

  ASSERT_EQ(tokens.size(), 5);
  AssertTokenSpan(tokens[0], TokenType::DIALECT, "dialect", 0, 7);
  AssertTokenSpan(tokens[1], TokenType::COLON, ":", 7, 8);
  AssertTokenSpan(tokens[2], TokenType::IDENTIFIER, "english", 8, 15);
  AssertTokenSpan(tokens[3], TokenType::SEMICOLON, ";", 15, 16);
  AssertTokenSpan(tokens[4], TokenType::END_OF_FILE, "", 16, 16);
}

TEST_F(LexerTest, Module_Path) {
  auto tokens = getTokens("math::sqrt", KEYWORDS_ENGLISH);

  ASSERT_EQ(tokens.size(), 4);
  AssertTokenSpan(tokens[0], TokenType::IDENTIFIER, "math", 0, 4);
  AssertTokenSpan(tokens[1], TokenType::DOUBLE_COLON, "::", 4, 6);
  AssertTokenSpan(tokens[2], TokenType::IDENTIFIER, "sqrt", 6, 10);
}

TEST_F(LexerTest, Byte_Literals) {
  Lexer lexer(R"('a' '\'' '\n' 'ab' '\q' 'c)", KEYWORDS_ENGLISH);
  auto tokens = lexer.tokenize();

  ASSERT_EQ(tokens.size(), 7);
  EXPECT_EQ(tokens[0].type, TokenType::BYTE_LITERAL);
  EXPECT_EQ(tokens[0].value, "a");
  EXPECT_EQ(tokens[1].value, "'");
  EXPECT_EQ(tokens[2].value, "\n");
  EXPECT_EQ(tokens[3].value, "ab");
  EXPECT_EQ(tokens[4].value, "\\q");
  EXPECT_EQ(tokens[5].type, TokenType::UNKNOWN);
}

TEST_F(LexerTest, Any_In_Every_Dialect) {
  for (const auto &[dialect, keywords] : DIALECTS) {
    auto tokens = getTokens("any anyone", *keywords);
    ASSERT_EQ(tokens.size(), 3) << dialect;
    AssertTokenSpan(tokens[0], TokenType::ANY, "any", 0, 3);
    AssertTokenSpan(tokens[1], TokenType::IDENTIFIER, "anyone", 4, 10);
  }
}

TEST_F(LexerTest, Map_In_Every_Dialect) {
  for (const auto &[dialect, keywords] : DIALECTS) {
    auto tokens = getTokens("map maps", *keywords);
    ASSERT_EQ(tokens.size(), 3) << dialect;
    AssertTokenSpan(tokens[0], TokenType::MAP, "map", 0, 3);
    AssertTokenSpan(tokens[1], TokenType::IDENTIFIER, "maps", 4, 8);
  }
}

TEST_F(LexerTest, BreakAndContinueInEveryDialect) {
  auto malinke = getTokens("lo taanye", KEYWORDS_MALINKE);
  ASSERT_EQ(malinke.size(), 3);
  AssertTokenSpan(malinke[0], TokenType::BREAK, "lo", 0, 2);
  AssertTokenSpan(malinke[1], TokenType::CONTINUE, "taanye", 3, 9);

  auto soussou = getTokens("ti siga", KEYWORDS_SOUSSOU);
  ASSERT_EQ(soussou.size(), 3);
  AssertTokenSpan(soussou[0], TokenType::BREAK, "ti", 0, 2);
  AssertTokenSpan(soussou[1], TokenType::CONTINUE, "siga", 3, 7);

  auto wolof = getTokens("taxaw wéy", KEYWORDS_WOLOF);
  ASSERT_EQ(wolof.size(), 3);
  AssertTokenSpan(wolof[0], TokenType::BREAK, "taxaw", 0, 5);
  AssertTokenSpan(wolof[1], TokenType::CONTINUE, "wéy", 6, 10);

  auto igbo = getTokens("kwụsị gaba", KEYWORDS_IGBO);
  ASSERT_EQ(igbo.size(), 3);
  AssertTokenSpan(igbo[0], TokenType::BREAK, "kwụsị", 0, 9);
  AssertTokenSpan(igbo[1], TokenType::CONTINUE, "gaba", 10, 14);

  auto swahili = getTokens("sitisha endelea", KEYWORDS_SWAHILI);
  ASSERT_EQ(swahili.size(), 3);
  AssertTokenSpan(swahili[0], TokenType::BREAK, "sitisha", 0, 7);
  AssertTokenSpan(swahili[1], TokenType::CONTINUE, "endelea", 8, 15);

  auto yoruba = getTokens("dúró tẹ̀síwájú", KEYWORDS_YORUBA);
  ASSERT_EQ(yoruba.size(), 3);
  AssertTokenSpan(yoruba[0], TokenType::BREAK, "dúró", 0, 6);
  AssertTokenSpan(yoruba[1], TokenType::CONTINUE, "tẹ̀síwájú", 7, 22);
}

TEST_F(LexerTest, Size_In_English) {
  auto tokens = getTokens("size", KEYWORDS_ENGLISH);

  ASSERT_EQ(tokens.size(), 2);
  AssertTokenSpan(tokens[0], TokenType::SIZE, "size", 0, 4);
}

TEST_F(LexerTest, Size_In_French) {
  auto tokens = getTokens("taille", KEYWORDS_FRENCH);

  ASSERT_EQ(tokens.size(), 2);
  AssertTokenSpan(tokens[0], TokenType::SIZE, "taille", 0, 6);
}

TEST_F(LexerTest, Size_In_Malinke) {
  auto tokens = getTokens("size", KEYWORDS_MALINKE);

  ASSERT_EQ(tokens.size(), 2);
  AssertTokenSpan(tokens[0], TokenType::SIZE, "size", 0, 4);
}

TEST_F(LexerTest, Size_In_Soussou) {
  auto tokens = getTokens("size", KEYWORDS_SOUSSOU);

  ASSERT_EQ(tokens.size(), 2);
  AssertTokenSpan(tokens[0], TokenType::SIZE, "size", 0, 4);
}

TEST_F(LexerTest, Size_In_Wolof) {
  auto tokens = getTokens("dayo", KEYWORDS_WOLOF);

  ASSERT_EQ(tokens.size(), 2);
  AssertTokenSpan(tokens[0], TokenType::SIZE, "dayo", 0, 4);
}

TEST_F(LexerTest, Size_In_Igbo) {
  auto tokens = getTokens("nha", KEYWORDS_IGBO);

  ASSERT_EQ(tokens.size(), 2);
  AssertTokenSpan(tokens[0], TokenType::SIZE, "nha", 0, 3);
}

TEST_F(LexerTest, Size_In_Swahili) {
  auto tokens = getTokens("ukubwa", KEYWORDS_SWAHILI);

  ASSERT_EQ(tokens.size(), 2);
  AssertTokenSpan(tokens[0], TokenType::SIZE, "ukubwa", 0, 6);
}

TEST_F(LexerTest, Size_In_Yoruba) {
  auto tokens = getTokens("ìwọ̀n", KEYWORDS_YORUBA);

  ASSERT_EQ(tokens.size(), 2);
  AssertTokenSpan(tokens[0], TokenType::SIZE, "ìwọ̀n", 0, 9);
}

TEST_F(LexerTest, AllDialectKeywordsAreEqual) {
  ASSERT_EQ(KEYWORDS_ENGLISH.size(), 41);
  ASSERT_EQ(KEYWORDS_FRENCH.size(), 40);
  ASSERT_EQ(KEYWORDS_MALINKE.size(), 40);
  ASSERT_EQ(KEYWORDS_SOUSSOU.size(), 40);
  ASSERT_EQ(KEYWORDS_WOLOF.size(), 40);
  ASSERT_EQ(KEYWORDS_IGBO.size(), 40);
  ASSERT_EQ(KEYWORDS_SWAHILI.size(), 40);
  ASSERT_EQ(KEYWORDS_YORUBA.size(), 40);
}

TEST_F(LexerTest, FrencDialect) {
  auto tokens =
      getTokens("dialecte constante fonction sinon si tantque demarrer "
                "afficher retourner structure variable entier entier64 octet "
                "erreur decimal chaine booleen et ou vrai faux variadique zero "
                "afficher_f",
                KEYWORDS_FRENCH);

  ASSERT_EQ(tokens.size(), 26);
  AssertTokenSpan(tokens[0], TokenType::DIALECT, "dialecte", 0, 8);
  AssertTokenSpan(tokens[1], TokenType::CONST, "constante", 9, 18);
  AssertTokenSpan(tokens[3], TokenType::ELSE, "sinon", 28, 33);
  AssertTokenSpan(tokens[4], TokenType::IF, "si", 34, 36);
  AssertTokenSpan(tokens[5], TokenType::WHILE, "tantque", 37, 44);
  AssertTokenSpan(tokens[6], TokenType::MAIN, "demarrer", 45, 53);
  AssertTokenSpan(tokens[7], TokenType::PRINT, "afficher", 54, 62);
  AssertTokenSpan(tokens[8], TokenType::RETURN, "retourner", 63, 72);
  AssertTokenSpan(tokens[9], TokenType::STRUCT, "structure", 73, 82);
  AssertTokenSpan(tokens[10], TokenType::LET, "variable", 83, 91);
  AssertTokenSpan(tokens[11], TokenType::INT, "entier", 92, 98);
  AssertTokenSpan(tokens[12], TokenType::INT64, "entier64", 99, 107);
  AssertTokenSpan(tokens[13], TokenType::BYTE, "octet", 108, 113);
  AssertTokenSpan(tokens[14], TokenType::ERROR, "erreur", 114, 120);
  AssertTokenSpan(tokens[15], TokenType::FLOAT, "decimal", 121, 128);
  AssertTokenSpan(tokens[16], TokenType::STRING, "chaine", 129, 135);
  AssertTokenSpan(tokens[17], TokenType::BOOL, "booleen", 136, 143);
  AssertTokenSpan(tokens[18], TokenType::AND, "et", 144, 146);
  AssertTokenSpan(tokens[19], TokenType::OR, "ou", 147, 149);
  AssertTokenSpan(tokens[20], TokenType::TRUE, "vrai", 150, 154);
  AssertTokenSpan(tokens[21], TokenType::FALSE, "faux", 155, 159);
  AssertTokenSpan(tokens[22], TokenType::VARIADIC, "variadique", 160, 170);
  AssertTokenSpan(tokens[23], TokenType::ZERO, "zero", 171, 175);
  AssertTokenSpan(tokens[24], TokenType::PRINT_F, "afficher_f", 176, 186);
  AssertTokenSpan(tokens[25], TokenType::END_OF_FILE, "", 186, 186);
}

TEST_F(LexerTest, MalinkeDialect) {
  auto tokens = getTokens(
      "tintin kan baara wala ni tuma atö daminen yira segin "
      "joyoro jatelen jate jate64 seben fili caaman foy tinye wouya tinyejate "
      "ani walima octet yira_f",
      KEYWORDS_MALINKE);

  ASSERT_EQ(tokens.size(), 26);
  AssertTokenSpan(tokens[0], TokenType::CONST, "tintin", 0, 6);
  AssertTokenSpan(tokens[1], TokenType::DIALECT, "kan", 7, 10);
  AssertTokenSpan(tokens[2], TokenType::FUNCTION, "baara", 11, 16);
  AssertTokenSpan(tokens[3], TokenType::ELSE, "wala", 17, 21);
  AssertTokenSpan(tokens[4], TokenType::IF, "ni", 22, 24);
  AssertTokenSpan(tokens[5], TokenType::WHILE, "tuma", 25, 29);
  AssertTokenSpan(tokens[6], TokenType::LET, "atö", 30, 34);
  AssertTokenSpan(tokens[7], TokenType::MAIN, "daminen", 35, 42);
  AssertTokenSpan(tokens[8], TokenType::PRINT, "yira", 43, 47);
  AssertTokenSpan(tokens[9], TokenType::RETURN, "segin", 48, 53);
  AssertTokenSpan(tokens[10], TokenType::STRUCT, "joyoro", 54, 60);
  AssertTokenSpan(tokens[11], TokenType::FLOAT, "jatelen", 61, 68);
  AssertTokenSpan(tokens[12], TokenType::INT, "jate", 69, 73);
  AssertTokenSpan(tokens[13], TokenType::INT64, "jate64", 74, 80);
  AssertTokenSpan(tokens[14], TokenType::STRING, "seben", 81, 86);
  AssertTokenSpan(tokens[15], TokenType::ERROR, "fili", 87, 91);
  AssertTokenSpan(tokens[16], TokenType::VARIADIC, "caaman", 92, 98);
  AssertTokenSpan(tokens[17], TokenType::ZERO, "foy", 99, 102);
  AssertTokenSpan(tokens[18], TokenType::TRUE, "tinye", 103, 108);
  AssertTokenSpan(tokens[19], TokenType::FALSE, "wouya", 109, 114);
  AssertTokenSpan(tokens[20], TokenType::BOOL, "tinyejate", 115, 124);
  AssertTokenSpan(tokens[21], TokenType::AND, "ani", 125, 128);
  AssertTokenSpan(tokens[22], TokenType::OR, "walima", 129, 135);
  AssertTokenSpan(tokens[23], TokenType::BYTE, "octet", 136, 141);
  AssertTokenSpan(tokens[24], TokenType::PRINT_F, "yira_f", 142, 148);
  AssertTokenSpan(tokens[25], TokenType::END_OF_FILE, "", 148, 148);
}

TEST_F(LexerTest, SoussouDialect) {
  auto tokens =
      getTokens("danyi khuien wali xamuara xa be kouicé sodé masen gbilen "
                "fokhi desimali konti konti64 sèbèli foutoura gbegbe maba true "
                "false bool "
                "nun hanma octet masen_f",
                KEYWORDS_SOUSSOU);

  ASSERT_EQ(tokens.size(), 26);
  AssertTokenSpan(tokens[0], TokenType::CONST, "danyi", 0, 5);
  AssertTokenSpan(tokens[1], TokenType::DIALECT, "khuien", 6, 12);
  AssertTokenSpan(tokens[2], TokenType::FUNCTION, "wali", 13, 17);
  AssertTokenSpan(tokens[3], TokenType::ELSE, "xamuara", 18, 25);
  AssertTokenSpan(tokens[4], TokenType::IF, "xa", 26, 28);
  AssertTokenSpan(tokens[5], TokenType::WHILE, "be", 29, 31);
  AssertTokenSpan(tokens[6], TokenType::LET, "kouicé", 32, 39);
  AssertTokenSpan(tokens[7], TokenType::MAIN, "sodé", 40, 45);
  AssertTokenSpan(tokens[8], TokenType::PRINT, "masen", 46, 51);
  AssertTokenSpan(tokens[9], TokenType::RETURN, "gbilen", 52, 58);
  AssertTokenSpan(tokens[10], TokenType::STRUCT, "fokhi", 59, 64);
  AssertTokenSpan(tokens[11], TokenType::FLOAT, "desimali", 65, 73);
  AssertTokenSpan(tokens[12], TokenType::INT, "konti", 74, 79);
  AssertTokenSpan(tokens[13], TokenType::INT64, "konti64", 80, 87);
  AssertTokenSpan(tokens[14], TokenType::STRING, "sèbèli", 88, 96);
  AssertTokenSpan(tokens[15], TokenType::ERROR, "foutoura", 97, 105);
  AssertTokenSpan(tokens[16], TokenType::VARIADIC, "gbegbe", 106, 112);
  AssertTokenSpan(tokens[17], TokenType::ZERO, "maba", 113, 117);
  AssertTokenSpan(tokens[18], TokenType::TRUE, "true", 118, 122);
  AssertTokenSpan(tokens[19], TokenType::FALSE, "false", 123, 128);
  AssertTokenSpan(tokens[20], TokenType::BOOL, "bool", 129, 133);
  AssertTokenSpan(tokens[21], TokenType::AND, "nun", 134, 137);
  AssertTokenSpan(tokens[22], TokenType::OR, "hanma", 138, 143);
  AssertTokenSpan(tokens[23], TokenType::BYTE, "octet", 144, 149);
  AssertTokenSpan(tokens[24], TokenType::PRINT_F, "masen_f", 150, 157);
  AssertTokenSpan(tokens[25], TokenType::END_OF_FILE, "", 157, 157);
}

TEST_F(LexerTest, WolofDialect) {
  auto tokens =
      getTokens("sax làkk doxalin sudee sudul feek dencukaay tàmbali wone "
                "delloo mbooloo fukkeel lëmm lëmm64 mbind njumte bari tus dëgg "
                "safaan bool ak mbaa octet wone_f",
                KEYWORDS_WOLOF);

  ASSERT_EQ(tokens.size(), 26);
  AssertTokenSpan(tokens[0], TokenType::CONST, "sax", 0, 3);
  AssertTokenSpan(tokens[1], TokenType::DIALECT, "làkk", 4, 9);
  AssertTokenSpan(tokens[2], TokenType::FUNCTION, "doxalin", 10, 17);
  AssertTokenSpan(tokens[3], TokenType::IF, "sudee", 18, 23);
  AssertTokenSpan(tokens[4], TokenType::ELSE, "sudul", 24, 29);
  AssertTokenSpan(tokens[5], TokenType::WHILE, "feek", 30, 34);
  AssertTokenSpan(tokens[6], TokenType::LET, "dencukaay", 35, 44);
  AssertTokenSpan(tokens[7], TokenType::MAIN, "tàmbali", 45, 53);
  AssertTokenSpan(tokens[8], TokenType::PRINT, "wone", 54, 58);
  AssertTokenSpan(tokens[9], TokenType::RETURN, "delloo", 59, 65);
  AssertTokenSpan(tokens[10], TokenType::STRUCT, "mbooloo", 66, 73);
  AssertTokenSpan(tokens[11], TokenType::FLOAT, "fukkeel", 74, 81);
  AssertTokenSpan(tokens[12], TokenType::INT, "lëmm", 82, 87);
  AssertTokenSpan(tokens[13], TokenType::INT64, "lëmm64", 88, 95);
  AssertTokenSpan(tokens[14], TokenType::STRING, "mbind", 96, 101);
  AssertTokenSpan(tokens[15], TokenType::ERROR, "njumte", 102, 108);
  AssertTokenSpan(tokens[16], TokenType::VARIADIC, "bari", 109, 113);
  AssertTokenSpan(tokens[17], TokenType::ZERO, "tus", 114, 117);
  AssertTokenSpan(tokens[18], TokenType::TRUE, "dëgg", 118, 123);
  AssertTokenSpan(tokens[19], TokenType::FALSE, "safaan", 124, 130);
  AssertTokenSpan(tokens[20], TokenType::BOOL, "bool", 131, 135);
  AssertTokenSpan(tokens[21], TokenType::AND, "ak", 136, 138);
  AssertTokenSpan(tokens[22], TokenType::OR, "mbaa", 139, 143);
  AssertTokenSpan(tokens[23], TokenType::BYTE, "octet", 144, 149);
  AssertTokenSpan(tokens[24], TokenType::PRINT_F, "wone_f", 150, 156);
  AssertTokenSpan(tokens[25], TokenType::END_OF_FILE, "", 156, 156);
}

TEST_F(LexerTest, IgboDialect) {
  auto tokens =
      getTokens("oluasusu ka ogidi maobu oburu dika oru weghachi mbido "
                "deputa nhazi ezigbo ụgha ezigha mkpụrụ ofe onuogugu "
                "onuogugu64 ederede njehie ogologo efu "
                "na mobu deputa_f",
                KEYWORDS_IGBO);

  ASSERT_EQ(tokens.size(), 26);
  AssertTokenSpan(tokens[0], TokenType::DIALECT, "oluasusu", 0, 8);
  AssertTokenSpan(tokens[1], TokenType::LET, "ka", 9, 11);
  AssertTokenSpan(tokens[2], TokenType::CONST, "ogidi", 12, 17);
  AssertTokenSpan(tokens[3], TokenType::ELSE, "maobu", 18, 23);
  AssertTokenSpan(tokens[4], TokenType::IF, "oburu", 24, 29);
  AssertTokenSpan(tokens[5], TokenType::WHILE, "dika", 30, 34);
  AssertTokenSpan(tokens[6], TokenType::FUNCTION, "oru", 35, 38);
  AssertTokenSpan(tokens[7], TokenType::RETURN, "weghachi", 39, 47);
  AssertTokenSpan(tokens[8], TokenType::MAIN, "mbido", 48, 53);
  AssertTokenSpan(tokens[9], TokenType::PRINT, "deputa", 54, 60);
  AssertTokenSpan(tokens[10], TokenType::STRUCT, "nhazi", 61, 66);
  AssertTokenSpan(tokens[11], TokenType::TRUE, "ezigbo", 67, 73);
  AssertTokenSpan(tokens[12], TokenType::FALSE, "ụgha", 74, 80);
  AssertTokenSpan(tokens[13], TokenType::BOOL, "ezigha", 81, 87);
  AssertTokenSpan(tokens[14], TokenType::BYTE, "mkpụrụ", 88, 98);
  AssertTokenSpan(tokens[15], TokenType::FLOAT, "ofe", 99, 102);
  AssertTokenSpan(tokens[16], TokenType::INT, "onuogugu", 103, 111);
  AssertTokenSpan(tokens[17], TokenType::INT64, "onuogugu64", 112, 122);
  AssertTokenSpan(tokens[18], TokenType::STRING, "ederede", 123, 130);
  AssertTokenSpan(tokens[19], TokenType::ERROR, "njehie", 131, 137);
  AssertTokenSpan(tokens[20], TokenType::VARIADIC, "ogologo", 138, 145);
  AssertTokenSpan(tokens[21], TokenType::ZERO, "efu", 146, 149);
  AssertTokenSpan(tokens[22], TokenType::AND, "na", 150, 152);
  AssertTokenSpan(tokens[23], TokenType::OR, "mobu", 153, 157);
  AssertTokenSpan(tokens[24], TokenType::PRINT_F, "deputa_f", 158, 166);
  AssertTokenSpan(tokens[25], TokenType::END_OF_FILE, "", 166, 166);
}

TEST_F(LexerTest, SwahiliDialect) {
  auto tokens = getTokens(
      "acha thabiti kama sivyo wakati kazi rudisha anza chapisha "
      "muundo kweli uongo bool baiti desimali namba namba64 maneno kosa "
      "lahaja na au anuwai sifuri chapisha_f",
      KEYWORDS_SWAHILI);

  ASSERT_EQ(tokens.size(), 26);
  AssertTokenSpan(tokens[0], TokenType::LET, "acha", 0, 4);
  AssertTokenSpan(tokens[1], TokenType::CONST, "thabiti", 5, 12);
  AssertTokenSpan(tokens[2], TokenType::IF, "kama", 13, 17);
  AssertTokenSpan(tokens[3], TokenType::ELSE, "sivyo", 18, 23);
  AssertTokenSpan(tokens[4], TokenType::WHILE, "wakati", 24, 30);
  AssertTokenSpan(tokens[5], TokenType::FUNCTION, "kazi", 31, 35);
  AssertTokenSpan(tokens[6], TokenType::RETURN, "rudisha", 36, 43);
  AssertTokenSpan(tokens[7], TokenType::MAIN, "anza", 44, 48);
  AssertTokenSpan(tokens[8], TokenType::PRINT, "chapisha", 49, 57);
  AssertTokenSpan(tokens[9], TokenType::STRUCT, "muundo", 58, 64);
  AssertTokenSpan(tokens[10], TokenType::TRUE, "kweli", 65, 70);
  AssertTokenSpan(tokens[11], TokenType::FALSE, "uongo", 71, 76);
  AssertTokenSpan(tokens[12], TokenType::BOOL, "bool", 77, 81);
  AssertTokenSpan(tokens[13], TokenType::BYTE, "baiti", 82, 87);
  AssertTokenSpan(tokens[14], TokenType::FLOAT, "desimali", 88, 96);
  AssertTokenSpan(tokens[15], TokenType::INT, "namba", 97, 102);
  AssertTokenSpan(tokens[16], TokenType::INT64, "namba64", 103, 110);
  AssertTokenSpan(tokens[17], TokenType::STRING, "maneno", 111, 117);
  AssertTokenSpan(tokens[18], TokenType::ERROR, "kosa", 118, 122);
  AssertTokenSpan(tokens[19], TokenType::DIALECT, "lahaja", 123, 129);
  AssertTokenSpan(tokens[20], TokenType::AND, "na", 130, 132);
  AssertTokenSpan(tokens[21], TokenType::OR, "au", 133, 135);
  AssertTokenSpan(tokens[22], TokenType::VARIADIC, "anuwai", 136, 142);
  AssertTokenSpan(tokens[23], TokenType::ZERO, "sifuri", 143, 149);
  AssertTokenSpan(tokens[24], TokenType::PRINT_F, "chapisha_f", 150, 160);
  AssertTokenSpan(tokens[25], TokenType::END_OF_FILE, "", 160, 160);
}

TEST_F(LexerTest, YorubaDialect) {
  auto tokens =
      getTokens("jẹ́ dandan bí míràn nígbàtí iṣẹ́ padà bẹ̀rẹ̀ tẹ̀jáde "
                "ètò òtítọ́ irọ́ bool byte float nọ́mbà nọ́mbà64 ọ̀rọ̀ àṣìṣe "
                "èdè àti tàbí oríṣiríṣi òdo tẹ̀jáde_f",
                KEYWORDS_YORUBA);

  ASSERT_EQ(tokens.size(), 26);
  AssertTokenSpan(tokens[0], TokenType::LET, "jẹ́", 0, 6);
  AssertTokenSpan(tokens[1], TokenType::CONST, "dandan", 7, 13);
  AssertTokenSpan(tokens[2], TokenType::IF, "bí", 14, 17);
  AssertTokenSpan(tokens[3], TokenType::ELSE, "míràn", 18, 25);
  AssertTokenSpan(tokens[4], TokenType::WHILE, "nígbàtí", 26, 36);
  AssertTokenSpan(tokens[5], TokenType::FUNCTION, "iṣẹ́", 37, 46);
  AssertTokenSpan(tokens[6], TokenType::RETURN, "padà", 47, 52);
  AssertTokenSpan(tokens[7], TokenType::MAIN, "bẹ̀rẹ̀", 53, 65);
  AssertTokenSpan(tokens[8], TokenType::PRINT, "tẹ̀jáde", 66, 77);
  AssertTokenSpan(tokens[9], TokenType::STRUCT, "ètò", 78, 83);
  AssertTokenSpan(tokens[10], TokenType::TRUE, "òtítọ́", 84, 95);
  AssertTokenSpan(tokens[11], TokenType::FALSE, "irọ́", 96, 103);
  AssertTokenSpan(tokens[12], TokenType::BOOL, "bool", 104, 108);
  AssertTokenSpan(tokens[13], TokenType::BYTE, "byte", 109, 113);
  AssertTokenSpan(tokens[14], TokenType::FLOAT, "float", 114, 119);
  AssertTokenSpan(tokens[15], TokenType::INT, "nọ́mbà", 120, 130);
  AssertTokenSpan(tokens[16], TokenType::INT64, "nọ́mbà64", 131, 143);
  AssertTokenSpan(tokens[17], TokenType::STRING, "ọ̀rọ̀", 144, 155);
  AssertTokenSpan(tokens[18], TokenType::ERROR, "àṣìṣe", 156, 167);
  AssertTokenSpan(tokens[19], TokenType::DIALECT, "èdè", 168, 173);
  AssertTokenSpan(tokens[20], TokenType::AND, "àti", 174, 178);
  AssertTokenSpan(tokens[21], TokenType::OR, "tàbí", 179, 185);
  AssertTokenSpan(tokens[22], TokenType::VARIADIC, "oríṣiríṣi", 186, 201);
  AssertTokenSpan(tokens[23], TokenType::ZERO, "òdo", 202, 206);
  AssertTokenSpan(tokens[24], TokenType::PRINT_F, "tẹ̀jáde_f", 207, 220);
  AssertTokenSpan(tokens[25], TokenType::END_OF_FILE, "", 220, 220);
}

TEST(LexerSpanTest, MultilineOffsets) {
  std::string source = "let a = 1;\nlet b = 2;";
  Lexer lexer(source, KEYWORDS_ENGLISH);
  auto tokens = lexer.tokenize();

  ASSERT_GE(tokens.size(), 11);
  AssertTokenSpan(tokens[0], TokenType::LET, "let", 0, 3);
  AssertTokenSpan(tokens[1], TokenType::IDENTIFIER, "a", 4, 5);
  AssertTokenSpan(tokens[2], TokenType::EQUALS, "=", 6, 7);
  AssertTokenSpan(tokens[3], TokenType::NUMBER, "1", 8, 9);
  AssertTokenSpan(tokens[4], TokenType::SEMICOLON, ";", 9, 10);
  AssertTokenSpan(tokens[5], TokenType::LET, "let", 11, 14);
  AssertTokenSpan(tokens[6], TokenType::IDENTIFIER, "b", 15, 16);
  AssertTokenSpan(tokens[7], TokenType::EQUALS, "=", 17, 18);
  AssertTokenSpan(tokens[8], TokenType::NUMBER, "2", 19, 20);
  AssertTokenSpan(tokens[9], TokenType::SEMICOLON, ";", 20, 21);
  AssertTokenSpan(tokens[10], TokenType::END_OF_FILE, "", 21, 21);
}

TEST(LexerSpanTest, Span_Details) {
  std::string source = R"(dialect:english;
    start() int{
      let x int := 2 + "10";
      return 0;
    }
  )";

  Lexer lexer(source, KEYWORDS_ENGLISH);
  auto tokens = lexer.tokenize();

  AssertTokenSpan(tokens[0], TokenType::DIALECT, "dialect", 0, 7);
  AssertTokenSpan(tokens[1], TokenType::COLON, ":", 7, 8);
  AssertTokenSpan(tokens[2], TokenType::IDENTIFIER, "english", 8, 15);
  AssertTokenSpan(tokens[3], TokenType::SEMICOLON, ";", 15, 16);

  AssertTokenSpan(tokens[4], TokenType::MAIN, "start", 21, 26);
  AssertTokenSpan(tokens[5], TokenType::OPEN_PAREN, "(", 26, 27);
  AssertTokenSpan(tokens[6], TokenType::CLOSE_PAREN, ")", 27, 28);
  AssertTokenSpan(tokens[7], TokenType::INT, "int", 29, 32);
  AssertTokenSpan(tokens[8], TokenType::OPEN_CURLY, "{", 32, 33);

  AssertTokenSpan(tokens[9], TokenType::LET, "let", 40, 43);
  AssertTokenSpan(tokens[10], TokenType::IDENTIFIER, "x", 44, 45);
  AssertTokenSpan(tokens[11], TokenType::INT, "int", 46, 49);
  AssertTokenSpan(tokens[12], TokenType::ASSIGNMENT, ":=", 50, 52);
  AssertTokenSpan(tokens[13], TokenType::NUMBER, "2", 53, 54);
  AssertTokenSpan(tokens[14], TokenType::PLUS, "+", 55, 56);
  AssertTokenSpan(tokens[15], TokenType::STRING_LITERAL, "10", 57, 61);
  AssertTokenSpan(tokens[16], TokenType::SEMICOLON, ";", 61, 62);

  AssertTokenSpan(tokens[17], TokenType::RETURN, "return", 69, 75);
  AssertTokenSpan(tokens[18], TokenType::NUMBER, "0", 76, 77);
  AssertTokenSpan(tokens[19], TokenType::SEMICOLON, ";", 77, 78);

  AssertTokenSpan(tokens[20], TokenType::CLOSE_CURLY, "}", 83, 84);

  AssertTokenSpan(tokens[21], TokenType::END_OF_FILE, "", 87, 87);
}

TEST_F(LexerTest, Comment) {
  auto tokens = getTokens("a # total\nb", KEYWORDS_ENGLISH);

  ASSERT_EQ(tokens.size(), 4);
  AssertTokenSpan(tokens[0], TokenType::IDENTIFIER, "a", 0, 1);
  AssertTokenSpan(tokens[1], TokenType::COMMENT, " total", 2, 9);
  AssertTokenSpan(tokens[2], TokenType::IDENTIFIER, "b", 10, 11);
  AssertTokenSpan(tokens[3], TokenType::END_OF_FILE, "", 11, 11);
}

TEST_F(LexerTest, Comment_At_The_End_Of_The_File) {
  auto tokens = getTokens("# prix payé", KEYWORDS_FRENCH);

  ASSERT_EQ(tokens.size(), 2);
  AssertTokenSpan(tokens[0], TokenType::COMMENT, " prix payé", 0, 12);
  AssertTokenSpan(tokens[1], TokenType::END_OF_FILE, "", 12, 12);
}

TEST_F(LexerTest, Comment_Without_Text) {
  auto tokens = getTokens("#\n", KEYWORDS_ENGLISH);

  ASSERT_EQ(tokens.size(), 2);
  AssertTokenSpan(tokens[0], TokenType::COMMENT, "", 0, 1);
  AssertTokenSpan(tokens[1], TokenType::END_OF_FILE, "", 2, 2);
}

TEST_F(LexerTest, Comment_With_A_Windows_Line_Ending) {
  auto tokens = getTokens("# total\r\nb", KEYWORDS_ENGLISH);

  ASSERT_EQ(tokens.size(), 3);
  AssertTokenSpan(tokens[0], TokenType::COMMENT, " total", 0, 7);
  AssertTokenSpan(tokens[1], TokenType::IDENTIFIER, "b", 9, 10);
  AssertTokenSpan(tokens[2], TokenType::END_OF_FILE, "", 10, 10);
}

TEST_F(LexerTest, Hash_In_A_String_Or_A_Byte) {
  auto tokens = getTokens("\"#1\" '#'", KEYWORDS_ENGLISH);

  ASSERT_EQ(tokens.size(), 3);
  AssertTokenSpan(tokens[0], TokenType::STRING_LITERAL, "#1", 0, 4);
  AssertTokenSpan(tokens[1], TokenType::BYTE_LITERAL, "#", 5, 8);
  AssertTokenSpan(tokens[2], TokenType::END_OF_FILE, "", 8, 8);
}
