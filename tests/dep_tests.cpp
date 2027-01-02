#include "support/jit_output_test.h"

#include <string>

TEST_F(JITOutputTest, French_Error_Unknown_Module) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      retourner nope::f();
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur\x1B[0m: module inconnu 'nope'\n"
      "  --> swa_source:4:17\n"
      "   |\n"
      " 4 |       retourner nope::f();\n"
      "   |                 "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m nope.swa n'est ni à côté de ce fichier ni dans la "
      "bibliothèque standard\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Module_And_Program_Declare_Same_Dep_Function) {
  std::string program = R"(
    dialect:english;
    dep "m" {
      func sqrtf(x float) float;
    }
    start() int {
      print_f("%f %f", sqrtf(4.0), math::sqrt(4.0));
      return 0;
    }
  )";

  assertSwaOutput(program, "2.000000 2.000000");
}

TEST_F(JITOutputTest, Dep_Function_Declared_With_Another_Argument_Type) {
  std::string program = R"(
    dialect:english;
    dep "c" {
      func memcpy(to *byte, from *byte, length int64) *byte;
    }
    start() int {
      let a byte := 'a';
      let b byte;
      memcpy(&b, &a, 1);
      print(strings::code(b));
      return 0;
    }
  )";

  assertSwaOutput(program, "97");
}

TEST_F(JITOutputTest, Dep_Function_Declared_With_Another_Return_Type) {
  std::string program = R"(
    dialect:english;
    dep "c" {
      func strlen(text string) int64;
    }
    start() int {
      print(strlen("Awa"), strings::length("Fatou"));
      return 0;
    }
  )";

  assertSwaOutput(program, "3 5");
}

TEST_F(JITOutputTest, Dep_Function_Declared_Differently_With_A_List) {
  std::string program = R"(
    dialect:english;
    dep "c" {
      func memcpy(to *byte, from *byte, length int64) *byte;
    }
    start() int {
      let ages []int;
      let err error := ints::add(&ages, 36);
      print(ages[0], err);
      return 0;
    }
  )";

  assertSwaOutput(program, "36 no error");
}

TEST_F(JITOutputTest, Dep_Function_Declared_Differently_With_A_Map) {
  std::string program = R"(
    dialect:english;
    dep "c" {
      func memcpy(to *int, from *int, length int64) *int;
    }
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      let age int, err error := ages["Awa"];
      print(age, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "36 no error");
}

TEST_F(JITOutputTest, Dep_Malloc_Declared_Differently_With_A_List_Copy) {
  std::string program = R"(
    dialect:english;
    dep "c" {
      func malloc(length int) *int;
      func free(data *int);
    }
    start() int {
      let ages []int;
      if ints::add(&ages, 36) != zero { return 1; }
      let same []int := ages;
      let place *int := malloc(4);
      free(place);
      print(same[0]);
      return 0;
    }
  )";

  assertSwaOutput(program, "36");
}

TEST_F(JITOutputTest, Module_Functions_Need_The_Module_Name) {
  std::string program = R"(
    dialect:english;
    start() int {
      print(math::abs(-1));
      return abs(-1);
    }
  )";

  std::string output = runAndCapture([&]() {
    SwaCompiler swa;
    swa.Run(program);
  });
  EXPECT_NE(output.find("abs does not exist"), std::string::npos) << output;
}

TEST_F(JITOutputTest, Unknown_Module) {
  std::string program = R"(
    dialect:english;
    start() int {
      return nope::f();
    }
  )";

  std::string output = runAndCapture([&]() {
    SwaCompiler swa;
    swa.Run(program);
  });
  EXPECT_NE(output.find("unknown module 'nope'"), std::string::npos) << output;
}

TEST_F(JITOutputTest, Unknown_Module_Function) {
  std::string program = R"(
    dialect:english;
    start() int {
      return math::nope(1);
    }
  )";

  std::string output = runAndCapture([&]() {
    SwaCompiler swa;
    swa.Run(program);
  });
  EXPECT_NE(output.find("math::nope does not exist"), std::string::npos)
      << output;
}

TEST_F(JITOutputTest, Dep_C_Functions) {
  std::string program = R"(
    dialect:english;
    dep "m" {
      func sqrtf(x float) float;
      func powf(x float, y float) float;
    }
    dep "c" {
      func abs(x int) int;
      func srand(seed int);
    }
    start() int {
      srand(1);
      print_f("%f %f %d", sqrtf(16.0), powf(2.0, 3.0), abs(-5));
      return 0;
    }
  )";

  assertSwaOutput(program, "4.000000 8.000000 5");
}

TEST_F(JITOutputTest, Dep_Functions_In_Tests) {
  std::string program = R"(
    dialect:english;
    dep "c" {
      func abs(x int) int;
    }
    test "abs" {
      assert_equal abs(-3), 3;
    }
  )";

  std::string output = runAndCapture([&]() {
    SwaCompiler swa;
    swa.Test(program);
  });
  EXPECT_NE(output.find("[PASS]"), std::string::npos) << output;
}

TEST_F(JITOutputTest, Dep_Missing_C_Function) {
  std::string program = R"(
    dialect:english;
    dep "c" {
      func no_such_function(x int) int;
    }
    start() int {
      return no_such_function(1);
    }
  )";

  assertSwaOutput(program,
                  "cannot find C function 'no_such_function' from dep \"c\"");
}

TEST_F(JITOutputTest, Dep_Inside_Function) {
  std::string program = R"(
    dialect:english;
    start() int {
      dep "c" {
        func abs(x int) int;
      }
      return 0;
    }
  )";

  std::string output = runAndCapture([&]() {
    SwaCompiler swa;
    swa.Run(program);
  });
  EXPECT_NE(output.find("dep blocks must be at the top level"),
            std::string::npos)
      << output;
}

TEST_F(JITOutputTest, Dep_Function_With_Struct_Argument) {
  std::string program = R"(
    dialect:english;
    struct Point {
      x int,
    }
    dep "c" {
      func bad(p Point) int;
    }
    start() int {
      return 0;
    }
  )";

  std::string output = runAndCapture([&]() {
    SwaCompiler swa;
    swa.Run(program);
  });
  EXPECT_NE(output.find("Unsupported type in a dep function"),
            std::string::npos)
      << output;
  EXPECT_NE(output.find("a C function cannot take a Struct Point"),
            std::string::npos)
      << output;
}

TEST_F(JITOutputTest, Function_Named_Strlen) {
  std::string program = R"(
    dialect:english;
    func strlen(number int) int {
      return number + 1;
    }
    start() int {
      print(strlen(3), strings::length("Awa"));
      return 0;
    }
  )";

  assertSwaOutput(program, "4 3");
}

TEST_F(JITOutputTest, Function_With_The_Signature_Of_Strlen) {
  std::string program = R"(
    dialect:english;
    func strlen(text string) int {
      return 7;
    }
    start() int {
      print(strlen("Awa"), strings::length("Awa"));
      return 0;
    }
  )";

  assertSwaOutput(program, "7 3");
}

TEST_F(JITOutputTest, Function_Named_Printf) {
  std::string program = R"(
    dialect:english;
    func printf(number int) int {
      return number + 1;
    }
    start() int {
      print(printf(3));
      return 0;
    }
  )";

  assertSwaOutput(program, "4");
}

TEST_F(JITOutputTest, Function_Named_Print_Float) {
  std::string program = R"(
    dialect:english;
    func print_float(number float) float {
      return number + 1.0;
    }
    start() int {
      print(print_float(1.5));
      return 0;
    }
  )";

  assertSwaOutput(program, "2.5");
}

TEST_F(JITOutputTest, Function_Named_Malloc_With_A_List) {
  std::string program = R"(
    dialect:english;
    func malloc(number int) int {
      return number + 1;
    }
    start() int {
      let a []int;
      if ints::add(&a, 7) != zero { return 1; }
      let b []int := a;
      print(malloc(3), size(b));
      return 0;
    }
  )";

  assertSwaOutput(program, "4 1");
}

TEST_F(JITOutputTest, Global_Named_Strlen) {
  std::string program = R"(
    dialect:english;
    let strlen int := 5;
    start() int {
      print(strlen, strings::length("Awa"));
      return 0;
    }
  )";

  assertSwaOutput(program, "5 3");
}

TEST_F(JITOutputTest, Global_Named_Printf) {
  std::string program = R"(
    dialect:english;
    let printf int := 5;
    start() int {
      print(printf);
      return 0;
    }
  )";

  assertSwaOutput(program, "5");
}

TEST_F(JITOutputTest, Error_Function_With_The_Name_Of_A_Dep_Function) {
  std::string program = R"(
    dialect:english;
    dep "c" { func strlen(text string) int; }
    func strlen(text string) int { return 99; }
    start() int {
      print(strlen("abc"));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: the function strlen is defined twice\n"
      "  --> swa_source:4:5\n"
      "   |\n"
      " 4 |     func strlen(text string) int { return 99; }\n"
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
      "\x1B[1;31m^\x1B[0m"
      " there is already a function named strlen on line 3\n"
      "   | \x1B[1;36mhelp\x1B[0m: give this function another name, or remove "
      "one of the two\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Dep_Function_Declared_Twice) {
  std::string program = R"(
    dialect:english;
    dep "c" { func strlen(text string) int; }
    dep "m" { func strlen(text string) int; }
    start() int {
      print(strlen("abc"));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: the function strlen is defined twice\n"
      "  --> swa_source:4:15\n"
      "   |\n"
      " 4 |     dep \"m\" { func strlen(text string) int; }\n"
      "   |               "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " there is already a function named strlen on line 3\n"
      "   | \x1B[1;36mhelp\x1B[0m: give this function another name, or remove "
      "one of the two\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}
