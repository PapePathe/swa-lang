#include "support/jit_output_test.h"

#include <string>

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
                      "let res int := a + (b * c) - (a / 2);return 0;}";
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

TEST_F(JITOutputTest, Int_Smallest_And_Biggest) {
  std::string program = R"(
    dialect:english;
    start() int {
      let low int := -2147483648;
      let high int := 2147483647;
      print(low, high);
      return 0;
    }
  )";

  assertSwaOutput(program, "-2147483648 2147483647");
}

TEST_F(JITOutputTest, Int_Minus_Literal_In_Subtraction) {
  std::string program = R"(
    dialect:english;
    start() int {
      print(5 -3, 5 - -3, -2 * 3);
      return 0;
    }
  )";

  assertSwaOutput(program, "2 8 -6");
}

TEST_F(JITOutputTest, Index_Variable_That_Starts_Negative) {
  std::string program = R"(
    dialect:english;
    start() int {
      let numbers [2]int := [10, 20];
      let i int := -1;
      i := i + 1;
      print(numbers[i]);
      return 0;
    }
  )";

  assertSwaOutput(program, "10");
}

TEST_F(JITOutputTest, Error_Int_Too_Big) {
  std::string program = R"(
    dialect:english;
    start() int {
      let number int := 2147483648;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: This number does not fit in an int\n"
      "  --> swa_source:4:25\n"
      "   |\n"
      " 4 |       let number int := 2147483648;\n"
      "   |                         \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m an int goes from -2147483648 to 2147483647\n"
      "   | \x1B[1;36mhelp\x1B[0m: use the type int64 for bigger numbers\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Int_Too_Small) {
  std::string program = R"(
    dialect:english;
    start() int {
      let number int := -2147483649;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: This number does not fit in an int\n"
      "  --> swa_source:4:25\n"
      "   |\n"
      " 4 |       let number int := -2147483649;\n"
      "   |                         \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m an int goes from -2147483648 to 2147483647\n"
      "   | \x1B[1;36mhelp\x1B[0m: use the type int64 for bigger numbers\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Int_With_Many_Digits) {
  std::string program = R"(
    dialect:english;
    start() int {
      let number int := 99999999999999999999;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: This number does not fit in an int64\n"
      "  --> swa_source:4:25\n"
      "   |\n"
      " 4 |       let number int := 99999999999999999999;\n"
      "   |                         \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m an int64 goes from -9223372036854775808 to 9223372036854775807\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_First_Array_Element_Too_Big) {
  std::string program = R"(
    dialect:english;
    start() int {
      let numbers [2]int := [5000000000, 1];
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: This number does not fit in an int\n"
      "  --> swa_source:4:30\n"
      "   |\n"
      " 4 |       let numbers [2]int := [5000000000, 1];\n"
      "   |                              \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m an int goes from -2147483648 to 2147483647\n"
      "   | \x1B[1;36mhelp\x1B[0m: use the type int64 for bigger numbers\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_Size_Too_Big) {
  std::string program = R"(
    dialect:english;
    start() int {
      let numbers [5000000000]int;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: This array is too big\n"
      "  --> swa_source:4:20\n"
      "   |\n"
      " 4 |       let numbers [5000000000]int;\n"
      "   |                    \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m an array has at most 2147483647 elements\n"
      "   | \x1B[1;36mhelp\x1B[0m: write a smaller size\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Float_Too_Big) {
  std::string program = R"(
    dialect:english;
    start() int {
      let number float := 1000000000000000000000000000000000000000.0;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: This number does not fit in a float\n"
      "  --> swa_source:4:27\n"
      "   |\n"
      " 4 |       let number float := 1000000000000000000000000000000000000000.0;\n"
      "   |                           \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m the biggest float is about 340 followed by 36 zeros\n"
      "   | \x1B[1;36mhelp\x1B[0m: write a smaller number\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Int_Too_Big) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable nombre entier := 5000000000;
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: ce nombre ne tient pas dans un entier\n"
      "  --> swa_source:4:33\n"
      "   |\n"
      " 4 |       variable nombre entier := 5000000000;\n"
      "   |                                 \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m un entier va de -2147483648 à 2147483647\n"
      "   | \x1B[1;36maide\x1B[0m: utilisez le type entier64 pour les grands nombres\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Array_Size_Too_Big) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable nombres [5000000000]entier;
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur\x1B[0m: ce tableau est trop grand\n"
      "  --> swa_source:4:25\n"
      "   |\n"
      " 4 |       variable nombres [5000000000]entier;\n"
      "   |                         \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m un tableau a au plus 2147483647 éléments\n"
      "   | \x1B[1;36maide\x1B[0m: écrivez une taille plus petite\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Float_Too_Big) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable nombre decimal := 1000000000000000000000000000000000000000.0;
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur\x1B[0m: ce nombre ne tient pas dans un decimal\n"
      "  --> swa_source:4:34\n"
      "   |\n"
      " 4 |       variable nombre decimal := 1000000000000000000000000000000000000000.0;\n"
      "   |                                  \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m le plus grand decimal vaut environ 340 suivi de 36 zéros\n"
      "   | \x1B[1;36maide\x1B[0m: écrivez un nombre plus petit\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Int_Divided_By_A_Variable) {
  const std::string program = R"swa(
    dialect:english;
    start() int {
      let total int := 10;
      let people int := 2;
      print(total / people);
      return 0;
    }
  )swa";

  assertSwaOutput(program,
      "\x1B[1;31mtype check error\x1B[0m: This division may be impossible\n"
      "  --> swa_source:6:21\n"
      "   |\n"
      " 6 |       print(total / people);\n"
      "   |                     \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this value is only known at run time, and it may be zero\n"
      "   | \x1B[1;36mhelp\x1B[0m: use ints::divide, which returns an error, such as: let share int, err error := ints::divide(total, count);\n"
      "\n");
}

TEST_F(JITOutputTest, Error_Int64_Divided_By_A_Variable) {
  const std::string program = R"swa(
    dialect:english;
    start() int {
      let total int64 := 10;
      let people int64 := 2;
      print(total / people);
      return 0;
    }
  )swa";

  assertSwaOutput(program,
      "\x1B[1;31mtype check error\x1B[0m: This division may be impossible\n"
      "  --> swa_source:6:21\n"
      "   |\n"
      " 6 |       print(total / people);\n"
      "   |                     \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this value is only known at run time, and it may be zero\n"
      "   | \x1B[1;36mhelp\x1B[0m: use int64s::divide, which returns an error, such as: let share int64, err error := int64s::divide(total, count);\n"
      "\n");
}

TEST_F(JITOutputTest, Error_Float_Divided_By_A_Variable) {
  const std::string program = R"swa(
    dialect:english;
    start() int {
      let total float := 10.0;
      let people float := 2.0;
      print(total / people);
      return 0;
    }
  )swa";

  assertSwaOutput(program,
      "\x1B[1;31mtype check error\x1B[0m: This division may be impossible\n"
      "  --> swa_source:6:21\n"
      "   |\n"
      " 6 |       print(total / people);\n"
      "   |                     \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this value is only known at run time, and it may be zero\n"
      "   | \x1B[1;36mhelp\x1B[0m: use floats::divide, which returns an error, such as: let share float, err error := floats::divide(total, count);\n"
      "\n");
}

TEST_F(JITOutputTest, Error_Byte_Divided_By_A_Variable) {
  const std::string program = R"swa(
    dialect:english;
    start() int {
      let total byte := 'd';
      let people byte := 'a';
      print(total / people);
      return 0;
    }
  )swa";

  assertSwaOutput(program,
      "\x1B[1;31mtype check error\x1B[0m: This division may be impossible\n"
      "  --> swa_source:6:21\n"
      "   |\n"
      " 6 |       print(total / people);\n"
      "   |                     \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this value is only known at run time, and it may be zero\n"
      "   | \x1B[1;36mhelp\x1B[0m: use bytes::divide, which returns an error, such as: let share byte, err error := bytes::divide(total, count);\n"
      "\n");
}

TEST_F(JITOutputTest, French_Error_Int_Divided_By_A_Variable) {
  const std::string program = R"swa(
    dialecte:french;
    demarrer() entier {
      variable total entier := 10;
      variable personnes entier := 2;
      afficher(total / personnes);
      retourner 0;
    }
  )swa";

  assertSwaOutput(program,
      "\x1B[1;31merreur de type\x1B[0m: cette division peut être impossible\n"
      "  --> swa_source:6:24\n"
      "   |\n"
      " 6 |       afficher(total / personnes);\n"
      "   |                        \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m cette valeur n'est connue qu'à l'exécution, et elle peut être zéro\n"
      "   | \x1B[1;36maide\x1B[0m: utilisez ints::divide, qui renvoie une erreur, comme : variable part entier, err erreur := ints::divide(total, nombre);\n"
      "\n");
}

TEST_F(JITOutputTest, Error_Array_Divided_By_A_Variable_Array) {
  const std::string program = R"swa(
    dialect:english;
    start() int {
      let totals [2]int := [10, 20];
      let people [2]int := [2, 5];
      print(totals / people);
      return 0;
    }
  )swa";

  assertSwaOutput(program,
      "\x1B[1;31mtype check error\x1B[0m: This division may be impossible\n"
      "  --> swa_source:6:22\n"
      "   |\n"
      " 6 |       print(totals / people);\n"
      "   |                      \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this value is only known at run time, and it may contain a zero\n"
      "   | \x1B[1;36mhelp\x1B[0m: use ints::divide_each, which changes the first list and returns an error, such as: let err error := ints::divide_each(totals, counts);\n"
      "\n");
}

TEST_F(JITOutputTest, Error_Division_By_A_Literal_Zero) {
  const std::string program = R"swa(
    dialect:english;
    start() int {
      let total int := 10;
      print(total / 0);
      return 0;
    }
  )swa";

  assertSwaOutput(program,
      "\x1B[1;31mtype check error\x1B[0m: Division by zero\n"
      "  --> swa_source:5:21\n"
      "   |\n"
      " 5 |       print(total / 0);\n"
      "   |                     \x1B[1;31m^\x1B[0m this value is zero\n"
      "   | \x1B[1;36mhelp\x1B[0m: divide by another value\n"
      "\n");
}

TEST_F(JITOutputTest, Error_Float_Divided_By_A_Literal_Zero) {
  const std::string program = R"swa(
    dialect:english;
    start() int {
      let total float := 10.0;
      print(total / 0.0);
      return 0;
    }
  )swa";

  assertSwaOutput(program,
      "\x1B[1;31mtype check error\x1B[0m: Division by zero\n"
      "  --> swa_source:5:21\n"
      "   |\n"
      " 5 |       print(total / 0.0);\n"
      "   |                     \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this value is zero\n"
      "   | \x1B[1;36mhelp\x1B[0m: divide by another value\n"
      "\n");
}

TEST_F(JITOutputTest, Error_Constant_Divided_By_A_Zero_Constant) {
  const std::string program = R"swa(
    dialect:english;
    const PEOPLE int := 5 - 5;
    const SHARE int := 1 / PEOPLE;
    start() int {
      print(SHARE);
      return 0;
    }
  )swa";

  assertSwaOutput(program,
      "\x1B[1;31mtype check error\x1B[0m: Division by zero\n"
      "  --> swa_source:4:28\n"
      "   |\n"
      " 4 |     const SHARE int := 1 / PEOPLE;\n"
      "   |                            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this value is zero\n"
      "   | \x1B[1;36mhelp\x1B[0m: divide by another value\n"
      "\n");
}

TEST_F(JITOutputTest, Error_Array_Divided_By_An_Array_With_A_Zero) {
  const std::string program = R"swa(
    dialect:english;
    start() int {
      let totals [2]int := [10, 20];
      print(totals / [2, 0]);
      return 0;
    }
  )swa";

  assertSwaOutput(program,
      "\x1B[1;31mtype check error\x1B[0m: Division by zero\n"
      "  --> swa_source:5:22\n"
      "   |\n"
      " 5 |       print(totals / [2, 0]);\n"
      "   |                      \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this value is zero\n"
      "   | \x1B[1;36mhelp\x1B[0m: divide by another value\n"
      "\n");
}

TEST_F(JITOutputTest, Error_Division_By_Minus_One) {
  const std::string program = R"swa(
    dialect:english;
    start() int {
      let total int := 10;
      print(total / -1);
      return 0;
    }
  )swa";

  assertSwaOutput(program,
      "\x1B[1;31mtype check error\x1B[0m: Division by -1\n"
      "  --> swa_source:5:13\n"
      "   |\n"
      " 5 |       print(total / -1);\n"
      "   |             \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m the result may not fit\n"
      "   | \x1B[1;36mhelp\x1B[0m: write a minus sign instead, such as: -total\n"
      "\n");
}

TEST_F(JITOutputTest, Error_Division_In_A_Function_Named_Divide) {
  const std::string program = R"swa(
    dialect:english;
    func divide(total int, people int) int {
      return total / people;
    }
    start() int {
      print(divide(4, 2));
      return 0;
    }
  )swa";

  assertSwaOutput(program,
      "\x1B[1;31mtype check error\x1B[0m: This division may be impossible\n"
      "  --> swa_source:4:22\n"
      "   |\n"
      " 4 |       return total / people;\n"
      "   |                      \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this value is only known at run time, and it may be zero\n"
      "   | \x1B[1;36mhelp\x1B[0m: use ints::divide, which returns an error, such as: let share int, err error := ints::divide(total, count);\n"
      "\n");
}

TEST_F(JITOutputTest, Error_Division_By_A_Constant_Hidden_By_A_Variable) {
  const std::string program = R"swa(
    dialect:english;
    const PEOPLE int := 5;
    start() int {
      let PEOPLE int := 0;
      print(10 / PEOPLE);
      return 0;
    }
  )swa";

  assertSwaOutput(program,
      "\x1B[1;31mtype check error\x1B[0m: This division may be impossible\n"
      "  --> swa_source:6:18\n"
      "   |\n"
      " 6 |       print(10 / PEOPLE);\n"
      "   |                  \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this value is only known at run time, and it may be zero\n"
      "   | \x1B[1;36mhelp\x1B[0m: use ints::divide, which returns an error, such as: let share int, err error := ints::divide(total, count);\n"
      "\n");
}

TEST_F(JITOutputTest, Division_After_Checking_Zero_And_Minus_One) {
  const std::string program = R"swa(
    dialect:english;
    func share(total int, people int) int {
      if people = 0 { return 0; }
      if people = -1 { return -total; }
      return total / people;
    }
    start() int {
      print(share(10, 2));
      return 0;
    }
  )swa";

  assertSwaOutput(program, "5");
}

TEST_F(JITOutputTest, Division_When_The_Divisor_Is_Positive) {
  const std::string program = R"swa(
    dialect:english;
    func share(total int, people int) int {
      if people > 0 { return total / people; }
      return 0;
    }
    start() int {
      print(share(10, 2));
      return 0;
    }
  )swa";

  assertSwaOutput(program, "5");
}

TEST_F(JITOutputTest, Division_After_A_Check_With_The_Constant_First) {
  const std::string program = R"swa(
    dialect:english;
    func share(total int, people int) int {
      if 0 >= people { return 0; }
      return total / people;
    }
    start() int {
      print(share(10, 2));
      return 0;
    }
  )swa";

  assertSwaOutput(program, "5");
}

TEST_F(JITOutputTest, Division_After_And) {
  const std::string program = R"swa(
    dialect:english;
    func share(total int, people int) int {
      if people > 0 && total / people > 2 { return 1; }
      return 0;
    }
    start() int {
      print(share(10, 2));
      return 0;
    }
  )swa";

  assertSwaOutput(program, "1");
}

TEST_F(JITOutputTest, Division_After_Or) {
  const std::string program = R"swa(
    dialect:english;
    func share(total int, people int) int {
      if people <= 0 || total / people > 2 { return 1; }
      return 0;
    }
    start() int {
      print(share(10, 2));
      return 0;
    }
  )swa";

  assertSwaOutput(program, "1");
}

TEST_F(JITOutputTest, Division_After_Not) {
  const std::string program = R"swa(
    dialect:english;
    func share(total int, people int) int {
      if !(people <= 0) { return total / people; }
      return 0;
    }
    start() int {
      print(share(10, 2));
      return 0;
    }
  )swa";

  assertSwaOutput(program, "5");
}

TEST_F(JITOutputTest, Division_In_A_Loop_That_Keeps_The_Divisor) {
  const std::string program = R"swa(
    dialect:english;
    func share(total int, people int) int {
      if people <= 0 { return 0; }
      let turn int := 0;
      let left int := total;
      while turn < 2 {
        left := left / people;
        turn := turn + 1;
      }
      return left;
    }
    start() int {
      print(share(10, 2));
      return 0;
    }
  )swa";

  assertSwaOutput(program, "2");
}

TEST_F(JITOutputTest, Division_In_A_Loop_That_Checks_The_Divisor) {
  const std::string program = R"swa(
    dialect:english;
    func share(total int, people int) int {
      let count int := people;
      let left int := total;
      while count > 0 {
        left := left / 2 + total / count;
        count := count - 1;
      }
      return left;
    }
    start() int {
      print(share(10, 2));
      return 0;
    }
  )swa";

  assertSwaOutput(program, "15");
}

TEST_F(JITOutputTest, Division_Of_A_Float_After_Checking_Zero) {
  const std::string program = R"swa(
    dialect:english;
    func share(total float, people float) float {
      if people = 0.0 { return 0.0; }
      return total / people;
    }
    start() int {
      print(share(5.0, 2.0));
      return 0;
    }
  )swa";

  assertSwaOutput(program, "2.5");
}

TEST_F(JITOutputTest, Division_Of_A_Byte_After_Checking_Zero) {
  const std::string program = R"swa(
    dialect:english;
    func share(total byte, people byte) byte {
      if people = '\0' { return people; }
      return total / people;
    }
    start() int {
      print(share('d', '2'));
      return 0;
    }
  )swa";

  assertSwaOutput(program, "2");
}

TEST_F(JITOutputTest, Error_Division_Without_Checking_Minus_One) {
  const std::string program = R"swa(
    dialect:english;
    func share(total int, people int) int {
      if people = 0 { return 0; }
      return total / people;
    }
    start() int {
      print(share(10, 2));
      return 0;
    }
  )swa";

  assertSwaOutput(program,
      "\x1B[1;31mtype check error\x1B[0m: This division may be impossible\n"
      "  --> swa_source:5:22\n"
      "   |\n"
      " 5 |       return total / people;\n"
      "   |                      \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this value may be -1, and the result may not fit\n"
      "   | \x1B[1;36mhelp\x1B[0m: check that it is not -1 too, such as: count > 0, or use ints::divide, which returns an error\n"
      "\n");
}

TEST_F(JITOutputTest, French_Error_Division_Without_Checking_Minus_One) {
  const std::string program = R"swa(
    dialecte:french;
    fonction part(total entier, nombre entier) entier {
      si nombre = 0 { retourner 0; }
      retourner total / nombre;
    }
    demarrer() entier {
      afficher(part(10, 2));
      retourner 0;
    }
  )swa";

  assertSwaOutput(program,
      "\x1B[1;31merreur de type\x1B[0m: cette division peut être impossible\n"
      "  --> swa_source:5:25\n"
      "   |\n"
      " 5 |       retourner total / nombre;\n"
      "   |                         \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m cette valeur peut être -1, et le résultat peut être trop grand\n"
      "   | \x1B[1;36maide\x1B[0m: vérifiez aussi qu'elle n'est pas -1, comme : nombre > 0, ou utilisez ints::divide, qui renvoie une erreur\n"
      "\n");
}

TEST_F(JITOutputTest, Error_Division_When_One_Path_Is_Not_Checked) {
  const std::string program = R"swa(
    dialect:english;
    func share(total int, people int) int {
      if total > 5 {
        if people <= 0 { return 0; }
      }
      return total / people;
    }
    start() int {
      print(share(10, 2));
      return 0;
    }
  )swa";

  assertSwaOutput(program,
      "\x1B[1;31mtype check error\x1B[0m: This division may be impossible\n"
      "  --> swa_source:7:22\n"
      "   |\n"
      " 7 |       return total / people;\n"
      "   |                      \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this value is only known at run time, and it may be zero\n"
      "   | \x1B[1;36mhelp\x1B[0m: use ints::divide, which returns an error, such as: let share int, err error := ints::divide(total, count);\n"
      "\n");
}

TEST_F(JITOutputTest, Error_Division_On_The_Unsafe_Side_Of_A_Check) {
  const std::string program = R"swa(
    dialect:english;
    func share(total int, people int) int {
      if people > 0 { return 0; }
      return total / people;
    }
    start() int {
      print(share(10, 2));
      return 0;
    }
  )swa";

  assertSwaOutput(program,
      "\x1B[1;31mtype check error\x1B[0m: This division may be impossible\n"
      "  --> swa_source:5:22\n"
      "   |\n"
      " 5 |       return total / people;\n"
      "   |                      \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this value is only known at run time, and it may be zero\n"
      "   | \x1B[1;36mhelp\x1B[0m: use ints::divide, which returns an error, such as: let share int, err error := ints::divide(total, count);\n"
      "\n");
}

TEST_F(JITOutputTest, Error_Division_Before_The_Check_In_And) {
  const std::string program = R"swa(
    dialect:english;
    func share(total int, people int) int {
      if total / people > 2 && people > 0 { return 1; }
      return 0;
    }
    start() int {
      print(share(10, 2));
      return 0;
    }
  )swa";

  assertSwaOutput(program,
      "\x1B[1;31mtype check error\x1B[0m: This division may be impossible\n"
      "  --> swa_source:4:18\n"
      "   |\n"
      " 4 |       if total / people > 2 && people > 0 { return 1; }\n"
      "   |                  \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this value is only known at run time, and it may be zero\n"
      "   | \x1B[1;36mhelp\x1B[0m: use ints::divide, which returns an error, such as: let share int, err error := ints::divide(total, count);\n"
      "\n");
}

TEST_F(JITOutputTest, Error_Division_By_A_Variable_Changed_After_The_Check) {
  const std::string program = R"swa(
    dialect:english;
    func share(total int, count int) int {
      let people int := count;
      if people <= 0 { return 0; }
      people := people - 1;
      return total / people;
    }
    start() int {
      print(share(10, 2));
      return 0;
    }
  )swa";

  assertSwaOutput(program,
      "\x1B[1;31mtype check error\x1B[0m: This division may be impossible\n"
      "  --> swa_source:7:22\n"
      "   |\n"
      " 7 |       return total / people;\n"
      "   |                      \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this value is only known at run time, and it may be zero\n"
      "   | \x1B[1;36mhelp\x1B[0m: use ints::divide, which returns an error, such as: let share int, err error := ints::divide(total, count);\n"
      "\n");
}

TEST_F(JITOutputTest, Error_Division_By_A_Variable_Declared_Again) {
  const std::string program = R"swa(
    dialect:english;
    func share(total int, count int) int {
      if count <= 0 { return 0; }
      let people int := count;
      if people <= 0 { return 0; }
      let people int := 0;
      return total / people;
    }
    start() int {
      print(share(10, 2));
      return 0;
    }
  )swa";

  assertSwaOutput(program,
      "\x1B[1;31mtype check error\x1B[0m: This division may be impossible\n"
      "  --> swa_source:8:22\n"
      "   |\n"
      " 8 |       return total / people;\n"
      "   |                      \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this value is only known at run time, and it may be zero\n"
      "   | \x1B[1;36mhelp\x1B[0m: use ints::divide, which returns an error, such as: let share int, err error := ints::divide(total, count);\n"
      "\n");
}

TEST_F(JITOutputTest, Error_Division_By_A_Variable_Changed_Later_In_The_Loop) {
  const std::string program = R"swa(
    dialect:english;
    func share(total int, count int) int {
      let people int := count;
      let left int := total;
      if people <= 0 { return 0; }
      while left > 0 {
        left := left / people;
        people := people - 1;
      }
      return left;
    }
    start() int {
      print(share(10, 2));
      return 0;
    }
  )swa";

  assertSwaOutput(program,
      "\x1B[1;31mtype check error\x1B[0m: This division may be impossible\n"
      "  --> swa_source:8:24\n"
      "   |\n"
      " 8 |         left := left / people;\n"
      "   |                        \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this value is only known at run time, and it may be zero\n"
      "   | \x1B[1;36mhelp\x1B[0m: use ints::divide, which returns an error, such as: let share int, err error := ints::divide(total, count);\n"
      "\n");
}

TEST_F(JITOutputTest, Error_Division_By_A_Variable_With_A_Pointer) {
  const std::string program = R"swa(
    dialect:english;
    func share(total int, count int) int {
      let people int := count;
      let pointer *int := &people;
      if people <= 0 { return 0; }
      return total / people;
    }
    start() int {
      print(share(10, 2));
      return 0;
    }
  )swa";

  assertSwaOutput(program,
      "\x1B[1;31mtype check error\x1B[0m: This division may be impossible\n"
      "  --> swa_source:7:22\n"
      "   |\n"
      " 7 |       return total / people;\n"
      "   |                      \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this value is only known at run time, and it may be zero\n"
      "   | \x1B[1;36mhelp\x1B[0m: use ints::divide, which returns an error, such as: let share int, err error := ints::divide(total, count);\n"
      "\n");
}

TEST_F(JITOutputTest, Division_By_A_Constant) {
  const std::string program = R"swa(
    dialect:english;
    const PEOPLE int := 10;
    start() int {
      const HALF int := PEOPLE / 2;
      let total int := 100;
      print(total / PEOPLE, total / HALF, total / (PEOPLE * 2 - 5));
      return 0;
    }
  )swa";

  assertSwaOutput(program, "10 20 6");
}

TEST_F(JITOutputTest, Division_By_The_Size_Of_An_Array) {
  const std::string program = R"swa(
    dialect:english;
    start() int {
      let prices [4]int := [1, 2, 3, 6];
      print(ints::sum(prices) / size(prices));
      return 0;
    }
  )swa";

  assertSwaOutput(program, "3");
}

TEST_F(JITOutputTest, Division_By_A_Constant_Array) {
  const std::string program = R"swa(
    dialect:english;
    start() int {
      const PEOPLE [2]int := [2, 5];
      let totals [2]int := [10, 20];
      print(totals / PEOPLE);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "[5, 4]");
}

TEST_F(JITOutputTest, Division_Of_A_Float_By_Minus_One) {
  const std::string program = R"swa(
    dialect:english;
    start() int {
      let total float := 2.5;
      print(total / -1.0);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "-2.5");
}

TEST_F(JITOutputTest, Division_By_Minus_Two) {
  const std::string program = R"swa(
    dialect:english;
    start() int {
      let total int := 10;
      print(total / -2);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "-5");
}
