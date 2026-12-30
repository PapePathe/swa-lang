#include "support/cli_test.h"
#include "support/jit_output_test.h"

#include <cstdlib>
#include <filesystem>
#include <string>
#include <sys/wait.h>

TEST_F(JITOutputTest, Map_Write_Then_Read) {
  std::string program = R"(
    dialect:english;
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

TEST_F(JITOutputTest, Map_Read_A_Missing_Key) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      let age int, err error := ages["Moussa"];
      print(age, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "0 the map does not have this key");
}

TEST_F(JITOutputTest, Map_Read_From_An_Empty_Map) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[string]int;
      let age int, err error := ages["Awa"];
      print(age, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "0 the map does not have this key");
}

TEST_F(JITOutputTest, Map_Write_A_Key_Twice) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      ages["Awa"] := 37;
      let age int, err error := ages["Awa"];
      print(age, err, size(ages));
      return 0;
    }
  )";

  assertSwaOutput(program, "37 no error 1");
}

TEST_F(JITOutputTest, Map_Missing_Text_Is_Empty) {
  std::string program = R"(
    dialect:english;
    start() int {
      let names map[int]string;
      let name string, err error := names[1];
      print("[", name, "]", err);
      return 0;
    }
  )";

  assertSwaOutput(program, "[  ] the map does not have this key");
}

TEST_F(JITOutputTest, Map_Read_Into_Existing_Variables) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      let age int;
      let err error;
      age, err := ages["Awa"];
      print(age, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "36 no error");
}

TEST_F(JITOutputTest, Map_Count_Words) {
  std::string program = R"(
    dialect:english;
    start() int {
      let words [5]string := ["a", "b", "a", "c", "a"];
      let counts map[string]int;
      let i int := 0;
      while i < size(words) {
        let count int, err error := counts[words[i]];
        if err != zero {
          count := 0;
        }
        counts[words[i]] := count + 1;
        i := i + 1;
      }
      let count int, err error := counts["a"];
      print(count, err, size(counts));
      return 0;
    }
  )";

  assertSwaOutput(program, "3 no error 3");
}

TEST_F(JITOutputTest, Map_Keeps_Many_Keys) {
  std::string program = R"(
    dialect:english;
    start() int {
      let squares map[int]int;
      let i int := 0;
      while i < 1000 {
        squares[i] := i * i;
        i := i + 1;
      }
      let square int, err error := squares[999];
      print(square, err, size(squares));
      return 0;
    }
  )";

  assertSwaOutput(program, "998001 no error 1000");
}

TEST_F(JITOutputTest, Map_With_Int64_Keys) {
  std::string program = R"(
    dialect:english;
    start() int {
      let names map[int64]string;
      names[5000000000] := "big";
      names[705032704] := "small";
      let name string, err error := names[5000000000];
      print(name, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "big no error");
}

TEST_F(JITOutputTest, Map_With_Byte_Keys) {
  std::string program = R"(
    dialect:english;
    start() int {
      let codes map[byte]int;
      codes['a'] := 1;
      let code int, err error := codes['a'];
      print(code, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "1 no error");
}

TEST_F(JITOutputTest, Map_With_Bool_Keys) {
  std::string program = R"(
    dialect:english;
    start() int {
      let names map[bool]string;
      names[true] := "yes";
      names[false] := "no";
      let name string, err error := names[1 = 2];
      print(name, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "no no error");
}

TEST_F(JITOutputTest, Map_With_Struct_Values) {
  std::string program = R"(
    dialect:english;
    struct Person {
      name string,
      age int,
    }
    start() int {
      let people map[int]Person;
      people[7] := Person{name: "Awa", age: 36};
      let person Person, err error := people[7];
      print(person.name, person.age, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "Awa 36 no error");
}

TEST_F(JITOutputTest, Map_With_Array_Values) {
  std::string program = R"(
    dialect:english;
    start() int {
      let rows map[int][2]int;
      rows[1] := [5, 6];
      let row [2]int, err error := rows[1];
      print(row, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "[5, 6] no error");
}

TEST_F(JITOutputTest, Map_With_List_Values) {
  std::string program = R"(
    dialect:english;
    start() int {
      let row []int;
      if ints::add(&row, 5) != zero {
        return 1;
      }
      let rows map[string][]int;
      rows["a"] := row;
      let found []int, err error := rows["a"];
      print(found[0], size(found), err);
      return 0;
    }
  )";

  assertSwaOutput(program, "5 1 no error");
}

TEST_F(JITOutputTest, Map_With_Map_Values) {
  std::string program = R"(
    dialect:english;
    start() int {
      let row map[string]int;
      row["b"] := 7;
      let table map[string]map[string]int;
      table["a"] := row;
      let found map[string]int, err error := table["a"];
      let value int, missing error := found["b"];
      print(value, err, missing);
      return 0;
    }
  )";

  assertSwaOutput(program, "7 no error no error");
}

TEST_F(JITOutputTest, Map_Of_Any_Read_As_An_Int) {
  std::string program = R"(
    dialect:english;
    start() int {
      let person map[string]any;
      person["age"] := 36;
      let age int, err error := person["age"];
      print(age, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "36 no error");
}

TEST_F(JITOutputTest, Map_Of_Any_Read_As_Another_Type) {
  std::string program = R"(
    dialect:english;
    start() int {
      let person map[string]any;
      person["name"] := "Awa";
      let age int, err error := person["name"];
      print(age, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "0 the value is a string, not an int");
}

TEST_F(JITOutputTest, Map_Of_Any_Read_A_Missing_Key) {
  std::string program = R"(
    dialect:english;
    start() int {
      let person map[string]any;
      let age int, err error := person["age"];
      print(age, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "0 the map does not have this key");
}

TEST_F(JITOutputTest, Map_Of_Any_Read_As_Any) {
  std::string program = R"(
    dialect:english;
    start() int {
      let person map[string]any;
      person["name"] := "Awa";
      let value any, err error := person["name"];
      let name string, wrong error := value;
      print(name, err, wrong);
      return 0;
    }
  )";

  assertSwaOutput(program, "Awa no error no error");
}

TEST_F(JITOutputTest, Map_Of_Any_Printed) {
  std::string program = R"(
    dialect:english;
    start() int {
      let person map[string]any;
      person["name"] := "Awa";
      person["age"] := 36;
      let all any := person;
      print(all);
      return 0;
    }
  )";

  assertSwaOutput(program, "{\"name\": \"Awa\", \"age\": 36}");
}

TEST_F(JITOutputTest, Map_Parameter_Read) {
  std::string program = R"(
    dialect:english;
    func age_of(ages map[string]int, name string) int {
      let age int, err error := ages[name];
      if err != zero {
        return -1;
      }
      return age;
    }
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      print(age_of(ages, "Awa"), age_of(ages, "Moussa"));
      return 0;
    }
  )";

  assertSwaOutput(program, "36 -1");
}

TEST_F(JITOutputTest, Map_Pointer_Read_And_Written) {
  std::string program = R"(
    dialect:english;
    func birthday(ages *map[string]int, name string) error {
      let age int, err error := ages[name];
      if err != zero {
        return err;
      }
      ages[name] := age + 1;
      return zero;
    }
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      print(birthday(&ages, "Awa"), birthday(&ages, "Moussa"));
      let age int, err error := ages["Awa"];
      print(age, err);
      return 0;
    }
  )";

  assertSwaOutput(program,
                  "no error the map does not have this key37 no error");
}

TEST_F(JITOutputTest, Map_Field_Written) {
  std::string program = R"(
    dialect:english;
    struct School {
      ages map[string]int,
    }
    start() int {
      let school School;
      school.ages["Awa"] := 36;
      let age int, err error := school.ages["Awa"];
      print(age, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "36 no error");
}

TEST_F(JITOutputTest, Map_In_An_Array_Written) {
  std::string program = R"(
    dialect:english;
    start() int {
      let maps_of_ages [2]map[string]int;
      maps_of_ages[1]["Awa"] := 36;
      let age int, err error := maps_of_ages[1]["Awa"];
      print(age, err, size(maps_of_ages[0]));
      return 0;
    }
  )";

  assertSwaOutput(program, "36 no error 0");
}

TEST_F(JITOutputTest, Map_Returned_Then_Read) {
  std::string program = R"(
    dialect:english;
    func ages() map[string]int {
      let result map[string]int;
      result["Awa"] := 36;
      return result;
    }
    start() int {
      let age int, err error := ages()["Awa"];
      print(age, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "36 no error");
}

TEST_F(JITOutputTest, Map_Write_From_Several_Results) {
  std::string program = R"(
    dialect:english;
    func read() (int, error) {
      return 36, zero;
    }
    start() int {
      let ages map[string]int;
      let err error;
      ages["Awa"], err := read();
      let age int, missing error := ages["Awa"];
      print(age, err, missing);
      return 0;
    }
  )";

  assertSwaOutput(program, "36 no error no error");
}

TEST_F(JITOutputTest, Map_With_A_Struct_Named_Shape) {
  std::string program = R"(
    dialect:english;
    struct Shape {
      sides int,
    }
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      let shape Shape := Shape{sides: 3};
      let age int, err error := ages["Awa"];
      print(shape.sides, age, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "3 36 no error");
}

TEST_F(JITOutputTest, Error_Map_Read_Into_One_Variable) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      let age int := ages["Awa"];
      print(age);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Reading a key of a map can fail\n"
      "  --> swa_source:6:26\n"
      "   |\n"
      " 6 |       let age int := ages[\"Awa\"];\n"
      "   |                          "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " the map may not have this key\n"
      "   | \x1B[1;36mhelp\x1B[0m: read it into two variables first, such as: "
      "let value int, err error := m[key];\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Map_Read_Into_One_Variable) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable ages map[chaine]entier;
      ages["Awa"] := 36;
      variable age entier := ages["Awa"];
      afficher(age);
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: lire une clé dans une map peut "
      "échouer\n"
      "  --> swa_source:6:34\n"
      "   |\n"
      " 6 |       variable age entier := ages[\"Awa\"];\n"
      "   |                                  "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " la map n'a peut-être pas cette clé\n"
      "   | \x1B[1;36maide\x1B[0m: lisez-la d'abord dans deux variables, comme "
      ": variable valeur entier, err erreur := m[cle];\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Print_A_Map_Read) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      print(ages["Awa"]);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Reading a key of a map can fail\n"
      "  --> swa_source:6:17\n"
      "   |\n"
      " 6 |       print(ages[\"Awa\"]);\n"
      "   |                 "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " the map may not have this key\n"
      "   | \x1B[1;36mhelp\x1B[0m: read it into two variables first, such as: "
      "let value int, err error := m[key];\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Field_Of_A_Map_Read) {
  std::string program = R"(
    dialect:english;
    struct Person {
      name string,
      age int,
    }
    start() int {
      let people map[int]Person;
      print(people[1].age);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Reading a key of a map can fail\n"
      "  --> swa_source:9:19\n"
      "   |\n"
      " 9 |       print(people[1].age);\n"
      "   |                   "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " the map may not have this key\n"
      "   | \x1B[1;36mhelp\x1B[0m: read it into two variables first, such as: "
      "let value int, err error := m[key];\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Write_A_Field_In_A_Map) {
  std::string program = R"(
    dialect:english;
    struct Person {
      name string,
      age int,
    }
    start() int {
      let people map[int]Person;
      people[1].age := 36;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Reading a key of a map can fail\n"
      "  --> swa_source:9:13\n"
      "   |\n"
      " 9 |       people[1].age := 36;\n"
      "   |             "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " the map may not have this key\n"
      "   | \x1B[1;36mhelp\x1B[0m: read it into two variables first, such as: "
      "let value int, err error := m[key];\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Write_In_A_Map_In_A_Map) {
  std::string program = R"(
    dialect:english;
    start() int {
      let table map[string]map[string]int;
      table["a"]["b"] := 1;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Reading a key of a map can fail\n"
      "  --> swa_source:5:12\n"
      "   |\n"
      " 5 |       table[\"a\"][\"b\"] := 1;\n"
      "   |            "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " the map may not have this key\n"
      "   | \x1B[1;36mhelp\x1B[0m: read it into two variables first, such as: "
      "let value int, err error := m[key];\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Address_Of_A_Map_Read) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      let age *int := &ages["Awa"];
      print(age = zero);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Reading a key of a map can fail\n"
      "  --> swa_source:6:28\n"
      "   |\n"
      " 6 |       let age *int := &ages[\"Awa\"];\n"
      "   |                            "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " the map may not have this key\n"
      "   | \x1B[1;36mhelp\x1B[0m: read it into two variables first, such as: "
      "let value int, err error := m[key];\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Map_Read_Without_Checking) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      let age int, err error := ages["Awa"];
      print(age);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The error err is never checked\n"
      "  --> swa_source:6:20\n"
      "   |\n"
      " 6 |       let age int, err error := ages[\"Awa\"];\n"
      "   |                    "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " a failure would go unnoticed\n"
      "   | \x1B[1;36mhelp\x1B[0m: check it, such as: if err != zero { ... }\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Map_Write_With_Another_Key_Type) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[string]int;
      ages[1] := 36;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n"
      "  --> swa_source:5:12\n"
      "   |\n"
      " 5 |       ages[1] := 36;\n"
      "   |            "
      "\x1B[1;31m^\x1B[0m"
      " Expected String but got Int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Map_Read_With_Another_Key_Type) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      let age int, err error := ages[1];
      print(age, err);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n"
      "  --> swa_source:6:38\n"
      "   |\n"
      " 6 |       let age int, err error := ages[1];\n"
      "   |                                      "
      "\x1B[1;31m^\x1B[0m"
      " Expected String but got Int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Map_Write_With_Another_Value_Type) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[string]int;
      ages["Awa"] := "old";
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n"
      "  --> swa_source:5:22\n"
      "   |\n"
      " 5 |       ages[\"Awa\"] := \"old\";\n"
      "   |                      "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " Expected Int but got String\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Map_Read_With_Another_Value_Type) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      let age string, err error := ages["Awa"];
      print(age, err);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n"
      "  --> swa_source:6:11\n"
      "   |\n"
      " 6 |       let age string, err error := ages[\"Awa\"];\n"
      "   |           "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " Expected String but got Int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Map_Read_Into_Three_Variables) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      let age int, other int, err error := ages["Awa"];
      print(age, other, err);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Wrong number of values\n"
      "  --> swa_source:6:48\n"
      "   |\n"
      " 6 |       let age int, other int, err error := ages[\"Awa\"];\n"
      "   |                                                "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " Expected 3 values but got 2: (Int, Error)\n"
      "   | \x1B[1;36mhelp\x1B[0m: Write one variable for each value, "
      "separated by commas.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Write_In_A_Map_Parameter) {
  std::string program = R"(
    dialect:english;
    func birthday(ages map[string]int) {
      ages["Awa"] := 37;
    }
    start() int {
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The map ages is borrowed\n"
      "  --> swa_source:4:7\n"
      "   |\n"
      " 4 |       ages[\"Awa\"] := 37;\n"
      "   |       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " a map parameter can only be read, measured or passed to a function\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change the map itself, take a pointer to "
      "it as parameter\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Write_In_A_Returned_Map) {
  std::string program = R"(
    dialect:english;
    func ages() map[string]int {
      let result map[string]int;
      return result;
    }
    start() int {
      ages()["Awa"] := 36;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Cannot assign to this expression\n"
      "  --> swa_source:8:7\n"
      "   |\n"
      " 8 |       ages()[\"Awa\"] := 36;\n"
      "   |       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " only variables and array elements can be assigned\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Write_In_A_Given_Map) {
  std::string program = R"(
    dialect:english;
    start() int {
      let person map[string]any;
      let value any := person;
      person["name"] := "Awa";
      print(value);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The map person was given away\n"
      "  --> swa_source:6:7\n"
      "   |\n"
      " 6 |       person[\"name\"] := \"Awa\";\n"
      "   |       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " it now belongs to what it was stored in\n"
      "   | \x1B[1;36mhelp\x1B[0m: finish the map before storing it, or store "
      "a copy\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Write_A_Map_In_Itself) {
  std::string program = R"(
    dialect:english;
    start() int {
      let person map[string]any;
      person["me"] := person;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The map person was given away\n"
      "  --> swa_source:5:7\n"
      "   |\n"
      " 5 |       person[\"me\"] := person;\n"
      "   |       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " it now belongs to what it was stored in\n"
      "   | \x1B[1;36mhelp\x1B[0m: finish the map before storing it, or store "
      "a copy\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Write_In_A_Map_Read_From_An_Any) {
  std::string program = R"(
    dialect:english;
    start() int {
      let person map[string]any;
      let value any := person;
      let found map[string]any, err error := value;
      print(err);
      found["name"] := "Awa";
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The map found is borrowed\n"
      "  --> swa_source:8:7\n"
      "   |\n"
      " 8 |       found[\"name\"] := \"Awa\";\n"
      "   |       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " it was read from an Any, which still owns it\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change the map, make a copy of it first\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Write_In_A_Map_Read_From_A_Map) {
  std::string program = R"(
    dialect:english;
    start() int {
      let table map[string]map[string]int;
      let row map[string]int, err error := table["a"];
      print(err);
      row["b"] := 1;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The map row is borrowed\n"
      "  --> swa_source:7:7\n"
      "   |\n"
      " 7 |       row[\"b\"] := 1;\n"
      "   |       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " it was read from a map, which still owns it\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change the map, make a copy of it first\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Grow_A_List_Read_From_A_Map) {
  std::string program = R"(
    dialect:english;
    start() int {
      let rows map[string][]int;
      let row []int, err error := rows["a"];
      print(err);
      if ints::add(&row, 1) != zero {
        return 1;
      }
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row is borrowed\n"
      "  --> swa_source:7:20\n"
      "   |\n"
      " 7 |       if ints::add(&row, 1) != zero {\n"
      "   |                    "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " it was read from a map, which still owns it\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change the list, make a copy of it "
      "first\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Grow_A_List_Read_From_A_Map) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable lignes map[chaine][]entier;
      variable ligne []entier, err erreur := lignes["a"];
      afficher(err);
      si ints::add(&ligne, 1) != zero {
        retourner 1;
      }
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: la liste ligne est empruntée\n"
      "  --> swa_source:7:20\n"
      "   |\n"
      " 7 |       si ints::add(&ligne, 1) != zero {\n"
      "   |                    "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " elle a été lue dans une map, qui la possède toujours\n"
      "   | \x1B[1;36maide\x1B[0m: pour changer la liste, faites-en d'abord "
      "une copie\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Write_The_Same_List_In_A_Loop) {
  std::string program = R"(
    dialect:english;
    start() int {
      let row []int;
      let rows map[int][]int;
      let i int := 0;
      while i < 2 {
        rows[i] := row;
        i := i + 1;
      }
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row would be given away "
      "twice\n"
      "  --> swa_source:8:20\n"
      "   |\n"
      " 8 |         rows[i] := row;\n"
      "   |                    "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " the loop can store the same list again\n"
      "   | \x1B[1;36mhelp\x1B[0m: declare the list inside the loop, to have a "
      "new one each time\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(CliTest, Map_Access_In_A_Debug_Build) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      let age int, err error := ages["Awa"];
      print(age, err);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--debug"}, out, err), 0)
      << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "36 no error");
}

TEST_F(CliTest, Map_Access_In_A_Release_Build) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      let age int, err error := ages["Awa"];
      print(age, err);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--release"}, out, err), 0)
      << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "36 no error");
}

TEST_F(CliTest, Map_Access_With_A_Module_Named_Maps) {
  writeSource("maps.swa", R"swa(
    dialect:english;
    func level() int {
      return 3;
    }
  )swa");
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      let age int, err error := ages["Awa"];
      print(maps::level(), age, err);
      return 0;
    }
  )swa");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 0) << err;
  EXPECT_EQ(out, "3 36 no error");
}

TEST_F(CliTest, Map_Access_With_A_Module_Named_Strings) {
  writeSource("strings.swa", R"swa(
    dialect:english;
    func width() int {
      return 3;
    }
  )swa");
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      let age int, err error := ages["Awa"];
      print(strings::width(), age, err);
      return 0;
    }
  )swa");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 0) << err;
  EXPECT_EQ(out, "3 36 no error");
}

TEST_F(CliTest, Map_Too_Big_Stops_The_Program) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let rows map[int][268435456]byte;
      let row [268435456]byte;
      rows[1] := row;
      print("after");
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "");
  EXPECT_EQ(readFile("err.txt"), "the map is too big\n");
}
