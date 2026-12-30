#include "support/jit_output_test.h"

#include <string>
#include <unistd.h>

TEST_F(JITOutputTest, French_Error_Undefined_Struct) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable p Personne;
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de génération de code\x1B[0m: la structure Personne "
      "n'existe pas\n"
      "  --> swa_source:4:18\n"
      "   |\n"
      " 4 |       variable p Personne;\n"
      "   |                  "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Recursive_Struct) {
  std::string program = R"(
    dialecte:french;
    structure Noeud { suivant Noeud }
    demarrer() entier { retourner 0; }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de génération de code\x1B[0m: la structure 'Noeud' ne "
      "peut pas se contenir elle-même sans pointeur\n"
      "  --> swa_source:3:5\n"
      "   |\n"
      " 3 |     structure Noeud { suivant Noeud }\n"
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
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Self_Referencing_Struct) {
  std::string program = R"(
    dialect:english;
    struct Node {
      value int,
      prev *Node,
      next *Node,
    }
    func new_node(value int, left Node, right Node) int {
      return 0;
    }
    start() int {
      let n Node;
      print("TODO");
      return 0;
    }
  )";

  assertSwaOutput(program, "TODO");
}

TEST_F(JITOutputTest, Self_Referencing_Struct_Without_pointer) {
  std::string program = R"(
     dialect:english;
     struct Node {
       value int,
       prev Node,
       next Node,
     }
     start() int {
      let n Node;
       return 0;
     }
   )";

  assertSwaOutput(
      program,
      "\x1B[1;31mcode generation error\x1B[0m: Compile Error: Invalid "
      "recursive type. Struct 'Node' cannot directly contain itself without a "
      "pointer.\n  --> swa_source:3:6\n   |\n 3 |      struct Node {\n   |     "
      " \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\n\n");
}

TEST_F(JITOutputTest, Function_Parameter_Struct_by_Pointer) {
  std::string program = R"(
    dialect:english;
    struct Node {
      value int,
    }
    func new_node(value int, left *Node, right *Node) int {
      return 0;
    }
    start() int {
      let n Node;
      print("TODO");
      return 0;
    }
  )";

  assertSwaOutput(program, "TODO");
}

TEST_F(JITOutputTest, Pointers_To_Different_Structs_Are_Incompatible) {
  std::string program = R"(
    dialect:english;
    struct A {
      x int,
    }
    struct B {
      x int,
    }
    start() int {
      let p *A;
      let q *B := p;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n"
      "  --> swa_source:11:19\n"
      "   |\n"
      " 11 |       let q *B := p;\n"
      "   |                   \x1B[1;31m^\x1B[0m Expected "
      "Pointer[Struct B] but got Pointer[Struct A]\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Print_Struct_Is_Reported) {
  std::string program = R"(
    dialect:english;
    struct Node {
      value int,
    }
    start() int {
      let n Node;
      print(n);
      return 0;
    }
  )";

  assertSwaOutput(
      program, "\x1B[1;31mtype check error\x1B[0m: Unsupported print "
               "argument\n  --> swa_source:8:13\n   |\n 8 |       print(n);\n  "
               " |             \x1B[1;31m^\x1B[0m Cannot "
               "print a value of type Struct Node\n\n");
}

TEST_F(JITOutputTest, Reference_To_Undefined_Struct) {
  std::string program = R"(
    dialect:english;
    func new_node(value int, left Node, right Node) int {
      return 0;
    }
    start() int {
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mcode generation error\x1B[0m: Undefined struct Node\n  --> "
      "swa_source:3:35\n   |\n 3 |     func new_node(value int, left Node, "
      "right Node) int {\n   |                                   "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\n\n";
  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Struct_Fields) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    start() int {
      let p Point;
      p.x := 3;
      p.y := p.x + 1;
      print(p.x, p.y);
      return 0;
    }
  )";

  assertSwaOutput(program, "3 4");
}

TEST_F(JITOutputTest, Struct_Literal) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    start() int {
      let p Point := Point{x: 1, y: 2};
      p := Point{x: p.y, y: p.x};
      print(p.x, p.y);
      return 0;
    }
  )";

  assertSwaOutput(program, "2 1");
}

TEST_F(JITOutputTest, Struct_Literal_Missing_Fields_Are_Zero) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    start() int {
      let p Point := Point{y: 2};
      print(p.x, p.y);
      return 0;
    }
  )";

  assertSwaOutput(program, "0 2");
}

TEST_F(JITOutputTest, Struct_Fields_Through_A_Pointer) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    func move(p *Point, by int) {
      p.x := p.x + by;
    }
    start() int {
      let p Point := Point{x: 1, y: 2};
      move(&p, 10);
      print(p.x, p.y);
      return 0;
    }
  )";

  assertSwaOutput(program, "11 2");
}

TEST_F(JITOutputTest, Struct_Address_Of_Field) {
  std::string program = R"(
    dialect:english;
    struct Line { from Point, to Point }
    struct Point { x int, y int }
    start() int {
      let line Line;
      let end *Point := &line.to;
      end.y := 5;
      print(line.from.y, line.to.y);
      return 0;
    }
  )";

  assertSwaOutput(program, "0 5");
}

TEST_F(JITOutputTest, Struct_Nested_Fields_And_Arrays) {
  std::string program = R"(
    dialect:english;
    struct Pupil { name string, marks [3]int }
    struct Class { best Pupil, pupils [2]Pupil }
    start() int {
      let class Class := Class{best: Pupil{name: "Awa", marks: [1, 2, 3]}};
      class.pupils[1] := class.best;
      class.pupils[1].marks[0] := 20;
      print(class.pupils[1].name, class.pupils[1].marks, class.best.marks);
      return 0;
    }
  )";

  assertSwaOutput(program, "Awa [20, 2, 3] [1, 2, 3]");
}

TEST_F(JITOutputTest, Struct_Linked_List) {
  std::string program = R"(
    dialect:english;
    struct Node { value int, next *Node }
    start() int {
      let last Node := Node{value: 2};
      let first Node := Node{value: 1, next: &last};
      first.next.value := 20;
      let node *Node := &first;
      while node != zero {
        print(node.value, "");
        node := node.next;
      }
      return 0;
    }
  )";

  assertSwaOutput(program, "1 20 ");
}

TEST_F(JITOutputTest, Struct_Argument_Is_A_Copy) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    func moved(p Point) Point {
      p.x := 100;
      return p;
    }
    start() int {
      let p Point := Point{x: 1, y: 2};
      print(moved(p).x, p.x);
      p := moved(p);
      print("", p.x, p.y);
      return 0;
    }
  )";

  assertSwaOutput(program, "100 1 100 2");
}

TEST_F(JITOutputTest, Struct_Returned_With_An_Error) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    func read() (Point, error) {
      return Point{x: 1, y: 2}, error("half");
    }
    start() int {
      let p Point, err error := read();
      print(p.y, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "2 half");
}

TEST_F(JITOutputTest, Struct_Huge) {
  std::string program = R"(
    dialect:english;
    struct Table { numbers [100000]int, last int }
    func ending(table Table) int {
      return table.numbers[99999] + table.last;
    }
    start() int {
      let table Table;
      table.numbers[99999] := 6;
      table.last := 5;
      let copy Table := table;
      table.last := 0;
      print(ending(copy), ending(table));
      return 0;
    }
  )";

  assertSwaOutput(program, "11 6");
}

TEST_F(JITOutputTest, Struct_Global) {
  std::string program = R"(
    dialect:english;
    let home Point;
    struct Point { x int, y int }
    start() int {
      home := Point{x: 1, y: 2};
      home.x := 7;
      print(home.x, home.y);
      return 0;
    }
  )";

  assertSwaOutput(program, "7 2");
}

TEST_F(JITOutputTest, Struct_Field_In_A_Condition) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    start() int {
      let p Point;
      while p.x < 3 {
        p.x := p.x + 1;
      }
      if p.y = p.x {
        print("same");
      }
      print(p.x);
      return 0;
    }
  )";

  assertSwaOutput(program, "3");
}

TEST_F(JITOutputTest, Error_Struct_Unknown_Field) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    start() int {
      let p Point;
      print(p.z);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Unknown field\n"
      "  --> swa_source:6:15\n"
      "   |\n"
      " 6 |       print(p.z);\n"
      "   |               \x1B[1;31m^\x1B[0m Point does not have a field named z\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Struct_Literal_Unknown_Field) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    start() int {
      let p Point := Point{z: 1};
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Unknown field\n"
      "  --> swa_source:5:28\n"
      "   |\n"
      " 5 |       let p Point := Point{z: 1};\n"
      "   |                            \x1B[1;31m^\x1B[0m Point does not have a field named z\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Struct_Literal_Wrong_Type) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    start() int {
      let p Point := Point{x: "a"};
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n"
      "  --> swa_source:5:31\n"
      "   |\n"
      " 5 |       let p Point := Point{x: \"a\"};\n"
      "   |                               \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Expected Int but got String\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Struct_Literal_Repeats_A_Field) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    start() int {
      let p Point := Point{x: 1, x: 2};
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Field defined twice\n"
      "  --> swa_source:5:34\n"
      "   |\n"
      " 5 |       let p Point := Point{x: 1, x: 2};\n"
      "   |                                  \x1B[1;31m^\x1B[0m there is already a field named x\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Struct_Literal_Undefined_Struct) {
  std::string program = R"(
    dialect:english;

    start() int {
      let p Point := Point{x: 1};
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Undefined struct Point\n"
      "  --> swa_source:5:22\n"
      "   |\n"
      " 5 |       let p Point := Point{x: 1};\n"
      "   |                      \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Field_Of_A_Number) {
  std::string program = R"(
    dialect:english;

    start() int {
      let n int;
      print(n.x);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Cannot read a field of this value\n"
      "  --> swa_source:6:13\n"
      "   |\n"
      " 6 |       print(n.x);\n"
      "   |             \x1B[1;31m^\x1B[0m only a struct has fields but got Int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Assign_Field_Of_A_Call) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    func make() Point { return Point{x: 1}; }
    start() int {
      make().x := 2;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Cannot assign to this expression\n"
      "  --> swa_source:6:7\n"
      "   |\n"
      " 6 |       make().x := 2;\n"
      "   |       \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m only variables and array elements can be assigned\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Address_Of_Field_Of_A_Call) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    func make() Point { return Point{x: 1}; }
    start() int {
      let x *int := &make().x;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Cannot take the address of this expression\n"
      "  --> swa_source:6:21\n"
      "   |\n"
      " 6 |       let x *int := &make().x;\n"
      "   |                     \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m only variables, their fields and their elements have an address\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Struct_Defined_Twice) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    struct Point { z int }
    start() int {
      print(1);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Struct defined twice\n"
      "  --> swa_source:4:5\n"
      "   |\n"
      " 4 |     struct Point { z int }\n"
      "   |     \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m there is already a struct named Point\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Struct_With_A_Repeated_Field) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, x int }
    start() int {
      print(1);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Field defined twice\n"
      "  --> swa_source:3:29\n"
      "   |\n"
      " 3 |     struct Point { x int, x int }\n"
      "   |                             \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m there is already a field named x\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Structs_Containing_Each_Other) {
  std::string program = R"(
    dialect:english;
    struct A { b B }
    struct B { a A }
    start() int {
      print(1);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mcode generation error\x1B[0m: Compile Error: Invalid recursive type. Struct 'A' cannot directly contain itself without a pointer.\n"
      "  --> swa_source:3:5\n"
      "   |\n"
      " 3 |     struct A { b B }\n"
      "   |     \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Structs_Containing_Each_Other_Through_A_Pointer) {
  std::string program = R"(
    dialect:english;
    struct A { n int, b *B }
    struct B { n int, a A }
    start() int {
      let b B;
      b.n := 7;
      let a A := A{n: 1, b: &b};
      print(a.b.n, a.n);
      return 0;
    }
  )";

  assertSwaOutput(program, "7 1");
}

TEST_F(JITOutputTest, French_Error_Unknown_Field) {
  std::string program = R"(
    dialecte:french;
    structure Point { x entier }
    demarrer() entier {
      variable p Point;
      afficher(p.y);
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: champ inconnu\n"
      "  --> swa_source:6:18\n"
      "   |\n"
      " 6 |       afficher(p.y);\n"
      "   |                  \x1B[1;31m^\x1B[0m Point n'a pas de champ nommé y\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}
