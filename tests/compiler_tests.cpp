#include "support/jit_output_test.h"
#include "support/cli_test.h"

#include <unistd.h>

#include <compiler/codegen.h>
#include <cstdlib>
#include <errors/error.h>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <gtest/gtest.h>
#include <iterator>
#include <lexer/keywords.h>
#include <regex>
#include <set>
#include <stdexcept>
#include <string>
#include <sys/wait.h>
#include <vector>

static std::set<std::string> placeholdersIn(const Message &message) {
  const std::string text = message.title + message.label + message.help;
  const std::regex pattern("\\{[^}]*\\}");
  return {std::sregex_token_iterator(text.begin(), text.end(), pattern),
          std::sregex_token_iterator()};
}

TEST_F(JITOutputTest, Error_Without_A_Translation_Is_In_English) {
  std::string program = R"(
    làkk:wolof;
    tàmbali() lëmm {
      delloo nope::f();
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: unknown module 'nope'\n"
      "  --> swa_source:4:14\n"
      "   |\n"
      " 4 |       delloo nope::f();\n"
      "   |              "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m no nope.swa next to this file or in the standard "
      "library\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_End_Of_File_Shows_The_Missing_Symbol) {
  std::string program = R"(dialect:english; start() int { return 0;)";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: Unexpected end of file. Expected: '}'\n"
      "  --> swa_source:1:41\n"
      "   |\n"
      " 1 | dialect:english; start() int { return 0;\n"
      "   |                                         "
      "\x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_End_Of_File_Shows_The_Missing_Name) {
  std::string program = R"(dialect:english; func)";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: Unexpected end of file. Expected: a name\n"
      "  --> swa_source:1:22\n"
      "   |\n"
      " 1 | dialect:english; func\n"
      "   |                      "
      "\x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_End_Of_File_Shows_The_Missing_Symbol) {
  std::string program = R"(dialecte:french; demarrer() entier { retourner 0;)";

  std::string expected_diagnostic =
      "\x1B[1;31merreur\x1B[0m: fin de fichier inattendue, il manque '}'\n"
      "  --> swa_source:1:50\n"
      "   |\n"
      " 1 | dialecte:french; demarrer() entier { retourner 0;\n"
      "   |                                                  "
      "\x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_End_Of_File_Shows_The_Missing_Name) {
  std::string program = R"(dialecte:french; fonction)";

  std::string expected_diagnostic =
      "\x1B[1;31merreur\x1B[0m: fin de fichier inattendue, il manque un nom\n"
      "  --> swa_source:1:26\n"
      "   |\n"
      " 1 | dialecte:french; fonction\n"
      "   |                          "
      "\x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Print_Without_Semicolon) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      afficher(1)
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur\x1B[0m: l'instruction afficher doit se terminer par un "
      "point-virgule\n"
      "  --> swa_source:4:17\n"
      "   |\n"
      " 4 |       afficher(1)\n"
      "   |                 "
      "\x1B[1;31m^\x1B[0m\n"
      "   | \x1B[1;36maide\x1B[0m: ajoutez ; après l'instruction afficher\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Unclosed_Call) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      f(1, 2;
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur\x1B[0m: l'appel de fonction n'est pas fermé\n"
      "  --> swa_source:4:12\n"
      "   |\n"
      " 4 |       f(1, 2;\n"
      "   |            "
      "\x1B[1;31m^\x1B[0m il manque une ')' pour fermer la parenthèse ouverte\n"
      "   | \x1B[1;36maide\x1B[0m: ajoutez une parenthèse fermante après les "
      "arguments\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Missing_Expression) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      afficher(1 + );
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur\x1B[0m: une expression est attendue, mais on trouve )\n"
      "  --> swa_source:4:20\n"
      "   |\n"
      " 4 |       afficher(1 + );\n"
      "   |                    "
      "\x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Unknown_Name) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      afficher(note);
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: note n'existe pas\n"
      "  --> swa_source:4:16\n"
      "   |\n"
      " 4 |       afficher(note);\n"
      "   |                "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Incompatible_Type) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable x entier := "a";
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: type incompatible\n"
      "  --> swa_source:4:28\n"
      "   |\n"
      " 4 |       variable x entier := \"a\";\n"
      "   |                            "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m entier est "
      "attendu, mais on trouve chaine\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Names_The_Types_Inside_Types) {
  std::string program = R"(
    dialecte:french;
    fonction f(a *octet, b []chaine) {
    }
    demarrer() entier {
      f(zero, [[1.0, 2.0]]);
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: type d'argument incompatible\n"
      "  --> swa_source:6:15\n"
      "   |\n"
      " 6 |       f(zero, [[1.0, 2.0]]);\n"
      "   |               "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m l'argument 2 de "
      "'f' attend tableau[chaine], mais on trouve tableau[1 * tableau[2 * "
      "decimal]]\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest,
       Error_Without_A_Translation_Quotes_The_Keywords_Of_The_Dialect) {
  std::string program = R"(
    làkk:wolof;
    tàmbali() lëmm {
      taxaw;
      delloo 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Invalid taxaw\n"
      "  --> swa_source:4:7\n"
      "   |\n"
      " 4 |       taxaw;\n"
      "   |       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m 'taxaw' can only "
      "be used inside a 'feek' loop\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Several_Errors_Keep_Their_Order) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      afficher(note, 1 + "a", age);
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: note n'existe pas\n"
      "  --> swa_source:4:16\n"
      "   |\n"
      " 4 |       afficher(note, 1 + \"a\", age);\n"
      "   |                "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\n"
      "\n"
      "\x1B[1;31merreur de type\x1B[0m: types incompatibles dans l'addition\n"
      "  --> swa_source:4:22\n"
      "   |\n"
      " 4 |       afficher(note, 1 + \"a\", age);\n"
      "   |                      "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m impossible de faire entier + chaine\n"
      "\n"
      "\x1B[1;31merreur de type\x1B[0m: age n'existe pas\n"
      "  --> swa_source:4:31\n"
      "   |\n"
      " 4 |       afficher(note, 1 + \"a\", age);\n"
      "   |                               "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Mismatched_Comparison) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      si 1 = 2.0 { }
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: comparaison impossible\n"
      "  --> swa_source:4:10\n"
      "   |\n"
      " 4 |       si 1 = 2.0 { }\n"
      "   |          "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m impossible de comparer entier et decimal\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Not_Of_An_Int) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      si !1 { }
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: opération impossible\n"
      "  --> swa_source:4:10\n"
      "   |\n"
      " 4 |       si !1 { }\n"
      "   |          "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m l'opérateur '!' ne marche pas avec "
      "le type 'entier'\n"
      "   | \x1B[1;36maide\x1B[0m: L'opérateur '!' marche seulement avec un "
      "booleen.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Undefined_Struct) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable p Personne;
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de génération de code\x1B[0m: la structure Personne "
      "n'existe pas\n"
      "  --> swa_source:4:18\n"
      "   |\n"
      " 4 |       variable p Personne;\n"
      "   |                  "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Recursive_Struct) {
  std::string program = R"(
    dialecte:french;
    structure Noeud { suivant Noeud }
    demarrer() entier { retourner 0; }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de génération de code\x1B[0m: la structure 'Noeud' ne "
      "peut pas se contenir elle-même sans pointeur\n"
      "  --> swa_source:3:5\n"
      "   |\n"
      " 3 |     structure Noeud { suivant Noeud }\n"
      "   |     "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST(MessagesTest, Translations_Use_The_English_Placeholders) {
  const auto &english = MESSAGES.at("english").errors;
  for (const auto &[dialect, messages] : MESSAGES) {
    for (const auto &[id, message] : messages.errors) {
      ASSERT_EQ(english.count(id), 1u) << dialect << ": " << message.title;
      EXPECT_EQ(placeholdersIn(message), placeholdersIn(english.at(id)))
          << dialect << ": " << message.title;
    }
  }
}

TEST(MessagesTest, Placeholders_Are_Filled_Once) {
  EXPECT_EQ(
      fillPlaceholders("{a} and {b}", {{"a", "{b}"}, {"b", "two"}}, "english"),
      "{b} and two");
}

TEST_F(JITOutputTest, MissingSemiColonVarDecl) {
  std::string program = R"(
    dialect:english;
    start() int {
      let x int := 10
      return 0;
    }
  )";

  assertSwaOutput(program,
                  "\x1B[1;31merror\x1B[0m: expected variable declaration to "
                  "end with a semicolon\n  --> swa_source:4:20\n   |\n 4 |     "
                  "  let x int := 10\n   |                    "
                  "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n\n");
}

TEST_F(JITOutputTest, MissingSemiColonReturnStmt) {
  std::string program = R"(
    dialect:english;
    start() int {
      let x int := 10;
      return 0
    }
  )";

  assertSwaOutput(
      program, "\x1B[1;31merror\x1B[0m: return statement must be terminated by "
               "a semi colon\n  --> swa_source:5:14\n   |\n 5 |       return "
               "0\n   |              \x1B[1;31m^\x1B[0m\n   "
               "| \x1B[1;36mhelp\x1B[0m: add ; after the return statement\n\n");
}

TEST_F(JITOutputTest, MissingSemiColonPrintStmt) {
  std::string program = R"(
    dialect:english;
    start() int {
      print("test")
    }
  )";

  assertSwaOutput(
      program,
      "\x1B[1;31merror\x1B[0m: print statement must be terminated by a semi "
      "colon\n  --> swa_source:4:19\n   |\n 4 |       print(\"test\")\n   |    "
      "               \x1B[1;31m^\x1B[0m\n   | "
      "\x1B[1;36mhelp\x1B[0m: add ; after the print statement\n\n");
}

TEST_F(JITOutputTest, MissingSemiColonPrintfStmt) {
  std::string program = R"(
    dialect:english;
    start() int {
      print_f("test %d", x)
    }
  )";

  assertSwaOutput(
      program, "\x1B[1;31merror\x1B[0m: formatted print statement must be "
               "terminated by a semi colon\n  --> swa_source:4:27\n   |\n 4 |  "
               "     print_f(\"test %d\", x)\n   |                           "
               "\x1B[1;31m^\x1B[0m\n   | "
               "\x1B[1;36mhelp\x1B[0m: add ; after the print_f statement\n\n");
}

TEST_F(JITOutputTest, MissingCloseParentInFunctionCall) {
  std::string program = R"(
    dialect:english;
    start() int {
      call("test %d", x;
    }
  )";

  assertSwaOutput(
      program,
      "\x1B[1;31merror\x1B[0m: unclosed function call parameter block\n  --> "
      "swa_source:4:23\n   |\n 4 |       call(\"test %d\", x;\n   |            "
      "           \x1B[1;31m^\x1B[0m expected a closing ')' "
      "to match the open parenthesis\n   | \x1B[1;36mhelp\x1B[0m: add a "
      "closing parenthesis to terminate the call parameters list\n\n");
}

TEST_F(JITOutputTest, TestFrameworkAssertEqual) {
  std::string program = R"(
    dialect:english;

    func add_not_impl(a int, b int)int {
      return -1;
    }

    func add(a int, b int)int {
      return a + b;
    }

    test "assert equal success" {
      let result int := add(5, 5);

      assert_equal result, 10;
      assert_equal result, 11;
    }
  )";

  assertSwaTestOutput(
      program,
      "[RUN] swa_test_assert_equal_success\n  -> \x1B[31m[FAIL]\x1B[0m "
      "Expected 11, but got 10\n");
}

TEST_F(JITOutputTest, TestFrameworkAssertTrue) {
  std::string program = R"(
    dialect:english;
    test "assert true" {
      let b bool := false;
      assert_true 1 < 2;
      assert_true b;
    }
  )";

  assertSwaTestOutput(program,
                      "[RUN] swa_test_assert_true\n  -> \x1B[31m[FAIL]\x1B[0m "
                      "Expected true, but got false\n");
}

TEST_F(JITOutputTest, TestFrameworkAssertTrueOnInt) {
  std::string program = R"(
    dialect:english;
    test "t" {
      assert_true 3;
    }
  )";

  assertSwaTestOutput(
      program, "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n  --> "
               "swa_source:4:19\n   |\n 4 |       assert_true 3;\n   |         "
               "          \x1B[1;31m^\x1B[0m assert_true "
               "expects Bool but got Int\n\n");
}

TEST_F(JITOutputTest, TestFrameworkAssertFalse) {
  std::string program = R"(
    dialect:english;
    test "passes" {
      assert_false 2 < 1;
    }
    test "fails" {
      let b bool := true;
      assert_false b;
    }
  )";

  assertSwaTestOutput(program,
                      "[RUN] swa_test_passes\n  -> \x1B[32m[PASS]\x1B[0m\n"
                      "[RUN] swa_test_fails\n  -> \x1B[31m[FAIL]\x1B[0m "
                      "Expected false, but got true\n");
}

TEST_F(JITOutputTest, TestFrameworkAssertFalseOnInt) {
  std::string program = R"(
    dialect:english;
    test "t" {
      assert_false 3;
    }
  )";

  assertSwaTestOutput(
      program, "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n  --> "
               "swa_source:4:20\n   |\n 4 |       assert_false 3;\n   |        "
               "            \x1B[1;31m^\x1B[0m assert_false "
               "expects Bool but got Int\n\n");
}

TEST_F(JITOutputTest, TestFrameworkComparisonAsserts) {
  std::string program = R"(
    dialect:english;
    test "passes" {
      let x int := 2;
      let f float := 1.5;
      assert_not_equal 1, x;
      assert_less_than 1, x;
      assert_less_than_or_equals x, 2;
      assert_greater_than x, 1;
      assert_greater_than_or_equals 2, x;
      assert_less_than f, 2.5;
      assert_not_equal true, false;
    }
    test "fails" {
      let x int := 2;
      let f float := 1.5;
      assert_not_equal x, 2;
      assert_less_than 3, x;
      assert_less_than_or_equals 3, x;
      assert_greater_than 1, x;
      assert_greater_than_or_equals 1, x;
      assert_greater_than f, 2.5;
      assert_not_equal false, false;
    }
  )";

  assertSwaTestOutput(
      program, "[RUN] swa_test_passes\n  -> \x1B[32m[PASS]\x1B[0m\n"
               "[RUN] swa_test_fails\n"
               "  -> \x1B[31m[FAIL]\x1B[0m Expected 2 != 2\n"
               "  -> \x1B[31m[FAIL]\x1B[0m Expected 3 < 2\n"
               "  -> \x1B[31m[FAIL]\x1B[0m Expected 3 <= 2\n"
               "  -> \x1B[31m[FAIL]\x1B[0m Expected 1 > 2\n"
               "  -> \x1B[31m[FAIL]\x1B[0m Expected 1 >= 2\n"
               "  -> \x1B[31m[FAIL]\x1B[0m Expected 1.500000 > 2.500000\n"
               "  -> \x1B[31m[FAIL]\x1B[0m Expected false != false\n");
}

TEST_F(JITOutputTest, TestFrameworkComparisonAssertTypeMismatch) {
  std::string program = R"(
    dialect:english;
    test "t" {
      assert_less_than 1, 2.5;
    }
  )";

  assertSwaTestOutput(
      program,
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in comparison\n  --> "
      "swa_source:4:7\n   |\n 4 |       assert_less_than 1, 2.5;\n   |       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m Cannot compare Int with Float\n\n");
}

TEST_F(JITOutputTest, TestFrameworkAssertEqualFloatsStringsAndBools) {
  std::string program = R"(
    dialect:english;
    test "passes" {
      let f float := 1.5;
      let s string := "abc";
      let p *int := zero;
      assert_equal f, 1.5;
      assert_equal s, "abc";
      assert_equal true, true;
      assert_equal p, zero;
      assert_not_equal s, "abd";
    }
    test "fails" {
      let f float := 1.5;
      let s string := "abc";
      assert_equal f, 2.5;
      assert_equal s, "abd";
      assert_equal true, false;
      assert_not_equal s, "abc";
    }
  )";

  assertSwaTestOutput(
      program,
      "[RUN] swa_test_passes\n  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_fails\n"
      "  -> \x1B[31m[FAIL]\x1B[0m Expected 2.500000, but got 1.500000\n"
      "  -> \x1B[31m[FAIL]\x1B[0m Expected \"abd\", but got \"abc\"\n"
      "  -> \x1B[31m[FAIL]\x1B[0m Expected false, but got true\n"
      "  -> \x1B[31m[FAIL]\x1B[0m Expected \"abc\" != \"abc\"\n");
}

TEST_F(JITOutputTest, TestFrameworkAssertEqualTypeMismatch) {
  std::string program = R"(
    dialect:english;
    test "t" {
      assert_equal "a", 1;
    }
  )";

  assertSwaTestOutput(
      program,
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in comparison\n  --> "
      "swa_source:4:7\n   |\n 4 |       assert_equal \"a\", 1;\n   |       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m Cannot compare String with Int\n\n");
}

TEST_F(JITOutputTest, TestFrameworkFailingTestIsNotReportedAsPassed) {
  std::string program = R"(
    dialect:english;
    test "fails" {
      assert_equal 1, 2;
    }
    test "passes" {
      assert_equal 2, 2;
    }
  )";

  assertSwaTestOutput(program,
                      "[RUN] swa_test_fails\n  -> \x1B[31m[FAIL]\x1B[0m "
                      "Expected 2, but got 1\n[RUN] swa_test_passes\n  -> "
                      "\x1B[32m[PASS]\x1B[0m\n");
}

TEST_F(JITOutputTest, TestFrameworkExitStatus) {
  std::string failing = R"(
    dialect:english;
    test "fails" {
      assert_equal 1, 2;
    }
    test "passes" {
      assert_equal 2, 2;
    }
  )";
  std::string passing = R"(
    dialect:english;
    test "passes" {
      assert_equal 2, 2;
    }
  )";
  std::string invalid = R"(
    dialect:english;
    test "t" {
      assert_true 3;
    }
  )";

  testing::internal::CaptureStdout();
  SwaCompiler swa;
  int failingStatus = swa.Test(failing);
  int passingStatus = swa.Test(passing);
  int invalidStatus = swa.Test(invalid);
  testing::internal::GetCapturedStdout();

  EXPECT_EQ(failingStatus, 1);
  EXPECT_EQ(passingStatus, 0);
  EXPECT_EQ(invalidStatus, 1);
}

TEST_F(JITOutputTest, Self_Referencing_Struct) {
  std::string program = R"(
    dialect:english;
    struct Node {
      value int,
      prev *Node,
      next *Node,
    }
    func new_node(value int, left Node, right Node) int {
      return 0;
    }
    start() int {
      let n Node;
      print("TODO");
      return 0;
    }
  )";

  assertSwaOutput(program, "TODO");
}

TEST_F(JITOutputTest, Self_Referencing_Struct_Without_pointer) {
  std::string program = R"(
     dialect:english;
     struct Node {
       value int,
       prev Node,
       next Node,
     }
     start() int {
      let n Node;
       return 0;
     }
   )";

  assertSwaOutput(
      program,
      "\x1B[1;31mcode generation error\x1B[0m: Compile Error: Invalid "
      "recursive type. Struct 'Node' cannot directly contain itself without a "
      "pointer.\n  --> swa_source:3:6\n   |\n 3 |      struct Node {\n   |     "
      " \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\n\n");
}

TEST_F(JITOutputTest, Function_Parameter_Struct_by_Pointer) {
  std::string program = R"(
    dialect:english;
    struct Node {
      value int,
    }
    func new_node(value int, left *Node, right *Node) int {
      return 0;
    }
    start() int {
      let n Node;
      print("TODO");
      return 0;
    }
  )";

  assertSwaOutput(program, "TODO");
}

TEST_F(JITOutputTest, Pointers_To_Different_Structs_Are_Incompatible) {
  std::string program = R"(
    dialect:english;
    struct A {
      x int,
    }
    struct B {
      x int,
    }
    start() int {
      let p *A;
      let q *B := p;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n"
      "  --> swa_source:11:19\n"
      "   |\n"
      " 11 |       let q *B := p;\n"
      "   |                   \x1B[1;31m^\x1B[0m Expected "
      "Pointer[Struct B] but got Pointer[Struct A]\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Print_Struct_Is_Reported) {
  std::string program = R"(
    dialect:english;
    struct Node {
      value int,
    }
    start() int {
      let n Node;
      print(n);
      return 0;
    }
  )";

  assertSwaOutput(
      program, "\x1B[1;31mtype check error\x1B[0m: Unsupported print "
               "argument\n  --> swa_source:8:13\n   |\n 8 |       print(n);\n  "
               " |             \x1B[1;31m^\x1B[0m Cannot "
               "print a value of type Struct Node\n\n");
}

TEST_F(JITOutputTest, Reference_To_Undefined_Struct) {
  std::string program = R"(
    dialect:english;
    func new_node(value int, left Node, right Node) int {
      return 0;
    }
    start() int {
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mcode generation error\x1B[0m: Undefined struct Node\n  --> "
      "swa_source:3:35\n   |\n 3 |     func new_node(value int, left Node, "
      "right Node) int {\n   |                                   "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\n\n";
  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Struct_Fields) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    start() int {
      let p Point;
      p.x := 3;
      p.y := p.x + 1;
      print(p.x, p.y);
      return 0;
    }
  )";

  assertSwaOutput(program, "3 4");
}

TEST_F(JITOutputTest, Struct_Literal) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    start() int {
      let p Point := Point{x: 1, y: 2};
      p := Point{x: p.y, y: p.x};
      print(p.x, p.y);
      return 0;
    }
  )";

  assertSwaOutput(program, "2 1");
}

TEST_F(JITOutputTest, Struct_Literal_Missing_Fields_Are_Zero) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    start() int {
      let p Point := Point{y: 2};
      print(p.x, p.y);
      return 0;
    }
  )";

  assertSwaOutput(program, "0 2");
}

TEST_F(JITOutputTest, Struct_Fields_Through_A_Pointer) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    func move(p *Point, by int) {
      p.x := p.x + by;
    }
    start() int {
      let p Point := Point{x: 1, y: 2};
      move(&p, 10);
      print(p.x, p.y);
      return 0;
    }
  )";

  assertSwaOutput(program, "11 2");
}

TEST_F(JITOutputTest, Struct_Address_Of_Field) {
  std::string program = R"(
    dialect:english;
    struct Line { from Point, to Point }
    struct Point { x int, y int }
    start() int {
      let line Line;
      let end *Point := &line.to;
      end.y := 5;
      print(line.from.y, line.to.y);
      return 0;
    }
  )";

  assertSwaOutput(program, "0 5");
}

TEST_F(JITOutputTest, Struct_Nested_Fields_And_Arrays) {
  std::string program = R"(
    dialect:english;
    struct Pupil { name string, marks [3]int }
    struct Class { best Pupil, pupils [2]Pupil }
    start() int {
      let class Class := Class{best: Pupil{name: "Awa", marks: [1, 2, 3]}};
      class.pupils[1] := class.best;
      class.pupils[1].marks[0] := 20;
      print(class.pupils[1].name, class.pupils[1].marks, class.best.marks);
      return 0;
    }
  )";

  assertSwaOutput(program, "Awa [20, 2, 3] [1, 2, 3]");
}

TEST_F(JITOutputTest, Struct_Linked_List) {
  std::string program = R"(
    dialect:english;
    struct Node { value int, next *Node }
    start() int {
      let last Node := Node{value: 2};
      let first Node := Node{value: 1, next: &last};
      first.next.value := 20;
      let node *Node := &first;
      while node != zero {
        print(node.value, "");
        node := node.next;
      }
      return 0;
    }
  )";

  assertSwaOutput(program, "1 20 ");
}

TEST_F(JITOutputTest, Struct_Argument_Is_A_Copy) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    func moved(p Point) Point {
      p.x := 100;
      return p;
    }
    start() int {
      let p Point := Point{x: 1, y: 2};
      print(moved(p).x, p.x);
      p := moved(p);
      print("", p.x, p.y);
      return 0;
    }
  )";

  assertSwaOutput(program, "100 1 100 2");
}

TEST_F(JITOutputTest, Struct_Returned_With_An_Error) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    func read() (Point, error) {
      return Point{x: 1, y: 2}, error("half");
    }
    start() int {
      let p Point, err error := read();
      print(p.y, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "2 half");
}

TEST_F(JITOutputTest, Struct_Huge) {
  std::string program = R"(
    dialect:english;
    struct Table { numbers [100000]int, last int }
    func ending(table Table) int {
      return table.numbers[99999] + table.last;
    }
    start() int {
      let table Table;
      table.numbers[99999] := 6;
      table.last := 5;
      let copy Table := table;
      table.last := 0;
      print(ending(copy), ending(table));
      return 0;
    }
  )";

  assertSwaOutput(program, "11 6");
}

TEST_F(JITOutputTest, Struct_Global) {
  std::string program = R"(
    dialect:english;
    let home Point;
    struct Point { x int, y int }
    start() int {
      home := Point{x: 1, y: 2};
      home.x := 7;
      print(home.x, home.y);
      return 0;
    }
  )";

  assertSwaOutput(program, "7 2");
}

TEST_F(JITOutputTest, Struct_Field_In_A_Condition) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    start() int {
      let p Point;
      while p.x < 3 {
        p.x := p.x + 1;
      }
      if p.y = p.x {
        print("same");
      }
      print(p.x);
      return 0;
    }
  )";

  assertSwaOutput(program, "3");
}

TEST_F(JITOutputTest, Error_Struct_Unknown_Field) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    start() int {
      let p Point;
      print(p.z);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Unknown field\n"
      "  --> swa_source:6:15\n"
      "   |\n"
      " 6 |       print(p.z);\n"
      "   |               \x1B[1;31m^\x1B[0m Point does not have a field named z\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Struct_Literal_Unknown_Field) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    start() int {
      let p Point := Point{z: 1};
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Unknown field\n"
      "  --> swa_source:5:28\n"
      "   |\n"
      " 5 |       let p Point := Point{z: 1};\n"
      "   |                            \x1B[1;31m^\x1B[0m Point does not have a field named z\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Struct_Literal_Wrong_Type) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    start() int {
      let p Point := Point{x: "a"};
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n"
      "  --> swa_source:5:31\n"
      "   |\n"
      " 5 |       let p Point := Point{x: \"a\"};\n"
      "   |                               \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Expected Int but got String\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Struct_Literal_Repeats_A_Field) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    start() int {
      let p Point := Point{x: 1, x: 2};
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Field defined twice\n"
      "  --> swa_source:5:34\n"
      "   |\n"
      " 5 |       let p Point := Point{x: 1, x: 2};\n"
      "   |                                  \x1B[1;31m^\x1B[0m there is already a field named x\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Struct_Literal_Undefined_Struct) {
  std::string program = R"(
    dialect:english;

    start() int {
      let p Point := Point{x: 1};
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Undefined struct Point\n"
      "  --> swa_source:5:22\n"
      "   |\n"
      " 5 |       let p Point := Point{x: 1};\n"
      "   |                      \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Field_Of_A_Number) {
  std::string program = R"(
    dialect:english;

    start() int {
      let n int;
      print(n.x);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Cannot read a field of this value\n"
      "  --> swa_source:6:13\n"
      "   |\n"
      " 6 |       print(n.x);\n"
      "   |             \x1B[1;31m^\x1B[0m only a struct has fields but got Int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Assign_Field_Of_A_Call) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    func make() Point { return Point{x: 1}; }
    start() int {
      make().x := 2;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Cannot assign to this expression\n"
      "  --> swa_source:6:7\n"
      "   |\n"
      " 6 |       make().x := 2;\n"
      "   |       \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m only variables and array elements can be assigned\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Address_Of_Field_Of_A_Call) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    func make() Point { return Point{x: 1}; }
    start() int {
      let x *int := &make().x;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Cannot take the address of this expression\n"
      "  --> swa_source:6:21\n"
      "   |\n"
      " 6 |       let x *int := &make().x;\n"
      "   |                     \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m only variables, their fields and their elements have an address\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Struct_Defined_Twice) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    struct Point { z int }
    start() int {
      print(1);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Struct defined twice\n"
      "  --> swa_source:4:5\n"
      "   |\n"
      " 4 |     struct Point { z int }\n"
      "   |     \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m there is already a struct named Point\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Struct_With_A_Repeated_Field) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, x int }
    start() int {
      print(1);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Field defined twice\n"
      "  --> swa_source:3:29\n"
      "   |\n"
      " 3 |     struct Point { x int, x int }\n"
      "   |                             \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m there is already a field named x\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Structs_Containing_Each_Other) {
  std::string program = R"(
    dialect:english;
    struct A { b B }
    struct B { a A }
    start() int {
      print(1);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mcode generation error\x1B[0m: Compile Error: Invalid recursive type. Struct 'A' cannot directly contain itself without a pointer.\n"
      "  --> swa_source:3:5\n"
      "   |\n"
      " 3 |     struct A { b B }\n"
      "   |     \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Structs_Containing_Each_Other_Through_A_Pointer) {
  std::string program = R"(
    dialect:english;
    struct A { n int, b *B }
    struct B { n int, a A }
    start() int {
      let b B;
      b.n := 7;
      let a A := A{n: 1, b: &b};
      print(a.b.n, a.n);
      return 0;
    }
  )";

  assertSwaOutput(program, "7 1");
}

TEST_F(JITOutputTest, French_Error_Unknown_Field) {
  std::string program = R"(
    dialecte:french;
    structure Point { x entier }
    demarrer() entier {
      variable p Point;
      afficher(p.y);
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: champ inconnu\n"
      "  --> swa_source:6:18\n"
      "   |\n"
      " 6 |       afficher(p.y);\n"
      "   |                  \x1B[1;31m^\x1B[0m Point n'a pas de champ nommé y\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_AddIntString) {
  std::string input = "dialect:english;\n"
                      "let a int := 10 + \"10\";";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in addition \n  --> "
      "swa_source:2:14\n   |\n 2 | let a int := 10 + \"10\";\n   |             "
      " \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m Cannot '+' variable of type Int "
      "with a value of type String\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_NestedMathMismatch) {
  std::string input = "dialect:english;\n"
                      "let x int := (10 + (20 + (30 + \"40\")));";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in addition \n  --> "
      "swa_source:2:26\n   |\n 2 | let x int := (10 + (20 + (30 + \"40\")));\n "
      "  |                          "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Cannot '+' "
      "variable of type Int with a value of type "
      "String\n\n\x1B[1;31mtype check error\x1B[0m: Type mismatch in addition "
      "\n  --> swa_source:2:20\n   |\n 2 | let x int := (10 + (20 + (30 + "
      "\"40\")));\n   |                    "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Cannot '+' "
      "variable of type Int with a value of type Dirty(TypeChecking "
      "failed)\n\n\x1B[1;31mtype check error\x1B[0m: Type mismatch in addition "
      "\n  --> swa_source:2:14\n   |\n 2 | let x int := (10 + (20 + (30 + "
      "\"40\")));\n   |              "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m Cannot '+' variable of type Int "
      "with a value of type Dirty(TypeChecking failed)\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_AddBooleans) {
  std::string input = "dialect:english;\n"
                      "let a bool := true + false;";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type Error\n  --> swa_source:2:15\n  "
      " |\n 2 | let a bool := true + false;\n   |               "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m The '+'  operator cannot be applied to type "
      "'Bool'.\n   | \x1B[1;36mhelp\x1B[0m: Consider using logical operators "
      "like '&&' or '||' if you intended to perform a logical operation.\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_AssignStringToInt) {
  std::string input = "dialect:english;\n"
                      "let a int := \"hello world\";";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n  --> "
      "swa_source:2:14\n   |\n 2 | let a int := \"hello world\";\n   |         "
      "     "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m Expected Int but got String\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_AddStringsNotSupported) {
  std::string input = "dialect:english;\n"
                      "let a string := \"hello\" + \"world\";";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Invalid Operation\n  --> "
      "swa_source:2:17\n   |\n 2 | let a string := \"hello\" + \"world\";\n   "
      "|                 "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m Operator '+' is not supported "
      "for types 'String' and 'String'.\n   | \x1B[1;36mhelp\x1B[0m: Check "
      "your types or use the appropriate library function for this "
      "operation.\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_VariableTypeMismatch) {
  std::string input = "dialect:english;\n"
                      "let x int := 10; let y string := x + 5;";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n  --> "
      "swa_source:2:34\n   |\n 2 | let x int := 10; let y string := x + 5;\n   "
      "|                                  "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m Expected String but got Int\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_IntMultiplyString) {
  std::string input = "dialect:english;\n"
                      "let x int := 10 * \"5\";";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in multiplication \n  "
      "--> "
      "swa_source:2:14\n   |\n 2 | let x int := 10 * \"5\";\n   |              "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m Cannot '*' variable of type Int with a value of "
      "type String\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_BoolDivideInt) {
  std::string input = "dialect:english;\n"
                      "let x int := true / 2;";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in division \n  --> "
      "swa_source:2:14\n   |\n 2 | let x int := true / 2;\n   |              "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m Cannot '/' variable of type Bool with a value of "
      "type Int\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_ComplexNestedArithmeticMismatch) {
  std::string input = "dialect:english;\n"
                      "let x int := (5 * (10 - 2)) + (\"invalid\" / 2);";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in division \n  --> "
      "swa_source:2:31\n   |\n 2 | let x int := (5 * (10 - 2)) + (\"invalid\" "
      "/ 2);\n   |                               "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Cannot '/' "
      "variable of type String with a value of type "
      "Int\n\n\x1B[1;31mtype check error\x1B[0m: Type mismatch in addition \n  "
      "--> swa_source:2:14\n   |\n 2 | let x int := (5 * (10 - 2)) + "
      "(\"invalid\" / 2);\n   |              "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m Cannot '+' variable of type Int with a value of "
      "type Dirty(TypeChecking failed)\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_AssignBoolToString) {
  std::string input = "dialect:english;\n"
                      "let x string := true;";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n  --> "
      "swa_source:2:17\n   |\n 2 | let x string := true;\n   |                 "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m Expected String but got Bool\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

// Operator Precedence/Grouping Errors
// Tests if the compiler correctly types the intermediate result of a
// sub-expression
TEST_F(JITOutputTest, Error_OperatorPrecedenceMismatch) {
  // Programmer expects 10 + 20 then * "3", compiler should catch String type in
  // multiplication
  std::string input = "dialect:english;\n"
                      "let x int := 10 + 20 * \"3\";";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in multiplication \n  "
      "--> "
      "swa_source:2:19\n   |\n 2 | let x int := 10 + 20 * \"3\";\n   |         "
      "          "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m Cannot '*' variable of type Int with a value of "
      "type String\n\n\x1B[1;31mtype check error\x1B[0m: Type mismatch in "
      "addition \n  --> swa_source:2:14\n   |\n 2 | let x int := 10 + 20 * "
      "\"3\";\n   |              "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m Cannot '+' variable of type Int "
      "with a value of type Dirty(TypeChecking failed)\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

// Type "Shadowing" / Variable Drift
// Tests if the compiler resolves the type of a variable correctly within a
// nested scope
TEST_F(JITOutputTest, Error_VariableTypeDrift) {
  std::string input =
      "dialect:english;\n"
      "let x int := 10; { let x string := \"hello\"; let y int := x + 5; }";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in addition \n  --> "
      "swa_source:2:58\n   |\n 2 | let x int := 10; { let x string := "
      "\"hello\"; let y int := x + 5; }\n   |                                  "
      "                        "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m Cannot '+' variable of type "
      "String with a value of type Int\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

// Chain of Operation Failure
// Errors often occur at the "leaf" of a complex tree; this ensures the error
// bubbles up
TEST_F(JITOutputTest, Error_DeepExpressionTypeCollision) {
  std::string input = "dialect:english;\n"
                      "let a int := 1; let b int := 2; let c int := (a + (b * "
                      "(10 / (a + \"str\"))));";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in addition \n  --> "
      "swa_source:2:62\n   |\n 2 | let a int := 1; let b int := 2; let c int "
      ":= (a + (b * (10 / (a + \"str\"))));\n   |                              "
      "                                "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Cannot '+' "
      "variable of type Int with a value of type "
      "String\n\n\x1B[1;31mtype check error\x1B[0m: Type mismatch in "
      "division \n  --> swa_source:2:56\n   |\n 2 | let a int := 1; let b int "
      ":= 2; let c int "
      ":= (a + (b * (10 / (a + \"str\"))));\n   |                              "
      "                          "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Cannot '/' "
      "variable of type Int with a value of type Dirty(TypeChecking "
      "failed)\n\n\x1B[1;31mtype check error\x1B[0m: Type mismatch in "
      "multiplication "
      "\n  --> swa_source:2:51\n   |\n 2 | let a int := 1; let b int := 2; let "
      "c int := (a + (b * (10 / (a + \"str\"))));\n   |                        "
      "                           "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m Cannot '*' variable of type Int with a value of "
      "type Dirty(TypeChecking failed)\n\n\x1B[1;31mtype check error\x1B[0m: "
      "Type mismatch in addition \n  --> swa_source:2:46\n   |\n 2 | let a int "
      ":= 1; let b int := 2; let c int := (a + (b * (10 / (a + \"str\"))));\n  "
      " |                                              "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Cannot '+' "
      "variable of type Int with a value of type Dirty(TypeChecking "
      "failed)\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

// Mixed Arithmetic/Boolean Logic
// A classic "logical error" where a user mixes up numeric comparison and
// boolean logic
TEST_F(JITOutputTest, Error_BooleanNumericMixedOp) {
  std::string input =
      "dialect:english;\n"
      "let a int := 5; let b bool := true; let res int := a + (b * 10);";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in multiplication \n  "
      "--> "
      "swa_source:2:56\n   |\n 2 | let a int := 5; let b bool := true; let res "
      "int := a + (b * 10);\n   |                                              "
      "          "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m Cannot '*' variable of type Bool with a value of "
      "type Int\n\n\x1B[1;31mtype check error\x1B[0m: Type mismatch in "
      "addition \n  --> swa_source:2:52\n   |\n 2 | let a int := 5; let b bool "
      ":= true; let res int := a + (b * 10);\n   |                             "
      "                       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m Cannot '+' variable of type Int with a value of "
      "type Dirty(TypeChecking failed)\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

//  Implicit Type Conversion Attempt
// Modern compilers are strict; this tests the rejection of "loose" coding
// styles
TEST_F(JITOutputTest, Error_StringAdditionAttempt) {
  std::string input = "dialect:english;\n"
                      "let a string := \"val\" + 5;";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in addition \n  --> "
      "swa_source:2:17\n   |\n 2 | let a string := \"val\" + 5;\n   |          "
      "       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m Cannot '+' variable of type "
      "String with a value of type Int\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_MultiplyStringWithInt) {
  std::string input = "dialect:english;\n"
                      "let x string := \"hello\"; let y int := x * 5;";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in multiplication \n  "
      "--> "
      "swa_source:2:39\n   |\n 2 | let x string := \"hello\"; let y int := x * "
      "5;\n   |                                       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m Cannot '*' variable of type "
      "String with a value of type Int\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_DivideBoolWithBool) {
  std::string input = "dialect:english;\n"
                      "let x bool := true / false;";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type Error\n  --> swa_source:2:15\n  "
      " |\n 2 | let x bool := true / false;\n   |               "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m The '/'  operator cannot be applied to type "
      "'Bool'.\n   | \x1B[1;36mhelp\x1B[0m: Consider using logical operators "
      "like '&&' or '||' if you intended to perform a logical operation.\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_SubtractIntAndString) {
  std::string input = "dialect:english;\n"
                      "let x int := 10 - \"5\";";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in subtraction \n  --> "
      "swa_source:2:14\n   |\n 2 | let x int := 10 - \"5\";\n   |              "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m Cannot '-' variable of type Int with a value of "
      "type String\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_DeclarationMismatch) {
  std::string input = "dialect:english;\n"
                      "let x int := \"not an int\";";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n  --> "
      "swa_source:2:14\n   |\n 2 | let x int := \"not an int\";\n   |          "
      "    "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m Expected Int but got String\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_ComplexArithmeticMixingTypes) {
  std::string input =
      "dialect:english;\n"
      "let x int := 10; let y int := 20; let z int := (x + y) - \"string\";";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in subtraction \n  --> "
      "swa_source:2:48\n   |\n 2 | let x int := 10; let y int := 20; let z int "
      ":= (x + y) - \"string\";\n   |                                          "
      "      "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Cannot '-' "
      "variable of type Int with a value of type String\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Valid_BasicArithmetic) {
  std::string input =
      "dialect:english; start() int{let x int := 10 + 20 * 5;return 0;}";
  std::string expected_diagnostic = "";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Valid_NestedArithmetic) {
  std::string input = "dialect:english; start() int{let x int := (10 + 20) * "
                      "(30 - 5);return 0;}";
  std::string expected_diagnostic = "";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Valid_VariableReassignmentInBlock) {
  // Tests that scoping works and doesn't trigger false error on shadowing
  std::string input = "dialect:english; start() int{let x int := 10; { let x "
                      "int := 20; let y int := x + 5; }return 0;}";
  std::string expected_diagnostic = "";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Valid_ComplexArithmeticWithVariables) {
  std::string input = "dialect:english; start() int{let a int := 1; let b int "
                      ":= 2; let c int := 3; "
                      "let res int := a + (b * c) - (a / b);return 0;}";
  std::string expected_diagnostic = "";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Valid_DeeplyNestedValidArithmetic) {
  std::string input = "dialect:english; start() int{let res int := (1 + (2 * "
                      "(3 - (4 / 2))));return 0;}";
  std::string expected_diagnostic = "";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Valid_MultipleDeclarations) {
  std::string input = "dialect:english; start() int{let a int := 10; let b int "
                      ":= a + 5; let c int := b * 2;return 0;}";
  std::string expected_diagnostic = "";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Program_Valid_ScopeIsolation) {
  std::string input = R"(
        dialect:english;
        start() int {
            let x int := 10;
            {
                let x int := 20;
                let y int := x + 5;
            }
            let z int := x + 5;
            return 0;
        }
    )";
  std::string expected_diagnostic = "";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Program_Valid_OperatorPrecedence) {
  std::string input = R"(
        dialect:english;
        start() int {
            let a int := 10 + 5 * 2;
            let b int := (10 + 5) * 2;
            let c int := a + b * 0;
            return 0;
        }
    )";
  std::string expected_diagnostic = "";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Program_Valid_DeeplyNestedArithmetic) {
  std::string input = R"(
        dialect:english;
        start() int {
            let a int := 1;
            let b int := 2;
            let c int := 3;
            let d int := (a + (b * (c - (a + b))));
            return 0;
        }
    )";
  std::string expected_diagnostic = "";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Program_Error_ScopeBoundaryViolation) {
  std::string input = R"(
        dialect:english;
        start() int {
            let x int := 10;
            {
                let y int := 20;
            }
            let z int := y + 5;
            return 0;
        }
    )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: y does not exist\n  --> "
      "swa_source:8:26\n   |\n 8 |             let z int := y + 5;\n   |       "
      "                   "
      "\x1B[1;31m^\x1B[0m\n\n\x1B[1;31mtype check "
      "error\x1B[0m: Type mismatch in addition \n  --> swa_source:8:26\n   |\n "
      "8 |             let z int := y + 5;\n   |                          "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m Cannot '+' variable of type "
      "Dirty(TypeChecking failed) with a value of type Int\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Program_Error_SelfReferencingInitializer) {
  std::string input = R"(
        dialect:english;
        start() int {
            let x int := x;
            return 0;
        }
    )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: x does not exist\n  --> "
      "swa_source:4:26\n   |\n 4 |             let x int := x;\n   |           "
      "               \x1B[1;31m^\x1B[0m\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Program_Error_TypeMismatchInExpression) {
  std::string input = R"(
        dialect:english;
        start() int {
            let a int := 10;
            let b string := "20";
            let c int := a + b;
            return 0;
        }
    )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in addition \n  --> "
      "swa_source:6:26\n   |\n 6 |             let c int := a + b;\n   |       "
      "                   "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m Cannot '+' variable of type Int "
      "with a value of type String\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Program_Error_ComplexNestedMismatch) {
  std::string input = R"(
        dialect:english;
        start() int {
            let a int := 1;
            let b int := 2;
            let c int := (a * b) + (a - "invalid");
            return 0;
        }
    )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in subtraction \n  --> "
      "swa_source:6:36\n   |\n 6 |             let c int := (a * b) + (a - "
      "\"invalid\");\n   |                                    "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Cannot '-' "
      "variable of type Int with a value of type "
      "String\n\n\x1B[1;31mtype check error\x1B[0m: Type mismatch in addition "
      "\n  --> swa_source:6:26\n   |\n 6 |             let c int := (a * b) + "
      "(a - \"invalid\");\n   |                          "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m Cannot '+' variable of type Int "
      "with a value of type Dirty(TypeChecking failed)\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

// Ensures that shadowing a variable in an inner block does not break the
// outer variable's integrity once the block scope is popped.
TEST_F(JITOutputTest, Program_Scope_ShadowingIntegrity) {
  std::string input = R"(
dialect:english;
start() int {
    let x int := 10;
    {
        let x int := 20;
        let y int := x + 5;
    }
    let z int := x + 5;
    return 0;
}
    )";
  std::string expected_diagnostic = "";
  assertSwaOutput(input, expected_diagnostic);
}

// Tests if the TypeChecker correctly evaluates types based on tree structure
// rather than linear order. 10 + 5 * 2 should be parsed as 10 + (5 * 2).
TEST_F(JITOutputTest, Program_Precedence_StandardOrder) {
  std::string input = R"(
dialect:english;
start() int {
    let val int := 10 + 5 * 2;
    let check int := 20;
    return 0;
}
    )";
  std::string expected_diagnostic = "";
  assertSwaOutput(input, expected_diagnostic);
}

// Stress-tests the Visitor's ability to propagate types up from a deep leaf
// to a root node without dropping or mislabeling the datatype.
TEST_F(JITOutputTest, Program_Boundary_DeepArithmeticLeaf) {
  std::string input = R"(
dialect:english;
start() int {
    let a int := 1;
    let b int := (a + (a + (a + (a + (a + (a + (a + (a + 1))))))));
    return 0;
}
    )";
  std::string expected_diagnostic = "";
  assertSwaOutput(input, expected_diagnostic);
}

// A common real-world bug: attempting to access a variable initialized only
// within an inner block scope.
TEST_F(JITOutputTest, Program_Error_ScopeLeakage) {
  std::string input = R"(
dialect:english;
start() int {
    let a int := 10;
    {
        let b int := 20;
    }
    let c int := a + b;
    return 0;
}
    )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: b does not exist\n  --> "
      "swa_source:8:22\n   |\n 8 |     let c int := a + b;\n   |               "
      "       \x1B[1;31m^\x1B[0m\n\n\x1B[1;31mtype check "
      "error\x1B[0m: Type mismatch in addition \n  --> swa_source:8:18\n   |\n "
      "8 |     let c int := a + b;\n   |                  "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m Cannot '+' variable of type Int "
      "with a value of type Dirty(TypeChecking failed)\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Assign_Global_And_Float) {
  std::string program = R"(
    dialect:english;
    let count int := 1;
    start() int {
      let x float := 1.5;
      x := x * 2.0;
      count := count + 41;
      print(count, x);
      return 0;
    }
  )";

  assertSwaOutput(program, "42 3.0");
}

TEST_F(JITOutputTest, Assign_Wrong_Type) {
  std::string program = R"(
    dialect:english;
    start() int {
      let x int := 1;
      x := "no";
      return 0;
    }
  )";

  assertSwaOutput(
      program, "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n  --> "
               "swa_source:5:12\n   |\n 5 |       x := \"no\";\n   |          "
               "  "
               "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;"
               "31m^\x1B[0m Expected Int but got String\n\n");
}

TEST_F(JITOutputTest, Assign_To_Function) {
  std::string program = R"(
    dialect:english;
    func f() int {
      return 1;
    }
    start() int {
      f := 2;
      return 0;
    }
  )";

  std::string output = runAndCapture([&]() {
    SwaCompiler swa;
    swa.Run(program);
  });
  EXPECT_NE(output.find("Cannot assign to f"), std::string::npos) << output;
}

TEST_F(JITOutputTest, Assign_Undefined_Variable) {
  std::string program = R"(
    dialect:english;
    start() int {
      y := 2;
      return 0;
    }
  )";

  std::string output = runAndCapture([&]() {
    SwaCompiler swa;
    swa.Run(program);
  });
  EXPECT_NE(output.find("y does not exist"), std::string::npos) << output;
}

TEST_F(JITOutputTest, Assign_To_Call_Result) {
  std::string program = R"(
    dialect:english;
    func f() int {
      return 1;
    }
    start() int {
      let a [2]int := [1, 2];
      f() := 2;
      return 0;
    }
  )";

  std::string output = runAndCapture([&]() {
    SwaCompiler swa;
    swa.Run(program);
  });
  EXPECT_NE(output.find("Cannot assign to this expression"), std::string::npos)
      << output;
}
