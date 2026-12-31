#include "support/jit_output_test.h"

#include <fcntl.h>
#include <string>

TEST_F(JITOutputTest, Error_Constant_Without_Use) {
  std::string program = R"swa(
    dialect:english;
    let last error := zero;
    start() int {
      const FULL error := error("full");
      print("ok");
      return 0;
    }
  )swa";

  assertSwaOutput(program, "ok");
}

TEST_F(JITOutputTest, Constant_Global) {
  std::string program = R"(
    dialect:english;
    const LIMIT int := 100;
    start() int {
      print(LIMIT, LIMIT + 1);
      return 0;
    }
  )";

  assertSwaOutput(program, "100 101");
}

TEST_F(JITOutputTest, Constant_Local) {
  std::string program = R"(
    dialect:english;
    start() int {
      const STEP int := 5;
      print(STEP * 2);
      return 0;
    }
  )";

  assertSwaOutput(program, "10");
}

TEST_F(JITOutputTest, Constant_Int) {
  std::string program = R"(
    dialect:english;
    const COUNT int := -3 * 2;
    start() int {
      print(COUNT);
      return 0;
    }
  )";

  assertSwaOutput(program, "-6");
}

TEST_F(JITOutputTest, Constant_Float) {
  std::string program = R"(
    dialect:english;
    const HALF float := 1.0 / 2.0;
    start() int {
      print(HALF);
      return 0;
    }
  )";

  assertSwaOutput(program, "0.5");
}

TEST_F(JITOutputTest, Constant_Bool) {
  std::string program = R"(
    dialect:english;
    const DEBUG bool := true;
    start() int {
      if DEBUG {
        print("debug");
      }
      return 0;
    }
  )";

  assertSwaOutput(program, "debug");
}

TEST_F(JITOutputTest, Constant_String) {
  std::string program = R"(
    dialect:english;
    const NAME string := "Awa";
    start() int {
      print(NAME, strings::length(NAME));
      return 0;
    }
  )";

  assertSwaOutput(program, "Awa 3");
}

TEST_F(JITOutputTest, Constant_Error) {
  std::string program = R"(
    dialect:english;
    const MISSING error := error("no file");
    func open() error {
      return MISSING;
    }
    start() int {
      print(open());
      return 0;
    }
  )";

  assertSwaOutput(program, "no file");
}

TEST_F(JITOutputTest, Constant_Array) {
  std::string program = R"(
    dialect:english;
    const COLORS [3]int := [1, 2, 3];
    start() int {
      print(COLORS, COLORS[1], size(COLORS));
      return 0;
    }
  )";

  assertSwaOutput(program, "[1, 2, 3] 2 3");
}

TEST_F(JITOutputTest, Constant_Array_Of_Strings) {
  std::string program = R"(
    dialect:english;
    const NAMES [2]string := ["Awa", "Moussa"];
    start() int {
      print(NAMES, NAMES[1]);
      return 0;
    }
  )";

  assertSwaOutput(program, "[\"Awa\", \"Moussa\"] Moussa");
}

TEST_F(JITOutputTest, Constant_Array_Of_Constant_Arrays) {
  std::string program = R"(
    dialect:english;
    const ROW [2]int := [1, 2];
    const GRID [2][2]int := [ROW, [3, 4]];
    const SAME [2][2]int := GRID;
    start() int {
      print(SAME);
      return 0;
    }
  )";

  assertSwaOutput(program, "[[1, 2], [3, 4]]");
}

TEST_F(JITOutputTest, Constant_Local_Array) {
  std::string program = R"(
    dialect:english;
    start() int {
      const SIZES [2]int := [1, 2];
      print(SIZES[0], SIZES);
      return 0;
    }
  )";

  assertSwaOutput(program, "1 [1, 2]");
}

TEST_F(JITOutputTest, Constant_Uses_Another_Constant) {
  std::string program = R"(
    dialect:english;
    const LIMIT int := 100;
    const DOUBLE int := LIMIT * 2;
    start() int {
      const MORE int := DOUBLE + 1;
      print(DOUBLE, MORE);
      return 0;
    }
  )";

  assertSwaOutput(program, "200 201");
}

TEST_F(JITOutputTest, Constant_Declared_After_Its_Use) {
  std::string program = R"(
    dialect:english;
    const DOUBLE int := LIMIT * 2;
    const LIMIT int := 100;
    start() int {
      print(DOUBLE);
      return 0;
    }
  )";

  assertSwaOutput(program, "200");
}

TEST_F(JITOutputTest, Constant_In_A_Global_Variable) {
  std::string program = R"(
    dialect:english;
    let counter int := LIMIT + 1;
    const LIMIT int := 100;
    start() int {
      counter := counter + 1;
      print(counter, LIMIT);
      return 0;
    }
  )";

  assertSwaOutput(program, "102 100");
}

TEST_F(JITOutputTest, Constant_Hidden_By_Local_Names) {
  std::string program = R"(
    dialect:english;
    const LIMIT int := 100;
    func parameter(LIMIT int) int {
      LIMIT := LIMIT + 1;
      return LIMIT;
    }
    start() int {
      print(parameter(1), LIMIT);
      let LIMIT int := 3;
      LIMIT := 4;
      print("", LIMIT);
      return 0;
    }
  )";

  assertSwaOutput(program, "2 100 4");
}

TEST_F(JITOutputTest, Constant_Array_Argument_Is_A_Copy) {
  std::string program = R"(
    dialect:english;
    const COLORS [2]int := [1, 2];
    func change(colors [2]int) int {
      colors[0] := 9;
      return colors[0];
    }
    start() int {
      print(change(COLORS), COLORS);
      return 0;
    }
  )";

  assertSwaOutput(program, "9 [1, 2]");
}

TEST_F(JITOutputTest, Constant_Array_Copied_To_A_Variable) {
  std::string program = R"(
    dialect:english;
    const COLORS [2]int := [1, 2];
    start() int {
      let colors [2]int := COLORS;
      colors[0] := 9;
      print(ints::sum(colors), COLORS);
      return 0;
    }
  )";

  assertSwaOutput(program, "11 [1, 2]");
}

TEST_F(JITOutputTest, Constant_From_French) {
  std::string program = R"(
    dialecte:french;
    constante LIMITE entier := 100;
    demarrer() entier {
      afficher(LIMITE);
      retourner 0;
    }
  )";

  assertSwaOutput(program, "100");
}

TEST_F(JITOutputTest, Constant_From_Wolof) {
  std::string program = R"(
    làkk:wolof;
    sax LIMIT lëmm := 100;
    tàmbali() lëmm {
      wone(LIMIT);
      delloo 0;
    }
  )";

  assertSwaOutput(program, "100");
}

TEST_F(JITOutputTest, Error_Constant_Without_A_Value) {
  std::string program = R"(
    dialect:english;
    const LIMIT int;
    start() int {
      print(1);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: The constant LIMIT needs a value\n"
      "  --> swa_source:3:5\n"
      "   |\n"
      " 3 |     const LIMIT int;\n"
      "   |     \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n"
      "   | \x1B[1;36mhelp\x1B[0m: write the value after the type, for example := 100\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Constant_Set_By_A_Function) {
  std::string program = R"(
    dialect:english;
    func count() int {
      return 1;
    }
    const LIMIT int := count();
    start() int {
      print(LIMIT);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The value of a constant must be known before the program runs\n"
      "  --> swa_source:6:24\n"
      "   |\n"
      " 6 |     const LIMIT int := count();\n"
      "   |                        \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m use a literal, another constant, or arithmetic on them\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Constant_Set_By_A_Variable) {
  std::string program = R"(
    dialect:english;
    start() int {
      let count int := 1;
      const LIMIT int := count;
      print(LIMIT);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The value of a constant must be known before the program runs\n"
      "  --> swa_source:5:26\n"
      "   |\n"
      " 5 |       const LIMIT int := count;\n"
      "   |                          \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m use a literal, another constant, or arithmetic on them\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Constant_Changed) {
  std::string program = R"(
    dialect:english;
    const LIMIT int := 100;
    start() int {
      LIMIT := 5;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: LIMIT is a constant\n"
      "  --> swa_source:5:7\n"
      "   |\n"
      " 5 |       LIMIT := 5;\n"
      "   |       \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m its value cannot change\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Local_Constant_Changed) {
  std::string program = R"(
    dialect:english;
    start() int {
      const LIMIT int := 100;
      LIMIT := 5;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: LIMIT is a constant\n"
      "  --> swa_source:5:7\n"
      "   |\n"
      " 5 |       LIMIT := 5;\n"
      "   |       \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m its value cannot change\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Constant_Array_Element_Changed) {
  std::string program = R"(
    dialect:english;
    const COLORS [2]int := [1, 2];
    start() int {
      COLORS[0] := 5;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: COLORS is a constant\n"
      "  --> swa_source:5:7\n"
      "   |\n"
      " 5 |       COLORS[0] := 5;\n"
      "   |       \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m its value cannot change\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Constant_Changed_With_Several_Values) {
  std::string program = R"(
    dialect:english;
    const LIMIT int := 100;
    func f() (int, error) {
      return 1, zero;
    }
    start() int {
      let err error;
      LIMIT, err := f();
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: LIMIT is a constant\n"
      "  --> swa_source:9:7\n"
      "   |\n"
      " 9 |       LIMIT, err := f();\n"
      "   |       \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m its value cannot change\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Address_Of_Constant) {
  std::string program = R"(
    dialect:english;
    const LIMIT int := 100;
    start() int {
      let p *int := &LIMIT;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: LIMIT is a constant\n"
      "  --> swa_source:5:21\n"
      "   |\n"
      " 5 |       let p *int := &LIMIT;\n"
      "   |                     \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m its value could be changed through this\n"
      "   | \x1B[1;36mhelp\x1B[0m: copy it to a variable first\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Address_Of_Constant_Array_Element) {
  std::string program = R"(
    dialect:english;
    const COLORS [2]int := [1, 2];
    start() int {
      let p *int := &COLORS[0];
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: COLORS is a constant\n"
      "  --> swa_source:5:21\n"
      "   |\n"
      " 5 |       let p *int := &COLORS[0];\n"
      "   |                     \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m its value could be changed through this\n"
      "   | \x1B[1;36mhelp\x1B[0m: copy it to a variable first\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Constant_Array_As_Slice) {
  std::string program = R"(
    dialect:english;
    const COLORS [2]int := [1, 2];
    start() int {
      print(ints::sum(COLORS));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: COLORS is a constant\n"
      "  --> swa_source:5:23\n"
      "   |\n"
      " 5 |       print(ints::sum(COLORS));\n"
      "   |                       \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m its value could be changed through this\n"
      "   | \x1B[1;36mhelp\x1B[0m: copy it to a variable first\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Constant_Array_Given_To_C) {
  std::string program = R"(
    dialect:english;
    const COLORS [2]int := [1, 2];
    dep "c" {
      func memset(numbers *int, value int, bytes int) *int;
    }
    start() int {
      memset(COLORS, 0, 8);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: COLORS is a constant\n"
      "  --> swa_source:8:14\n"
      "   |\n"
      " 8 |       memset(COLORS, 0, 8);\n"
      "   |              \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m its value could be changed through this\n"
      "   | \x1B[1;36mhelp\x1B[0m: copy it to a variable first\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Constants_Need_Each_Other) {
  std::string program = R"(
    dialect:english;
    const A int := B;
    const B int := A;
    start() int {
      print(A);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The value of the constant A depends on itself\n"
      "  --> swa_source:4:20\n"
      "   |\n"
      " 4 |     const B int := A;\n"
      "   |                    \x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Constant_Slice) {
  std::string program = R"(
    dialect:english;
    func f(numbers []int) {
      const SAME []int := numbers;
    }
    start() int {
      print(1);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Unsupported constant\n"
      "  --> swa_source:4:18\n"
      "   |\n"
      " 4 |       const SAME []int := numbers;\n"
      "   |                  \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m a constant cannot be of type Slice[Int]\n"
      "\n"
      "\x1B[1;31mtype check error\x1B[0m: The slice numbers is borrowed\n"
      "  --> swa_source:4:27\n"
      "   |\n"
      " 4 |       const SAME []int := numbers;\n"
      "   |                           \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m a slice parameter can only be indexed, measured or passed to a function\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change the slice itself, take a pointer to it as parameter\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Constant_Struct) {
  std::string program = R"(
    dialect:english;
    struct Point { x int }
    const ORIGIN Point := Point{x: 1};
    start() int {
      print(1);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Unsupported constant\n"
      "  --> swa_source:4:18\n"
      "   |\n"
      " 4 |     const ORIGIN Point := Point{x: 1};\n"
      "   |                  \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m a constant cannot be of type Struct Point\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Constant_Of_Another_Type) {
  std::string program = R"(
    dialect:english;
    const LIMIT int := "a";
    start() int {
      print(LIMIT);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n"
      "  --> swa_source:3:24\n"
      "   |\n"
      " 3 |     const LIMIT int := \"a\";\n"
      "   |                        \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Expected Int but got String\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Constant_Without_A_Value) {
  std::string program = R"(
    dialecte:french;
    constante LIMITE entier;
    demarrer() entier {
      afficher(1);
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur\x1B[0m: la constante LIMITE doit avoir une valeur\n"
      "  --> swa_source:3:5\n"
      "   |\n"
      " 3 |     constante LIMITE entier;\n"
      "   |     \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n"
      "   | \x1B[1;36maide\x1B[0m: écrivez la valeur après le type, par exemple := 100\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Constant_Set_By_A_Function) {
  std::string program = R"(
    dialecte:french;
    fonction compter() entier {
      retourner 1;
    }
    constante LIMITE entier := compter();
    demarrer() entier {
      afficher(LIMITE);
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: la valeur d'une constante doit être connue avant l'exécution\n"
      "  --> swa_source:6:32\n"
      "   |\n"
      " 6 |     constante LIMITE entier := compter();\n"
      "   |                                \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m utilisez une valeur simple, une autre constante ou un calcul sur elles\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Constant_Changed) {
  std::string program = R"(
    dialecte:french;
    constante LIMITE entier := 100;
    demarrer() entier {
      LIMITE := 5;
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: LIMITE est une constante\n"
      "  --> swa_source:5:7\n"
      "   |\n"
      " 5 |       LIMITE := 5;\n"
      "   |       \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m sa valeur ne peut pas changer\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Address_Of_Constant) {
  std::string program = R"(
    dialecte:french;
    constante LIMITE entier := 100;
    demarrer() entier {
      variable p *entier := &LIMITE;
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: LIMITE est une constante\n"
      "  --> swa_source:5:29\n"
      "   |\n"
      " 5 |       variable p *entier := &LIMITE;\n"
      "   |                             \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m sa valeur pourrait être changée de cette façon\n"
      "   | \x1B[1;36maide\x1B[0m: copiez-la d'abord dans une variable\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Constants_Need_Each_Other) {
  std::string program = R"(
    dialecte:french;
    constante A entier := B;
    constante B entier := A;
    demarrer() entier {
      afficher(A);
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: la valeur de la constante A dépend d'elle-même\n"
      "  --> swa_source:4:27\n"
      "   |\n"
      " 4 |     constante B entier := A;\n"
      "   |                           \x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Constant_Struct) {
  std::string program = R"(
    dialecte:french;
    structure Point { x entier }
    constante ORIGINE Point := Point{x: 1};
    demarrer() entier {
      afficher(1);
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: constante impossible\n"
      "  --> swa_source:4:23\n"
      "   |\n"
      " 4 |     constante ORIGINE Point := Point{x: 1};\n"
      "   |                       \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m une constante ne peut pas être de type structure Point\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Constant_Used_In_Test_Block) {
  std::string program = R"(
    dialect:english;
    const LIMIT int := 21;
    test "constant" {
      const HALF int := LIMIT / 2;
      assert_equal LIMIT, 21;
      assert_equal HALF, 10;
    }
  )";

  assertSwaTestOutput(
      program, "[RUN] swa_test_constant\n  -> \x1B[32m[PASS]\x1B[0m\n");
}

TEST_F(JITOutputTest, Error_Constant_Divided_By_Zero) {
  const std::string program = R"swa(
    dialect:english;
    const PEOPLE int := 0;
    const SHARE int := 1 / PEOPLE;
    start() int {
      print(SHARE);
      return 0;
    }
  )swa";

  assertSwaOutput(program,
      "\x1B[1;31merror\x1B[0m: Division by zero\n"
      "  --> swa_source:4:28\n"
      "   |\n"
      " 4 |     const SHARE int := 1 / PEOPLE;\n"
      "   |                            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this value is zero\n"
      "   | \x1B[1;36mhelp\x1B[0m: check it before dividing, such as: if divisor != 0 { ... }\n"
      "\n");
}

TEST_F(JITOutputTest, Error_Constant_Division_Too_Large) {
  const std::string program = R"swa(
    dialect:english;
    const SHARE int := (-2147483647 - 1) / -1;
    start() int {
      print(SHARE);
      return 0;
    }
  )swa";

  assertSwaOutput(program,
      "\x1B[1;31merror\x1B[0m: The result of the division is too big for type 'Int'\n"
      "  --> swa_source:3:24\n"
      "   |\n"
      " 3 |     const SHARE int := (-2147483647 - 1) / -1;\n"
      "   |                        \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m the smallest value of type 'Int' is divided by -1\n"
      "   | \x1B[1;36mhelp\x1B[0m: check it before dividing, such as: if divisor != -1 { ... }\n"
      "\n");
}
