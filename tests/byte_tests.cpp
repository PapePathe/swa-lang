#include "support/jit_output_test.h"

#include <string>

TEST_F(JITOutputTest, Print_F_Byte_Array) {
  std::string program = R"(
    dialect:english;
    dep "c" {
      func strcpy(to *byte, from string) *byte;
    }
    start() int {
      let name [20]byte;
      strcpy(name, "Awa");
      print_f("hello %s, %d", name, 7);
      return 0;
    }
  )";

  assertSwaOutput(program, "hello Awa, 7");
}

TEST_F(JITOutputTest, Print_F_Global_Byte_Array) {
  std::string program = R"(
    dialect:english;
    dep "c" {
      func strcpy(to *byte, from string) *byte;
    }
    let name [20]byte;
    start() int {
      strcpy(name, "Awa");
      print_f("hello %s", name);
      return 0;
    }
  )";

  assertSwaOutput(program, "hello Awa");
}

TEST_F(JITOutputTest, Print_F_Row_Of_Byte_Matrix) {
  std::string program = R"(
    dialect:english;
    dep "c" {
      func strcpy(to *byte, from string) *byte;
    }
    start() int {
      let names [2][20]byte;
      strcpy(names[0], "Awa");
      strcpy(names[1], "Moussa");
      print_f("%s and %s", names[0], names[1]);
      return 0;
    }
  )";

  assertSwaOutput(program, "Awa and Moussa");
}

TEST_F(JITOutputTest, Byte_Literal) {
  std::string program = R"(
    dialect:english;
    start() int {
      let letter byte := 'a';
      print(letter);
      return 0;
    }
  )";

  assertSwaOutput(program, "97");
}

TEST_F(JITOutputTest, Byte_Literal_Escapes) {
  std::string program = R"(
    dialect:english;
    start() int {
      print('\n', '\t', '\r', '\\', '\'', '\"', '\0');
      return 0;
    }
  )";

  assertSwaOutput(program, "10 9 13 92 39 34 0");
}

TEST_F(JITOutputTest, Byte_Literal_Quotes_And_Spaces) {
  std::string program = R"(
    dialect:english;
    start() int {
      print('"', ' ', ';');
      return 0;
    }
  )";

  assertSwaOutput(program, "34 32 59");
}

TEST_F(JITOutputTest, Byte_Literal_Compared_With_A_Letter) {
  std::string program = R"(
    dialect:english;
    start() int {
      print(strings::letter("a,b", 1) = ',', 'a' < 'b', 'a' != 'a');
      return 0;
    }
  )";

  assertSwaOutput(program, "true true false");
}

TEST_F(JITOutputTest, Byte_Literal_In_Maths) {
  std::string program = R"(
    dialect:english;
    func upper(letter byte) byte {
      return letter - ' ';
    }
    start() int {
      print_f("%c %d", upper('q'), strings::code('z') + 1);
      return 0;
    }
  )";

  assertSwaOutput(program, "Q 123");
}

TEST_F(JITOutputTest, Byte_Literal_In_A_Struct) {
  std::string program = R"(
    dialect:english;
    struct Key { name byte, count int }
    start() int {
      let key Key := Key{name: 'k', count: 2};
      print(key.name, key.count);
      return 0;
    }
  )";

  assertSwaOutput(program, "107 2");
}

TEST_F(JITOutputTest, Byte_Literal_In_A_Changing_Text) {
  std::string program = R"(
    dialect:english;
    start() int {
      let word [4]byte := ['A', 'w', 'a', '\0'];
      word[0] := 'E';
      print_f("%s", word);
      return 0;
    }
  )";

  assertSwaOutput(program, "Ewa");
}

TEST_F(JITOutputTest, Byte_Global) {
  std::string program = R"(
    dialect:english;
    let last byte := 'z';
    let letters [2]byte := ['a', 'b'];
    start() int {
      print(last, letters);
      return 0;
    }
  )";

  assertSwaOutput(program, "122 [97, 98]");
}

TEST_F(JITOutputTest, Constant_Byte) {
  std::string program = R"(
    dialect:english;
    const COMMA byte := ',';
    const AFTER byte := COMMA + '\n';
    const MARKS [2]byte := [COMMA, ';'];
    start() int {
      print(COMMA, AFTER, MARKS);
      return 0;
    }
  )";

  assertSwaOutput(program, "44 54 [44, 59]");
}

TEST_F(JITOutputTest, Print_Byte_Above_127) {
  std::string program = R"(
    dialect:english;
    start() int {
      print(strings::letter("é", 0), strings::from_code(255));
      return 0;
    }
  )";

  assertSwaOutput(program, "195 255");
}

TEST_F(JITOutputTest, Print_Array_Of_Bytes) {
  std::string program = R"(
    dialect:english;
    start() int {
      let empty [2]byte;
      let grid [2][2]byte := [['a', 'b'], ['c', 'd']];
      print(empty, grid);
      return 0;
    }
  )";

  assertSwaOutput(program, "[0, 0] [[97, 98], [99, 100]]");
}

TEST_F(JITOutputTest, Single_Quote_In_A_String) {
  std::string program = R"(
    dialect:english;
    start() int {
      print("it's");
      return 0;
    }
  )";

  assertSwaOutput(program, "it's");
}

TEST_F(JITOutputTest, Byte_Literal_From_French) {
  std::string program = R"(
    dialecte:french;
    constante VIRGULE octet := ',';
    demarrer() entier {
      afficher(VIRGULE);
      retourner 0;
    }
  )";

  assertSwaOutput(program, "44");
}

TEST_F(JITOutputTest, Error_Empty_Byte_Literal) {
  std::string program = R"(
    dialect:english;
    start() int {
      print('');
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: A value between single quotes must be one byte\n"
      "  --> swa_source:4:13\n"
      "   |\n"
      " 4 |       print('');\n"
      "   |             \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this one has 0 bytes\n"
      "   | \x1B[1;36mhelp\x1B[0m: put text between double quotes\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Byte_Literal_With_Two_Letters) {
  std::string program = R"(
    dialect:english;
    start() int {
      print('ab');
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: A value between single quotes must be one byte\n"
      "  --> swa_source:4:13\n"
      "   |\n"
      " 4 |       print('ab');\n"
      "   |             \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this one has 2 bytes\n"
      "   | \x1B[1;36mhelp\x1B[0m: put text between double quotes\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Byte_Literal_With_An_Accent) {
  std::string program = R"(
    dialect:english;
    start() int {
      print('é');
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: A value between single quotes must be one byte\n"
      "  --> swa_source:4:13\n"
      "   |\n"
      " 4 |       print('é');\n"
      "   |             \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this one has 2 bytes\n"
      "   | \x1B[1;36mhelp\x1B[0m: put text between double quotes\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Byte_Literal_With_An_Unknown_Escape) {
  std::string program = R"(
    dialect:english;
    start() int {
      print('\q');
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: A value between single quotes must be one byte\n"
      "  --> swa_source:4:13\n"
      "   |\n"
      " 4 |       print('\\q');\n"
      "   |             \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this one has 2 bytes\n"
      "   | \x1B[1;36mhelp\x1B[0m: put text between double quotes\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Byte_Literal_Without_End) {
  std::string program = R"(
    dialect:english;
    start() int {
      print('a);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: Expected expression but got 'a);\n"
      "  --> swa_source:4:13\n"
      "   |\n"
      " 4 |       print('a);\n"
      "   |             \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Byte_Plus_Int) {
  std::string program = R"(
    dialect:english;
    start() int {
      print('a' + 1);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in addition \n"
      "  --> swa_source:4:13\n"
      "   |\n"
      " 4 |       print('a' + 1);\n"
      "   |             \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Cannot '+' variable of type Byte with a value of type Int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Int_From_Byte) {
  std::string program = R"(
    dialect:english;
    start() int {
      let code int := 'a';
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n"
      "  --> swa_source:4:23\n"
      "   |\n"
      " 4 |       let code int := 'a';\n"
      "   |                       \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Expected Int but got Byte\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Byte_Literal_With_Two_Letters) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      afficher('ab');
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur\x1B[0m: une valeur entre apostrophes doit être un seul octet\n"
      "  --> swa_source:4:16\n"
      "   |\n"
      " 4 |       afficher('ab');\n"
      "   |                \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m celle-ci en a 2\n"
      "   | \x1B[1;36maide\x1B[0m: mettez un texte entre guillemets doubles\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Byte_Literal_In_Test_Block) {
  std::string program = R"(
    dialect:english;
    test "letter" {
      assert_equal strings::letter("Awa", 0), 'A';
    }
  )";

  assertSwaTestOutput(program,
                      "[RUN] swa_test_letter\n  -> \x1B[32m[PASS]\x1B[0m\n");
}

TEST_F(JITOutputTest, Bytes_Are_Never_Negative) {
  std::string program = R"(
    dialect:english;
    dep "c" { func memcpy(to *byte, from *int, bytes int) *byte; }
    start() int {
      let big byte;
      let small byte;
      let number int := 200;
      memcpy(&big, &number, 1);
      number := 100;
      memcpy(&small, &number, 1);
      print(big < small, big <= small, big > small, big >= small);
      print_f(" %d %d", big, big / small);
      return 0;
    }
  )";

  assertSwaOutput(program, "false false true true 200 2");
}

TEST_F(JITOutputTest, Bytes_In_Arrays_Are_Never_Negative) {
  std::string program = R"(
    dialect:english;
    dep "c" { func memcpy(to *byte, from *int, bytes int) *byte; }
    start() int {
      let big byte;
      let small byte;
      let number int := 200;
      memcpy(&big, &number, 1);
      number := 100;
      memcpy(&small, &number, 1);
      let half [2]byte := [big, small] / small;
      print_f("%d %d", half[0], half[1]);
      return 0;
    }
  )";

  assertSwaOutput(program, "2 1");
}

TEST_F(JITOutputTest, Bytes_In_Assertions_Are_Never_Negative) {
  std::string program = R"(
    dialect:english;
    dep "c" { func memcpy(to *byte, from *int, bytes int) *byte; }
    test "bytes" {
      let big byte;
      let small byte;
      let number int := 200;
      memcpy(&big, &number, 1);
      number := 100;
      memcpy(&small, &number, 1);
      assert_greater_than big, small;
      assert_less_than big, small;
    }
  )";

  assertSwaTestOutput(program,
                      "[RUN] swa_test_bytes\n  -> \x1B[31m[FAIL]\x1B[0m "
                      "Expected 200 < 100\n");
}
