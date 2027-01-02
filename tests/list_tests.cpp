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

  assertSanitizedOutput(program, "ok");
}

TEST_F(JITOutputTest, List_Parameter_Can_Be_Used) {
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

  assertSanitizedOutput(program, "6");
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

  assertSanitizedOutput(program, "0");
}

TEST_F(JITOutputTest, Error_Address_Of_A_List_Parameter) {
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
      "\x1B[1;31mtype check error\x1B[0m: The function cannot change the list s\n"
      "  --> swa_source:6:12\n"
      "   |\n"
      " 6 |       grow(&s);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it belongs to the caller\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change it, take a pointer as parameter: s *[]int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Returned_List_Parameter_Is_A_Copy) {
  std::string program = R"(
    dialect:english;
    func same(s []int) []int {
      return s;
    }
    start() int {
      let a []int;
      if ints::add(&a, 7) != zero { return 1; }
      let b []int := same(a);
      b[0] := 9;
      print(a[0], b[0]);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "7 9");
}

TEST_F(JITOutputTest, Returned_List_Parameter_With_Error) {
  std::string program = R"(
    dialect:english;
    func same(s []int) ([]int, error) {
      return s, zero;
    }
    start() int {
      let a []int;
      if ints::add(&a, 7) != zero { return 1; }
      let b []int, err error := same(a);
      b[0] := 9;
      print(a[0], b[0], err);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "7 9 no error");
}

TEST_F(JITOutputTest, Copied_List_Parameter) {
  std::string program = R"(
    dialect:english;
    func f(s []int) int {
      let t []int := s;
      t[0] := 9;
      return t[0];
    }
    start() int {
      let a []int;
      if ints::add(&a, 7) != zero { return 1; }
      print(f(a), a[0]);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "9 7");
}

TEST_F(JITOutputTest, Copied_List_Parameter_With_The_Same_Name) {
  std::string program = R"(
    dialect:english;
    func f(s []int) int {
      let s []int := s;
      if ints::add(&s, 8) != zero { return 0; }
      return size(s);
    }
    start() int {
      let a []int;
      if ints::add(&a, 7) != zero { return 1; }
      print(f(a), size(a));
      return 0;
    }
  )";

  assertSanitizedOutput(program, "2 1");
}

TEST_F(JITOutputTest, Assigned_List_Parameter) {
  std::string program = R"(
    dialect:english;
    func f(s []int) int {
      let t []int;
      t := s;
      t[0] := 9;
      return t[0];
    }
    start() int {
      let a []int;
      if ints::add(&a, 7) != zero { return 1; }
      print(f(a), a[0]);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "9 7");
}

TEST_F(JITOutputTest, List_Parameter_In_A_Struct) {
  std::string program = R"(
    dialect:english;
    struct List { items []int }
    func f(s []int) int {
      let list List := List{items: s};
      list.items[0] := 9;
      return list.items[0];
    }
    start() int {
      let a []int;
      if ints::add(&a, 7) != zero { return 1; }
      print(f(a), a[0]);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "9 7");
}

TEST_F(JITOutputTest, List_Parameter_In_An_Array) {
  std::string program = R"(
    dialect:english;
    func f(s []int) int {
      let all [1][]int := [s];
      all[0][0] := 9;
      return all[0][0];
    }
    start() int {
      let a []int;
      if ints::add(&a, 7) != zero { return 1; }
      print(f(a), a[0]);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "9 7");
}

TEST_F(JITOutputTest, French_Error_Address_Of_A_List_Parameter) {
  std::string program = R"(
    dialecte:french;
    fonction grandir(liste *[]entier) {
    }
    fonction f(s []entier) {
      grandir(&s);
    }
    demarrer() entier {
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: la fonction ne peut pas changer la liste s\n"
      "  --> swa_source:6:15\n"
      "   |\n"
      " 6 |       grandir(&s);\n"
      "   |               \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m elle appartient à l'appelant\n"
      "   | \x1B[1;36maide\x1B[0m: pour la changer, prenez un pointeur en paramètre : s *[]entier\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Stored_List_Can_Be_Read) {
  std::string program = R"(
    dialect:english;
    start() int {
      let row []int;
      let other []int := row;
      print(size(row), size(other));
      return 0;
    }
  )";

  assertSanitizedOutput(program, "0 0");
}

TEST_F(JITOutputTest, List_Grows_After_It_Is_Copied) {
  std::string program = R"(
    dialect:english;
    start() int {
      let row []int;
      let other []int := row;
      if ints::add(&row, 7) != zero { return 1; }
      print(size(row), size(other));
      return 0;
    }
  )";

  assertSanitizedOutput(program, "1 0");
}

TEST_F(JITOutputTest, List_Grows_After_It_Is_Stored_In_An_Any) {
  std::string program = R"(
    dialect:english;
    start() int {
      let row []any;
      if lists::add(&row, 1) != zero { return 1; }
      let x any := row;
      if lists::add(&row, 2) != zero { return 1; }
      print(x, size(row));
      return 0;
    }
  )";

  assertSanitizedOutput(program, "[1] 2");
}

TEST_F(JITOutputTest, List_Grows_After_It_Is_Assigned) {
  std::string program = R"(
    dialect:english;
    start() int {
      let row []int;
      let other []int;
      other := row;
      if ints::add(&row, 7) != zero { return 1; }
      print(size(row), size(other));
      return 0;
    }
  )";

  assertSanitizedOutput(program, "1 0");
}

TEST_F(JITOutputTest, List_Grows_After_It_Is_Stored_In_A_Struct) {
  std::string program = R"(
    dialect:english;
    struct Box { items []int }
    start() int {
      let row []int;
      let box Box := Box{items: row};
      if ints::add(&row, 7) != zero { return 1; }
      print(size(row), size(box.items));
      return 0;
    }
  )";

  assertSanitizedOutput(program, "1 0");
}

TEST_F(JITOutputTest, List_Grows_After_It_Is_Stored_In_A_Field) {
  std::string program = R"(
    dialect:english;
    struct Box { items []int }
    start() int {
      let row []int;
      let box Box;
      box.items := row;
      if ints::add(&row, 7) != zero { return 1; }
      print(size(row), size(box.items));
      return 0;
    }
  )";

  assertSanitizedOutput(program, "1 0");
}

TEST_F(JITOutputTest, List_Grows_After_It_Is_Stored_In_An_Array) {
  std::string program = R"(
    dialect:english;
    start() int {
      let row []int;
      let rows [1][]int := [row];
      if ints::add(&row, 7) != zero { return 1; }
      print(size(row), size(rows[0]));
      return 0;
    }
  )";

  assertSanitizedOutput(program, "1 0");
}

TEST_F(JITOutputTest, List_Grows_After_It_Is_Passed_As_Any) {
  std::string program = R"(
    dialect:english;
    func show(x any) {
      print(x, "");
    }
    start() int {
      let row []any;
      if lists::add(&row, 1) != zero { return 1; }
      show(row);
      if lists::add(&row, 2) != zero { return 1; }
      print(size(row));
      return 0;
    }
  )";

  assertSanitizedOutput(program, "[1] 2");
}

TEST_F(JITOutputTest, List_Stored_In_Itself) {
  std::string program = R"(
    dialect:english;
    start() int {
      let row []any;
      if lists::add(&row, 1) != zero { return 1; }
      if lists::add(&row, row) != zero { return 1; }
      let x any := row;
      print(x);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "[1, [1]]");
}

TEST_F(JITOutputTest, List_Copied_Twice) {
  std::string program = R"(
    dialect:english;
    start() int {
      let row []int;
      if ints::add(&row, 7) != zero { return 1; }
      let first []int := row;
      let second []int := row;
      first[0] := 8;
      second[0] := 9;
      print(row[0], first[0], second[0]);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "7 8 9");
}

TEST_F(JITOutputTest, List_Returned_Twice) {
  std::string program = R"(
    dialect:english;
    func both() ([]int, []int) {
      let row []int;
      let err error := ints::add(&row, 7);
      if err != zero { io::die(string(err)); }
      return row, row;
    }
    start() int {
      let a []int, b []int := both();
      a[0] := 8;
      print(a[0], b[0]);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "8 7");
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

  assertSanitizedOutput(program, "00");
}

TEST_F(JITOutputTest, Stored_Variable_With_New_List_Can_Grow) {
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

  assertSanitizedOutput(program, "0 0");
}

TEST_F(JITOutputTest, List_Grows_After_It_Is_Copied_In_One_Branch) {
  std::string program = R"(
    dialect:english;
    start() int {
      let row []int;
      let other []int;
      if size(row) = 0 {
        other := row;
      }
      if ints::add(&row, 7) != zero { return 1; }
      print(size(row), size(other));
      return 0;
    }
  )";

  assertSanitizedOutput(program, "1 0");
}

TEST_F(JITOutputTest, List_Stored_In_Branch_That_Returns) {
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

  assertSanitizedOutput(program, "0 0");
}

TEST_F(JITOutputTest, List_Copied_In_A_Loop) {
  std::string program = R"(
    dialect:english;
    start() int {
      let row []int;
      let other []int;
      let i int := 0;
      while i < 2 {
        other := row;
        if ints::add(&row, i) != zero { return 1; }
        i := i + 1;
      }
      print(size(row), size(other));
      return 0;
    }
  )";

  assertSanitizedOutput(program, "2 1");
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

  assertSanitizedOutput(program, "0");
}

TEST_F(JITOutputTest, List_Stored_Before_Break) {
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

  assertSanitizedOutput(program, "0");
}

TEST_F(JITOutputTest, List_Grows_After_It_Is_Copied_Before_Break) {
  std::string program = R"(
    dialect:english;
    start() int {
      let row []int;
      let other []int;
      while true {
        other := row;
        break;
      }
      if ints::add(&row, 7) != zero { return 1; }
      print(size(row), size(other));
      return 0;
    }
  )";

  assertSanitizedOutput(program, "1 0");
}

TEST_F(JITOutputTest, List_Copied_Before_Continue) {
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
        if ints::add(&row, 7) != zero { return 1; }
      }
      print(size(row), size(other));
      return 0;
    }
  )";

  assertSanitizedOutput(program, "1 0");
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

  assertSanitizedOutput(program, "0");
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

  assertSanitizedOutput(program, "0 no error");
}

TEST_F(JITOutputTest, List_Read_From_Any_Grows) {
  std::string program = R"(
    dialect:english;
    start() int {
      let source []any;
      if lists::add(&source, 1) != zero { return 1; }
      let x any := source;
      let row []any, err error := x;
      if lists::add(&row, 2) != zero { return 1; }
      print(x, size(row), err);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "[1] 2 no error");
}

TEST_F(JITOutputTest, List_Read_From_Any_Is_Stored) {
  std::string program = R"(
    dialect:english;
    start() int {
      let source []any;
      if lists::add(&source, 1) != zero { return 1; }
      let x any := source;
      let row []any;
      let err error;
      row, err := x;
      if lists::add(&row, 2) != zero { return 1; }
      let y any := row;
      print(y, x, err);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "[1, 2] [1] no error");
}

TEST_F(JITOutputTest, List_Read_From_Any_Grows_In_The_Next_Turn) {
  std::string program = R"(
    dialect:english;
    start() int {
      let source []any;
      if lists::add(&source, 1) != zero { return 1; }
      let x any := source;
      let row []any;
      let i int := 0;
      while i < 2 {
        if lists::add(&row, 2) != zero { return 1; }
        print(size(row), "");
        let err error;
        row, err := x;
        print(err, "");
        i := i + 1;
      }
      return 0;
    }
  )";

  assertSwaOutput(program, "1 no error 2 no error ");
}

TEST_F(JITOutputTest, French_List_Grows_After_It_Is_Copied) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable notes []entier;
      variable b []entier := notes;
      si ints::add(&notes, 7) != zero { retourner 1; }
      afficher(taille(notes), taille(b));
      retourner 0;
    }
  )";

  assertSanitizedOutput(program, "1 0");
}

TEST_F(JITOutputTest, French_List_Copied_In_A_Loop) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable notes []entier;
      variable b []entier;
      variable i entier := 0;
      tantque i < 2 {
        b := notes;
        si ints::add(&notes, i) != zero { retourner 1; }
        i := i + 1;
      }
      afficher(taille(notes), taille(b));
      retourner 0;
    }
  )";

  assertSanitizedOutput(program, "2 1");
}

TEST_F(JITOutputTest, French_List_Read_From_Any_Grows) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable a []any;
      si lists::add(&a, 1) != zero { retourner 1; }
      variable x any := a;
      variable b []any, err erreur := x;
      si err != zero { retourner 1; }
      si lists::add(&b, 2) != zero { retourner 1; }
      afficher(x, taille(b));
      retourner 0;
    }
  )";

  assertSanitizedOutput(program, "[1] 2");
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

  assertSanitizedOutput(program, "3 15");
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

  assertSanitizedOutput(program, "15 14 110");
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

  assertSanitizedOutput(program, "7");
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

  assertSanitizedOutput(program, "0");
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

  assertSanitizedOutput(program, "[2, 4, 6]");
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

  assertSanitizedOutput(program, "20");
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

  assertSanitizedOutput(program, "6");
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

  assertSanitizedOutput(program, "2.5 Awa");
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

  assertSanitizedOutput(program, "5 2 3 2");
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

  assertSanitizedOutput(program, "5");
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

  assertSanitizedOutput(program, "5");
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

  assertSanitizedOutput(program, "999 1.5 97 Awa 999 1");
}

TEST_F(JITOutputTest, Pointer_Taken_Before_A_List_Is_Stored) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a []int;
      if ints::add(&a, 1) != zero { return 1; }
      let p *[]int := &a;
      let b []int := a;
      ints::release(p);
      print(size(a), b[0]);
      ints::release(&b);
      return 0;
    }
  )";

  assertSanitizedOutput(program, "0 1");
}

TEST_F(JITOutputTest, Error_Address_Of_A_List_Of_Any_Parameter) {
  std::string program = R"(
    dialect:english;
    func grow(items *[]any) {
    }
    func f(items []any) {
      grow(&items);
    }
    start() int {
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The function cannot change the list items\n"
      "  --> swa_source:6:12\n"
      "   |\n"
      " 6 |       grow(&items);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it belongs to the caller\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change it, take a pointer as parameter: items *[]any\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}
