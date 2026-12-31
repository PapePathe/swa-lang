#include "support/jit_output_test.h"

#include <string>

TEST_F(JITOutputTest, Multiple_Returns_Result_And_Error) {
  std::string program = R"(
    dialect:english;
    func divide(a int, b int) (int, error) {
      if b = 0 {
        return 0, error("cannot divide by zero");
      }
      return ints::divide(a, b);
    }
    start() int {
      let share int, err error := divide(10, 2);
      print(share, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "5 no error");
}

TEST_F(JITOutputTest, Multiple_Returns_With_An_Error) {
  std::string program = R"(
    dialect:english;
    func divide(a int, b int) (int, error) {
      if b = 0 {
        return 0, error("cannot divide by zero");
      }
      return ints::divide(a, b);
    }
    start() int {
      let share int, err error := divide(1, 0);
      if err != zero {
        print(err);
      }
      return 0;
    }
  )";

  assertSwaOutput(program, "cannot divide by zero");
}

TEST_F(JITOutputTest, Multiple_Returns_Assignment) {
  std::string program = R"(
    dialect:english;
    func divide(a int, b int) (int, error) {
      if b = 0 {
        return 0, error("cannot divide by zero");
      }
      return ints::divide(a, b);
    }
    start() int {
      let share int, err error := divide(10, 2);
      share, err := divide(1, 0);
      print(share, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "0 cannot divide by zero");
}

TEST_F(JITOutputTest, Multiple_Returns_Error_Name_Used_Again) {
  std::string program = R"(
    dialect:english;
    func divide(a int, b int) (int, error) {
      if b = 0 {
        return 0, error("cannot divide by zero");
      }
      return ints::divide(a, b);
    }
    start() int {
      let share int, err error := divide(10, 2);
      print(share, err, "");
      let half int, err error := divide(8, 0);
      print(half, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "5 no error 0 cannot divide by zero");
}

TEST_F(JITOutputTest, Multiple_Returns_Passed_On) {
  std::string program = R"(
    dialect:english;
    func divide(a int, b int) (int, error) {
      if b = 0 {
        return 0, error("cannot divide by zero");
      }
      return ints::divide(a, b);
    }
    func again(a int) (int, error) {
      return divide(a, 3);
    }
    start() int {
      let share int, err error := again(9);
      print(share, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "3 no error");
}

TEST_F(JITOutputTest, Multiple_Returns_Ignored) {
  std::string program = R"(
    dialect:english;
    func divide(a int, b int) (int, int) {
      return a + b, a - b;
    }
    start() int {
      divide(7, 2);
      print("done");
      return 0;
    }
  )";

  assertSwaOutput(program, "done");
}

TEST_F(JITOutputTest, Multiple_Returns_Many_Types) {
  std::string program = R"(
    dialect:english;
    func all(n int) (int, float, bool, string, error) {
      return n, 1.5, n > 2, "hi", error("late");
    }
    start() int {
      let a int, b float, c bool, d string, e error := all(3);
      print(a, b, c, d, e);
      return 0;
    }
  )";

  assertSwaOutput(program, "3 1.5 true hi late");
}

TEST_F(JITOutputTest, Multiple_Returns_Arrays) {
  std::string program = R"(
    dialect:english;
    func lists() ([3]int, [2]float) {
      let a [3]int := [1, 2, 3];
      return a + 1, [0.5, 2.5];
    }
    start() int {
      let a [3]int, b [2]float := lists();
      print(a, b);
      return 0;
    }
  )";

  assertSwaOutput(program, "[2, 3, 4] [0.5, 2.5]");
}

TEST_F(JITOutputTest, Multiple_Returns_Into_Array_Elements) {
  std::string program = R"(
    dialect:english;
    func pair(n int) (int, int) {
      return n + 1, n * 2;
    }
    start() int {
      let a [3]int := [0, 0, 0];
      a[0], a[2] := pair(4);
      print(a);
      return 0;
    }
  )";

  assertSwaOutput(program, "[5, 0, 8]");
}

TEST_F(JITOutputTest, Multiple_Returns_In_French) {
  std::string program = R"(
    dialecte:french;
    fonction partage(a entier, b entier) (entier, erreur) {
      si b = 0 {
        retourner 0, erreur("partage impossible");
      }
      retourner ints::divide(a, b);
    }
    demarrer() entier {
      variable part entier, faute erreur := partage(1, 0);
      afficher(part, faute);
      retourner 0;
    }
  )";

  assertSwaOutput(program, "0 partage impossible");
}

TEST_F(JITOutputTest, Error_Multiple_Returns_Into_One_Variable) {
  std::string program = R"(
    dialect:english;
    func f() (int, error) {
      return 1, zero;
    }
    start() int {
      let x int := f();
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n"
      "  --> swa_source:7:20\n"
      "   |\n"
      " 7 |       let x int := f();\n"
      "   |                    "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " Expected Int but got (Int, Error)\n"
      "   | \x1B[1;36mhelp\x1B[0m: Write one variable for each value, "
      "separated by commas.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Multiple_Returns_Too_Many_Variables) {
  std::string program = R"(
    dialect:english;
    func f() (int, error) {
      return 1, zero;
    }
    start() int {
      let a int, b error, c int := f();
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Wrong number of values\n"
      "  --> swa_source:7:36\n"
      "   |\n"
      " 7 |       let a int, b error, c int := f();\n"
      "   |                                    "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " Expected 3 values but got 2: (Int, Error)\n"
      "   | \x1B[1;36mhelp\x1B[0m: Write one variable for each value, "
      "separated by commas.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Multiple_Returns_From_One_Value) {
  std::string program = R"(
    dialect:english;
    func g() int {
      return 1;
    }
    start() int {
      let a int, b error := g();
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Wrong number of values\n"
      "  --> swa_source:7:29\n"
      "   |\n"
      " 7 |       let a int, b error := g();\n"
      "   |                             "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " Expected 2 values but got Int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Multiple_Returns_Wrong_Variable_Type) {
  std::string program = R"(
    dialect:english;
    func f() (int, error) {
      return 1, zero;
    }
    start() int {
      let a int, b string := f();
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n"
      "  --> swa_source:7:18\n"
      "   |\n"
      " 7 |       let a int, b string := f();\n"
      "   |                  "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " Expected String but got Error\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Multiple_Returns_Variable_Declared_Twice) {
  std::string program = R"(
    dialect:english;
    func f() (int, error) {
      return 1, zero;
    }
    start() int {
      let a int, a error := f();
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Variable declared twice\n"
      "  --> swa_source:7:18\n"
      "   |\n"
      " 7 |       let a int, a error := f();\n"
      "   |                  "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " 'a' is already in this declaration\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Multiple_Returns_Assigned_To_Wrong_Type) {
  std::string program = R"(
    dialect:english;
    func f() (int, error) {
      return 1, zero;
    }
    start() int {
      let a int;
      let b int;
      a, b := f();
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n"
      "  --> swa_source:9:10\n"
      "   |\n"
      " 9 |       a, b := f();\n"
      "   |          "
      "\x1B[1;31m^\x1B[0m"
      " Expected Int but got Error\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Multiple_Returns_Assigned_To_A_Call) {
  std::string program = R"(
    dialect:english;
    func f() (int, error) {
      return 1, zero;
    }
    start() int {
      let a int;
      a, f() := f();
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Cannot assign to this expression\n"
      "  --> swa_source:8:10\n"
      "   |\n"
      " 8 |       a, f() := f();\n"
      "   |          "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " only variables and array elements can be assigned\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Multiple_Returns_Global) {
  std::string program = R"(
    dialect:english;
    func f() (int, error) {
      return 1, zero;
    }
    let a int, b error := f();
    start() int {
      return 0;
    }
  )";

  std::string expected_diagnostic = "\x1B[1;31mtype check error\x1B[0m: Global "
                                    "variable initializers must be constant\n"
                                    "  --> swa_source:6:27\n"
                                    "   |\n"
                                    " 6 |     let a int, b error := f();\n"
                                    "   |                           "
                                    "\x1B[1;31m^\x1B[0m"
                                    "\x1B[1;31m^\x1B[0m"
                                    "\x1B[1;31m^\x1B[0m"
                                    " use a literal or arithmetic on literals\n"
                                    "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Multiple_Returns_Printed) {
  std::string program = R"(
    dialect:english;
    func f() (int, error) {
      return 1, zero;
    }
    start() int {
      print(f());
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Unsupported print argument\n"
      "  --> swa_source:7:13\n"
      "   |\n"
      " 7 |       print(f());\n"
      "   |             "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " Cannot print a value of type (Int, Error)\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Multiple_Returns_In_Print_F) {
  std::string program = R"(
    dialect:english;
    func f() (int, error) {
      return 1, zero;
    }
    start() int {
      print_f("%d", f());
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Unsupported print_f argument\n"
      "  --> swa_source:7:21\n"
      "   |\n"
      " 7 |       print_f(\"%d\", f());\n"
      "   |                     "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " Cannot format a value of type (Int, Error)\n"
      "   | \x1B[1;36mhelp\x1B[0m: Write one variable for "
      "each value, "
      "separated by commas.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Multiple_Returns_Added) {
  std::string program = R"(
    dialect:english;
    func f() (int, error) {
      return 1, zero;
    }
    start() int {
      print(f() + f());
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Invalid Operation\n"
      "  --> swa_source:7:13\n"
      "   |\n"
      " 7 |       print(f() + f());\n"
      "   |             "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " Operator '+' is not supported for types '(Int, Error)' and '(Int, "
      "Error)'.\n"
      "   | \x1B[1;36mhelp\x1B[0m: Check your types or use the appropriate "
      "library function for this operation.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Multiple_Returns_Negated) {
  std::string program = R"(
    dialect:english;
    func f() (int, error) {
      return 1, zero;
    }
    start() int {
      print(-f());
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type Error\n"
      "  --> swa_source:7:13\n"
      "   |\n"
      " 7 |       print(-f());\n"
      "   |             "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " The '-' operator cannot be applied to type '(Int, Error)'.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Return_One_Value_Instead_Of_Two) {
  std::string program = R"(
    dialect:english;
    func f() (int, error) {
      return 1;
    }
    start() int {
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible return type\n"
      "  --> swa_source:4:14\n"
      "   |\n"
      " 4 |       return 1;\n"
      "   |              "
      "\x1B[1;31m^\x1B[0m"
      " Expected (Int, Error) but got Int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Return_Too_Many_Values) {
  std::string program = R"(
    dialect:english;
    func f() (int, error) {
      return 1, zero, 3;
    }
    start() int {
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Wrong number of return values\n"
      "  --> swa_source:4:14\n"
      "   |\n"
      " 4 |       return 1, zero, 3;\n"
      "   |              "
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
      " Expected (Int, Error) but got 3 values\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Return_Two_Values_Instead_Of_One) {
  std::string program = R"(
    dialect:english;
    func f() int {
      return 1, zero;
    }
    start() int {
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Wrong number of return values\n"
      "  --> swa_source:4:14\n"
      "   |\n"
      " 4 |       return 1, zero;\n"
      "   |              "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " Expected Int but got 2 values\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Return_Wrong_Type_In_Second_Place) {
  std::string program = R"(
    dialect:english;
    func f() (int, error) {
      return 1, 2;
    }
    start() int {
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible return type\n"
      "  --> swa_source:4:17\n"
      "   |\n"
      " 4 |       return 1, 2;\n"
      "   |                 "
      "\x1B[1;31m^\x1B[0m"
      " Expected Error but got Int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_One_Return_Type_In_Parentheses) {
  std::string program = R"(
    dialect:english;
    func f() (int) {
      return 1;
    }
    start() int {
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: Expected several return types\n"
      "  --> swa_source:3:14\n"
      "   |\n"
      " 3 |     func f() (int) {\n"
      "   |              "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\n"
      "   | \x1B[1;36mhelp\x1B[0m: write one return type without parentheses\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}
