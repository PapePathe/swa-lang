#include "support/jit_output_test.h"

#include <string>

TEST_F(JITOutputTest, French_Error_Index_Out_Of_Bounds) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable notes [3]entier := [12, 15, 9];
      afficher(notes[3]);
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: indice en dehors du tableau\n"
      "  --> swa_source:5:22\n"
      "   |\n"
      " 5 |       afficher(notes[3]);\n"
      "   |                      "
      "\x1B[1;31m^\x1B[0m l'indice 3 n'existe pas\n"
      "   | \x1B[1;36maide\x1B[0m: La taille du tableau est 3, et ses indices "
      "vont de 0 à 2\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Strings_In_Array_Maths) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable noms [2]chaine := ["Awa", "Moussa"];
      noms := noms + noms;
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: opération impossible\n"
      "  --> swa_source:5:15\n"
      "   |\n"
      " 5 |       noms := noms + noms;\n"
      "   |               "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m l'opérateur '+' ne marche pas avec "
      "le type 'tableau[2 * chaine]'\n"
      "   | \x1B[1;36maide\x1B[0m: Le calcul sur les tableaux marche avec "
      "entier, decimal ou octet.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Call_Of_An_Array_Element) {
  std::string program = R"(
    dialect:english;
    start() int {
      let marks [2]int; marks[0](1);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Cannot call this expression\n"
      "  --> swa_source:4:30\n"
      "   |\n"
      " 4 |       let marks [2]int; marks[0](1);\n"
      "   |                              "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m only functions "
      "can be called\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Print_Array_Of_Ints) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [4]int := [11, 22, 33, 44];
      print(a);
      return 0;
    }
  )";

  assertSwaOutput(program, "[11, 22, 33, 44]");
}

TEST_F(JITOutputTest, Print_Array_Of_Strings) {
  std::string program = R"(
    dialect:english;
    start() int {
      let fruits [2]string := ["mango", "100%"];
      print(fruits);
      return 0;
    }
  )";

  assertSwaOutput(program, "[\"mango\", \"100%\"]");
}

TEST_F(JITOutputTest, Print_Array_Of_Floats) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [2]float := [30.5, 0.25];
      print(a);
      return 0;
    }
  )";

  assertSwaOutput(program, "[30.5, 0.25]");
}

TEST_F(JITOutputTest, Print_Array_Of_Bools) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [2]bool := [true, false];
      print(a);
      return 0;
    }
  )";

  assertSwaOutput(program, "[true, false]");
}

TEST_F(JITOutputTest, Print_Array_Between_Other_Values) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [2]int := [1, 2];
      print("list", a, 5, true);
      return 0;
    }
  )";

  assertSwaOutput(program, "list [1, 2] 5 true");
}

TEST_F(JITOutputTest, Print_Array_Of_One_Or_Zero_Elements) {
  std::string program = R"(
    dialect:english;
    start() int {
      let one [1]int := [7];
      let none [0]int;
      print(one, none);
      return 0;
    }
  )";

  assertSwaOutput(program, "[7] []");
}

TEST_F(JITOutputTest, Print_Array_From_Function) {
  std::string program = R"(
    dialect:english;
    func evens() [3]int {
      return [2, 4, 6];
    }
    start() int {
      print(evens(), [9, 8]);
      return 0;
    }
  )";

  assertSwaOutput(program, "[2, 4, 6] [9, 8]");
}

TEST_F(JITOutputTest, Error_Print_F_Array_Of_Ints) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [3]int := [7, 8, 9];
      print_f("%d", a);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Unsupported print_f argument\n"
      "  --> swa_source:5:21\n"
      "   |\n"
      " 5 |       print_f(\"%d\", a);\n"
      "   |                     \x1B[1;31m^\x1B[0m Cannot format a value of "
      "type Array[3 * Int]\n"
      "   | \x1B[1;36mhelp\x1B[0m: Use print to show an array, or print_f with "
      "one element.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Print_Array_Of_Pointers) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [2]*int;
      print(a);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Unsupported print argument\n"
      "  --> swa_source:5:13\n"
      "   |\n"
      " 5 |       print(a);\n"
      "   |             \x1B[1;31m^\x1B[0m Cannot print a value of type Array[2 * Pointer[Int]]\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Array_Maths_Add) {
  std::string program = R"(
    dialect:english;
    start() int {
      let monday [4]int := [1, 2, 3, 4];
      let tuesday [4]int := [10, 20, 30, 40];
      let total [4]int := monday + tuesday;
      print(total[0], total[1], total[2], total[3]);
      return 0;
    }
  )";

  assertSwaOutput(program, "11 22 33 44");
}

TEST_F(JITOutputTest, Array_Maths_Two_Groups_And_Leftovers) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [19]int := [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19];
      print(a * 2);
      return 0;
    }
  )";

  assertSwaOutput(program, "[2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, "
                           "28, 30, 32, 34, 36, 38]");
}

TEST_F(JITOutputTest, Array_Maths_Printed_Directly) {
  std::string program = R"(
    dialect:english;
    start() int {
      let celsius [3]float := [31.0, 32.5, 34.5];
      print(celsius * 1.8 + 32.0, [1, 2] + [3, 4]);
      return 0;
    }
  )";

  assertSwaOutput(program, "[87.8, 90.5, 94.1] [4, 6]");
}

TEST_F(JITOutputTest, Array_Maths_Subtract_Multiply_Divide) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [3]int := [10, 20, 30];
      const b [3]int := [2, 5, 7];
      let less [3]int := a - b;
      let times [3]int := a * b;
      let shared [3]int := a / b;
      print(less[0], less[1], less[2]);
      print("", times[0], times[1], times[2]);
      print("", shared[0], shared[1], shared[2]);
      return 0;
    }
  )";

  assertSwaOutput(program, "8 15 23 20 100 210 5 4 4");
}

TEST_F(JITOutputTest, Array_Maths_With_One_Number) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [3]int := [1, 2, 3];
      let double [3]int := a * 2;
      let left [3]int := 10 - a;
      print(double[0], double[1], double[2], left[0], left[1], left[2]);
      return 0;
    }
  )";

  assertSwaOutput(program, "2 4 6 9 8 7");
}

TEST_F(JITOutputTest, Array_Maths_Long_Expression) {
  std::string program = R"(
    dialect:english;
    start() int {
      let maths [2]float := [12.0, 15.5];
      let reading [2]float := [14.0, 17.5];
      let science [2]float := [13.0, 12.0];
      let average [2]float := (maths + reading + science) / 3.0;
      print_f("%.1f %.1f", average[0], average[1]);
      return 0;
    }
  )";

  assertSwaOutput(program, "13.0 15.0");
}

TEST_F(JITOutputTest, Array_Maths_Size_Not_Multiple_Of_Four) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [11]int := [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11];
      let b [11]int := a * a;
      let i int := 0;
      while i < 11 {
        print_f("%d ", b[i]);
        i := i + 1;
      }
      return 0;
    }
  )";

  assertSwaOutput(program, "1 4 9 16 25 36 49 64 81 100 121 ");
}

TEST_F(JITOutputTest, Array_Maths_One_Element) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [1]int := [20];
      let b [1]int := a + a + 2;
      print(b[0]);
      return 0;
    }
  )";

  assertSwaOutput(program, "42");
}

TEST_F(JITOutputTest, Array_Maths_Bytes) {
  std::string program = R"(
    dialect:english;
    func fill(row [19]byte, value byte) [19]byte {
      let i int := 0;
      while i < 19 {
        row[i] := value;
        i := i + 1;
      }
      return row;
    }
    func same(row [19]byte, value byte) bool {
      let i int := 0;
      while i < 19 {
        if row[i] != value {
          return false;
        }
        i := i + 1;
      }
      return true;
    }
    start() int {
      let empty [19]byte;
      let bytes [2]byte;
      let result [19]byte := empty + bytes[0];
      print(same(result, bytes[1]));
      return 0;
    }
  )";

  assertSwaOutput(program, "true");
}

TEST_F(JITOutputTest, Array_Maths_Reuses_Its_Target) {
  std::string program = R"(
    dialect:english;
    start() int {
      let position [5]int := [0, 0, 5, 40, 1];
      let speed [5]int := [8, 7, 6, 1, 0];
      let second int := 0;
      while second < 5 {
        position := position + speed;
        second := second + 1;
      }
      print(position[0], position[1], position[2], position[3], position[4]);
      return 0;
    }
  )";

  assertSwaOutput(program, "40 35 35 45 1");
}

TEST_F(JITOutputTest, Array_Maths_In_Functions) {
  std::string program = R"(
    dialect:english;
    func add(a [6]int, b [6]int) [6]int {
      return a + b;
    }
    func last(a [6]int) int {
      return a[5];
    }
    start() int {
      let a [6]int := [1, 2, 3, 4, 5, 6];
      let b [6]int := add(a, a) * add(a, a);
      print(b[0], b[5], last(a + a), last(a - [1, 1, 1, 1, 1, 1]));
      return 0;
    }
  )";

  assertSwaOutput(program, "4 144 12 5");
}

TEST_F(JITOutputTest, Array_Maths_On_Global_Arrays) {
  std::string program = R"(
    dialect:english;
    let prices [5]int := [1, 2, 3, 4, 5];
    start() int {
      prices := prices * 10;
      let more [5]int := prices + 1;
      print(prices[4], more[0]);
      return 0;
    }
  )";

  assertSwaOutput(program, "50 11");
}

TEST_F(JITOutputTest, Array_Maths_On_Matrix_Rows) {
  std::string program = R"(
    dialect:english;
    start() int {
      let grid [2][5]int := [[1, 2, 3, 4, 5], [10, 20, 30, 40, 50]];
      let both [5]int := grid[0] + grid[1];
      grid[0] := grid[0] * 3;
      print(both[0], both[4], grid[0][0], grid[0][4], grid[1][0]);
      return 0;
    }
  )";

  assertSwaOutput(program, "11 55 3 15 10");
}

TEST_F(JITOutputTest, Array_Maths_On_A_Constant_In_A_Matrix) {
  std::string program = R"(
    dialect:english;
    const ROW [2]int := [1, 2];
    start() int {
      let grid [2][2]int := [ROW * 2, [3, 4]];
      print(grid);
      return 0;
    }
  )";

  assertSwaOutput(program, "[[2, 4], [3, 4]]");
}

TEST_F(JITOutputTest, Array_Maths_On_Large_Arrays) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [100003]int;
      a[0] := 1;
      a[100002] := 7;
      let b [100003]int := a * 6 + 1;
      a := b + a;
      print(b[0], b[1], b[100002], a[100002]);
      return 0;
    }
  )";

  assertSwaOutput(program, "7 1 43 50");
}

TEST_F(JITOutputTest, Array_Maths_In_If_And_While) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [5]int := [1, 1, 1, 1, 1];
      let i int := 0;
      while i < 3 {
        if i = 1 {
          a := a * 10;
        } else {
          a := a + 1;
        }
        i := i + 1;
      }
      print(a[0], a[4]);
      return 0;
    }
  )";

  assertSwaOutput(program, "21 21");
}

TEST_F(JITOutputTest, Error_Array_Maths_Different_Sizes) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [3]int := [1, 2, 3];
      let b [2]int := [1, 2];
      let c [3]int := a + b;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in addition \n"
      "  --> swa_source:6:23\n"
      "   |\n"
      " 6 |       let c [3]int := a + b;\n"
      "   |                       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " Cannot '+' variable of type Array[3 * Int] with a value of type "
      "Array[2 * Int]\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_Maths_Different_Number_Types) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [2]int := [1, 2];
      let b [2]int := a * 1.5;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in multiplication \n"
      "  --> swa_source:5:23\n"
      "   |\n"
      " 5 |       let b [2]int := a * 1.5;\n"
      "   |                       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " Cannot '*' variable of type Array[2 * Int] with a value of type Float\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_Maths_On_Strings) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [2]string := ["x", "y"];
      let b [2]string := a + a;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Invalid Operation\n"
      "  --> swa_source:5:26\n"
      "   |\n"
      " 5 |       let b [2]string := a + a;\n"
      "   |                          "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " Operator '+' is not supported for type 'Array[2 * String]'\n"
      "   | \x1B[1;36mhelp\x1B[0m: Array maths works on arrays of Int, Float "
      "or Byte.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Array_Maths_Negate_Ints) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [5]int := [1, -2, 3, 0, 5];
      print(-a);
      return 0;
    }
  )";

  assertSwaOutput(program, "[-1, 2, -3, 0, -5]");
}

TEST_F(JITOutputTest, Array_Maths_Negate_Floats) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [3]float := [1.5, -2.5, 3.0];
      let b [3]float := -a;
      print(b);
      return 0;
    }
  )";

  assertSwaOutput(program, "[-1.5, 2.5, -3.0]");
}

TEST_F(JITOutputTest, Array_Maths_Negate_In_Formula) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [4]int := [1, 2, 3, 4];
      let b [4]int := [10, 10, 10, 10];
      print(-a * 2 + b, b - -a, -(a + b));
      return 0;
    }
  )";

  assertSwaOutput(program,
                  "[8, 6, 4, 2] [11, 12, 13, 14] [-11, -12, -13, -14]");
}

TEST_F(JITOutputTest, Array_Maths_Negate_In_Place) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [5]int := [1, 2, 3, 4, 5];
      a := -a;
      print(a);
      return 0;
    }
  )";

  assertSwaOutput(program, "[-1, -2, -3, -4, -5]");
}

TEST_F(JITOutputTest, Error_Array_Maths_Negate_Strings) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [2]string := ["x", "y"];
      let b [2]string := -a;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Invalid Operation\n"
      "  --> swa_source:5:26\n"
      "   |\n"
      " 5 |       let b [2]string := -a;\n"
      "   |                          "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " Operator '-' is not supported for type 'Array[2 * String]'\n"
      "   | \x1B[1;36mhelp\x1B[0m: Array maths works on arrays of Int, Float "
      "or Byte.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_Maths_On_Matrices) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [2][2]int := [[1, 2], [3, 4]];
      let b [2][2]int := a + a;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Invalid Operation\n"
      "  --> swa_source:5:26\n"
      "   |\n"
      " 5 |       let b [2][2]int := a + a;\n"
      "   |                          "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " Operator '+' is not supported for type 'Array[2 * Array[2 * Int]]'\n"
      "   | \x1B[1;36mhelp\x1B[0m: Array maths works on arrays of Int, Float "
      "or Byte.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_Maths_In_Global_Initializer) {
  std::string program = R"(
    dialect:english;
    let a [2]int := [1, 2] + [3, 4];
    start() int {
      print(a[0]);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Global variable initializers must be "
      "constant\n"
      "  --> swa_source:3:21\n"
      "   |\n"
      " 3 |     let a [2]int := [1, 2] + [3, 4];\n"
      "   |                     "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " use a literal or arithmetic on literals\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_Type_Mismatch) {
  std::string input = R"(
      dialect:english;
      start() int {
          let arr [2]int := [1.5, 2.5];
          return 0;
      }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n  --> "
      "swa_source:4:29\n   |\n 4 |           let arr [2]int := [1.5, 2.5];\n   "
      "|                             "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Expected "
      "Array[2 * Int] but got Array[2 * Float]\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_SizeMismatch) {
  std::string input = R"(
      dialect:english;
      start() int {
          let arr [2]int := [1, 2, 3];
          return 0;
      }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n  --> "
      "swa_source:4:29\n   |\n 4 |           let arr [2]int := [1, 2, 3];\n   "
      "|                             "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m Expected Array[2 * Int] but got "
      "Array[3 * Int]\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_TypeMismatch) {
  std::string input = R"(
      dialect:english;
      start() int {
          let arr [2]int := [1, "string"];
          return 0;
      }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Mixed datatatypes in array "
      "initialization\n  --> swa_source:4:33\n   |\n 4 |           let arr "
      "[2]int := [1, \"string\"];\n   |                                 "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\n   | \x1B[1;36mhelp\x1B[0m: Use only one "
      "datatype\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_OutOfBounds_Constant) {
  std::string input = R"(
      dialect:english;
      start() int {
          let arr [2]int := [1, 2];
          print(arr[5]);
          return 0;
      }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Out of bounds array access\n  --> "
      "swa_source:5:21\n   |\n 5 |           print(arr[5]);\n   |              "
      "       \x1B[1;31m^\x1B[0m Index 5 is out of bounds\n  "
      " | \x1B[1;36mhelp\x1B[0m: Array contains 2 values and valid indexes go "
      "from 0 to 1\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_InvalidIndexType) {
  std::string input = R"(
      dialect:english;
      start() int {
          let arr [2]int := [1, 2];
          print(arr[1.5]);
          return 0;
      }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Array index must be of type int or int64\n  "
      "--> swa_source:5:21\n   |\n 5 |           print(arr[1.5]);\n   |        "
      "             "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_InvalidIndexType_Expression) {
  std::string input = R"(
      dialect:english;
      start() int {
          let arr [2]int := [1, 2];
          let idx string := "index";
          print(arr[idx]);
          return 0;
      }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Array index must be of type int or int64\n  "
      "--> swa_source:6:21\n   |\n 6 |           print(arr[idx]);\n   |        "
      "             "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_InvalidIndexType_Function) {
  std::string input = R"(
      dialect:english;
      func get_index() float { return 1.5; }
      start() int {
          let arr [2]int := [1, 2];
          print(arr[get_index()]);
          return 0;
      }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Array index must be of type int or int64\n  "
      "--> swa_source:6:21\n   |\n 6 |           print(arr[get_index()]);\n   "
      "|                     "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_NegativeIndex) {
  std::string input = R"(
      dialect:english;
      start() int {
          let arr [2]int := [1, 2];
          print(arr[-1]);
          return 0;
      }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Array index must be positive\n  --> "
      "swa_source:5:21\n   |\n 5 |           print(arr[-1]);\n   |             "
      "        \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m the index is -1\n"
      "   | \x1B[1;36mhelp\x1B[0m: the first index is 0\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_OutOfBounds_Exact) {
  std::string input = R"(
      dialect:english;
      start() int {
          let arr [2]int := [1, 2];
          print(arr[2]);
          return 0;
      }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Out of bounds array access\n  --> "
      "swa_source:5:21\n   |\n 5 |           print(arr[2]);\n   |              "
      "       \x1B[1;31m^\x1B[0m Index 2 is out of bounds\n  "
      " | \x1B[1;36mhelp\x1B[0m: Array contains 2 values and valid indexes go "
      "from 0 to 1\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_Access_EmptyArray) {
  std::string input = R"(
      dialect:english;
      start() int {
          let arr [0]int := [];
          return arr[0];
      }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Array initialization must have "
      "values\n  --> swa_source:4:29\n   |\n 4 |           let arr [0]int := "
      "[];\n   |                             "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n   | "
      "\x1B[1;36mhelp\x1B[0m: Add values to the array\n\n"
      "\x1B[1;31mtype check error\x1B[0m: Out of bounds array access\n  --> "
      "swa_source:5:22\n   |\n 5 |           return arr[0];\n   |          "
      "            \x1B[1;31m^\x1B[0m Index 0 is out of "
      "bounds\n   | \x1B[1;36mhelp\x1B[0m: Array is empty and has no valid "
      "indexes\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_NestedDimensionMismatch) {
  std::string input = R"(
      dialect:english;
      start() int {
          let arr [2][2]int := [[1], [3]];
          return 0;
      }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n  --> "
      "swa_source:4:32\n   |\n 4 |           let arr [2][2]int := [[1], "
      "[3]];\n   |                                "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Expected "
      "Array[2 * Array[2 * Int]] but got Array[2 * Array[1 * Int]]\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_NestedDimensionMismatch_2) {
  std::string input = R"(
      dialect:english;
      start() int {
          let arr [2][2]int := [[1], [3, 4]];
          return 0;
      }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Mixed datatatypes in array "
      "initialization\n  --> swa_source:4:38\n   |\n 4 |           let arr "
      "[2][2]int := [[1], [3, 4]];\n   |                                      "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n   | "
      "\x1B[1;36mhelp\x1B[0m: Use only one datatype\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Array_Nested_Access) {
  std::string input = R"(
      dialect:english;
      start() int {
        let matrix [2][2]int := [[1, 2], [3, 4]];
        print(matrix[1][0]);
        return 0;
      }
  )";
  std::string expected_diagnostic = "3";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Array_Access) {
  std::string input = R"(
      dialect:english;
      start() int {
        let arr [2]int := [10, 20];
        print(arr[1]);
        return 0;
      }
  )";
  std::string expected_diagnostic = "20";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Array_Access_With_Non_Array_Variable) {
  std::string input = R"(
      dialect:english;
      start() int {
        let arr int := 10;
        print(arr[1]);
        return 0;
      }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Cannot index a non-array value\n  "
      "--> swa_source:5:15\n   |\n 5 |         print(arr[1]);\n   |            "
      "   "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m the expression  "
      "has type 'Int', but an 'Array' is required\n   | "
      "\x1B[1;36mhelp\x1B[0m: Ensure the expression is declared as an array "
      "before attempting to index it\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Array_With_Index_Identifier) {
  std::string input = R"(
      dialect:english;
      start() int {
        let arr [2]int := [10, 20];
        let x int := 1;
        print(arr[x-1], arr[x]);
        return 0;
      }
  )";
  std::string expected_diagnostic = "10 20";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Array_With_Index_Identifier_Out_Of_Bounds) {
  std::string input = R"(
      dialect:english;
      start() int {
        let arr [2]int := [10, 20];
        let x int := 5;
        print(arr[x]);
        return 0;
      }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Out of bounds array access\n  --> "
      "swa_source:6:19\n   |\n 6 |         print(arr[x]);\n   |                "
      "   \x1B[1;31m^\x1B[0m Index 5 is out of bounds\n   | "
      "\x1B[1;36mhelp\x1B[0m: Array contains 2 values and valid indexes go "
      "from 0 to 1\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Array_With_Index_Identifier_Negative) {
  std::string input = R"(
      dialect:english;
      start() int {
        let arr [3]int := [10, 20, 30];
        let x int := 0;
        x := x - 2;
        print(arr[-x]);
        return 0;
      }
  )";
  assertSwaOutput(input, "30");
}

TEST_F(JITOutputTest, Error_Array_Negative_Constant_Index) {
  std::string input = R"(
      dialect:english;
      const LAST int := 1;
      start() int {
        let arr [2]int := [10, 20];
        print(arr[-LAST]);
        return 0;
      }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Array index must be positive\n  --> "
      "swa_source:6:19\n   |\n 6 |         print(arr[-LAST]);\n   |            "
      "       \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^"
      "\x1B[0m\x1B[1;31m^\x1B[0m the index is -1\n"
      "   | \x1B[1;36mhelp\x1B[0m: the first index is 0\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Index_That_A_Loop_Brings_Inside_An_Array) {
  std::string input = R"(
      dialect:english;
      start() int {
        let arr [3]int := [10, 20, 30];
        let i int := 5;
        while i >= 0 {
          if i < 3 {
            print(arr[i], "");
          }
          i := i - 1;
        }
        return 0;
      }
  )";
  assertSwaOutput(input, "30 20 10 ");
}

TEST_F(JITOutputTest, Index_That_An_Inner_Loop_Brings_Inside_An_Array) {
  std::string input = R"(
      dialect:english;
      start() int {
        let arr [3]int := [10, 20, 30];
        let i int := 3;
        let turn int := 0;
        while turn < 2 {
          if i < 3 {
            print(arr[i]);
          }
          while i > 1 {
            i := i - 1;
          }
          turn := turn + 1;
        }
        return 0;
      }
  )";
  assertSwaOutput(input, "20");
}

TEST_F(JITOutputTest, Index_Changed_Through_Its_Address_In_A_Loop) {
  std::string input = R"(
      dialect:english;
      dep "c" {
        func memset(numbers *int, value int, bytes int) *int;
      }
      start() int {
        let arr [3]int := [10, 20, 30];
        let i int := 5;
        let turn int := 0;
        while turn < 2 {
          if i < 3 {
            print(arr[i]);
          }
          memset(&i, 0, 4);
          turn := turn + 1;
        }
        return 0;
      }
  )";
  assertSwaOutput(input, "10");
}

TEST_F(JITOutputTest, Error_Index_That_Is_A_Sum) {
  std::string input = R"(
      dialect:english;
      start() int {
        let row [3]int := [1, 2, 3];
        print(row[1 + 2]);
        return 0;
      }
  )";
  assertSwaOutput(
      input, "\x1B[1;31mtype check error\x1B[0m: Out of bounds array access\n"
             "  --> swa_source:5:19\n"
             "   |\n"
             " 5 |         print(row[1 + 2]);\n"
             "   |                   "
             "\x1B[1;31m^\x1B[0m"
             "\x1B[1;31m^\x1B[0m"
             "\x1B[1;31m^\x1B[0m"
             "\x1B[1;31m^\x1B[0m"
             "\x1B[1;31m^\x1B[0m"
             " Index 3 is out of bounds\n"
             "   | \x1B[1;36mhelp\x1B[0m: Array contains 3 values and valid "
             "indexes go from 0 to 2\n"
             "\n");
}

TEST_F(JITOutputTest, Error_Index_That_Is_The_Size_Of_The_Array) {
  std::string input = R"(
      dialect:english;
      start() int {
        let row [3]int := [1, 2, 3];
        print(row[size(row)]);
        return 0;
      }
  )";
  assertSwaOutput(
      input, "\x1B[1;31mtype check error\x1B[0m: Out of bounds array access\n"
             "  --> swa_source:5:19\n"
             "   |\n"
             " 5 |         print(row[size(row)]);\n"
             "   |                   "
             "\x1B[1;31m^\x1B[0m"
             "\x1B[1;31m^\x1B[0m"
             "\x1B[1;31m^\x1B[0m"
             "\x1B[1;31m^\x1B[0m"
             "\x1B[1;31m^\x1B[0m"
             "\x1B[1;31m^\x1B[0m"
             "\x1B[1;31m^\x1B[0m"
             "\x1B[1;31m^\x1B[0m"
             "\x1B[1;31m^\x1B[0m"
             " Index 3 is out of bounds\n"
             "   | \x1B[1;36mhelp\x1B[0m: Array contains 3 values and valid "
             "indexes go from 0 to 2\n"
             "\n");
}

TEST_F(JITOutputTest, Error_Index_That_Is_A_Calculated_Constant) {
  std::string input = R"(
      dialect:english;
      const LAST int := 2 + 3;
      start() int {
        let row [3]int := [1, 2, 3];
        row[LAST] := 4;
        return 0;
      }
  )";
  assertSwaOutput(
      input, "\x1B[1;31mtype check error\x1B[0m: Out of bounds array access\n"
             "  --> swa_source:6:13\n"
             "   |\n"
             " 6 |         row[LAST] := 4;\n"
             "   |             "
             "\x1B[1;31m^\x1B[0m"
             "\x1B[1;31m^\x1B[0m"
             "\x1B[1;31m^\x1B[0m"
             "\x1B[1;31m^\x1B[0m"
             " Index 5 is out of bounds\n"
             "   | \x1B[1;36mhelp\x1B[0m: Array contains 3 values and valid "
             "indexes go from 0 to 2\n"
             "\n");
}

TEST_F(JITOutputTest, Error_Index_That_Is_A_Negative_Constant) {
  std::string input = R"(
      dialect:english;
      const BEFORE int := 0 - 1;
      start() int {
        let row [3]int := [1, 2, 3];
        print(row[BEFORE]);
        return 0;
      }
  )";
  assertSwaOutput(
      input, "\x1B[1;31mtype check error\x1B[0m: Array index must be positive\n"
             "  --> swa_source:6:19\n"
             "   |\n"
             " 6 |         print(row[BEFORE]);\n"
             "   |                   "
             "\x1B[1;31m^\x1B[0m"
             "\x1B[1;31m^\x1B[0m"
             "\x1B[1;31m^\x1B[0m"
             "\x1B[1;31m^\x1B[0m"
             "\x1B[1;31m^\x1B[0m"
             "\x1B[1;31m^\x1B[0m"
             " the index is -1\n"
             "   | \x1B[1;36mhelp\x1B[0m: the first index is 0\n"
             "\n");
}

TEST_F(JITOutputTest, Error_List_Index_That_Is_A_Negative_Constant) {
  std::string input = R"(
      dialect:english;
      const BEFORE int := 0 - 1;
      start() int {
        let row []int;
        print(row[BEFORE]);
        return 0;
      }
  )";
  assertSwaOutput(
      input, "\x1B[1;31mtype check error\x1B[0m: Array index must be positive\n"
             "  --> swa_source:6:19\n"
             "   |\n"
             " 6 |         print(row[BEFORE]);\n"
             "   |                   "
             "\x1B[1;31m^\x1B[0m"
             "\x1B[1;31m^\x1B[0m"
             "\x1B[1;31m^\x1B[0m"
             "\x1B[1;31m^\x1B[0m"
             "\x1B[1;31m^\x1B[0m"
             "\x1B[1;31m^\x1B[0m"
             " the index is -1\n"
             "   | \x1B[1;36mhelp\x1B[0m: the first index is 0\n"
             "\n");
}

TEST_F(JITOutputTest, Error_Index_Variable_That_Is_Negative) {
  std::string input = R"(
      dialect:english;
      start() int {
        let row [3]int := [1, 2, 3];
        let i int := -1;
        print(row[i]);
        return 0;
      }
  )";
  assertSwaOutput(
      input, "\x1B[1;31mtype check error\x1B[0m: Array index must be positive\n"
             "  --> swa_source:6:19\n"
             "   |\n"
             " 6 |         print(row[i]);\n"
             "   |                   "
             "\x1B[1;31m^\x1B[0m"
             " the index is -1\n"
             "   | \x1B[1;36mhelp\x1B[0m: the first index is 0\n"
             "\n");
}

TEST_F(JITOutputTest, Index_That_Is_The_Last_Of_The_Array) {
  std::string input = R"(
      dialect:english;
      const LAST int := 1 + 1;
      start() int {
        let row [3]int := [1, 2, 3];
        print(row[size(row) - 1], row[LAST], row[LAST - 2]);
        return 0;
      }
  )";
  assertSwaOutput(input, "3 3 1");
}

TEST_F(JITOutputTest, Index_That_Is_A_Global_Changed_Later_In_The_File) {
  std::string input = R"(
      dialect:english;
      let i int := 5;
      start() int {
        let row [2]int := [10, 20];
        set();
        print(row[i]);
        return 0;
      }
      func set() {
        i := 1;
      }
  )";
  assertSwaOutput(input, "20");
}

TEST_F(JITOutputTest, Error_Array_DeepIndex_OutOfBounds) {
  // Indexing second dimension out of bounds
  std::string input = R"(
       dialect:english;
       start() int {
         let arr [2][2]int := [[1, 2], [3, 4]];
         print(arr[0][5]);
         return 0;
       }
   )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Out of bounds array access\n  --> "
      "swa_source:5:23\n   |\n 5 |          print(arr[0][5]);\n   |            "
      "           \x1B[1;31m^\x1B[0m Index 5 is out of "
      "bounds\n   | \x1B[1;36mhelp\x1B[0m: Array contains 2 values and valid "
      "indexes go from 0 to 1\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Array_Index_Expression_Evaluation) {
  std::string input = R"(
       dialect:english;
       start() int {
         let arr [2]int := [10, 20];
         let x int := 1;
         print(arr[x * 1 + 0]);
         return 0;
       }
   )";
  std::string expected_diagnostic = "20";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Array_Dynamic_Initialization) {
  std::string input = R"(
       dialect:english;
       start() int {
         let x int := 5;
         let arr [2]int := [x, x * 2];
         print(arr[0], arr[1]);
         return 0;
       }
   )";
  assertSwaOutput(input, "5 10");
}

TEST_F(JITOutputTest, Array_Dynamic_Initialization_With_Array_Access_Expr) {
  std::string input = R"(
       dialect:english;
       start() int {
         let x int := 5;
         let zeros [2]int := [0, 1];
         let arr [2]int := [zeros[1], x * 2];
         print(arr[0], arr[1]);
         return 0;
       }
   )";
  assertSwaOutput(input, "1 10");
}

TEST_F(JITOutputTest, Global_Array_First_Element) {
  std::string input = R"(
    dialect:english;
    let g [3]int := [5, 6, 7];
    let f [2]float := [1.5, 2.5];
    func first() int {
      return g[0];
    }
    start() int {
      print(g[0], f[0], first(), 9);
      return 0;
    }
  )";

  assertSwaOutput(input, "5 1.5 5 9");
}

TEST_F(JITOutputTest, Global_Array_Of_Strings) {
  std::string program = R"(
    dialect:english;
    let names [3]string := ["Awa", "Moussa", "Awa"];
    start() int {
      print(names[1]);
      print(names);
      return 0;
    }
  )";

  assertSwaOutput(program, R"(Moussa["Awa", "Moussa", "Awa"])");
}

TEST_F(JITOutputTest, Global_Array_Of_Strings_Changes_One_Element) {
  std::string program = R"(
    dialect:english;
    let names [3]string := ["Awa", "Moussa", "Awa"];
    start() int {
      names[0] := "Fatou";
      print(names);
      return 0;
    }
  )";

  assertSwaOutput(program, R"(["Fatou", "Moussa", "Awa"])");
}

TEST_F(JITOutputTest, Global_Nested_Array_Of_Strings) {
  std::string program = R"(
    dialect:english;
    let grid [2][2]string := [["a", "b"], ["c", "d"]];
    start() int {
      print(grid[1][0]);
      print(grid);
      return 0;
    }
  )";

  assertSwaOutput(program, R"(c[["a", "b"], ["c", "d"]])");
}

TEST_F(JITOutputTest, Global_Array_Of_Errors) {
  std::string program = R"(
    dialect:english;
    let problems [2]error := [error("no file"), zero];
    start() int {
      print(problems);
      return 0;
    }
  )";

  assertSwaOutput(program, "[no file, no error]");
}

TEST_F(JITOutputTest, Global_Array_Of_Pointers) {
  std::string program = R"(
    dialect:english;
    let files [2]*byte := [zero, zero];
    start() int {
      print(files[1] = zero);
      return 0;
    }
  )";

  assertSwaOutput(program, "true");
}

TEST_F(JITOutputTest, Local_Array_Of_Strings_With_A_Variable) {
  std::string program = R"(
    dialect:english;
    start() int {
      let name string := "Awa";
      let names [3]string := [name, "Moussa", "Awa"];
      print(names);
      return 0;
    }
  )";

  assertSwaOutput(program, R"(["Awa", "Moussa", "Awa"])");
}

TEST_F(JITOutputTest, Global_Nested_Array_First_Element) {
  std::string input = R"(
    dialect:english;
    let m [2][2]int := [[1, 2], [3, 4]];
    start() int {
      print(m[0][0], m[0][1], m[1][0], m[1][1]);
      return 0;
    }
  )";

  assertSwaOutput(input, "1 2 3 4");
}

TEST_F(JITOutputTest, Large_Array_Stack_Allocation) {
  std::string input = R"(
      dialect:english;
      start() int {
        let arr [1000000000]int;
        let arr2 [1000000000]float;
        print(arr[0], arr[999999999], arr2[0], arr2[999999999]);
        return 0;
      }
  )";

  std::string expected_diagnostic = "0 0 0.0 0.0";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Large_Array_Stack_Allocation_Nested_Blocks) {
  std::string input = R"(
      dialect:english;
      start() int {
        {
          let arr [1000000000]int;
          let arr2 [1000000000]float;
          print(arr[0], arr[999999999], arr2[0], arr2[999999999]);
        }

        let arr [1000000000]int;
        let arr2 [1000000000]float;
        print(arr[0], arr[999999999], arr2[0], arr2[999999999]);
        return 0;
      }
  )";

  std::string expected_diagnostic = "0 0 0.0 0.00 0 0.0 0.0";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Big_Array_Returned) {
  std::string program = R"(
    dialect:english;
    func made(value int) [20000]int {
      let numbers [20000]int;
      numbers[19999] := value;
      return numbers;
    }
    start() int {
      let numbers [20000]int := made(9);
      print(numbers[19999]);
      return 0;
    }
  )";

  assertSwaOutput(program, "9");
}

TEST_F(JITOutputTest, Big_Array_Returned_Through_Two_Functions) {
  std::string program = R"(
    dialect:english;
    func made(value int) [20000]int {
      let numbers [20000]int;
      numbers[19999] := value;
      return numbers;
    }
    func again(value int) [20000]int {
      return made(value);
    }
    start() int {
      let numbers [20000]int := again(8);
      print(numbers[19999]);
      return 0;
    }
  )";

  assertSwaOutput(program, "8");
}

TEST_F(JITOutputTest, Big_Array_Returned_With_An_Error) {
  std::string program = R"(
    dialect:english;
    func made() ([20000]int, error) {
      let numbers [20000]int;
      numbers[19999] := 7;
      return numbers, zero;
    }
    start() int {
      let numbers [20000]int, err error := made();
      print(numbers[19999], err);
      return 0;
    }
  )";

  assertSwaOutput(program, "7 no error");
}

TEST_F(JITOutputTest, Big_Array_Assigned_From_Call) {
  std::string program = R"(
    dialect:english;
    func made(value int) [20000]int {
      let numbers [20000]int;
      numbers[19999] := value;
      return numbers;
    }
    start() int {
      let numbers [20000]int;
      numbers := made(5);
      print(numbers[19999]);
      return 0;
    }
  )";

  assertSwaOutput(program, "5");
}

TEST_F(JITOutputTest, Big_Array_As_Argument) {
  std::string program = R"(
    dialect:english;
    func last(numbers [20000]int) int {
      return numbers[19999];
    }
    start() int {
      let numbers [20000]int;
      numbers[19999] := 4;
      print(last(numbers));
      return 0;
    }
  )";

  assertSwaOutput(program, "4");
}

TEST_F(JITOutputTest, Big_Array_Call_As_Argument) {
  std::string program = R"(
    dialect:english;
    func made(value int) [20000]int {
      let numbers [20000]int;
      numbers[19999] := value;
      return numbers;
    }
    func last(numbers [20000]int) int {
      return numbers[19999];
    }
    start() int {
      print(last(made(6)));
      return 0;
    }
  )";

  assertSwaOutput(program, "6");
}

TEST_F(JITOutputTest, Big_Array_Argument_Is_A_Copy) {
  std::string program = R"(
    dialect:english;
    func change(numbers [20000]int) {
      numbers[0] := 5;
    }
    start() int {
      let numbers [20000]int;
      change(numbers);
      print(numbers[0]);
      return 0;
    }
  )";

  assertSwaOutput(program, "0");
}

TEST_F(JITOutputTest, Array_Argument_Is_A_Copy) {
  std::string program = R"(
    dialect:english;
    func change(numbers [2]int) {
      numbers[0] := 5;
    }
    start() int {
      let numbers [2]int := [1, 2];
      change(numbers);
      print(numbers);
      return 0;
    }
  )";

  assertSwaOutput(program, "[1, 2]");
}

TEST_F(JITOutputTest, Array_Assigned_From_A_Function_That_Reads_It) {
  std::string program = R"(
    dialect:english;
    let numbers [3]int := [1, 2, 3];
    func backwards() [3]int {
      return [numbers[2], numbers[1], numbers[0]];
    }
    start() int {
      numbers := backwards();
      print(numbers);
      return 0;
    }
  )";

  assertSwaOutput(program, "[3, 2, 1]");
}

TEST_F(JITOutputTest, Array_Of_Arrays_Returned) {
  std::string program = R"(
    dialect:english;
    func rows() [2][2]int {
      let row [2]int := [1, 2];
      return [row, row + 2];
    }
    start() int {
      print(rows());
      return 0;
    }
  )";

  assertSwaOutput(program, "[[1, 2], [3, 4]]");
}

TEST_F(JITOutputTest, Huge_Array_Returned) {
  std::string program = R"(
    dialect:english;
    func made() [3000000]int {
      let numbers [3000000]int;
      numbers[2999999] := 3;
      return numbers;
    }
    start() int {
      let numbers [3000000]int := made();
      numbers := made();
      print(numbers[2999999]);
      return 0;
    }
  )";

  assertSwaOutput(program, "3");
}

TEST_F(JITOutputTest, Huge_Array_Result_Ignored) {
  std::string program = R"(
    dialect:english;
    func made(value int) [3000000]int {
      let numbers [3000000]int;
      numbers[5] := value;
      return numbers;
    }
    start() int {
      made(3);
      print("done");
      return 0;
    }
  )";

  assertSwaOutput(program, "done");
}

TEST_F(JITOutputTest, Huge_Array_Result_Indexed) {
  std::string program = R"(
    dialect:english;
    func made(value int) [3000000]int {
      let numbers [3000000]int;
      numbers[5] := value;
      return numbers;
    }
    start() int {
      print(made(3)[5]);
      return 0;
    }
  )";

  assertSwaOutput(program, "3");
}

TEST_F(JITOutputTest, Huge_Array_Result_In_A_Skipped_Condition) {
  std::string program = R"(
    dialect:english;
    func made(value int) [3000000]int {
      let numbers [3000000]int;
      numbers[5] := value;
      return numbers;
    }
    start() int {
      let ready bool := false;
      if ready && made(3)[5] = 3 {
        print("yes");
      } else {
        print("no");
      }
      return 0;
    }
  )";

  assertSwaOutput(program, "no");
}

TEST_F(JITOutputTest, Huge_Array_Result_In_A_Loop) {
  std::string program = R"(
    dialect:english;
    func made(value int) [3000000]int {
      let numbers [3000000]int;
      numbers[5] := value;
      return numbers;
    }
    start() int {
      let i int := 0;
      while made(i)[5] < 3 {
        i := i + 1;
      }
      print(i);
      return 0;
    }
  )";

  assertSwaOutput(program, "3");
}

TEST_F(JITOutputTest, Huge_Array_Maths_Indexed) {
  std::string program = R"(
    dialect:english;
    func made(value int) [3000000]int {
      let numbers [3000000]int;
      numbers[5] := value;
      return numbers;
    }
    start() int {
      let numbers [3000000]int := made(3);
      print((numbers + 1)[5]);
      return 0;
    }
  )";

  assertSwaOutput(program, "4");
}

TEST_F(JITOutputTest, Huge_Array_Result_First_In_A_Function) {
  std::string program = R"(
    dialect:english;
    func made() [3000000]int {
      let numbers [3000000]int;
      return numbers;
    }
    func skip() {
      made();
    }
    start() int {
      skip();
      print("done");
      return 0;
    }
  )";

  assertSwaOutput(program, "done");
}

TEST_F(JITOutputTest, Assign_Array_From_Itself) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [2]int := [1, 2];
      let b [2]int := [7, 8];
      a := [a[1], a[0]];
      b := a;
      print(a[0], a[1], b[0], b[1]);
      return 0;
    }
  )";

  assertSwaOutput(program, "2 1 2 1");
}

TEST_F(JITOutputTest, Assign_Array_Element) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [3]int := [1, 2, 3];
      a[1] := a[0] + 10;
      a[2] := a[1];
      print(a[0], a[1], a[2]);
      return 0;
    }
  )";

  assertSwaOutput(program, "1 11 11");
}

TEST_F(JITOutputTest, Assign_Array_Elements_In_Loop) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [4]int;
      let i int := 4;
      while i > 0 {
        i := i - 1;
        a[i] := i * i;
      }
      print(a[0], a[1], a[2], a[3]);
      return 0;
    }
  )";

  assertSwaOutput(program, "0 1 4 9");
}

TEST_F(JITOutputTest, Assign_Array_Element_Of_Each_Type) {
  std::string program = R"(
    dialect:english;
    start() int {
      let f [2]float := [1.0, 2.0];
      let s [2]string := ["a", "b"];
      let b [2]bool := [true, true];
      f[0] := f[1] + 0.5;
      s[1] := "changed";
      b[0] := false;
      print(f[0], f[1], s[0], s[1], b[0], b[1]);
      return 0;
    }
  )";

  assertSwaOutput(program, "2.5 2.0 a changed false true");
}

TEST_F(JITOutputTest, Assign_Nested_Array_Element) {
  std::string program = R"(
    dialect:english;
    start() int {
      let m [2][2]int := [[1, 2], [3, 4]];
      m[1][0] := 9;
      m[0] := m[1];
      m[1][1] := 5;
      print(m[0][0], m[0][1], m[1][0], m[1][1]);
      return 0;
    }
  )";

  assertSwaOutput(program, "9 4 9 5");
}

TEST_F(JITOutputTest, Assign_Global_Array_Element) {
  std::string program = R"(
    dialect:english;
    let a [3]int := [1, 2, 3];
    let last int := 2;
    func set(i int, value int) int {
      a[i] := value;
      return a[i];
    }
    start() int {
      print(set(0, 7));
      a[last] := 8;
      print("", a[0], a[1], a[2]);
      return 0;
    }
  )";

  assertSwaOutput(program, "7 7 2 8");
}

TEST_F(JITOutputTest, Assign_Array_Element_Indexed_By_Array) {
  std::string program = R"(
    dialect:english;
    start() int {
      let order [3]int := [2, 0, 1];
      let a [3]int := [0, 0, 0];
      let i int := 0;
      while i < 3 {
        a[order[i]] := i;
        i := i + 1;
      }
      print(a[0], a[1], a[2]);
      return 0;
    }
  )";

  assertSwaOutput(program, "1 2 0");
}

TEST_F(JITOutputTest, Assign_Array_Parameter_Element_Keeps_Caller_Array) {
  std::string program = R"(
    dialect:english;
    func first(a [2]int) int {
      a[0] := 5;
      return a[0];
    }
    start() int {
      let a [2]int := [1, 2];
      print(first(a), a[0]);
      return 0;
    }
  )";

  assertSwaOutput(program, "5 1");
}

TEST_F(JITOutputTest, Assign_Array_Element_Wrong_Type) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [2]int := [1, 2];
      a[0] := "no";
      return 0;
    }
  )";

  std::string output = runAndCapture([&]() {
    SwaCompiler swa;
    swa.Run(program);
  });
  EXPECT_NE(output.find("Expected Int but got String"), std::string::npos)
      << output;
}

TEST_F(JITOutputTest, Assign_Array_Element_Out_Of_Bounds) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [2]int := [1, 2];
      a[2] := 1;
      return 0;
    }
  )";

  std::string output = runAndCapture([&]() {
    SwaCompiler swa;
    swa.Run(program);
  });
  EXPECT_NE(output.find("Out of bounds array access"), std::string::npos)
      << output;
}

TEST_F(JITOutputTest, Assign_Element_Of_Non_Array) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [2]int := [1, 2];
      let x int := 1; x[0] := 1;
      return 0;
    }
  )";

  std::string output = runAndCapture([&]() {
    SwaCompiler swa;
    swa.Run(program);
  });
  EXPECT_NE(output.find("Cannot index a non-array value"), std::string::npos)
      << output;
}

TEST_F(JITOutputTest, Address_Of_Global_And_Array) {
  std::string program = R"(
    dialect:english;
    dep "m" {
      func frexpf(x float, exponent *int) float;
    }
    let exponent int := 0;
    start() int {
      frexpf(16.0, &exponent);
      let values [2]int := [0, 0];
      let at *[2]int := &values;
      print(exponent, at != zero);
      return 0;
    }
  )";

  assertSwaOutput(program, "5 true");
}

TEST_F(JITOutputTest, Array_Passed_As_Pointer) {
  std::string program = R"(
    dialect:english;
    dep "m" {
      func frexpf(x float, exponent *int) float;
    }
    dep "c" {
      func strtol(text string, end *string, base int) int;
    }
    start() int {
      let exponents [2]int := [0, 7];
      frexpf(8.0, exponents);
      let rest [1]string := [""];
      let number int := strtol("42abc", rest, 10);
      print(exponents[0], exponents[1], number, rest[0]);
      return 0;
    }
  )";

  assertSwaOutput(program, "4 7 42 abc");
}

TEST_F(JITOutputTest, Array_Passed_As_Pointer_Through_Swa_Function) {
  std::string program = R"(
    dialect:english;
    dep "m" {
      func frexpf(x float, exponent *int) float;
    }
    func fill(out *int) {
      frexpf(32.0, out);
    }
    func count(values *string, n int) int {
      return n;
    }
    let digits [2]int := [0, 0];
    start() int {
      let local [1]int := [0];
      fill(local);
      fill(digits);
      let copy [2]int := digits;
      print(local[0], copy[0], count(["a", "b"], 2));
      return 0;
    }
  )";

  assertSwaOutput(program, "6 6 2");
}

TEST_F(JITOutputTest, Array_Element_Type_Must_Match_Pointer) {
  std::string program = R"(
    dialect:english;
    dep "c" {
      func strtol(text string, end *string, base int) int;
    }
    start() int {
      let numbers [2]int := [1, 2];
      return strtol("1", numbers, 10);
    }
  )";

  std::string output = runAndCapture([&]() {
    SwaCompiler swa;
    swa.Run(program);
  });
  EXPECT_NE(output.find("Argument 2 of 'strtol' expects Pointer[String] but "
                        "got Array[2 * Int]"),
            std::string::npos)
      << output;
}
