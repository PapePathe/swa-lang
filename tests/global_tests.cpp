#include "support/jit_output_test.h"

#include <string>

TEST_F(JITOutputTest, Global_Initialized_With_Arithmetic_On_Literals) {
  std::string program = R"(
    dialect:english;
    let minutes int := 2 * 60 + -1;
    let half float := 1.5 / 3.0;
    let name string := "swa";
    let ready bool := true;
    let values [3]int := [1, 2 + 3, -4];
    start() int {
      print(minutes, half, name, ready, values[1], values[2]);
      return 0;
    }
  )";

  assertSwaOutput(program, "119 0.5 swa true 5 -4");
}

TEST_F(JITOutputTest, Global_Initialized_With_Function_Call) {
  std::string program = R"(
    dialect:english;
    func three() int {
      return 3;
    }
    let g int := three();
    start() int {
      print(g);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Global variable initializers must be "
      "constant\n"
      "  --> swa_source:6:18\n"
      "   |\n"
      " 6 |     let g int := three();\n"
      "   |                  "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m use a literal "
      "or arithmetic on literals\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Global_Initialized_With_Another_Global) {
  std::string program = R"(
    dialect:english;
    let g int := 3;
    let h int := g;
    start() int {
      print(h);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Global variable initializers must be "
      "constant\n"
      "  --> swa_source:4:18\n"
      "   |\n"
      " 4 |     let h int := g;\n"
      "   |                  \x1B[1;31m^\x1B[0m use a "
      "literal or arithmetic on literals\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Global_Declared_After_Main) {
  std::string program = R"(
    dialect:english;
    func twice() int {
      return limit * 2;
    }
    start() int {
      print(limit, twice());
      return 0;
    }
    let limit int := 21;
  )";

  assertSwaOutput(program, "21 42");
}

TEST_F(JITOutputTest, Global_Used_In_Test_Block) {
  std::string program = R"(
    dialect:english;
    test "global" {
      assert_equal limit, 21;
    }
    let limit int := 21;
  )";

  assertSwaTestOutput(program,
                      "[RUN] swa_test_global\n  -> \x1B[32m[PASS]\x1B[0m\n");
}

TEST_F(JITOutputTest, Error_Global_Defined_Twice) {
  std::string program = R"(
    dialect:english;
    let limit int := 1;
    let limit int := 2;
    start() int {
      print(limit);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Global variable defined twice\n"
      "  --> swa_source:4:5\n"
      "   |\n"
      " 4 |     let limit int := 2;\n"
      "   |     \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m there is already a global variable named limit\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Global_Defined_Twice) {
  std::string program = R"(
    dialecte:french;
    variable limite entier := 1;
    variable limite entier := 2;
    demarrer() entier {
      afficher(limite);
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: variable globale définie deux fois\n"
      "  --> swa_source:4:5\n"
      "   |\n"
      " 4 |     variable limite entier := 2;\n"
      "   |     \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m il y a déjà une variable globale nommée limite\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}
