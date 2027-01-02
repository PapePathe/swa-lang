#include "support/jit_output_test.h"

#include <string>

TEST_F(JITOutputTest, Copied_List_Is_Separate) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a []int;
      if ints::add(&a, 7) != zero { return 1; }
      let b []int := a;
      a[0] := 9;
      print(a[0], b[0]);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "9 7");
}

TEST_F(JITOutputTest, Assigned_List_Is_Separate) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a []int;
      if ints::add(&a, 7) != zero { return 1; }
      let b []int;
      b := a;
      a[0] := 9;
      print(a[0], b[0]);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "9 7");
}

TEST_F(JITOutputTest, Copy_Of_An_Empty_List) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a []int;
      let b []int := a;
      if ints::add(&b, 7) != zero { return 1; }
      print(size(a), size(b));
      return 0;
    }
  )";

  assertSanitizedOutput(program, "0 1");
}

TEST_F(JITOutputTest, Copied_List_Of_Texts_Is_Separate) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a []string;
      if string_lists::add(&a, "Awa") != zero { return 1; }
      let b []string := a;
      a[0] := "Moussa";
      print(a[0], b[0]);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "Moussa Awa");
}

TEST_F(JITOutputTest, Copied_Struct_Has_Its_Own_List) {
  std::string program = R"(
    dialect:english;
    struct Box { items []int }
    start() int {
      let a Box;
      if ints::add(&a.items, 1) != zero { return 1; }
      let b Box := a;
      ints::release(&a.items);
      ints::release(&b.items);
      print(size(a.items), size(b.items));
      return 0;
    }
  )";

  assertSanitizedOutput(program, "0 0");
}

TEST_F(JITOutputTest, Copied_Nested_Struct_Has_Its_Own_List) {
  std::string program = R"(
    dialect:english;
    struct Box { items []int }
    struct Shop { name string, box Box }
    start() int {
      let a Shop := Shop{name: "Awa"};
      if ints::add(&a.box.items, 1) != zero { return 1; }
      let b Shop := a;
      a.box.items[0] := 9;
      print(a.box.items[0], b.box.items[0], b.name);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "9 1 Awa");
}

TEST_F(JITOutputTest, Copied_Array_Of_Structs_Has_Its_Own_Lists) {
  std::string program = R"(
    dialect:english;
    struct Box { items []int }
    start() int {
      let a [2]Box;
      if ints::add(&a[1].items, 1) != zero { return 1; }
      let b [2]Box := a;
      a[1].items[0] := 9;
      print(size(b[0].items), b[1].items[0]);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "0 1");
}

TEST_F(JITOutputTest, List_Read_From_A_Struct_Is_Separate) {
  std::string program = R"(
    dialect:english;
    struct Box { items []int }
    start() int {
      let a Box;
      if ints::add(&a.items, 1) != zero { return 1; }
      let b []int := a.items;
      ints::release(&a.items);
      print(b[0]);
      ints::release(&b);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "1");
}

TEST_F(JITOutputTest, List_Stored_In_A_Struct_Is_Separate) {
  std::string program = R"(
    dialect:english;
    struct Box { items []int }
    start() int {
      let row []int;
      if ints::add(&row, 1) != zero { return 1; }
      let a Box := Box{items: row};
      row[0] := 9;
      print(a.items[0], row[0]);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "1 9");
}

TEST_F(JITOutputTest, List_Stored_In_A_Map_Is_Separate) {
  std::string program = R"(
    dialect:english;
    start() int {
      let row []int;
      if ints::add(&row, 1) != zero { return 1; }
      let rows map[int][]int;
      rows[4] := row;
      row[0] := 9;
      let found []int, err error := rows[4];
      if err != zero { return 1; }
      print(found[0], row[0]);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "1 9");
}

TEST_F(JITOutputTest, Copied_Map_Is_Separate) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a map[string]int;
      a["Awa"] := 12;
      let b map[string]int := a;
      print(size(a));
      b["Awa"] := 13;
      b["Moussa"] := 15;
      let age int, err error := a["Awa"];
      if err != zero { return 1; }
      print("", size(a), size(b), age);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "1 1 2 12");
}

TEST_F(JITOutputTest, Copied_Map_With_Many_Keys) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a map[int]int;
      let i int := 0;
      while i < 1000 {
        a[i] := i * 2;
        i := i + 1;
      }
      let b map[int]int := a;
      let last int, err error := b[999];
      if err != zero { return 1; }
      print(size(b), last);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "1000 1998");
}

TEST_F(JITOutputTest, Map_Read_From_A_Map_Is_Separate) {
  std::string program = R"(
    dialect:english;
    start() int {
      let inner map[string]any;
      inner["city"] := "Dakar";
      let outer map[string]any;
      outer["address"] := inner;
      let address map[string]any, err error := outer["address"];
      if err != zero { return 1; }
      outer["address"] := zero;
      let city string, missing error := address["city"];
      if missing != zero { return 1; }
      print(city);
      return 0;
    }
  )";

  assertSwaOutput(program, "Dakar");
}

TEST_F(JITOutputTest, Copied_Any_Has_Its_Own_List) {
  std::string program = R"(
    dialect:english;
    start() int {
      let row []any;
      if lists::add(&row, 1) != zero { return 1; }
      let a any := row;
      let b any := a;
      row[0] := 9;
      print(a, b);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "[1] [1]");
}

TEST_F(JITOutputTest, Copied_Any_Is_Copied_With_Everything_Inside) {
  std::string program = R"(
    dialect:english;
    start() int {
      let inner []any;
      if lists::add(&inner, 1) != zero { return 1; }
      let outer []any;
      if lists::add(&outer, inner) != zero { return 1; }
      inner[0] := 9;
      let copy any := outer;
      print(copy, inner[0]);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "[[1]] 9");
}

TEST_F(JITOutputTest, Copied_Any_Without_A_List) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a any := "Awa";
      let b any := a;
      a := 5;
      print(a, b);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "5 Awa");
}

TEST_F(JITOutputTest, Struct_With_A_List_Of_Itself) {
  std::string program = R"(
    dialect:english;
    struct Node { name string, children []Node }
    start() int {
      let a Node := Node{name: "Awa"};
      let b Node := a;
      print(b.name, size(b.children));
      return 0;
    }
  )";

  assertSanitizedOutput(program, "Awa 0");
}

TEST_F(JITOutputTest, Assign_A_Struct_To_Itself) {
  std::string program = R"(
    dialect:english;
    struct Box { items []int }
    start() int {
      let a Box;
      if ints::add(&a.items, 4) != zero { return 1; }
      a := a;
      print(a.items[0]);
      return 0;
    }
  )";

  assertSwaOutput(program, "4");
}

TEST_F(JITOutputTest, Returned_List_Keeps_Its_Values) {
  std::string program = R"(
    dialect:english;
    func make() []int {
      let a []int;
      if ints::add(&a, 3) != zero { return a; }
      return a;
    }
    start() int {
      let a []int := make();
      print(a[0], make()[0]);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "3 3");
}

TEST_F(JITOutputTest, Returned_Parameter_Is_Separate) {
  std::string program = R"(
    dialect:english;
    struct Box { items []int }
    func same(box Box) Box { return box; }
    start() int {
      let a Box;
      if ints::add(&a.items, 1) != zero { return 1; }
      let b Box := same(a);
      a.items[0] := 9;
      print(b.items[0]);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "1");
}

TEST_F(JITOutputTest, Returned_Values_Are_Separate) {
  std::string program = R"(
    dialect:english;
    struct Box { items []int }
    func twice(box Box) (Box, Box) {
      let local Box := box;
      return local, local;
    }
    start() int {
      let a Box;
      if ints::add(&a.items, 1) != zero { return 1; }
      let b Box, c Box := twice(a);
      b.items[0] := 9;
      print(b.items[0], c.items[0]);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "9 1");
}

TEST_F(JITOutputTest, Struct_Argument_Has_Its_Own_List) {
  std::string program = R"(
    dialect:english;
    struct Box { items []int }
    func change(box Box) {
      box.items[0] := 99;
    }
    start() int {
      let a Box;
      if ints::add(&a.items, 1) != zero { return 1; }
      change(a);
      print(a.items[0]);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "1");
}

TEST_F(JITOutputTest, Struct_Argument_Can_Be_Released_On_Both_Sides) {
  std::string program = R"(
    dialect:english;
    struct Box { items []int }
    func empty(box Box) {
      ints::release(&box.items);
    }
    start() int {
      let a Box;
      if ints::add(&a.items, 1) != zero { return 1; }
      empty(a);
      print(size(a.items));
      ints::release(&a.items);
      print("", size(a.items));
      return 0;
    }
  )";

  assertSanitizedOutput(program, "1 0");
}

TEST_F(JITOutputTest, Array_Of_Structs_Argument_Has_Its_Own_Lists) {
  std::string program = R"(
    dialect:english;
    struct Box { items []int }
    func change(boxes [2]Box) {
      boxes[1].items[0] := 99;
    }
    start() int {
      let boxes [2]Box;
      if ints::add(&boxes[1].items, 1) != zero { return 1; }
      change(boxes);
      print(boxes[1].items[0]);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "1");
}

TEST_F(JITOutputTest, Struct_Argument_By_Pointer_Can_Change) {
  std::string program = R"(
    dialect:english;
    struct Box { items []int }
    func change(box *Box) {
      box.items[0] := 99;
    }
    start() int {
      let a Box;
      if ints::add(&a.items, 1) != zero { return 1; }
      change(&a);
      print(a.items[0]);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "99");
}

TEST_F(JITOutputTest, List_Argument_Next_To_Its_Pointer) {
  std::string program = R"(
    dialect:english;
    func first(list *[]int, values []int) int {
      ints::release(list);
      let other []int;
      if ints::add(&other, 777) != zero { return 0; }
      return values[0];
    }
    start() int {
      let row []int;
      if ints::add(&row, 1) != zero { return 1; }
      let p *[]int := &row;
      print(first(p, row));
      return 0;
    }
  )";

  assertSanitizedOutput(program, "1");
}

TEST_F(JITOutputTest, Map_Argument_Next_To_Its_Pointer) {
  std::string program = R"(
    dialect:english;
    struct School { ages map[string]int }
    func before(school *School, ages map[string]int) int {
      school.ages["Awa"] := 99;
      let age int, err error := ages["Awa"];
      if err != zero { return 0; }
      return age;
    }
    start() int {
      let school School;
      school.ages["Awa"] := 36;
      print(before(&school, school.ages));
      return 0;
    }
  )";

  assertSanitizedOutput(program, "36");
}

TEST_F(JITOutputTest, Copy_With_A_Function_Named_Exit) {
  std::string program = R"(
    dialect:english;
    func exit(message string, code int) int {
      print(message);
      return code;
    }
    start() int {
      let a []int;
      if ints::add(&a, 7) != zero { return 1; }
      let b []int := a;
      print(b[0], "");
      return exit("bye", 0);
    }
  )";

  assertSanitizedOutput(program, "7 bye");
}

TEST_F(JITOutputTest, List_Added_To_Itself) {
  std::string program = R"(
    dialect:english;
    start() int {
      let all []any;
      if lists::add(&all, 7) != zero { return 1; }
      if lists::add(&all, all) != zero { return 2; }
      if lists::add(&all, all) != zero { return 3; }
      let last []any, err error := all[2];
      if err != zero { return 4; }
      let number int, missing error := last[0];
      if missing != zero { return 5; }
      print(size(all), size(last), number);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "3 2 7");
}

TEST_F(JITOutputTest, Any_Argument_Is_Separate_From_The_Pointer) {
  std::string program = R"(
    dialect:english;
    func first(all *[]any, value any) int {
      lists::release(all);
      let items []any, err error := value;
      if err != zero { return 0; }
      let number int, missing error := items[0];
      if missing != zero { return 0; }
      return number;
    }
    start() int {
      let all []any;
      if lists::add(&all, 7) != zero { return 1; }
      print(first(&all, all), size(all));
      return 0;
    }
  )";

  assertSanitizedOutput(program, "7 0");
}

TEST_F(JITOutputTest, Returned_List_Is_Separate_From_A_Later_Call) {
  std::string program = R"(
    dialect:english;
    func clear(row *[]int) error {
      ints::release(row);
      return zero;
    }
    func make() ([]int, error) {
      let row []int;
      if ints::add(&row, 7) != zero { return row, zero; }
      return row, clear(&row);
    }
    start() int {
      let row []int, err error := make();
      print(size(row), row[0], err);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "1 7 no error");
}
