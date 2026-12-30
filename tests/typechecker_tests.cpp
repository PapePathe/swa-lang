#include "support/jit_output_test.h"

#include <string>

TEST_F(JITOutputTest, Error_Compare_String_With_Bool) {
  std::string program = R"(
    dialect:english;

    start() int {
      let a string := "hello";
      let b bool := true;
      if a != b { print("different"); }
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in comparison\n"
      "  --> swa_source:7:10\n"
      "   |\n"
      " 7 |       if a != b { print(\"different\"); }\n"
      "   |          "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " Cannot compare String with Bool\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Compare_Int_With_String) {
  std::string program = R"(
    dialect:english;

    start() int {
      let x int := 10;
      let y string := "10";
      if x = y { print("equal"); }
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in comparison\n"
      "  --> swa_source:7:10\n"
      "   |\n"
      " 7 |       if x = y { print(\"equal\"); }\n"
      "   |          "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " Cannot compare Int with String\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Compare_Sum_With_String) {
  std::string program = R"(
    dialect:english;

    start() int {
      let a bool := (10 + 20) < "30";
      print(a);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in comparison\n"
      "  --> swa_source:5:21\n"
      "   |\n"
      " 5 |       let a bool := (10 + 20) < \"30\";\n"
      "   |                     "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " Cannot compare Int with String\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Order_String_And_Int) {
  std::string program = R"(
    dialect:english;

    start() int {
      let x bool := "10" >= 10;
      print(x);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in comparison\n"
      "  --> swa_source:5:21\n"
      "   |\n"
      " 5 |       let x bool := \"10\" >= 10;\n"
      "   |                     "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " Cannot compare String with Int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Order_Booleans) {
  std::string program = R"(
    dialect:english;

    start() int {
      let a bool := true;
      let b bool := false;
      if a > b { print("bigger"); }
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Invalid Comparison\n"
      "  --> swa_source:7:10\n"
      "   |\n"
      " 7 |       if a > b { print(\"bigger\"); }\n"
      "   |          "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " The '>' operator is not supported for type 'Bool'\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_And_With_Int) {
  std::string program = R"(
    dialect:english;

    start() int {
      let a bool := true && 1;
      print(a);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type Error\n"
      "  --> swa_source:5:29\n"
      "   |\n"
      " 5 |       let a bool := true && 1;\n"
      "   |                             "
      "\x1B[1;31m^\x1B[0m"
      " The operands of '&&' must be of type 'Bool' but got 'Int'.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Or_With_String) {
  std::string program = R"(
    dialect:english;

    start() int {
      let x bool := "true" || true;
      print(x);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type Error\n"
      "  --> swa_source:5:21\n"
      "   |\n"
      " 5 |       let x bool := \"true\" || true;\n"
      "   |                     "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " The operands of '||' must be of type 'Bool' but got 'String'.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Not_Of_A_String) {
  std::string program = R"(
    dialect:english;

    start() int {
      let x bool := !"hello";
      print(x);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type Error\n"
      "  --> swa_source:5:21\n"
      "   |\n"
      " 5 |       let x bool := !\"hello\";\n"
      "   |                     "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " The '!' operator cannot be applied to type 'String'.\n"
      "   | \x1B[1;36mhelp\x1B[0m: The '!' operator only works on Bool "
      "values.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_If_Condition_Is_A_Call_That_Returns_Int) {
  std::string program = R"(
    dialect:english;

    func get_int() int {
      return 1;
    }

    start() int {
      if get_int() { print("yes"); }
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type Error\n"
      "  --> swa_source:9:10\n"
      "   |\n"
      " 9 |       if get_int() { print(\"yes\"); }\n"
      "   |          "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " The condition of an 'if' must be of type 'Bool' but got 'Int'.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Call_With_Too_Few_Arguments) {
  std::string program = R"(
    dialect:english;

    func calculate(a int, b int) int {
      return a + b;
    }

    start() int {
      let res int := calculate(10);
      print(res);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Wrong number of arguments\n"
      "  --> swa_source:9:22\n"
      "   |\n"
      " 9 |       let res int := calculate(10);\n"
      "   |                      "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " Function 'calculate' expects 2 argument(s) but got 1\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Call_With_Too_Many_Arguments) {
  std::string program = R"(
    dialect:english;

    func calculate(a int, b int) int {
      return a + b;
    }

    start() int {
      let res int := calculate(10, 20, 30);
      print(res);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Wrong number of arguments\n"
      "  --> swa_source:9:22\n"
      "   |\n"
      " 9 |       let res int := calculate(10, 20, 30);\n"
      "   |                      "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " Function 'calculate' expects 2 argument(s) but got 3\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Recursive_Call_With_Too_Many_Arguments) {
  std::string program = R"(
    dialect:english;

    func recurse(a int) int {
      return recurse(a, 10);
    }

    start() int {
      print(recurse(1));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Wrong number of arguments\n"
      "  --> swa_source:5:14\n"
      "   |\n"
      " 5 |       return recurse(a, 10);\n"
      "   |              "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " Function 'recurse' expects 1 argument(s) but got 2\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Argument_Is_A_Call_That_Returns_String) {
  std::string program = R"(
    dialect:english;

    func get_name() string {
      return "test";
    }

    func process(val int) int {
      return val;
    }

    start() int {
      let res int := process(get_name());
      print(res);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible argument type\n"
      "  --> swa_source:13:30\n"
      "   |\n"
      " 13 |       let res int := process(get_name());\n"
      "   |                              "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " Argument 1 of 'process' expects Int but got String\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Argument_Is_A_Float_Instead_Of_Int) {
  std::string program = R"(
    dialect:english;

    func accept_int(a int) int {
      return a;
    }

    start() int {
      let x float := 10.5;
      let y int := accept_int(x);
      print(y);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible argument type\n"
      "  --> swa_source:10:31\n"
      "   |\n"
      " 10 |       let y int := accept_int(x);\n"
      "   |                               "
      "\x1B[1;31m^\x1B[0m"
      " Argument 1 of 'accept_int' expects Int but got Float\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Argument_Is_A_Call_Without_Result) {
  std::string program = R"(
    dialect:english;

    func do_nothing() {
      print("hi");
    }

    func take_int(a int) int {
      return a;
    }

    start() int {
      let x int := take_int(do_nothing());
      print(x);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible argument type\n"
      "  --> swa_source:13:29\n"
      "   |\n"
      " 13 |       let x int := take_int(do_nothing());\n"
      "   |                             "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " Argument 1 of 'take_int' expects Int but got Void\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Inside_An_Argument) {
  std::string program = R"(
    dialect:english;

    func process(val int) int {
      return val;
    }

    start() int {
      let res int := process("invalid" + 10);
      print(res);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in addition \n"
      "  --> swa_source:9:30\n"
      "   |\n"
      " 9 |       let res int := process(\"invalid\" + 10);\n"
      "   |                              "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " Cannot '+' variable of type String with a value of type Int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Variable_Gets_A_Call_Of_Another_Type) {
  std::string program = R"(
    dialect:english;

    func get_val() int {
      return 10;
    }

    start() int {
      let res string := get_val();
      print(res);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n"
      "  --> swa_source:9:25\n"
      "   |\n"
      " 9 |       let res string := get_val();\n"
      "   |                         "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " Expected String but got Int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Variable_Gets_A_Call_Without_Result) {
  std::string program = R"(
    dialect:english;

    func procedure() {
      print("hi");
    }

    start() int {
      let x int := procedure();
      print(x);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n"
      "  --> swa_source:9:20\n"
      "   |\n"
      " 9 |       let x int := procedure();\n"
      "   |                    "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " Expected Int but got Void\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_One_Return_Has_Another_Type) {
  std::string program = R"(
    dialect:english;

    func check(a int) int {
      if a = 0 { return "oops"; }
      return a;
    }

    start() int {
      print(check(1));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible return type\n"
      "  --> swa_source:5:25\n"
      "   |\n"
      " 5 |       if a = 0 { return \"oops\"; }\n"
      "   |                         "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " Expected Int but got String\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Recursive_Result_Added_To_String) {
  std::string program = R"(
    dialect:english;

    func recursive(n int) int {
      return recursive(n) + "wrong";
    }

    start() int {
      print(recursive(1));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in addition \n"
      "  --> swa_source:5:14\n"
      "   |\n"
      " 5 |       return recursive(n) + \"wrong\";\n"
      "   |              "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " Cannot '+' variable of type Int with a value of type String\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Call_Of_A_Parameter_That_Hides_A_Function) {
  std::string program = R"(
    dialect:english;

    func calculate(a int) int {
      return a;
    }

    func run(calculate int) int {
      return calculate(10);
    }

    start() int {
      print(run(1));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Cannot call calculate\n"
      "  --> swa_source:9:14\n"
      "   |\n"
      " 9 |       return calculate(10);\n"
      "   |              "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " only functions can be called\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Call_Of_A_Number) {
  std::string program = R"(
    dialect:english;

    start() int {
      let x int := 10(5);
      print(x);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Cannot call this expression\n"
      "  --> swa_source:5:20\n"
      "   |\n"
      " 5 |       let x int := 10(5);\n"
      "   |                    "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " only functions can be called\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}
