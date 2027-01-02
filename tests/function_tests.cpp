#include "support/jit_output_test.h"

#include <string>

TEST_F(JITOutputTest, French_Error_Wrong_Argument_Count) {
  std::string program = R"(
    dialecte:french;
    fonction f(a octet, b []chaine) (entier, decimal) {
      retourner 1, 2.0;
    }
    demarrer() entier {
      f(1);
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: mauvais nombre d'arguments\n"
      "  --> swa_source:7:7\n"
      "   |\n"
      " 7 |       f(1);\n"
      "   |       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m la fonction 'f' attend 2 argument(s), mais en reçoit "
      "1\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Missing_Return) {
  std::string program = R"(
    dialecte:french;
    fonction notes() [3]decimal {
    }
    demarrer() entier { retourner 0; }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: il manque un retour\n"
      "  --> swa_source:4:5\n"
      "   |\n"
      " 4 |     }\n"
      "   |     "
      "\x1B[1;31m^\x1B[0m chaque chemin doit retourner tableau[3 * decimal]\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Call_Of_A_Variable) {
  std::string program = R"(
    dialect:english;
    start() int {
      let age int := 7; age();
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Cannot call age\n"
      "  --> swa_source:4:25\n"
      "   |\n"
      " 4 |       let age int := 7; age();\n"
      "   |                         "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m only functions "
      "can be called\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Call_Of_A_Variable_That_Hides_A_Function) {
  std::string program = R"(
    dialect:english;
    dep "c" { func abs(x int) int; }
    start() int {
      let abs int := 1; print(abs(2));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Cannot call abs\n"
      "  --> swa_source:5:31\n"
      "   |\n"
      " 5 |       let abs int := 1; print(abs(2));\n"
      "   |                               "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m only functions "
      "can be called\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Call_Of_A_Variable) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable age entier := 7; age();
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: impossible d'appeler age\n"
      "  --> swa_source:4:33\n"
      "   |\n"
      " 4 |       variable age entier := 7; age();\n"
      "   |                                 "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m seule une "
      "fonction peut être appelée\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, MainReturnZero) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      start() int {
        return 0;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  // FIXME assert exit code is success
  ASSERT_EQ(output, "");
}

TEST_F(JITOutputTest, MainReturnNonZero) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      start() int {
        return 1;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  // FIXME assert exit code is error
  ASSERT_EQ(output, "");
}

TEST_F(JITOutputTest, MainReturnInvalidStatus) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      start() int {
        return 404;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  // FIXME assert exit code is error
  ASSERT_EQ(output, "");
}

TEST_F(JITOutputTest, Call_Function_That_Does_Not_Exist) {
  std::string program = R"(
    dialect:english;
    start() int {
      print("Result", my_func());
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: my_func does not exist\n  --> "
      "swa_source:4:23\n   |\n 4 |       print(\"Result\", my_func());\n   |   "
      "                    "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Call_Function_With_Wrong_Argument_Type) {
  std::string program = R"(
    dialect:english;
    func add(a int, b int) int {
      return a + b;
    }
    start() int {
      print(add(1, "x"));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible argument type\n"
      "  --> swa_source:7:20\n"
      "   |\n"
      " 7 |       print(add(1, \"x\"));\n"
      "   |                    "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Argument 2 of "
      "'add' expects Int but got String\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, FunctionCalls1) {
  std::string program = R"(
    dialect:english;
    func my_func()int {
      return 21;
    }
    start() int {
      print("Result", my_func());
      return 0;
    }
  )";

  assertSwaOutput(program, "Result 21");
}

TEST_F(JITOutputTest, FunctionCalls2) {
  std::string program = R"(
    dialect:english;
    func add(a int, b int)int {
      return a + b;
    }
    func sub(a int, b int)int {
      return a - b;
    }
    func mul(a int, b int)int {
      return a * b;
    }
    func half(a int)int {
      return a / 2;
    }
    start() int {
      print("Add", add(4,2), "\n");
      print("Sub", sub(4,2), "\n");
      print("Mul", mul(4,2), "\n");
      print("Half", half(4), "\n");
      return 0;
    }
  )";

  assertSwaOutput(program, "Add 6 \nSub 2 \nMul 8 \nHalf 2 \n");
}

TEST_F(JITOutputTest, FunctionCalls3) {
  std::string program = R"(
    dialect:english;
    func mul_three(a int)int {
      return 3 * a;
    }
    func mul_two(a int)int {
      return 2 * a;
    }
    func add(a int, b int)int {
      return a + b;
    }
    start() int {
      print("Result", mul_three(mul_two(add(2, 3))));
      return 0;
    }
  )";

  assertSwaOutput(program, "Result 30");
}

TEST_F(JITOutputTest, FunctionCallsVoid) {
  std::string program = R"(
    dialect:english;
    func greet(n int) {
      print("Hello", n);
    }
    start() int {
      greet(7);
      return 0;
    }
  )";

  assertSwaOutput(program, "Hello 7");
}

TEST_F(JITOutputTest, FunctionCallsVoidEarlyReturn) {
  std::string program = R"(
    dialect:english;
    func maybe(x int) {
      if x > 0 {
        return;
      }
      print("non-positive");
    }
    start() int {
      maybe(1);
      maybe(0);
      return 0;
    }
  )";

  assertSwaOutput(program, "non-positive");
}

TEST_F(JITOutputTest, Error_Missing_Return_After_If) {
  std::string program = R"(
    dialect:english;
    func f(x int) int {
      if x > 0 {
        return 1;
      }
    }
    start() int {
      print(f(0));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Missing return\n"
      "  --> swa_source:7:5\n"
      "   |\n"
      " 7 |     }\n"
      "   |     \x1B[1;31m^\x1B[0m Every path must return Int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Missing_Return_In_Else) {
  std::string program = R"(
    dialect:english;
    func f(x int) string {
      if x > 0 {
        return "positive";
      } else {
        print("other");
      }
    }
    start() int {
      print(f(0));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Missing return\n"
      "  --> swa_source:9:5\n"
      "   |\n"
      " 9 |     }\n"
      "   |     \x1B[1;31m^\x1B[0m Every path must return String\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Missing_Return_In_Empty_Function) {
  std::string program = R"(
    dialect:english;
    func f(x int) int {
    }
    start() int {
      print(f(0));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Missing return\n"
      "  --> swa_source:4:5\n"
      "   |\n"
      " 4 |     }\n"
      "   |     \x1B[1;31m^\x1B[0m Every path must return Int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Missing_Return_In_Start) {
  std::string program = R"(
    dialect:english;
    start() int {
      print("hello");
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Missing return\n"
      "  --> swa_source:5:5\n"
      "   |\n"
      " 5 |     }\n"
      "   |     \x1B[1;31m^\x1B[0m Every path must return Int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Return_In_If_And_Else) {
  std::string program = R"(
    dialect:english;
    func f(x int) int {
      if x > 0 {
        return 1;
      } else {
        if x < 0 {
          return 2;
        } else {
          return 3;
        }
      }
    }
    start() int {
      print(f(0));
      return 0;
    }
  )";

  assertSwaOutput(program, "3");
}

TEST_F(JITOutputTest, Return_Not_Needed_In_Void_Function) {
  std::string program = R"(
    dialect:english;
    func greet() {
      print("hello");
    }
    start() int {
      greet();
      return 0;
    }
  )";

  assertSwaOutput(program, "hello");
}

TEST_F(JITOutputTest, Return_Without_Value_In_Function_With_Return_Type) {
  std::string program = R"(
    dialect:english;
    func answer() int {
      return;
    }
    start() int {
      print(answer());
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Missing return value\n"
      "  --> swa_source:4:7\n"
      "   |\n"
      " 4 |       return;\n"
      "   |       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Expected Int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Call_Functions_That_Are_Defined_After_Main) {
  std::string program = R"(
    dialect:english;

    func add(a int, b int)int {
      return a + b;
    }

    func mul_two(a int)int {
      return 2 * a;
    }
    start() int {
      print("Result", mul_three(mul_two(add(2, 3))));
      return 0;
    }

    func mul_three(a int)int {
      return 3 * a;
    }

  )";

  assertSwaOutput(program, "Result 30");
}

TEST_F(JITOutputTest, Call_Inner_Functions_That_Are_Defined_After_Main) {
  std::string program = R"(
     dialect:english;

     func mul_two_add(a int, b int)int {
       return 2 * add(a,b);
     }

     start() int {
       print("Result", mul_three(mul_two_add(2, 3)));
       return 0;
     }

     func mul_three(a int)int {
       return 3 * a;
     }

     func add(a int, b int)int {
       return a + b;
     }
   )";

  assertSwaOutput(program, "Result 30");
}

TEST_F(JITOutputTest, ThrowsErrorOnInvalidMainSignature) {
  std::string input = R"(dialect:english;
    start(argc int, argv int) int {
      return 0;
    }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: second argument of main should "
      "be a slice of strings\n  --> swa_source:2:26\n   |\n 2 |     start(argc "
      "int, argv int) int {\n   |                          "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n\n";

  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, ThrowsErrorOnInvalidMainSignature2) {
  std::string input = R"(dialect:english;
    start(argc string) int {
      return 0;
    }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: first argument of main should "
      "be of TypeInt\n  --> swa_source:2:16\n   |\n 2 |     start(argc string) "
      "int {\n   |                "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n\n";

  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, ThrowsErrorOnInvalidMainSignature3) {
  std::string input = R"(dialect:english;
    start(a int, b []string, c []string) int {
      return 0;
    }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: main should have at most 2 "
      "arguments\n"
      "  --> swa_source:2:5\n"
      "   |\n"
      " 2 |     start(a int, b []string, c []string) int {\n"
      "   |     "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\n\n";

  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, ThrowsErrorOnInvalidMainSignature4) {
  std::string input = R"(dialect:english;
    start(a int, b []string, c []string, d int) int {
      return 0;
    }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: main should have at most 2 "
      "arguments\n"
      "  --> swa_source:2:5\n"
      "   |\n"
      " 2 |     start(a int, b []string, c []string, d int) int {\n"
      "   |     "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\n\n";

  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, ThrowsErrorOnInvalidMainSignature5) {
  std::string input = R"(dialect:english;
    start() string{
      return 0;
    }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: return value of main should be "
      "TypeInt\n  --> swa_source:2:13\n   |\n 2 |     start() string{\n   |    "
      "         "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n\n"
      "\x1B[1;31mtype check error\x1B[0m: Incompatible return type\n  --> "
      "swa_source:3:14\n   |\n 3 |       return 0;\n   |              "
      "\x1B[1;31m^\x1B[0m Expected String but got Int\n\n";

  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Function_Inside_A_Function) {
  std::string program = R"(
    dialect:english;
    start() int {
      func hidden() int { return 1; }
      print(hidden());
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: the function hidden cannot be declared here\n"
      "  --> swa_source:4:7\n"
      "   |\n"
      " 4 |       func hidden() int { return 1; }\n"
      "   |       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " a function must be outside the other functions and blocks\n"
      "   | \x1B[1;36mhelp\x1B[0m: move the whole function hidden out of the "
      "braces that surround it\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Function_Inside_A_Function) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      fonction cachee() entier { retourner 1; }
      afficher(cachee());
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur\x1B[0m: la fonction cachee ne peut pas être déclarée "
      "ici\n"
      "  --> swa_source:4:7\n"
      "   |\n"
      " 4 |       fonction cachee() entier { retourner 1; }\n"
      "   |       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " une fonction doit être en dehors des autres fonctions et des blocs\n"
      "   | \x1B[1;36maide\x1B[0m: déplacez toute la fonction cachee hors des "
      "accolades qui l'entourent\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Function_Inside_An_If) {
  std::string program = R"(
    dialect:english;
    start() int {
      if 1 < 2 {
        func hidden() int { return 1; }
      }
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: the function hidden cannot be declared here\n"
      "  --> swa_source:5:9\n"
      "   |\n"
      " 5 |         func hidden() int { return 1; }\n"
      "   |         "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " a function must be outside the other functions and blocks\n"
      "   | \x1B[1;36mhelp\x1B[0m: move the whole function hidden out of the "
      "braces that surround it\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Function_Inside_A_While) {
  std::string program = R"(
    dialect:english;
    start() int {
      while 1 < 2 {
        func hidden() int { return 1; }
      }
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: the function hidden cannot be declared here\n"
      "  --> swa_source:5:9\n"
      "   |\n"
      " 5 |         func hidden() int { return 1; }\n"
      "   |         "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " a function must be outside the other functions and blocks\n"
      "   | \x1B[1;36mhelp\x1B[0m: move the whole function hidden out of the "
      "braces that surround it\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Start_Inside_A_Function) {
  std::string program = R"(
    dialect:english;
    func outer() int {
      start() int { return 1; }
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: the function start cannot be declared here\n"
      "  --> swa_source:4:7\n"
      "   |\n"
      " 4 |       start() int { return 1; }\n"
      "   |       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " a function must be outside the other functions and blocks\n"
      "   | \x1B[1;36mhelp\x1B[0m: move the whole function start out of the "
      "braces that surround it\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Function_Inside_A_Test) {
  std::string program = R"(
    dialect:english;
    test "hidden" {
      func hidden() int { return 1; }
      assert_equal hidden(), 1;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: the function hidden cannot be declared here\n"
      "  --> swa_source:4:7\n"
      "   |\n"
      " 4 |       func hidden() int { return 1; }\n"
      "   |       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " a function must be outside the other functions and blocks\n"
      "   | \x1B[1;36mhelp\x1B[0m: move the whole function hidden out of the "
      "braces that surround it\n"
      "\n";

  assertSwaTestOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Function_Defined_Twice) {
  std::string program = R"(
    dialect:english;
    func add(a int) int { return 1; }
    func add(a int) int { return 2; }
    start() int {
      print(add(1));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: the function add is defined twice\n"
      "  --> swa_source:4:5\n"
      "   |\n"
      " 4 |     func add(a int) int { return 2; }\n"
      "   |     "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " there is already a function named add on line 3\n"
      "   | \x1B[1;36mhelp\x1B[0m: give this function another name, or remove "
      "one of the two\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Function_Defined_Twice) {
  std::string program = R"(
    dialecte:french;
    fonction ajouter(a entier) entier { retourner 1; }
    fonction ajouter(a entier) entier { retourner 2; }
    demarrer() entier {
      afficher(ajouter(1));
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur\x1B[0m: la fonction ajouter est définie deux fois\n"
      "  --> swa_source:4:5\n"
      "   |\n"
      " 4 |     fonction ajouter(a entier) entier { retourner 2; }\n"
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
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " il y a déjà une fonction nommée ajouter à la ligne 3\n"
      "   | \x1B[1;36maide\x1B[0m: donnez un autre nom à cette fonction, ou "
      "supprimez l'une des deux\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Function_Defined_Twice_With_Other_Arguments) {
  std::string program = R"(
    dialect:english;
    func add(a int) int { return a; }
    func add(a int, b int) int { return a + b; }
    start() int {
      print(add(1));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: the function add is defined twice\n"
      "  --> swa_source:4:5\n"
      "   |\n"
      " 4 |     func add(a int, b int) int { return a + b; }\n"
      "   |     "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " there is already a function named add on line 3\n"
      "   | \x1B[1;36mhelp\x1B[0m: give this function another name, or remove "
      "one of the two\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Start_Defined_Twice) {
  std::string program = R"(
    dialect:english;
    start() int { return 0; }
    start() int { return 1; }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: the function start is defined twice\n"
      "  --> swa_source:4:5\n"
      "   |\n"
      " 4 |     start() int { return 1; }\n"
      "   |     "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " there is already a function named start on line 3\n"
      "   | \x1B[1;36mhelp\x1B[0m: give this function another name, or remove "
      "one of the two\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Main_Defined_Twice) {
  std::string program = R"(
    dialect:english;
    main() int { return 0; }
    main() int { return 1; }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: the function main is defined twice\n"
      "  --> swa_source:4:5\n"
      "   |\n"
      " 4 |     main() int { return 1; }\n"
      "   |     "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " there is already a function named main on line 3\n"
      "   | \x1B[1;36mhelp\x1B[0m: give this function another name, or remove "
      "one of the two\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Start_Defined_Twice) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier { retourner 0; }
    demarrer() entier { retourner 1; }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur\x1B[0m: la fonction demarrer est définie deux fois\n"
      "  --> swa_source:4:5\n"
      "   |\n"
      " 4 |     demarrer() entier { retourner 1; }\n"
      "   |     "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m il y a déjà une fonction nommée demarrer à la "
      "ligne 3\n"
      "   | \x1B[1;36maide\x1B[0m: donnez un autre nom à cette fonction, ou "
      "supprimez l'une des deux\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}
