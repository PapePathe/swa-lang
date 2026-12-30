#include "support/jit_output_test.h"

#include <string>

TEST_F(JITOutputTest, Int64_From_C) {
  std::string program = R"(
    dialect:english;
    dep "c" {
      func atoll(text string) int64;
    }
    start() int {
      let number int64 := atoll("5000000000");
      print(number);
      return 0;
    }
  )";

  assertSwaOutput(program, "5000000000");
}

TEST_F(JITOutputTest, Int64_Passed_To_C) {
  std::string program = R"(
    dialect:english;
    dep "c" {
      func llabs(number int64) int64;
    }
    start() int {
      print(llabs(-5000000000));
      return 0;
    }
  )";

  assertSwaOutput(program, "5000000000");
}

TEST_F(JITOutputTest, Int64_Add_Past_The_Biggest_Int) {
  std::string program = R"(
    dialect:english;
    start() int {
      let number int64 := 2147483647;
      number := number + 1;
      print(number);
      return 0;
    }
  )";

  assertSwaOutput(program, "2147483648");
}

TEST_F(JITOutputTest, Int64_Smallest_And_Biggest) {
  std::string program = R"(
    dialect:english;
    start() int {
      let low int64 := -9223372036854775808;
      let high int64 := 9223372036854775807;
      print(low, high);
      return 0;
    }
  )";

  assertSwaOutput(program, "-9223372036854775808 9223372036854775807");
}

TEST_F(JITOutputTest, Int64_Arithmetic) {
  std::string program = R"(
    dialect:english;
    start() int {
      let n int64 := 5000000000;
      print(n - 1, 1 - n, n * 3, n / 1000, -n);
      return 0;
    }
  )";

  assertSwaOutput(program, "4999999999 -4999999999 15000000000 5000000 -5000000000");
}

TEST_F(JITOutputTest, Int64_Literals_On_Both_Sides) {
  std::string program = R"(
    dialect:english;
    start() int {
      let n int64 := 1;
      print(5000000000 + n, n + 2 * 3000000000);
      return 0;
    }
  )";

  assertSwaOutput(program, "5000000001 6000000001");
}

TEST_F(JITOutputTest, Int64_Literal_Arithmetic) {
  std::string program = R"(
    dialect:english;
    start() int {
      let n int64 := (2147483647 + 1) * 2;
      print(n);
      return 0;
    }
  )";

  assertSwaOutput(program, "4294967296");
}

TEST_F(JITOutputTest, Int64_Comparisons) {
  std::string program = R"(
    dialect:english;
    start() int {
      let n int64 := 4294967296;
      print(n > 0, n = 0, 1 < n, n != 4294967296);
      return 0;
    }
  )";

  assertSwaOutput(program, "true false true false");
}

TEST_F(JITOutputTest, Int64_Constant_And_Global) {
  std::string program = R"(
    dialect:english;
    const BIG int64 := 5000000000;
    let total int64 := 1;
    start() int {
      total := total + BIG;
      print(total, BIG);
      return 0;
    }
  )";

  assertSwaOutput(program, "5000000001 5000000000");
}

TEST_F(JITOutputTest, Int64_Global_Array) {
  std::string program = R"(
    dialect:english;
    let numbers [2]int64 := [1, -5000000000];
    start() int {
      print(numbers);
      return 0;
    }
  )";

  assertSwaOutput(program, "[1, -5000000000]");
}

TEST_F(JITOutputTest, Int64_Array_With_A_Variable) {
  std::string program = R"(
    dialect:english;
    start() int {
      let n int64 := 5000000000;
      let numbers [3]int64 := [1, n, 2];
      print(numbers);
      return 0;
    }
  )";

  assertSwaOutput(program, "[1, 5000000000, 2]");
}

TEST_F(JITOutputTest, Int64_Nested_Array) {
  std::string program = R"(
    dialect:english;
    start() int {
      let numbers [2][2]int64 := [[1, 2], [3, 5000000000]];
      print(numbers);
      return 0;
    }
  )";

  assertSwaOutput(program, "[[1, 2], [3, 5000000000]]");
}

TEST_F(JITOutputTest, Int64_Array_Maths) {
  std::string program = R"(
    dialect:english;
    start() int {
      let numbers [5]int64 := [1, 2, 3, 4, 5];
      print(numbers * 3000000000 + 1);
      return 0;
    }
  )";

  assertSwaOutput(program, "[3000000001, 6000000001, 9000000001, 12000000001, 15000000001]");
}

TEST_F(JITOutputTest, Int64_Struct_Field) {
  std::string program = R"(
    dialect:english;
    struct File {
      id int,
      bytes int64,
    }
    start() int {
      let file File := File{id: 7, bytes: 5000000000};
      file.bytes := file.bytes + 1;
      print(file.id, file.bytes);
      return 0;
    }
  )";

  assertSwaOutput(program, "7 5000000001");
}

TEST_F(JITOutputTest, Int64_Function) {
  std::string program = R"(
    dialect:english;
    func twice(number int64) int64 {
      return number * 2;
    }
    start() int {
      print(twice(3000000000), twice(1));
      return 0;
    }
  )";

  assertSwaOutput(program, "6000000000 2");
}

TEST_F(JITOutputTest, Int64_Several_Return_Values) {
  std::string program = R"(
    dialect:english;
    func both() (int64, int) {
      return 5000000000, 1;
    }
    start() int {
      let big int64, small int := both();
      print(big, small);
      return 0;
    }
  )";

  assertSwaOutput(program, "5000000000 1");
}

TEST_F(JITOutputTest, Int64_Pointer) {
  std::string program = R"(
    dialect:english;
    dep "c" {
      func memcpy(to *int64, from *int64, bytes int) *int64;
    }
    func grow(number *int64) {
      let big int64 := 5000000000;
      memcpy(number, &big, 8);
    }
    start() int {
      let n int64 := 1;
      grow(&n);
      print(n);
      return 0;
    }
  )";

  assertSwaOutput(program, "5000000000");
}

TEST_F(JITOutputTest, Int64_Formatted_Print) {
  std::string program = R"(
    dialect:english;
    start() int {
      let n int64 := 5000000000;
      print_f("%ld", n);
      return 0;
    }
  )";

  assertSwaOutput(program, "5000000000");
}

TEST_F(JITOutputTest, Int64_Index_Of_An_Array) {
  std::string program = R"(
    dialect:english;
    start() int {
      let numbers [3]int := [10, 20, 30];
      let i int64 := 2;
      numbers[i] := 40;
      print(numbers[i], numbers[i - 1]);
      return 0;
    }
  )";

  assertSwaOutput(program, "40 20");
}

TEST_F(JITOutputTest, Int64_Index_Of_A_List) {
  std::string program = R"(
    dialect:english;
    func last(numbers []int, i int64) int {
      return numbers[i];
    }
    start() int {
      print(last([10, 20, 30], 2));
      return 0;
    }
  )";

  assertSwaOutput(program, "30");
}

TEST_F(JITOutputTest, Int64_Index_In_A_Loop) {
  std::string program = R"(
    dialect:english;
    start() int {
      let numbers [3]int64 := [1, 2, 5000000000];
      let total int64 := 0;
      let i int64 := 0;
      while i < 3 {
        total := total + numbers[i];
        i := i + 1;
      }
      print(total);
      return 0;
    }
  )";

  assertSwaOutput(program, "5000000003");
}

TEST_F(JITOutputTest, Int64_From_French) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable nombre entier64 := 5000000000;
      afficher(nombre + 1);
      retourner 0;
    }
  )";

  assertSwaOutput(program, "5000000001");
}

TEST_F(JITOutputTest, Error_Int64_Plus_Int) {
  std::string program = R"(
    dialect:english;
    start() int {
      let n int64 := 1;
      let i int := 1;
      print(n + i);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in addition \n"
      "  --> swa_source:6:13\n"
      "   |\n"
      " 6 |       print(n + i);\n"
      "   |             \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Cannot '+' variable of type Int64 with a value of type Int\n"
      "   | \x1B[1;36mhelp\x1B[0m: convert the int with int64s::from_int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Int_In_Int64_Variable) {
  std::string program = R"(
    dialect:english;
    start() int {
      let i int := 1;
      let n int64 := i;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n"
      "  --> swa_source:5:22\n"
      "   |\n"
      " 5 |       let n int64 := i;\n"
      "   |                      \x1B[1;31m^\x1B[0m Expected Int64 but got Int\n"
      "   | \x1B[1;36mhelp\x1B[0m: convert the int with int64s::from_int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Int64_In_Int_Variable) {
  std::string program = R"(
    dialect:english;
    start() int {
      let n int64 := 1;
      let i int := n;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n"
      "  --> swa_source:5:20\n"
      "   |\n"
      " 5 |       let i int := n;\n"
      "   |                    \x1B[1;31m^\x1B[0m Expected Int but got Int64\n"
      "   | \x1B[1;36mhelp\x1B[0m: convert the int64 with int64s::to_int, which also returns an error\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Int64_In_Any) {
  std::string program = R"(
    dialect:english;
    start() int {
      let n int64 := 1;
      let value any := n;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Any cannot hold this value\n"
      "  --> swa_source:5:24\n"
      "   |\n"
      " 5 |       let value any := n;\n"
      "   |                        \x1B[1;31m^\x1B[0m a value of type Int64 cannot go into Any\n"
      "   | \x1B[1;36mhelp\x1B[0m: Any holds a bool, a byte, an int, a float, a string, zero, a slice of Any or a map[string]any\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Int64_Too_Big) {
  std::string program = R"(
    dialect:english;
    start() int {
      let n int64 := 9223372036854775808;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: This number does not fit in an int64\n"
      "  --> swa_source:4:22\n"
      "   |\n"
      " 4 |       let n int64 := 9223372036854775808;\n"
      "   |                      \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m an int64 goes from -9223372036854775808 to 9223372036854775807\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Int64_Index_Out_Of_Bounds) {
  std::string program = R"(
    dialect:english;
    start() int {
      let numbers [2]int := [10, 20];
      let i int64 := 2;
      print(numbers[i]);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Out of bounds array access\n"
      "  --> swa_source:6:21\n"
      "   |\n"
      " 6 |       print(numbers[i]);\n"
      "   |                     \x1B[1;31m^\x1B[0m Index 2 is out of bounds\n"
      "   | \x1B[1;36mhelp\x1B[0m: Array contains 2 values and valid indexes go from 0 to 1\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Int_In_Entier64) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable i entier := 1;
      variable n entier64 := i;
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: type incompatible\n"
      "  --> swa_source:5:30\n"
      "   |\n"
      " 5 |       variable n entier64 := i;\n"
      "   |                              \x1B[1;31m^\x1B[0m entier64 est attendu, mais on trouve entier\n"
      "   | \x1B[1;36maide\x1B[0m: convertissez l'entier avec int64s::from_int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Entier64_Too_Big) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable n entier64 := 9223372036854775808;
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur\x1B[0m: ce nombre ne tient pas dans un entier64\n"
      "  --> swa_source:4:30\n"
      "   |\n"
      " 4 |       variable n entier64 := 9223372036854775808;\n"
      "   |                              \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m un entier64 va de -9223372036854775808 à 9223372036854775807\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Int64_In_Test_Block) {
  std::string program = R"(
    dialect:english;
    test "big numbers" {
      let number int64 := 5000000000;
      assert_equal number, 5000000000;
      assert_equal number, 705032704;
    }
  )";

  assertSwaTestOutput(program,
                      "[RUN] swa_test_big_numbers\n"
                      "  -> \x1B[31m[FAIL]\x1B[0m Expected 705032704, but got "
                      "5000000000\n");
}

TEST_F(JITOutputTest, Error_Int_Times_Int64) {
  std::string program = R"(
    dialect:english;
    start() int {
      let n int64 := 1;
      let i int := 1;
      print(i * n);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in multiplication \n"
      "  --> swa_source:6:13\n"
      "   |\n"
      " 6 |       print(i * n);\n"
      "   |             \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Cannot '*' variable of type Int with a value of type Int64\n"
      "   | \x1B[1;36mhelp\x1B[0m: convert the int with int64s::from_int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Compare_Int64_With_Int) {
  std::string program = R"(
    dialect:english;
    start() int {
      let n int64 := 1;
      let i int := 1;
      print(n < i);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in comparison\n"
      "  --> swa_source:6:13\n"
      "   |\n"
      " 6 |       print(n < i);\n"
      "   |             \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Cannot compare Int64 with Int\n"
      "   | \x1B[1;36mhelp\x1B[0m: convert the int with int64s::from_int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Int_Argument_For_Int64) {
  std::string program = R"(
    dialect:english;
    func show(number int64) {
      print(number);
    }
    start() int {
      let i int := 1;
      show(i);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible argument type\n"
      "  --> swa_source:8:12\n"
      "   |\n"
      " 8 |       show(i);\n"
      "   |            \x1B[1;31m^\x1B[0m Argument 1 of 'show' expects Int64 but got Int\n"
      "   | \x1B[1;36mhelp\x1B[0m: convert the int with int64s::from_int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Return_Int64_As_Int) {
  std::string program = R"(
    dialect:english;
    func small(number int64) int {
      return number;
    }
    start() int {
      print(small(1));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible return type\n"
      "  --> swa_source:4:14\n"
      "   |\n"
      " 4 |       return number;\n"
      "   |              \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Expected Int but got Int64\n"
      "   | \x1B[1;36mhelp\x1B[0m: convert the int64 with int64s::to_int, which also returns an error\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Entier64_In_Entier) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable n entier64 := 1;
      variable i entier := n;
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: type incompatible\n"
      "  --> swa_source:5:28\n"
      "   |\n"
      " 5 |       variable i entier := n;\n"
      "   |                            \x1B[1;31m^\x1B[0m entier est attendu, mais on trouve entier64\n"
      "   | \x1B[1;36maide\x1B[0m: convertissez l'entier64 avec int64s::to_int, qui renvoie aussi une erreur\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}
