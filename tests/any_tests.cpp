#include "support/jit_output_test.h"

#include <string>

TEST_F(JITOutputTest, Any_Holds_Each_Type) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := 36;
      print(x, "");
      x := 2.5;
      print(x, "");
      x := "Awa";
      print(x, "");
      x := true;
      print(x, "");
      x := 'a';
      print(x, "");
      x := zero;
      print(x);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "36 2.5 Awa true 97 zero");
}

TEST_F(JITOutputTest, Any_Read_With_The_Right_Type) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let a any := -36;
      let b any := -2.5;
      let c any := "Awa";
      let d any := true;
      let e any := 'z';
      let n int, err1 error := a;
      let f float, err2 error := b;
      let s string, err3 error := c;
      let t bool, err4 error := d;
      let z byte, err5 error := e;
      print(n, f, s, t, z, "");
      print(err1 = zero, err2 = zero, err3 = zero, err4 = zero, err5 = zero);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "-36 -2.5 Awa true 122 true true true true true");
}

TEST_F(JITOutputTest, Any_Read_With_The_Wrong_Type) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := "Awa";
      let n int, err1 error := x;
      let f float, err2 error := x;
      let t bool, err3 error := x;
      let b byte, err4 error := x;
      let list []any, err5 error := x;
      print(n, err1, "");
      print(f, err2, "");
      print(t, err3, "");
      print(b, err4, "");
      print(size(list), err5);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "0 the value is a string, not an int 0.0 the value is a string, not a float false the value is a string, not a bool 0 the value is a string, not a byte 0 the value is a string, not a list");
}

TEST_F(JITOutputTest, Any_Wrong_String_Is_Empty) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := 36;
      let s string, err error := x;
      print(s, "|", err);
      return 0;
    }
  )swa";

  assertSwaOutput(program, " | the value is an int, not a string");
}

TEST_F(JITOutputTest, Any_Int_Is_Not_A_Float) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := 36;
      let f float, err error := x;
      print(f, err);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "0.0 the value is an int, not a float");
}

TEST_F(JITOutputTest, Any_Read_Into_Existing_Variables) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := "one";
      let n int, err error := x;
      print(n, err, "");
      x := 1;
      n, err := x;
      print(n, err);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "0 the value is a string, not an int 1 no error");
}

TEST_F(JITOutputTest, Any_Without_Value_Is_Zero) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any;
      let n int, err error := x;
      print(x, x = zero, zero != x, err);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "zero true false the value is zero, not an int");
}

TEST_F(JITOutputTest, Any_Global) {
  std::string program = R"swa(
    dialect:english;
    let count any := 36;
    let name any := "Awa";
    let price any := -2.5;
    let nothing any;
    let row [4]any := [1, "two", zero, -3.5];
    start() int {
      let n int, err error := count;
      print(n, err, name, price, nothing, row);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "36 no error Awa -2.5 zero [1, \"two\", zero, -3.5]");
}

TEST_F(JITOutputTest, Any_From_A_Constant) {
  std::string program = R"swa(
    dialect:english;
    const LIMIT int := 100;
    const NAME string := "Awa";
    let start_value any := LIMIT + 1;
    start() int {
      let x any := LIMIT;
      let y any := NAME;
      print(x, y, start_value);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "100 Awa 101");
}

TEST_F(JITOutputTest, Any_Parameter) {
  std::string program = R"swa(
    dialect:english;
    func show(value any) {
      print(value, "");
    }
    start() int {
      show(36);
      show("Awa");
      show([true, false][1]);
      let x any := 2.5;
      show(x);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "36 Awa false 2.5 ");
}

TEST_F(JITOutputTest, Any_Returned) {
  std::string program = R"swa(
    dialect:english;
    func find(n int) any {
      if n = 0 {
        return "Awa";
      }
      if n = 1 {
        return n;
      }
      return zero;
    }
    start() int {
      print(find(0), find(1), find(2));
      return 0;
    }
  )swa";

  assertSwaOutput(program, "Awa 1 zero");
}

TEST_F(JITOutputTest, Any_Returned_With_An_Error) {
  std::string program = R"swa(
    dialect:english;
    func find(n int) (any, error) {
      if n = 0 {
        return zero, error("nothing here");
      }
      return "Awa", zero;
    }
    start() int {
      let x any, err error := find(1);
      print(x, err, "");
      x, err := find(0);
      print(x, err);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "Awa no error zero nothing here");
}

TEST_F(JITOutputTest, Any_In_An_Array) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let row [4]any := [36, "Awa", true, zero];
      row[3] := row[0];
      row[0] := 'a';
      let name string, err error := row[1];
      print(row, name, err);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "[97, \"Awa\", true, 36] Awa no error");
}

TEST_F(JITOutputTest, Any_In_A_Nested_Array) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let n int := 5;
      let grid [2][2]any := [[n, "a"], [zero, n + 1]];
      print(grid);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "[[5, \"a\"], [zero, 6]]");
}

TEST_F(JITOutputTest, Any_In_A_Struct) {
  std::string program = R"swa(
    dialect:english;
    struct Pair {
      name string,
      value any,
      both [2]any
    }
    start() int {
      let p Pair := Pair{name: "age", value: 36, both: [1, "x"]};
      print(p.value, p.both, "");
      p.value := p.both[1];
      p.both[0] := 2.5;
      print(p.value, p.both);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "36 [1, \"x\"] x [2.5, \"x\"]");
}

TEST_F(JITOutputTest, Any_Slice_Parameter) {
  std::string program = R"swa(
    dialect:english;
    func change(row []any) {
      row[size(row) - 1] := "last";
    }
    func first(row []any) any {
      return row[0];
    }
    start() int {
      let row [3]any := [1, "b", 3];
      change(row);
      print(row, first([true, 2]));
      return 0;
    }
  )swa";

  assertSwaOutput(program, "[1, \"b\", \"last\"] true");
}

TEST_F(JITOutputTest, Any_Holds_A_List) {
  std::string program = R"swa(
    dialect:english;
    struct View {
      data *any,
      count int
    }
    dep "c" {
      func memcpy(to *[]any, from *View, count int) *byte;
    }
    func total(value any) int {
      let n int, not_int error := value;
      if not_int = zero {
        return n;
      }
      let items []any, not_list error := value;
      if not_list != zero {
        return 0;
      }
      let sum int := 0;
      let i int := 0;
      while i < size(items) {
        sum := sum + total(items[i]);
        i := i + 1;
      }
      return sum;
    }
    start() int {
      let row [3]any := [1, "a", 40];
      let view View := View{data: &row[0], count: 3};
      let list []any;
      memcpy(&list, &view, 16);
      let x any := list;
      let nested [2]any := [x, 2];
      let items []any, err error := x;
      items[1] := zero;
      print(nested, total(x), size(items), err);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "[[1, \"a\", 40], 2] 41 3 no error");
}

TEST_F(JITOutputTest, Any_Behind_A_Pointer) {
  std::string program = R"swa(
    dialect:english;
    func change(x *any) {
      let p *any := x;
      replace(p);
    }
    dep "c" {
      func memcpy(to *any, from *any, count int) *byte;
    }
    func replace(x *any) {
      let y any := "new";
      memcpy(x, &y, 16);
    }
    start() int {
      let x any := 1;
      change(&x);
      print(x);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "new");
}

TEST_F(JITOutputTest, Any_In_A_Loop) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := 0;
      let i int := 0;
      while i < 3 {
        let n int, err error := x;
        x := n + i;
        print(err, "");
        i := i + 1;
      }
      print(x);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "no error no error no error 3");
}

TEST_F(JITOutputTest, Any_From_French) {
  std::string program = R"swa(
    dialecte:french;
    demarrer() entier {
      variable x any := 36;
      variable n entier, err erreur := x;
      si x != zero {
        afficher(n, x, err);
      }
      retourner 0;
    }
  )swa";

  assertSwaOutput(program, "36 36 no error");
}

TEST_F(JITOutputTest, Any_From_Wolof) {
  std::string program = R"swa(
    làkk:wolof;
    tàmbali() lëmm {
      dencukaay x any := "Awa";
      wone(x);
      delloo 0;
    }
  )swa";

  assertSwaOutput(program, "Awa");
}

TEST_F(JITOutputTest, Error_Any_Read_Without_Error) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := 36;
      let n int := x;
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Reading a value from Any can fail\n"
      "  --> swa_source:5:20\n"
      "   |\n"
      " 5 |       let n int := x;\n"
      "   |                    \x1B[1;31m^\x1B[0m this may not be of type Int\n"
      "   | \x1B[1;36mhelp\x1B[0m: write a second variable for the error, such as: let value int, err error := x;\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Any_Assigned_To_Int) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := 36;
      let n int := 0;
      n := x;
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Reading a value from Any can fail\n"
      "  --> swa_source:6:12\n"
      "   |\n"
      " 6 |       n := x;\n"
      "   |            \x1B[1;31m^\x1B[0m this may not be of type Int\n"
      "   | \x1B[1;36mhelp\x1B[0m: write a second variable for the error, such as: let value int, err error := x;\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Any_Passed_As_Int) {
  std::string program = R"swa(
    dialect:english;
    func show(n int) {
      print(n);
    }
    start() int {
      let x any := 36;
      show(x);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Reading a value from Any can fail\n"
      "  --> swa_source:8:12\n"
      "   |\n"
      " 8 |       show(x);\n"
      "   |            \x1B[1;31m^\x1B[0m this may not be of type Int\n"
      "   | \x1B[1;36mhelp\x1B[0m: write a second variable for the error, such as: let value int, err error := x;\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Any_Returned_As_Int) {
  std::string program = R"swa(
    dialect:english;
    func find() int {
      let x any := 36;
      return x;
    }
    start() int {
      print(find());
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Reading a value from Any can fail\n"
      "  --> swa_source:5:14\n"
      "   |\n"
      " 5 |       return x;\n"
      "   |              \x1B[1;31m^\x1B[0m this may not be of type Int\n"
      "   | \x1B[1;36mhelp\x1B[0m: write a second variable for the error, such as: let value int, err error := x;\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Any_In_Maths) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := 36;
      print(x + 1);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: This value is still an Any\n"
      "  --> swa_source:5:13\n"
      "   |\n"
      " 5 |       print(x + 1);\n"
      "   |             \x1B[1;31m^\x1B[0m its type is only known at run time\n"
      "   | \x1B[1;36mhelp\x1B[0m: read it first, such as: let value int, err error := x;\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Any_Minus) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := 36;
      print(-x);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: This value is still an Any\n"
      "  --> swa_source:5:14\n"
      "   |\n"
      " 5 |       print(-x);\n"
      "   |              \x1B[1;31m^\x1B[0m its type is only known at run time\n"
      "   | \x1B[1;36mhelp\x1B[0m: read it first, such as: let value int, err error := x;\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Any_Compared_With_Int) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := 36;
      print(x = 36);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: This value is still an Any\n"
      "  --> swa_source:5:13\n"
      "   |\n"
      " 5 |       print(x = 36);\n"
      "   |             \x1B[1;31m^\x1B[0m its type is only known at run time\n"
      "   | \x1B[1;36mhelp\x1B[0m: read it first, such as: let value int, err error := x;\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Any_Less_Than_Zero) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := 36;
      print(x < zero);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: This value is still an Any\n"
      "  --> swa_source:5:13\n"
      "   |\n"
      " 5 |       print(x < zero);\n"
      "   |             \x1B[1;31m^\x1B[0m its type is only known at run time\n"
      "   | \x1B[1;36mhelp\x1B[0m: read it first, such as: let value int, err error := x;\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Any_In_Formatted_Print) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := 36;
      print_f("%d", x);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: This value is still an Any\n"
      "  --> swa_source:5:21\n"
      "   |\n"
      " 5 |       print_f(\"%d\", x);\n"
      "   |                     \x1B[1;31m^\x1B[0m its type is only known at run time\n"
      "   | \x1B[1;36mhelp\x1B[0m: read it first, such as: let value int, err error := x;\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Any_From_Struct) {
  std::string program = R"swa(
    dialect:english;
    struct Point {
      x int
    }
    start() int {
      let p Point := Point{x: 1};
      let a any := p;
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Any cannot hold this value\n"
      "  --> swa_source:8:20\n"
      "   |\n"
      " 8 |       let a any := p;\n"
      "   |                    \x1B[1;31m^\x1B[0m a value of type Struct Point cannot go into Any\n"
      "   | \x1B[1;36mhelp\x1B[0m: Any holds a bool, a byte, an int, an int64, a float, a string, zero, a slice of Any or a map[string]any\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Any_From_Array_Argument) {
  std::string program = R"swa(
    dialect:english;
    func show(value any) {
      print(value);
    }
    start() int {
      show([1, 2]);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Any cannot hold this value\n"
      "  --> swa_source:7:12\n"
      "   |\n"
      " 7 |       show([1, 2]);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m a value of type Array[2 * Int] cannot go into Any\n"
      "   | \x1B[1;36mhelp\x1B[0m: Any holds a bool, a byte, an int, an int64, a float, a string, zero, a slice of Any or a map[string]any\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Any_From_Error) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let err error := error("bad");
      let x any := err;
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Any cannot hold this value\n"
      "  --> swa_source:5:20\n"
      "   |\n"
      " 5 |       let x any := err;\n"
      "   |                    \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m a value of type Error cannot go into Any\n"
      "   | \x1B[1;36mhelp\x1B[0m: Any holds a bool, a byte, an int, an int64, a float, a string, zero, a slice of Any or a map[string]any\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Any_Array_With_Struct) {
  std::string program = R"swa(
    dialect:english;
    struct Point {
      x int
    }
    start() int {
      let p Point := Point{x: 1};
      let row [2]any := [1, p];
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Any cannot hold this value\n"
      "  --> swa_source:8:29\n"
      "   |\n"
      " 8 |       let row [2]any := [1, p];\n"
      "   |                             \x1B[1;31m^\x1B[0m a value of type Struct Point cannot go into Any\n"
      "   | \x1B[1;36mhelp\x1B[0m: Any holds a bool, a byte, an int, an int64, a float, a string, zero, a slice of Any or a map[string]any\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Any_Read_As_Struct) {
  std::string program = R"swa(
    dialect:english;
    struct Point {
      x int
    }
    start() int {
      let x any := 1;
      let p Point, err error := x;
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Any cannot hold this value\n"
      "  --> swa_source:8:33\n"
      "   |\n"
      " 8 |       let p Point, err error := x;\n"
      "   |                                 \x1B[1;31m^\x1B[0m a value of type Struct Point cannot go into Any\n"
      "   | \x1B[1;36mhelp\x1B[0m: Any holds a bool, a byte, an int, an int64, a float, a string, zero, a slice of Any or a map[string]any\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Any_Read_Into_Two_Ints) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := 1;
      let a int, b int := x;
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Wrong number of values\n"
      "  --> swa_source:5:27\n"
      "   |\n"
      " 5 |       let a int, b int := x;\n"
      "   |                           \x1B[1;31m^\x1B[0m Expected 2 values but got Any\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Any_From_Borrowed_Slice) {
  std::string program = R"swa(
    dialect:english;
    func keep(row []any) {
      show(row);
    }
    func show(value any) {
      print(value);
    }
    start() int {
      let row [2]any := [1, 2];
      keep(row);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The slice row is borrowed\n"
      "  --> swa_source:4:12\n"
      "   |\n"
      " 4 |       show(row);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m a slice parameter can only be indexed, measured or passed to a function\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change the slice itself, take a pointer to it as parameter\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Any_Constant) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      const X any := 1;
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Unsupported constant\n"
      "  --> swa_source:4:15\n"
      "   |\n"
      " 4 |       const X any := 1;\n"
      "   |               \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m a constant cannot be of type Any\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Mixed_Array_Without_Any) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let row [2]int := [1, "a"];
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Mixed datatatypes in array initialization\n"
      "  --> swa_source:4:29\n"
      "   |\n"
      " 4 |       let row [2]int := [1, \"a\"];\n"
      "   |                             \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n"
      "   | \x1B[1;36mhelp\x1B[0m: Use only one datatype\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Any_Read_Without_Error) {
  std::string program = R"swa(
    dialecte:french;
    demarrer() entier {
      variable x any := 36;
      variable n entier := x;
      retourner 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: lire une valeur dans any peut échouer\n"
      "  --> swa_source:5:28\n"
      "   |\n"
      " 5 |       variable n entier := x;\n"
      "   |                            \x1B[1;31m^\x1B[0m elle n'est peut-être pas de type entier\n"
      "   | \x1B[1;36maide\x1B[0m: ajoutez une variable pour l'erreur, comme : variable valeur entier, err erreur := x;\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Any_In_Maths) {
  std::string program = R"swa(
    dialecte:french;
    demarrer() entier {
      variable x any := 36;
      afficher(x + 1);
      retourner 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: cette valeur est encore de type any\n"
      "  --> swa_source:5:16\n"
      "   |\n"
      " 5 |       afficher(x + 1);\n"
      "   |                \x1B[1;31m^\x1B[0m son type n'est connu qu'à l'exécution\n"
      "   | \x1B[1;36maide\x1B[0m: lisez-la d'abord, comme : variable valeur entier, err erreur := x;\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Any_From_Array) {
  std::string program = R"swa(
    dialecte:french;
    demarrer() entier {
      variable t [2]entier := [1, 2];
      variable x any := t;
      retourner 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: any ne peut pas contenir cette valeur\n"
      "  --> swa_source:5:25\n"
      "   |\n"
      " 5 |       variable x any := t;\n"
      "   |                         \x1B[1;31m^\x1B[0m une valeur de type tableau[2 * entier] n'entre pas dans any\n"
      "   | \x1B[1;36maide\x1B[0m: any contient un booleen, un octet, un entier, un entier64, un decimal, une chaine, zero, un tableau de any ou une map[chaine]any\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Any_In_Test_Block) {
  std::string program = R"swa(
    dialect:english;
    test "nothing" {
      let x any;
      assert_equal x, zero;
      x := 1;
      assert_not_equal zero, x;
      assert_equal x, zero;
    }
  )swa";

  assertSwaTestOutput(program, "[RUN] swa_test_nothing\n"
                               "  -> \x1B[31m[FAIL]\x1B[0m Expected zero, but got "
                               "another value\n");
}

TEST_F(JITOutputTest, Any_Holds_An_Int64) {
  std::string program = R"(
    dialect:english;
    start() int {
      let big int64 := 5000000000;
      let value any := big;
      print(value);
      return 0;
    }
  )";

  assertSwaOutput(program, "5000000000");
}

TEST_F(JITOutputTest, Any_Int64_Read) {
  std::string program = R"(
    dialect:english;
    start() int {
      let big int64 := 5000000000;
      let value any := big;
      let number int64, err error := value;
      print(number, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "5000000000 no error");
}

TEST_F(JITOutputTest, Any_Smallest_Int64_Read) {
  std::string program = R"(
    dialect:english;
    start() int {
      let low int64 := -9223372036854775808;
      let value any := low;
      let number int64, err error := value;
      print(number, value, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "-9223372036854775808 -9223372036854775808 no error");
}

TEST_F(JITOutputTest, Any_Int_Is_Not_An_Int64) {
  std::string program = R"(
    dialect:english;
    start() int {
      let value any := 42;
      let number int64, err error := value;
      print(number, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "0 the value is an int, not an int64");
}

TEST_F(JITOutputTest, Any_Int64_Is_Not_An_Int) {
  std::string program = R"(
    dialect:english;
    start() int {
      let small int64 := 42;
      let value any := small;
      let number int, err error := value;
      print(number, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "0 the value is an int64, not an int");
}

TEST_F(JITOutputTest, Any_Int64_Is_Not_A_String) {
  std::string program = R"(
    dialect:english;
    start() int {
      let big int64 := 5000000000;
      let value any := big;
      let text string, err error := value;
      print(err);
      return 0;
    }
  )";

  assertSwaOutput(program, "the value is an int64, not a string");
}

TEST_F(JITOutputTest, Any_Int64_In_An_Array) {
  std::string program = R"(
    dialect:english;
    start() int {
      let big int64 := 5000000000;
      let values [3]any := [1, big, "Awa"];
      print(values);
      return 0;
    }
  )";

  assertSwaOutput(program, "[1, 5000000000, \"Awa\"]");
}

TEST_F(JITOutputTest, Any_Int64_In_A_List) {
  std::string program = R"(
    dialect:english;
    start() int {
      let big int64 := 5000000000;
      let values []any;
      if lists::add(&values, big) != zero { return 1; }
      let number int64, err error := values[0];
      print(number, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "5000000000 no error");
}

TEST_F(JITOutputTest, Any_Int64_Parameter_And_Result) {
  std::string program = R"(
    dialect:english;
    func same(value any) any {
      return value;
    }
    start() int {
      let value any := same(int64s::from_int(7));
      let number int64, err error := value;
      print(number, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "7 no error");
}

TEST_F(JITOutputTest, Any_Entier64_From_French) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable grand entier64 := 5000000000;
      variable valeur any := grand;
      variable nombre entier64, err erreur := valeur;
      afficher(nombre, err);
      retourner 0;
    }
  )";

  assertSwaOutput(program, "5000000000 no error");
}
