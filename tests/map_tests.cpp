#include "support/cli_test.h"
#include "support/jit_output_test.h"

#include <cstdlib>
#include <filesystem>
#include <string>
#include <sys/wait.h>

TEST_F(JITOutputTest, Map_Starts_Empty) {
  std::string program = R"(
    dialect:english;
    start() int {
      let person map[string]any;
      print(size(person));
      return 0;
    }
  )";

  assertSwaOutput(program, "0");
}

TEST_F(JITOutputTest, Map_In_An_Any) {
  std::string program = R"(
    dialect:english;
    start() int {
      let person map[string]any;
      let value any := person;
      print(value);
      return 0;
    }
  )";

  assertSwaOutput(program, "{}");
}

TEST_F(JITOutputTest, Map_Read_From_An_Any) {
  std::string program = R"(
    dialect:english;
    start() int {
      let person map[string]any;
      let value any := person;
      let same map[string]any, err error := value;
      print(size(same), err);
      return 0;
    }
  )";

  assertSwaOutput(program, "0 no error");
}

TEST_F(JITOutputTest, Map_Read_From_An_Any_That_Holds_An_Int) {
  std::string program = R"(
    dialect:english;
    start() int {
      let value any := 36;
      let person map[string]any, err error := value;
      print(size(person), err);
      return 0;
    }
  )";

  assertSwaOutput(program, "0 the value is an int, not a map");
}

TEST_F(JITOutputTest, String_Read_From_An_Any_That_Holds_A_Map) {
  std::string program = R"(
    dialect:english;
    start() int {
      let person map[string]any;
      let value any := person;
      let name string, err error := value;
      print(err);
      return 0;
    }
  )";

  assertSwaOutput(program, "the value is a map, not a string");
}

TEST_F(JITOutputTest, List_Read_From_An_Any_That_Holds_A_Map) {
  std::string program = R"(
    dialect:english;
    start() int {
      let person map[string]any;
      let value any := person;
      let row []any, err error := value;
      print(size(row), err);
      return 0;
    }
  )";

  assertSwaOutput(program, "0 the value is a map, not a list");
}

TEST_F(JITOutputTest, Map_In_A_Struct) {
  std::string program = R"(
    dialect:english;
    struct Shop { name string, stock map[string]any }
    start() int {
      let shop Shop := Shop{name: "Dakar"};
      print(shop.name, size(shop.stock));
      return 0;
    }
  )";

  assertSwaOutput(program, "Dakar 0");
}

TEST_F(JITOutputTest, Map_As_Parameter) {
  std::string program = R"(
    dialect:english;
    func count(data map[string]any) int {
      return size(data);
    }
    start() int {
      let person map[string]any;
      print(count(person), count(person));
      return 0;
    }
  )";

  assertSwaOutput(program, "0 0");
}

TEST_F(JITOutputTest, Map_Returned) {
  std::string program = R"(
    dialect:english;
    func parse() map[string]any {
      let person map[string]any;
      return person;
    }
    start() int {
      let person map[string]any := parse();
      print(size(person));
      return 0;
    }
  )";

  assertSwaOutput(program, "0");
}

TEST_F(JITOutputTest, Map_Returned_With_An_Error) {
  std::string program = R"(
    dialect:english;
    func parse() (map[string]any, error) {
      let person map[string]any;
      return person, zero;
    }
    start() int {
      let person map[string]any, err error := parse();
      print(size(person), err);
      return 0;
    }
  )";

  assertSwaOutput(program, "0 no error");
}

TEST_F(JITOutputTest, Map_In_An_Array_Of_Any) {
  std::string program = R"(
    dialect:english;
    start() int {
      let person map[string]any;
      let row [2]any := [person, 7];
      print(row);
      return 0;
    }
  )";

  assertSwaOutput(program, "[{}, 7]");
}

TEST_F(JITOutputTest, Array_Of_Maps) {
  std::string program = R"(
    dialect:english;
    start() int {
      let people [2]map[string]any;
      print(size(people), size(people[1]));
      return 0;
    }
  )";

  assertSwaOutput(program, "2 0");
}

TEST_F(JITOutputTest, Slice_Of_Maps) {
  std::string program = R"(
    dialect:english;
    start() int {
      let people []map[string]any;
      print(size(people));
      return 0;
    }
  )";

  assertSwaOutput(program, "0");
}

TEST_F(JITOutputTest, Map_Assigned) {
  std::string program = R"(
    dialect:english;
    func empty() map[string]any {
      let m map[string]any;
      return m;
    }
    start() int {
      let person map[string]any;
      let other map[string]any;
      other := person;
      print(size(other));
      person := empty();
      print(size(person));
      return 0;
    }
  )";

  assertSwaOutput(program, "00");
}

TEST_F(JITOutputTest, Map_Pointer_As_Parameter) {
  std::string program = R"(
    dialect:english;
    func grow(data *map[string]any) {
    }
    start() int {
      let person map[string]any;
      grow(&person);
      grow(&person);
      print(size(person));
      return 0;
    }
  )";

  assertSwaOutput(program, "0");
}

TEST_F(JITOutputTest, Any_With_A_Map_Is_Not_Zero) {
  std::string program = R"(
    dialect:english;
    start() int {
      let person map[string]any;
      let value any := person;
      print(value = zero, value != zero);
      return 0;
    }
  )";

  assertSwaOutput(program, "false true");
}

TEST_F(JITOutputTest, Print_Map_With_Keys) {
  std::string program = R"(
    dialect:english;
    struct Pair { key string, value any }
    struct Parts { data *Pair, count int }
    dep "c" {
      func memmove(data *map[string]any, same *map[string]any, bytes int) *Parts;
    }
    start() int {
      let person map[string]any;
      let pairs [3]Pair := [Pair{key: "name", value: "Awa"}, Pair{key: "age", value: 36}, Pair{key: "tall", value: true}];
      let parts *Parts := memmove(&person, &person, 0);
      parts.data := &pairs[0];
      parts.count := 3;
      print(size(person));
      let value any := person;
      print("", value);
      return 0;
    }
  )";

  assertSwaOutput(program,
                  "3 {\"name\": \"Awa\", \"age\": 36, \"tall\": true}");
}

TEST_F(JITOutputTest, Print_Map_In_A_Map) {
  std::string program = R"(
    dialect:english;
    struct Pair { key string, value any }
    struct Parts { data *Pair, count int }
    dep "c" {
      func memmove(data *map[string]any, same *map[string]any, bytes int) *Parts;
    }
    start() int {
      let inner map[string]any;
      let inner_pairs [1]Pair := [Pair{key: "city", value: "Dakar"}];
      let parts *Parts := memmove(&inner, &inner, 0);
      parts.data := &inner_pairs[0];
      parts.count := 1;
      let empty map[string]any;
      let row [2]any := [1, zero];
      let list []any, err error := lists::copy(row);
      let pairs [3]Pair := [Pair{key: "home", value: inner}, Pair{key: "none", value: empty}, Pair{key: "row", value: list}];
      let outer map[string]any;
      parts := memmove(&outer, &outer, 0);
      parts.data := &pairs[0];
      parts.count := 3;
      let value any := outer;
      let same map[string]any, wrong error := value;
      print(value, size(same), err, wrong);
      return 0;
    }
  )";

  assertSwaOutput(program, "{\"home\": {\"city\": \"Dakar\"}, \"none\": {}, "
                           "\"row\": [1, zero]} 3 no error no error");
}

TEST_F(JITOutputTest, Map_Of_Int_To_Int) {
  std::string program = R"(
    dialect:english;
    start() int {
      let squares map[int]int;
      print(size(squares));
      return 0;
    }
  )";

  assertSwaOutput(program, "0");
}

TEST_F(JITOutputTest, Map_Of_Int64_To_Int64) {
  std::string program = R"(
    dialect:english;
    start() int {
      let squares map[int64]int64;
      print(size(squares));
      return 0;
    }
  )";

  assertSwaOutput(program, "0");
}

TEST_F(JITOutputTest, Error_Map_Of_Int_Instead_Of_Int64) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[string]int;
      let big map[string]int64 := ages;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n"
      "  --> swa_source:5:35\n"
      "   |\n"
      " 5 |       let big map[string]int64 := ages;\n"
      "   |                                   "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " Expected Map[String, Int64] but got Map[String, Int]\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Map_Key_Types) {
  std::string program = R"(
    dialect:english;
    start() int {
      let names map[string]int;
      let squares map[int]int;
      let letters map[byte]int;
      let answers map[bool]int;
      print(size(names), size(squares), size(letters), size(answers));
      return 0;
    }
  )";

  assertSwaOutput(program, "0 0 0 0");
}

TEST_F(JITOutputTest, Map_Value_Types) {
  std::string program = R"(
    dialect:english;
    struct Person { name string, age int }
    start() int {
      let a map[int]string;
      let b map[int]bool;
      let c map[int]byte;
      let d map[int]float;
      let e map[int]any;
      let f map[int]error;
      let g map[int]Person;
      let h map[int]*int;
      print(size(a), size(b), size(c), size(d), size(e), size(f), size(g), size(h));
      return 0;
    }
  )";

  assertSwaOutput(program, "0 0 0 0 0 0 0 0");
}

TEST_F(JITOutputTest, Map_Of_Lists) {
  std::string program = R"(
    dialect:english;
    start() int {
      let marks map[string][]int;
      let grid map[string][3]int;
      print(size(marks), size(grid));
      return 0;
    }
  )";

  assertSwaOutput(program, "0 0");
}

TEST_F(JITOutputTest, Map_Of_Maps) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[string]map[string]int;
      print(size(ages));
      return 0;
    }
  )";

  assertSwaOutput(program, "0");
}

TEST_F(JITOutputTest, Map_Of_Structs_In_The_Same_Struct) {
  std::string program = R"(
    dialect:english;
    struct Node { name string, children map[string]Node }
    start() int {
      let root Node := Node{name: "root"};
      print(root.name, size(root.children));
      return 0;
    }
  )";

  assertSwaOutput(program, "root 0");
}

TEST_F(JITOutputTest, Map_Of_Int_Values_As_Parameter) {
  std::string program = R"(
    dialect:english;
    func count(ages map[string]int) int {
      return size(ages);
    }
    start() int {
      let ages map[string]int;
      print(count(ages));
      return 0;
    }
  )";

  assertSwaOutput(program, "0");
}

TEST_F(JITOutputTest, Map_Of_Int_Keys_Returned_With_An_Error) {
  std::string program = R"(
    dialect:english;
    func make() (map[int]int, error) {
      let squares map[int]int;
      return squares, zero;
    }
    start() int {
      let squares map[int]int, err error := make();
      print(size(squares), err);
      return 0;
    }
  )";

  assertSwaOutput(program, "0 no error");
}

TEST_F(JITOutputTest, Error_Map_With_Another_Type_Of_Value) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[string]int;
      let prices map[string]float := ages;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n"
      "  --> swa_source:5:38\n"
      "   |\n"
      " 5 |       let prices map[string]float := ages;\n"
      "   |                                      "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " Expected Map[String, Float] but got Map[String, Int]\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Map_With_Another_Type_Of_Key) {
  std::string program = R"(
    dialect:english;
    func show(squares map[int]int) {
    }
    start() int {
      let ages map[string]int;
      show(ages);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible argument type\n"
      "  --> swa_source:7:12\n"
      "   |\n"
      " 7 |       show(ages);\n"
      "   |            "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " Argument 1 of 'show' expects Map[Int, Int] but got Map[String, Int]\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Map_With_Another_Type_Of_Value) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable ages map[chaine]entier;
      variable prix map[chaine][]decimal := ages;
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: type incompatible\n"
      "  --> swa_source:5:45\n"
      "   |\n"
      " 5 |       variable prix map[chaine][]decimal := ages;\n"
      "   |                                             "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " map[chaine, tableau[decimal]] est attendu, mais on trouve map[chaine, "
      "entier]\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Map_Of_Int_Values_In_Any) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[string]int;
      let value any := ages;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Any cannot hold this value\n"
      "  --> swa_source:5:24\n"
      "   |\n"
      " 5 |       let value any := ages;\n"
      "   |                        "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " a value of type Map[String, Int] cannot go into Any\n"
      "   | \x1B[1;36mhelp\x1B[0m: Any holds a bool, a byte, an int, an int64, a float, "
      "a string, zero, a slice of Any or a map[string]any\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Map_Of_Int_Values_In_Any) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable ages map[chaine]entier;
      variable valeur any := ages;
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: any ne peut pas contenir cette valeur\n"
      "  --> swa_source:5:30\n"
      "   |\n"
      " 5 |       variable valeur any := ages;\n"
      "   |                              "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " une valeur de type map[chaine, entier] n'entre pas dans any\n"
      "   | \x1B[1;36maide\x1B[0m: any contient un booleen, un octet, un "
      "entier, un entier64, un decimal, une chaine, zero, un tableau de "
      "any ou une map[chaine]any\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Map_With_Float_Keys) {
  std::string program = R"(
    dialect:english;
    start() int {
      let names map[float]string;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: unsupported type of key\n"
      "  --> swa_source:4:21\n"
      "   |\n"
      " 4 |       let names map[float]string;\n"
      "   |                     "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " a key cannot be of type Float\n"
      "   | \x1B[1;36mhelp\x1B[0m: a key can be a string, an int, an int64, a "
      "byte or a bool\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Map_With_Float_Keys) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable noms map[decimal]chaine;
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur\x1B[0m: type de clé impossible\n"
      "  --> swa_source:4:25\n"
      "   |\n"
      " 4 |       variable noms map[decimal]chaine;\n"
      "   |                         "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " une clé ne peut pas être de type decimal\n"
      "   | \x1B[1;36maide\x1B[0m: une clé peut être de type chaine, entier, "
      "entier64, octet ou booleen\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Map_With_Any_Keys) {
  std::string program = R"(
    dialect:english;
    start() int {
      let names map[any]string;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: unsupported type of key\n"
      "  --> swa_source:4:21\n"
      "   |\n"
      " 4 |       let names map[any]string;\n"
      "   |                     "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " a key cannot be of type Any\n"
      "   | \x1B[1;36mhelp\x1B[0m: a key can be a string, an int, an int64, a "
      "byte or a bool\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Map_With_Error_Keys) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[error]int;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: unsupported type of key\n"
      "  --> swa_source:4:20\n"
      "   |\n"
      " 4 |       let ages map[error]int;\n"
      "   |                    "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " a key cannot be of type Error\n"
      "   | \x1B[1;36mhelp\x1B[0m: a key can be a string, an int, an int64, a "
      "byte or a bool\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Map_With_List_Keys) {
  std::string program = R"(
    dialect:english;
    start() int {
      let names map[[]int]string;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: unsupported type of key\n"
      "  --> swa_source:4:21\n"
      "   |\n"
      " 4 |       let names map[[]int]string;\n"
      "   |                     "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " a key cannot be of type Slice[Int]\n"
      "   | \x1B[1;36mhelp\x1B[0m: a key can be a string, an int, an int64, a "
      "byte or a bool\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Map_With_Array_Keys) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[[2]int]int;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: unsupported type of key\n"
      "  --> swa_source:4:20\n"
      "   |\n"
      " 4 |       let ages map[[2]int]int;\n"
      "   |                    "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " a key cannot be of type Array[2 * Int]\n"
      "   | \x1B[1;36mhelp\x1B[0m: a key can be a string, an int, an int64, a "
      "byte or a bool\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Map_With_Map_Keys) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[map[int]int]int;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: unsupported type of key\n"
      "  --> swa_source:4:20\n"
      "   |\n"
      " 4 |       let ages map[map[int]int]int;\n"
      "   |                    "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " a key cannot be of type Map[Int, Int]\n"
      "   | \x1B[1;36mhelp\x1B[0m: a key can be a string, an int, an int64, a "
      "byte or a bool\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Map_With_Pointer_Keys) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[*int]int;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: unsupported type of key\n"
      "  --> swa_source:4:20\n"
      "   |\n"
      " 4 |       let ages map[*int]int;\n"
      "   |                    "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " a key cannot be of type Pointer[Int]\n"
      "   | \x1B[1;36mhelp\x1B[0m: a key can be a string, an int, an int64, a "
      "byte or a bool\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Map_With_Struct_Keys) {
  std::string program = R"(
    dialect:english;
    struct Person { name string }
    start() int {
      let ages map[Person]int;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: unsupported type of key\n"
      "  --> swa_source:5:20\n"
      "   |\n"
      " 5 |       let ages map[Person]int;\n"
      "   |                    "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " a key cannot be of type Struct Person\n"
      "   | \x1B[1;36mhelp\x1B[0m: a key can be a string, an int, an int64, a "
      "byte or a bool\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Map_Without_Types) {
  std::string program = R"(
    dialect:english;
    start() int {
      let person map;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: incomplete map type\n"
      "  --> swa_source:4:18\n"
      "   |\n"
      " 4 |       let person map;\n"
      "   |                  "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " the types of the keys and values are missing\n"
      "   | \x1B[1;36mhelp\x1B[0m: write them, such as map[string]float\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Map_Without_Types) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable noms map;
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur\x1B[0m: type de map incomplet\n"
      "  --> swa_source:4:21\n"
      "   |\n"
      " 4 |       variable noms map;\n"
      "   |                     "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " il manque le type des clés et celui des valeurs\n"
      "   | \x1B[1;36maide\x1B[0m: écrivez-les, comme map[chaine]decimal\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Grow_Given_Map_Of_Int_Values) {
  std::string program = R"(
    dialect:english;
    func grow(ages *map[string]int) {
    }
    start() int {
      let ages map[string]int;
      let other map[string]int := ages;
      grow(&ages);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The map ages was given away\n"
      "  --> swa_source:8:12\n"
      "   |\n"
      " 8 |       grow(&ages);\n"
      "   |            "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " it now belongs to what it was stored in\n"
      "   | \x1B[1;36mhelp\x1B[0m: finish the map before storing it, or store "
      "a copy\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Print_Map_Of_Int_Values) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[string]int;
      print(ages);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Unsupported print argument\n"
      "  --> swa_source:5:13\n"
      "   |\n"
      " 5 |       print(ages);\n"
      "   |             "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " Cannot print a value of type Map[String, Int]\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Map_As_A_Name) {
  std::string program = R"(
    dialect:english;
    start() int {
      let map int := 1;
      print(map);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: map cannot be a name\n"
      "  --> swa_source:4:11\n"
      "   |\n"
      " 4 |       let map int := 1;\n"
      "   |           "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " it is a word of the language\n"
      "   | \x1B[1;36mhelp\x1B[0m: choose another name\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Map_As_A_Name) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable map entier := 1;
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur\x1B[0m: map ne peut pas être un nom\n"
      "  --> swa_source:4:16\n"
      "   |\n"
      " 4 |       variable map entier := 1;\n"
      "   |                "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " c'est un mot du langage\n"
      "   | \x1B[1;36maide\x1B[0m: choisissez un autre nom\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Global_Map) {
  std::string program = R"(
    dialect:english;
    let person map[string]any;
    start() int {
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Unsupported global variable\n"
      "  --> swa_source:3:5\n"
      "   |\n"
      " 3 |     let person map[string]any;\n"
      "   |     "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " a global variable cannot be a map\n"
      "   | \x1B[1;36mhelp\x1B[0m: declare the map in a function, and pass it "
      "to the functions that use it\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Global_Map) {
  std::string program = R"(
    dialecte:french;
    variable personne map[chaine]any;
    demarrer() entier {
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: variable globale impossible\n"
      "  --> swa_source:3:5\n"
      "   |\n"
      " 3 |     variable personne map[chaine]any;\n"
      "   |     "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " une variable globale ne peut pas être une map\n"
      "   | \x1B[1;36maide\x1B[0m: déclarez la map dans une fonction, et "
      "passez-la aux fonctions qui l'utilisent\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Grow_Map_Given_To_Any) {
  std::string program = R"(
    dialect:english;
    func grow(data *map[string]any) {
    }
    start() int {
      let person map[string]any;
      let value any := person;
      grow(&person);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The map person was given away\n"
      "  --> swa_source:8:12\n"
      "   |\n"
      " 8 |       grow(&person);\n"
      "   |            "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " it now belongs to what it was stored in\n"
      "   | \x1B[1;36mhelp\x1B[0m: finish the map before storing it, or store "
      "a copy\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Grow_Map_Given_To_Variable) {
  std::string program = R"(
    dialect:english;
    func grow(data *map[string]any) {
    }
    start() int {
      let person map[string]any;
      let other map[string]any := person;
      grow(&person);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The map person was given away\n"
      "  --> swa_source:8:12\n"
      "   |\n"
      " 8 |       grow(&person);\n"
      "   |            "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " it now belongs to what it was stored in\n"
      "   | \x1B[1;36mhelp\x1B[0m: finish the map before storing it, or store "
      "a copy\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Grow_Map_Given_To_Any) {
  std::string program = R"(
    dialecte:french;
    fonction grandir(donnees *map[chaine]any) {
    }
    demarrer() entier {
      variable personne map[chaine]any;
      variable valeur any := personne;
      grandir(&personne);
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: la map personne a été donnée\n"
      "  --> swa_source:8:15\n"
      "   |\n"
      " 8 |       grandir(&personne);\n"
      "   |               "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " elle appartient maintenant à ce qui l'a reçue\n"
      "   | \x1B[1;36maide\x1B[0m: terminez la map avant de la ranger, ou "
      "rangez une copie\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Map_Given_In_Loop) {
  std::string program = R"(
    dialect:english;
    start() int {
      let person map[string]any;
      let i int := 0;
      while i < 2 {
        let value any := person;
        i := i + 1;
      }
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The map person would be given away "
      "twice\n"
      "  --> swa_source:7:26\n"
      "   |\n"
      " 7 |         let value any := person;\n"
      "   |                          "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " the loop can store the same map again\n"
      "   | \x1B[1;36mhelp\x1B[0m: declare the map inside the loop, to have a "
      "new one each time\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Map_Given_In_Loop) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable personne map[chaine]any;
      variable i entier := 0;
      tantque i < 2 {
        variable valeur any := personne;
        i := i + 1;
      }
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: la map personne serait donnée deux "
      "fois\n"
      "  --> swa_source:7:32\n"
      "   |\n"
      " 7 |         variable valeur any := personne;\n"
      "   |                                "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " la boucle peut ranger la même map à nouveau\n"
      "   | \x1B[1;36maide\x1B[0m: déclarez la map dans la boucle, pour en "
      "avoir une nouvelle à chaque tour\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Grow_Map_Read_From_Any) {
  std::string program = R"(
    dialect:english;
    func grow(data *map[string]any) {
    }
    start() int {
      let person map[string]any;
      let value any := person;
      let same map[string]any, err error := value;
      if err = zero {
        grow(&same);
      }
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The map same is borrowed\n"
      "  --> swa_source:10:14\n"
      "   |\n"
      " 10 |         grow(&same);\n"
      "   |              "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " it was read from an Any, which still owns it\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change the map, make a copy of it first\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Grow_Map_Read_From_Any) {
  std::string program = R"(
    dialecte:french;
    fonction grandir(donnees *map[chaine]any) {
    }
    demarrer() entier {
      variable personne map[chaine]any;
      variable valeur any := personne;
      variable copie map[chaine]any, err erreur := valeur;
      si err = zero {
        grandir(&copie);
      }
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: la map copie est empruntée\n"
      "  --> swa_source:10:17\n"
      "   |\n"
      " 10 |         grandir(&copie);\n"
      "   |                 "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " elle a été lue dans un any, qui la possède toujours\n"
      "   | \x1B[1;36maide\x1B[0m: pour changer la map, faites-en d'abord une "
      "copie\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Grow_Map_Parameter) {
  std::string program = R"(
    dialect:english;
    func grow(data *map[string]any) {
    }
    func fill(data map[string]any) {
      grow(&data);
    }
    start() int {
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The map data is borrowed\n"
      "  --> swa_source:6:12\n"
      "   |\n"
      " 6 |       grow(&data);\n"
      "   |            "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " a map parameter can only be read, measured or passed to a function\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change the map itself, take a pointer to "
      "it as parameter\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Grow_Map_Parameter) {
  std::string program = R"(
    dialecte:french;
    fonction grandir(donnees *map[chaine]any) {
    }
    fonction remplir(donnees map[chaine]any) {
      grandir(&donnees);
    }
    demarrer() entier {
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: la map donnees est empruntée\n"
      "  --> swa_source:6:15\n"
      "   |\n"
      " 6 |       grandir(&donnees);\n"
      "   |               "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " un tel paramètre peut seulement être lu, mesuré ou passé à une "
      "fonction\n"
      "   | \x1B[1;36maide\x1B[0m: pour changer la map elle-même, prenez un "
      "pointeur en paramètre\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Return_Map_Parameter) {
  std::string program = R"(
    dialect:english;
    func f(data map[string]any) map[string]any {
      return data;
    }
    start() int {
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The map data is borrowed\n"
      "  --> swa_source:4:14\n"
      "   |\n"
      " 4 |       return data;\n"
      "   |              "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " a map parameter can only be read, measured or passed to a function\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change the map itself, take a pointer to "
      "it as parameter\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Compare_Maps) {
  std::string program = R"(
    dialect:english;
    start() int {
      let person map[string]any;
      let other map[string]any;
      if person = other {
        print("same");
      }
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Invalid Comparison\n"
      "  --> swa_source:6:10\n"
      "   |\n"
      " 6 |       if person = other {\n"
      "   |          "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " The '=' operator is not supported for type 'Map[String, Any]'\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Print_Map) {
  std::string program = R"(
    dialect:english;
    start() int {
      let person map[string]any;
      print(person);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Unsupported print argument\n"
      "  --> swa_source:5:13\n"
      "   |\n"
      " 5 |       print(person);\n"
      "   |             "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " Cannot print a value of type Map[String, Any]\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Formatted_Print_Of_A_Map) {
  std::string program = R"(
    dialect:english;
    start() int {
      let person map[string]any;
      print_f("%d", person);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Unsupported print_f argument\n"
      "  --> swa_source:5:21\n"
      "   |\n"
      " 5 |       print_f(\"%d\", person);\n"
      "   |                     "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " Cannot format a value of type Map[String, Any]\n"
      "   | \x1B[1;36mhelp\x1B[0m: Use print_f with one element.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_List_Instead_Of_Map) {
  std::string program = R"(
    dialect:english;
    func show(data map[string]any) {
    }
    start() int {
      let row []any;
      show(row);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible argument type\n"
      "  --> swa_source:7:12\n"
      "   |\n"
      " 7 |       show(row);\n"
      "   |            "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " Argument 1 of 'show' expects Map[String, Any] but got Slice[Any]\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Map_Read_From_Any_Without_Error) {
  std::string program = R"(
    dialect:english;
    start() int {
      let person map[string]any;
      let value any := person;
      let same map[string]any := value;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Reading a value from Any can fail\n"
      "  --> swa_source:6:34\n"
      "   |\n"
      " 6 |       let same map[string]any := value;\n"
      "   |                                  "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " this may not be of type Map[String, Any]\n"
      "   | \x1B[1;36mhelp\x1B[0m: write a second variable for the error, such "
      "as: let value int, err error := x;\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Int_Instead_Of_Map) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable personne map[chaine]any := 3;
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: type incompatible\n"
      "  --> swa_source:4:43\n"
      "   |\n"
      " 4 |       variable personne map[chaine]any := 3;\n"
      "   |                                           "
      "\x1B[1;31m^\x1B[0m"
      " map[chaine, any] est attendu, mais on trouve entier\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Constant_Map) {
  std::string program = R"(
    dialect:english;
    start() int {
      const person map[string]any := zero;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Unsupported constant\n"
      "  --> swa_source:4:20\n"
      "   |\n"
      " 4 |       const person map[string]any := zero;\n"
      "   |                    "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " a constant cannot be of type Map[String, Any]\n"
      "\n"
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n"
      "  --> swa_source:4:38\n"
      "   |\n"
      " 4 |       const person map[string]any := zero;\n"
      "   |                                      "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " Expected Map[String, Any] but got Pointer[Void]\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Map_In_A_Dep_Function) {
  std::string program = R"(
    dialect:english;
    dep "c" {
      func f(m map[string]any) int;
    }
    start() int {
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Unsupported type in a dep function\n"
      "  --> swa_source:4:16\n"
      "   |\n"
      " 4 |       func f(m map[string]any) int;\n"
      "   |                "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " a C function cannot take a Map[String, Any]\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(CliTest, Maps_In_A_Debug_Build) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    struct Pair { key string, value any }
    struct Parts { data *Pair, count int }
    dep "c" {
      func memmove(data *map[string]any, same *map[string]any, bytes int) *Parts;
    }
    start() int {
      let inner map[string]any;
      let inner_pairs [1]Pair := [Pair{key: "city", value: "Dakar"}];
      let parts *Parts := memmove(&inner, &inner, 0);
      parts.data := &inner_pairs[0];
      parts.count := 1;
      let empty map[string]any;
      let row [2]any := [1, zero];
      let list []any, err error := lists::copy(row);
      let pairs [3]Pair := [Pair{key: "home", value: inner}, Pair{key: "none", value: empty}, Pair{key: "row", value: list}];
      let outer map[string]any;
      parts := memmove(&outer, &outer, 0);
      parts.data := &pairs[0];
      parts.count := 3;
      let value any := outer;
      let same map[string]any, wrong error := value;
      print(value, size(same), err, wrong);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt")), 0);
  EXPECT_EQ(readFile("out.txt"),
            "{\"home\": {\"city\": \"Dakar\"}, \"none\": {}, \"row\": "
            "[1, zero]} 3 no error no error");
}

TEST_F(CliTest, Maps_In_A_Release_Build) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    struct Pair { key string, value any }
    struct Parts { data *Pair, count int }
    dep "c" {
      func memmove(data *map[string]any, same *map[string]any, bytes int) *Parts;
    }
    start() int {
      let inner map[string]any;
      let inner_pairs [1]Pair := [Pair{key: "city", value: "Dakar"}];
      let parts *Parts := memmove(&inner, &inner, 0);
      parts.data := &inner_pairs[0];
      parts.count := 1;
      let empty map[string]any;
      let row [2]any := [1, zero];
      let list []any, err error := lists::copy(row);
      let pairs [3]Pair := [Pair{key: "home", value: inner}, Pair{key: "none", value: empty}, Pair{key: "row", value: list}];
      let outer map[string]any;
      parts := memmove(&outer, &outer, 0);
      parts.data := &pairs[0];
      parts.count := 3;
      let value any := outer;
      let same map[string]any, wrong error := value;
      print(value, size(same), err, wrong);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--release"}, out, err), 0)
      << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt")), 0);
  EXPECT_EQ(readFile("out.txt"),
            "{\"home\": {\"city\": \"Dakar\"}, \"none\": {}, \"row\": "
            "[1, zero]} 3 no error no error");
}
