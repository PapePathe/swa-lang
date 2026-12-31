#include "support/jit_output_test.h"

#include <string>

TEST_F(JITOutputTest, Slice_Variable_Copy) {
  std::string program = R"(
    dialect:english;
    start() int {
      let s []int;
      let t []int := s;
      print("ok");
      return 0;
    }
  )";

  assertSwaOutput(program, "ok");
}

TEST_F(JITOutputTest, Borrowed_Slice_Can_Be_Used) {
  std::string program = R"(
    dialect:english;
    func last(s []int) int {
      return s[size(s) - 1];
    }
    func f(s []int) int {
      s[1] := 5;
      let first *int := &s[0];
      let copy int := s[0];
      return last(s) + copy;
    }
    start() int {
      print(f([1, 2]));
      return 0;
    }
  )";

  assertSwaOutput(program, "6");
}

TEST_F(JITOutputTest, Own_Slice_Can_Be_Kept) {
  std::string program = R"(
    dialect:english;
    struct List { items []int }
    func count(items *[]int, list *List) int {
      return size(list.items);
    }
    func f(s []int) int {
      if size(s) > 0 {
        let s []int;
        let t []int := s;
        let list List := List{items: t};
        let empty []int;
        return count(&empty, &list);
      }
      return 1;
    }
    start() int {
      print(f([1, 2]));
      return 0;
    }
  )";

  assertSwaOutput(program, "0");
}

TEST_F(JITOutputTest, Error_Address_Of_Borrowed_Slice) {
  std::string program = R"(
    dialect:english;
    func grow(items *[]int) {
    }
    func f(s []int) int {
      grow(&s);
      return 0;
    }
    start() int {
      print(f([1, 2]));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The slice s is borrowed\n"
      "  --> swa_source:6:12\n"
      "   |\n"
      " 6 |       grow(&s);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m a slice parameter can only be indexed, measured or passed to a function\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change the slice itself, take a pointer to it as parameter\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Return_Borrowed_Slice) {
  std::string program = R"(
    dialect:english;
    func f(s []int) []int {
      return s;
    }
    start() int {
      print(size(f([1, 2])));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The slice s is borrowed\n"
      "  --> swa_source:4:14\n"
      "   |\n"
      " 4 |       return s;\n"
      "   |              \x1B[1;31m^\x1B[0m a slice parameter can only be indexed, measured or passed to a function\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change the slice itself, take a pointer to it as parameter\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Return_Borrowed_Slice_With_Error) {
  std::string program = R"(
    dialect:english;
    func f(s []int) ([]int, error) {
      return s, zero;
    }
    start() int {
      let t []int, err error := f([1, 2]);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The slice s is borrowed\n"
      "  --> swa_source:4:14\n"
      "   |\n"
      " 4 |       return s, zero;\n"
      "   |              \x1B[1;31m^\x1B[0m a slice parameter can only be indexed, measured or passed to a function\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change the slice itself, take a pointer to it as parameter\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Copy_Borrowed_Slice) {
  std::string program = R"(
    dialect:english;
    func f(s []int) int {
      let t []int := s;
      return 0;
    }
    start() int {
      print(f([1, 2]));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The slice s is borrowed\n"
      "  --> swa_source:4:22\n"
      "   |\n"
      " 4 |       let t []int := s;\n"
      "   |                      \x1B[1;31m^\x1B[0m a slice parameter can only be indexed, measured or passed to a function\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change the slice itself, take a pointer to it as parameter\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Copy_Borrowed_Slice_To_Same_Name) {
  std::string program = R"(
    dialect:english;
    func f(s []int) int {
      let s []int := s;
      return 0;
    }
    start() int {
      print(f([1, 2]));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The slice s is borrowed\n"
      "  --> swa_source:4:22\n"
      "   |\n"
      " 4 |       let s []int := s;\n"
      "   |                      \x1B[1;31m^\x1B[0m a slice parameter can only be indexed, measured or passed to a function\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change the slice itself, take a pointer to it as parameter\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Assign_Borrowed_Slice) {
  std::string program = R"(
    dialect:english;
    func f(s []int) int {
      let t []int;
      t := s;
      return 0;
    }
    start() int {
      print(f([1, 2]));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The slice s is borrowed\n"
      "  --> swa_source:5:12\n"
      "   |\n"
      " 5 |       t := s;\n"
      "   |            \x1B[1;31m^\x1B[0m a slice parameter can only be indexed, measured or passed to a function\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change the slice itself, take a pointer to it as parameter\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Borrowed_Slice_In_Struct) {
  std::string program = R"(
    dialect:english;
    struct List { items []int }
    func f(s []int) int {
      let list List := List{items: s};
      return 0;
    }
    start() int {
      print(f([1, 2]));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The slice s is borrowed\n"
      "  --> swa_source:5:36\n"
      "   |\n"
      " 5 |       let list List := List{items: s};\n"
      "   |                                    \x1B[1;31m^\x1B[0m a slice parameter can only be indexed, measured or passed to a function\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change the slice itself, take a pointer to it as parameter\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Borrowed_Slice_In_Array) {
  std::string program = R"(
    dialect:english;
    func f(s []int) int {
      let all [1][]int := [s];
      return 0;
    }
    start() int {
      print(f([1, 2]));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The slice s is borrowed\n"
      "  --> swa_source:4:28\n"
      "   |\n"
      " 4 |       let all [1][]int := [s];\n"
      "   |                            \x1B[1;31m^\x1B[0m a slice parameter can only be indexed, measured or passed to a function\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change the slice itself, take a pointer to it as parameter\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Return_Borrowed_Slice) {
  std::string program = R"(
    dialecte:french;
    fonction f(s []entier) []entier {
      retourner s;
    }
    demarrer() entier {
      afficher(taille(f([1, 2])));
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: le tableau s est emprunté\n"
      "  --> swa_source:4:17\n"
      "   |\n"
      " 4 |       retourner s;\n"
      "   |                 \x1B[1;31m^\x1B[0m un tel paramètre peut seulement être indexé, mesuré ou passé à une fonction\n"
      "   | \x1B[1;36maide\x1B[0m: pour changer le tableau lui-même, prenez un pointeur en paramètre\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Given_List_Can_Be_Read) {
  std::string program = R"(
    dialect:english;
    start() int {
      let row []int;
      let other []int := row;
      print(size(row), size(other));
      return 0;
    }
  )";

  assertSwaOutput(program, "0 0");
}

TEST_F(JITOutputTest, Error_Grow_List_Given_To_Variable) {
  std::string program = R"(
    dialect:english;
    func grow(list *[]int) {
    }
    start() int {
      let row []int;
      let other []int := row;
      grow(&row);
      print(size(other));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row was given away\n"
      "  --> swa_source:8:12\n"
      "   |\n"
      " 8 |       grow(&row);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it now belongs to what it was stored in\n"
      "   | \x1B[1;36mhelp\x1B[0m: finish the list before storing it, or store a copy\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Grow_List_Given_To_Any) {
  std::string program = R"(
    dialect:english;
    func grow(list *[]any) {
    }
    start() int {
      let row []any;
      let x any := row;
      grow(&row);
      print(x);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row was given away\n"
      "  --> swa_source:8:12\n"
      "   |\n"
      " 8 |       grow(&row);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it now belongs to what it was stored in\n"
      "   | \x1B[1;36mhelp\x1B[0m: finish the list before storing it, or store a copy\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Grow_List_Given_To_Assigned_Variable) {
  std::string program = R"(
    dialect:english;
    func grow(list *[]int) {
    }
    start() int {
      let row []int;
      let other []int;
      other := row;
      grow(&row);
      print(size(other));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row was given away\n"
      "  --> swa_source:9:12\n"
      "   |\n"
      " 9 |       grow(&row);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it now belongs to what it was stored in\n"
      "   | \x1B[1;36mhelp\x1B[0m: finish the list before storing it, or store a copy\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Grow_List_Given_To_Struct) {
  std::string program = R"(
    dialect:english;
    struct Box { items []int }
    func grow(list *[]int) {
    }
    start() int {
      let row []int;
      let box Box := Box{items: row};
      grow(&row);
      print(size(box.items));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row was given away\n"
      "  --> swa_source:9:12\n"
      "   |\n"
      " 9 |       grow(&row);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it now belongs to what it was stored in\n"
      "   | \x1B[1;36mhelp\x1B[0m: finish the list before storing it, or store a copy\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Grow_List_Given_To_Field) {
  std::string program = R"(
    dialect:english;
    struct Box { items []int }
    func grow(list *[]int) {
    }
    start() int {
      let row []int;
      let box Box;
      box.items := row;
      grow(&row);
      print(size(box.items));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row was given away\n"
      "  --> swa_source:10:12\n"
      "   |\n"
      " 10 |       grow(&row);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it now belongs to what it was stored in\n"
      "   | \x1B[1;36mhelp\x1B[0m: finish the list before storing it, or store a copy\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Grow_List_Given_To_Array) {
  std::string program = R"(
    dialect:english;
    func grow(list *[]int) {
    }
    start() int {
      let row []int;
      let rows [1][]int := [row];
      grow(&row);
      print(size(rows[0]));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row was given away\n"
      "  --> swa_source:8:12\n"
      "   |\n"
      " 8 |       grow(&row);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it now belongs to what it was stored in\n"
      "   | \x1B[1;36mhelp\x1B[0m: finish the list before storing it, or store a copy\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Grow_List_Given_To_Any_Parameter) {
  std::string program = R"(
    dialect:english;
    func show(x any) {
      print(x);
    }
    func grow(list *[]any) {
    }
    start() int {
      let row []any;
      show(row);
      grow(&row);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row was given away\n"
      "  --> swa_source:11:12\n"
      "   |\n"
      " 11 |       grow(&row);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it now belongs to what it was stored in\n"
      "   | \x1B[1;36mhelp\x1B[0m: finish the list before storing it, or store a copy\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_List_Stored_In_Itself) {
  std::string program = R"(
    dialect:english;
    func add(list *[]any, value any) {
    }
    start() int {
      let row []any;
      add(&row, row);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row was given away\n"
      "  --> swa_source:7:11\n"
      "   |\n"
      " 7 |       add(&row, row);\n"
      "   |           \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it now belongs to what it was stored in\n"
      "   | \x1B[1;36mhelp\x1B[0m: finish the list before storing it, or store a copy\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_List_Given_Twice) {
  std::string program = R"(
    dialect:english;
    start() int {
      let row []int;
      let first []int := row;
      let second []int := row;
      print(size(first), size(second));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row was given away\n"
      "  --> swa_source:6:27\n"
      "   |\n"
      " 6 |       let second []int := row;\n"
      "   |                           \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it now belongs to what it was stored in\n"
      "   | \x1B[1;36mhelp\x1B[0m: finish the list before storing it, or store a copy\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_List_Returned_Twice) {
  std::string program = R"(
    dialect:english;
    func both() ([]int, []int) {
      let row []int;
      return row, row;
    }
    start() int {
      let a []int, b []int := both();
      print(size(a), size(b));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row was given away\n"
      "  --> swa_source:5:19\n"
      "   |\n"
      " 5 |       return row, row;\n"
      "   |                   \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it now belongs to what it was stored in\n"
      "   | \x1B[1;36mhelp\x1B[0m: finish the list before storing it, or store a copy\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, List_Lent_To_Function_Can_Grow) {
  std::string program = R"(
    dialect:english;
    func count(list []int) int {
      return size(list);
    }
    func grow(list *[]int) {
    }
    start() int {
      let row []int;
      print(count(row));
      grow(&row);
      print(size(row));
      return 0;
    }
  )";

  assertSwaOutput(program, "00");
}

TEST_F(JITOutputTest, Given_Variable_With_New_List_Can_Grow) {
  std::string program = R"(
    dialect:english;
    func make() []int {
      let list []int;
      return list;
    }
    func grow(list *[]int) {
    }
    start() int {
      let row []int;
      let other []int := row;
      row := make();
      grow(&row);
      print(size(row), size(other));
      return 0;
    }
  )";

  assertSwaOutput(program, "0 0");
}

TEST_F(JITOutputTest, Error_List_Given_In_One_Branch) {
  std::string program = R"(
    dialect:english;
    func grow(list *[]int) {
    }
    start() int {
      let row []int;
      let other []int;
      if size(row) = 0 {
        other := row;
      }
      grow(&row);
      print(size(other));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row was given away\n"
      "  --> swa_source:11:12\n"
      "   |\n"
      " 11 |       grow(&row);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it now belongs to what it was stored in\n"
      "   | \x1B[1;36mhelp\x1B[0m: finish the list before storing it, or store a copy\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, List_Given_In_Branch_That_Returns) {
  std::string program = R"(
    dialect:english;
    func grow(list *[]int) {
    }
    func pick(early bool) []int {
      let row []int;
      if early {
        return row;
      }
      grow(&row);
      return row;
    }
    start() int {
      print(size(pick(true)), size(pick(false)));
      return 0;
    }
  )";

  assertSwaOutput(program, "0 0");
}

TEST_F(JITOutputTest, Error_List_Given_In_Loop) {
  std::string program = R"(
    dialect:english;
    start() int {
      let row []int;
      let other []int;
      let i int := 0;
      while i < 2 {
        other := row;
        i := i + 1;
      }
      print(size(other));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row would be given away twice\n"
      "  --> swa_source:8:18\n"
      "   |\n"
      " 8 |         other := row;\n"
      "   |                  \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m the loop can store the same list again\n"
      "   | \x1B[1;36mhelp\x1B[0m: declare the list inside the loop, to have a new one each time\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, List_Declared_In_Loop_Can_Be_Given) {
  std::string program = R"(
    dialect:english;
    func grow(list *[]int) {
    }
    start() int {
      let other []int;
      let i int := 0;
      while i < 2 {
        let row []int;
        grow(&row);
        other := row;
        i := i + 1;
      }
      print(size(other));
      return 0;
    }
  )";

  assertSwaOutput(program, "0");
}

TEST_F(JITOutputTest, List_Given_Before_Break) {
  std::string program = R"(
    dialect:english;
    start() int {
      let row []int;
      let other []int;
      while true {
        other := row;
        break;
      }
      print(size(other));
      return 0;
    }
  )";

  assertSwaOutput(program, "0");
}

TEST_F(JITOutputTest, Error_Grow_List_Given_Before_Break) {
  std::string program = R"(
    dialect:english;
    func grow(list *[]int) {
    }
    start() int {
      let row []int;
      let other []int;
      while true {
        other := row;
        break;
      }
      grow(&row);
      print(size(other));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row was given away\n"
      "  --> swa_source:12:12\n"
      "   |\n"
      " 12 |       grow(&row);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it now belongs to what it was stored in\n"
      "   | \x1B[1;36mhelp\x1B[0m: finish the list before storing it, or store a copy\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_List_Given_Before_Continue) {
  std::string program = R"(
    dialect:english;
    start() int {
      let row []int;
      let other []int;
      let i int := 0;
      while i < 2 {
        i := i + 1;
        if i = 1 {
          other := row;
          continue;
        }
      }
      print(size(other));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row would be given away twice\n"
      "  --> swa_source:10:20\n"
      "   |\n"
      " 10 |           other := row;\n"
      "   |                    \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m the loop can store the same list again\n"
      "   | \x1B[1;36mhelp\x1B[0m: declare the list inside the loop, to have a new one each time\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, List_Renewed_In_Loop_Can_Be_Given) {
  std::string program = R"(
    dialect:english;
    func make() []int {
      let list []int;
      return list;
    }
    func grow(list *[]int) {
    }
    start() int {
      let row []int;
      let other []int;
      let i int := 0;
      while i < 2 {
        row := make();
        grow(&row);
        other := row;
        i := i + 1;
      }
      print(size(other));
      return 0;
    }
  )";

  assertSwaOutput(program, "0");
}

TEST_F(JITOutputTest, List_Read_From_Any_Can_Be_Read) {
  std::string program = R"(
    dialect:english;
    start() int {
      let source []any;
      let x any := source;
      let row []any, err error := x;
      print(size(row), err);
      return 0;
    }
  )";

  assertSwaOutput(program, "0 no error");
}

TEST_F(JITOutputTest, Error_Grow_List_Read_From_Any) {
  std::string program = R"(
    dialect:english;
    func grow(list *[]any) {
    }
    start() int {
      let source []any;
      let x any := source;
      let row []any, err error := x;
      grow(&row);
      print(err);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row is borrowed\n"
      "  --> swa_source:9:12\n"
      "   |\n"
      " 9 |       grow(&row);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it was read from an Any, which still owns it\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change the list, make a copy of it first\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Store_List_Read_From_Any) {
  std::string program = R"(
    dialect:english;
    start() int {
      let source []any;
      let x any := source;
      let row []any;
      let err error;
      row, err := x;
      let y any := row;
      print(y, err);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row is borrowed\n"
      "  --> swa_source:9:20\n"
      "   |\n"
      " 9 |       let y any := row;\n"
      "   |                    \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it was read from an Any, which still owns it\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change the list, make a copy of it first\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_List_Read_From_Any_Grows_In_Next_Turn) {
  std::string program = R"(
    dialect:english;
    func grow(list *[]any) {
    }
    start() int {
      let source []any;
      let x any := source;
      let row []any;
      let i int := 0;
      while i < 2 {
        grow(&row);
        let err error;
        row, err := x;
        print(err);
        i := i + 1;
      }
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row is borrowed\n"
      "  --> swa_source:11:14\n"
      "   |\n"
      " 11 |         grow(&row);\n"
      "   |              \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it was read from an Any, which still owns it\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change the list, make a copy of it first\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Grow_Given_List) {
  std::string program = R"(
    dialecte:french;
    fonction agrandir(liste *[]entier) {
    }
    demarrer() entier {
      variable notes []entier;
      variable b []entier := notes;
      agrandir(&notes);
      afficher(taille(b));
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: la liste notes a été donnée\n"
      "  --> swa_source:8:16\n"
      "   |\n"
      " 8 |       agrandir(&notes);\n"
      "   |                \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m elle appartient maintenant à ce qui l'a reçue\n"
      "   | \x1B[1;36maide\x1B[0m: terminez la liste avant de la ranger, ou rangez une copie\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_List_Given_In_Loop) {
  std::string program = R"(
    dialecte:french;
    fonction agrandir(liste *[]entier) {
    }
    demarrer() entier {
      variable notes []entier;
      variable b []entier;
      variable i entier := 0;
      tantque i < 2 {
        b := notes;
        i := i + 1;
      }
      afficher(taille(b));
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: la liste notes serait donnée deux fois\n"
      "  --> swa_source:10:14\n"
      "   |\n"
      " 10 |         b := notes;\n"
      "   |              \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m la boucle peut ranger la même liste à nouveau\n"
      "   | \x1B[1;36maide\x1B[0m: déclarez la liste dans la boucle, pour en avoir une nouvelle à chaque tour\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Grow_List_Read_From_Any) {
  std::string program = R"(
    dialecte:french;
    fonction agrandir(liste *[]any) {
    }
    demarrer() entier {
      variable a []any;
      variable x any := a;
      variable b []any, err erreur := x;
      agrandir(&b);
      afficher(err);
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: la liste b est empruntée\n"
      "  --> swa_source:9:16\n"
      "   |\n"
      " 9 |       agrandir(&b);\n"
      "   |                \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m elle a été lue dans un any, qui la possède toujours\n"
      "   | \x1B[1;36maide\x1B[0m: pour changer la liste, faites-en d'abord une copie\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Slice_Accepts_Arrays_Of_Any_Size) {
  std::string program = R"(
    dialect:english;
    func sum(a []int) int {
      let total int := 0;
      let i int := 0;
      while i < size(a) {
        total := total + a[i];
        i := i + 1;
      }
      return total;
    }
    start() int {
      let few [2]int := [1, 2];
      let many [5]int := [1, 2, 3, 4, 5];
      print(sum(few), sum(many));
      return 0;
    }
  )";

  assertSwaOutput(program, "3 15");
}

TEST_F(JITOutputTest, Slice_Accepts_Array_Values) {
  std::string program = R"(
    dialect:english;
    func made() [2]int {
      return [50, 60];
    }
    func sum(a []int) int {
      let total int := 0;
      let i int := 0;
      while i < size(a) {
        total := total + a[i];
        i := i + 1;
      }
      return total;
    }
    start() int {
      let a [3]int := [1, 2, 3];
      print(sum([7, 8]), sum(a * a), sum(made()));
      return 0;
    }
  )";

  assertSwaOutput(program, "15 14 110");
}

TEST_F(JITOutputTest, Slice_Accepts_Matrix_Row) {
  std::string program = R"(
    dialect:english;
    func sum(a []int) int {
      let total int := 0;
      let i int := 0;
      while i < size(a) {
        total := total + a[i];
        i := i + 1;
      }
      return total;
    }
    start() int {
      let m [2][2]int := [[1, 2], [3, 4]];
      print(sum(m[1]));
      return 0;
    }
  )";

  assertSwaOutput(program, "7");
}

TEST_F(JITOutputTest, Slice_Of_Empty_Array) {
  std::string program = R"(
    dialect:english;
    func sum(a []int) int {
      let total int := 0;
      let i int := 0;
      while i < size(a) {
        total := total + a[i];
        i := i + 1;
      }
      return total;
    }
    start() int {
      let a [0]int;
      print(sum(a));
      return 0;
    }
  )";

  assertSwaOutput(program, "0");
}

TEST_F(JITOutputTest, Slice_Changes_The_Callers_Array) {
  std::string program = R"(
    dialect:english;
    func double(a []int) {
      let i int := 0;
      while i < size(a) {
        a[i] := a[i] * 2;
        i := i + 1;
      }
    }
    start() int {
      let a [3]int := [1, 2, 3];
      double(a);
      print(a);
      return 0;
    }
  )";

  assertSwaOutput(program, "[2, 4, 6]");
}

TEST_F(JITOutputTest, Slice_Passed_To_Another_Function) {
  std::string program = R"(
    dialect:english;
    func sum(a []int) int {
      let total int := 0;
      let i int := 0;
      while i < size(a) {
        total := total + a[i];
        i := i + 1;
      }
      return total;
    }
    func average(a []int) int {
      let share int, err error := ints::divide(sum(a), size(a));
      if err != zero {
        return 0;
      }
      return share;
    }
    start() int {
      print(average([10, 20, 30]));
      return 0;
    }
  )";

  assertSwaOutput(program, "20");
}

TEST_F(JITOutputTest, Slice_Of_Rows) {
  std::string program = R"(
    dialect:english;
    func corner(a [][2]int) int {
      return a[size(a) - 1][1];
    }
    start() int {
      print(corner([[1, 2], [3, 4], [5, 6]]));
      return 0;
    }
  )";

  assertSwaOutput(program, "6");
}

TEST_F(JITOutputTest, Slice_Of_Floats_And_Strings) {
  std::string program = R"(
    dialect:english;
    func last(a []float) float {
      return a[size(a) - 1];
    }
    func first(a []string) string {
      return a[0];
    }
    start() int {
      print(last([1.5, 2.5]), first(["Awa", "Moussa"]));
      return 0;
    }
  )";

  assertSwaOutput(program, "2.5 Awa");
}

TEST_F(JITOutputTest, Size_Of_Array) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [5]int;
      let m [2][3]int;
      print(size(a), size(m), size(m[0]), size([1, 2]));
      return 0;
    }
  )";

  assertSwaOutput(program, "5 2 3 2");
}

TEST_F(JITOutputTest, Error_Variable_Named_Size) {
  std::string program = R"(
    dialect:english;
    start() int {
      let size int := 5;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: Unexpected token: ```size```\n"
      "  --> swa_source:4:11\n"
      "   |\n"
      " 4 |       let size int := 5;\n"
      "   |           "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Size_In_French) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable a [5]entier;
      afficher(taille(a));
      retourner 0;
    }
  )";

  assertSwaOutput(program, "5");
}

TEST_F(JITOutputTest, Size_In_Wolof) {
  std::string program = R"(
    làkk:wolof;
    tàmbali() lëmm {
      dencukaay a [5]lëmm;
      wone(dayo(a));
      delloo 0;
    }
  )";

  assertSwaOutput(program, "5");
}

TEST_F(JITOutputTest, Error_Slice_Of_Another_Type) {
  std::string program = R"(
    dialect:english;
    func first(a []int) int {
      return a[0];
    }
    start() int {
      return first([1.5]);
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible argument type\n"
      "  --> swa_source:7:20\n"
      "   |\n"
      " 7 |       return first([1.5]);\n"
      "   |                    "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " Argument 1 of 'first' expects Slice[Int] but got Array[1 * Float]\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Slice_As_Global_Variable) {
  std::string program = R"(
    dialect:english;
    let a []int;
    start() int {
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Unsupported global variable\n"
      "  --> swa_source:3:5\n"
      "   |\n"
      " 3 |     let a []int;\n"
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
      " a global variable cannot be of type Slice[Int]\n"
      "   | \x1B[1;36mhelp\x1B[0m: give the array a size, for example [10]int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_Maths_On_Slice) {
  std::string program = R"(
    dialect:english;
    func f(a []int) int {
      print(size(a + 1));
      return 0;
    }
    start() int {
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Invalid Operation\n"
      "  --> swa_source:4:18\n"
      "   |\n"
      " 4 |       print(size(a + 1));\n"
      "   |                  "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " Operator '+' is not supported for type 'Slice[Int]'\n"
      "   | \x1B[1;36mhelp\x1B[0m: Array maths works on arrays of Int, Float "
      "or Byte.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Size_Of_Number) {
  std::string program = R"(
    dialect:english;
    start() int {
      return size(3);
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible argument type\n"
      "  --> swa_source:4:19\n"
      "   |\n"
      " 4 |       return size(3);\n"
      "   |                   "
      "\x1B[1;31m^\x1B[0m"
      " size works on arrays but got Int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Size_Without_Argument) {
  std::string program = R"(
    dialect:english;
    start() int {
      return size();
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: Expected expression but got )\n"
      "  --> swa_source:4:19\n"
      "   |\n"
      " 4 |       return size();\n"
      "   |                   "
      "\x1B[1;31m^\x1B[0m"
      "\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Function_Named_Size) {
  std::string program = R"(
    dialect:english;
    func size() {
    }
    start() int {
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: Unexpected token: ```size```\n"
      "  --> swa_source:3:10\n"
      "   |\n"
      " 3 |     func size() {\n"
      "   |          "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Slices_Of_Different_Types_Are_Incompatible) {
  std::string program = R"(
    dialect:english;
    start() int {
      let s []int;
      let t []string := s;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n"
      "  --> swa_source:5:25\n"
      "   |\n"
      " 5 |       let t []string := s;\n"
      "   |                         \x1B[1;31m^\x1B[0m "
      "Expected Slice[String] but got Slice[Int]\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Every_Kind_Of_List_With_A_Map) {
  const std::string program = R"swa(
    dialect:english;
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;

      let numbers []int;
      let prices []float;
      let letters []byte;
      let names []string;
      let values []any;
      let i int := 0;
      while i < 1000 {
        if ints::add(&numbers, i) != zero { return 1; }
        if floats::add(&prices, 1.5) != zero { return 1; }
        if bytes::add(&letters, 'a') != zero { return 1; }
        if string_lists::add(&names, "Awa") != zero { return 1; }
        if lists::add(&values, i) != zero { return 1; }
        i := i + 1;
      }

      let last int, err error := values[999];
      if err != zero { return 1; }
      print(numbers[999], prices[999], strings::code(letters[999]), names[999], last, size(ages));
      return 0;
    }
  )swa";

  assertSwaOutput(program, "999 1.5 97 Awa 999 1");
}
