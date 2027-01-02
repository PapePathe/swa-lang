#include "support/jit_output_test.h"

#include <string>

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

TEST_F(JITOutputTest, Error_Missing_Comma_In_A_Print) {
  std::string program = R"(
    dialect:english;
    start() int {
      print(4 15);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: a comma is missing\n"
      "  --> swa_source:4:15\n"
      "   |\n"
      " 4 |       print(4 15);\n"
      "   |               "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this is read as another value\n"
      "   | \x1B[1;36mhelp\x1B[0m: write a comma before it, or an operator "
      "such as +\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Missing_Comma_In_A_Print) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      afficher(4 15);
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur\x1B[0m: il manque une virgule\n"
      "  --> swa_source:4:18\n"
      "   |\n"
      " 4 |       afficher(4 15);\n"
      "   |                  "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m ceci est lu comme une autre "
      "valeur\n"
      "   | \x1B[1;36maide\x1B[0m: écrivez une virgule avant, ou un opérateur "
      "comme +\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Missing_Comma_In_A_Formatted_Print) {
  std::string program = R"(
    dialect:english;
    start() int {
      print_f("%d" 15);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: a comma is missing\n"
      "  --> swa_source:4:20\n"
      "   |\n"
      " 4 |       print_f(\"%d\" 15);\n"
      "   |                    "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this is read as another value\n"
      "   | \x1B[1;36mhelp\x1B[0m: write a comma before it, or an operator "
      "such as +\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Missing_Comma_In_A_Function_Call) {
  std::string program = R"(
    dialect:english;
    func add(a int, b int) int { return a + b; }
    start() int {
      print(add(1 25));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: a comma is missing\n"
      "  --> swa_source:5:19\n"
      "   |\n"
      " 5 |       print(add(1 25));\n"
      "   |                   "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this is read as another value\n"
      "   | \x1B[1;36mhelp\x1B[0m: write a comma before it, or an operator "
      "such as +\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Missing_Comma_Before_A_Not) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ready bool := true;
      print(ready ! ready);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: a comma is missing\n"
      "  --> swa_source:5:19\n"
      "   |\n"
      " 5 |       print(ready ! ready);\n"
      "   |                   "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this is read "
      "as another value\n"
      "   | \x1B[1;36mhelp\x1B[0m: write a comma before it, or an operator "
      "such as +\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Unclosed_Call_In_A_Print) {
  std::string program = R"(
    dialect:english;
    func add(a int, b int) int { return a + b; }
    start() int {
      print(add(1, 2);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: unclosed function call parameter block\n"
      "  --> swa_source:5:21\n"
      "   |\n"
      " 5 |       print(add(1, 2);\n"
      "   |                     "
      "\x1B[1;31m^\x1B[0m expected a closing ')' to match the open "
      "parenthesis\n"
      "   | \x1B[1;36mhelp\x1B[0m: add a closing parenthesis to terminate the "
      "call parameters list\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Unclosed_Print) {
  std::string program = R"(
    dialect:english;
    start() int {
      print(4;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: unclosed function call parameter block\n"
      "  --> swa_source:4:13\n"
      "   |\n"
      " 4 |       print(4;\n"
      "   |             "
      "\x1B[1;31m^\x1B[0m expected a closing ')' to match the open "
      "parenthesis\n"
      "   | \x1B[1;36mhelp\x1B[0m: add a closing parenthesis to terminate the "
      "call parameters list\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Comma_After_The_Last_Value) {
  std::string program = R"(
    dialect:english;
    func add(a int, b int) int { return a + b; }
    start() int {
      print(4, add(1, 2,),);
      return 0;
    }
  )";

  assertSwaOutput(program, "4 3");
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

TEST_F(JITOutputTest, Comments) {
  std::string program = R"(
    # The dialect comes next; not here.
    dialect:english; # chosen
    # Adds two numbers.
    func add(
      a int, # first
      b int  # second
    ) int {
      return a + b; # the sum
      # never reached
    }
    let limit int := 3; # a global
    start() int {
      # let hidden int := 1;
      if add(1, 2) = limit { # equal
        print("#", add(1, # one
          2));
      } # done
      else {
        # nothing
      }
      return 0;
    }
    # end)";

  assertSwaOutput(program, "# 3");
}

TEST_F(JITOutputTest, French_Comments) {
  std::string program = R"(#!/usr/bin/env -S swa run
    dialecte:french;
    # Point d'entrée
    demarrer() entier {
      afficher("Salut"); # à l'écran
      retourner 0;
    }
  )";

  assertSwaOutput(program, "Salut");
}

TEST_F(JITOutputTest, Comments_In_A_Test_Block) {
  std::string program = R"(
    dialect:english;
    # Checks the sum.
    test "sum" {
      # one and two
      assert_equal 1 + 2, 3; # three
    }
  )";

  assertSwaTestOutput(program, "[RUN] swa_test_sum\n  -> "
                               "\x1B[32m[PASS]\x1B[0m\n");
}

TEST_F(JITOutputTest, Error_After_A_Comment) {
  std::string program = R"(dialect:english;
start() int {
  # one line
  print("test") # no semicolon
}
)";

  assertSwaOutput(
      program,
      "\x1B[1;31merror\x1B[0m: print statement must be terminated by a semi "
      "colon\n"
      "  --> swa_source:4:15\n"
      "   |\n"
      " 4 |   print(\"test\") # no semicolon\n"
      "   |               \x1B[1;31m^\x1B[0m\n"
      "   | \x1B[1;36mhelp\x1B[0m: add ; after the print statement\n"
      "\n");
}

TEST_F(JITOutputTest, Error_Comment_Without_Dialect_Line) {
  std::string program = "# dialect:english;\nstart() int { return 0; }";

  assertSwaOutput(
      program, "\x1B[1;31merror\x1B[0m: missing dialect line\n"
               "  --> swa_source:2:1\n"
               "   |\n"
               " 2 | start() int { return 0; }\n"
               "   | "
               "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
               "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n"
               "   | \x1B[1;36mhelp\x1B[0m: start the file with a line such as "
               "dialect:english;\n"
               "\n");
}
