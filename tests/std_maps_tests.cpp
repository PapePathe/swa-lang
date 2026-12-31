#include "support/cli_test.h"
#include "support/jit_output_test.h"

#include <cstdlib>
#include <filesystem>
#include <string>
#include <sys/wait.h>

TEST_F(CliTest, Maps_Test_Blocks) {
  std::string out, err;
  EXPECT_EQ(
      run({"test", std::string(SWA_SOURCE_DIR) + "/std/maps.swa"}, out, err), 0)
      << out << err;
}

TEST_F(JITOutputTest, Maps_Has_A_Key) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      print(maps::has(ages, "Awa"), maps::has(ages, "Ali"));
      return 0;
    }
  )";

  assertSwaOutput(program, "true false");
}

TEST_F(JITOutputTest, Maps_Has_In_An_Empty_Map) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[string]int;
      print(maps::has(ages, "Awa"));
      return 0;
    }
  )";

  assertSwaOutput(program, "false");
}

TEST_F(JITOutputTest, Maps_Has_In_A_Map_Parameter) {
  std::string program = R"(
    dialect:english;
    func known(ages map[string]int, name string) bool {
      return maps::has(ages, name);
    }
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      print(known(ages, "Awa"));
      return 0;
    }
  )";

  assertSwaOutput(program, "true");
}

TEST_F(JITOutputTest, Maps_Has_With_A_Pointer) {
  std::string program = R"(
    dialect:english;
    func known(ages *map[string]int, name string) bool {
      return maps::has(ages, name);
    }
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      print(known(&ages, "Awa"));
      return 0;
    }
  )";

  assertSwaOutput(program, "true");
}

TEST_F(JITOutputTest, Maps_Has_With_Int64_Keys) {
  std::string program = R"(
    dialect:english;
    start() int {
      let names map[int64]string;
      names[5000000000] := "big";
      print(maps::has(names, 5000000000), maps::has(names, 705032704));
      return 0;
    }
  )";

  assertSwaOutput(program, "true false");
}

TEST_F(JITOutputTest, Maps_Remove_A_Key) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      ages["Moussa"] := 41;
      print(maps::remove(&ages, "Awa"), size(ages), maps::has(ages, "Awa"));
      return 0;
    }
  )";

  assertSwaOutput(program, "no error 1 false");
}

TEST_F(JITOutputTest, Maps_Remove_A_Missing_Key) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      print(maps::remove(&ages, "Ali"), size(ages));
      return 0;
    }
  )";

  assertSwaOutput(program, "the map does not have this key 1");
}

TEST_F(JITOutputTest, Maps_Remove_Keeps_The_Order) {
  std::string program = R"(
    dialect:english;
    start() int {
      let person map[string]any;
      person["name"] := "Awa";
      person["age"] := 36;
      person["city"] := "Dakar";
      if maps::remove(&person, "age") != zero {
        return 1;
      }
      let all any := person;
      print(all);
      return 0;
    }
  )";

  assertSwaOutput(program, "{\"name\": \"Awa\", \"city\": \"Dakar\"}");
}

TEST_F(JITOutputTest, Maps_Remove_With_A_Pointer) {
  std::string program = R"(
    dialect:english;
    func forget(ages *map[string]int, name string) error {
      return maps::remove(ages, name);
    }
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      ages["Moussa"] := 41;
      print(forget(&ages, "Awa"), size(ages));
      return 0;
    }
  )";

  assertSwaOutput(program, "no error 1");
}

TEST_F(JITOutputTest, Maps_Remove_From_A_Field) {
  std::string program = R"(
    dialect:english;
    struct School {
      ages map[string]int,
    }
    start() int {
      let school School;
      school.ages["Awa"] := 36;
      print(maps::remove(&school.ages, "Awa"), size(school.ages));
      return 0;
    }
  )";

  assertSwaOutput(program, "no error 0");
}

TEST_F(JITOutputTest, Maps_Release) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      maps::release(&ages);
      print(size(ages), maps::has(ages, "Awa"));
      return 0;
    }
  )";

  assertSwaOutput(program, "0 false");
}

TEST_F(JITOutputTest, Maps_Release_Twice) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      maps::release(&ages);
      maps::release(&ages);
      print(size(ages));
      return 0;
    }
  )";

  assertSwaOutput(program, "0");
}

TEST_F(JITOutputTest, Maps_Write_After_Release) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      maps::release(&ages);
      ages["Moussa"] := 41;
      let age int, err error := ages["Moussa"];
      print(age, err, size(ages));
      maps::release(&ages);
      return 0;
    }
  )";

  assertSwaOutput(program, "41 no error 1");
}

TEST_F(JITOutputTest, Error_Maps_Remove_Without_An_Address) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      if maps::remove(ages, "Awa") != zero {
        return 1;
      }
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: maps::remove changes the map\n"
      "  --> swa_source:6:23\n"
      "   |\n"
      " 6 |       if maps::remove(ages, \"Awa\") != zero {\n"
      "   |                       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " it needs the address of the map\n"
      "   | \x1B[1;36mhelp\x1B[0m: write & before the map, such as: &m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Maps_Release_Without_An_Address) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable ages map[chaine]entier;
      maps::release(ages);
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: maps::release change la map\n"
      "  --> swa_source:5:21\n"
      "   |\n"
      " 5 |       maps::release(ages);\n"
      "   |                     "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " il faut l'adresse de la map\n"
      "   | \x1B[1;36maide\x1B[0m: écrivez & devant la map, comme : &m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Maps_Release_A_List) {
  std::string program = R"(
    dialect:english;
    start() int {
      let row []int;
      maps::release(&row);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: maps::release needs a map\n"
      "  --> swa_source:5:21\n"
      "   |\n"
      " 5 |       maps::release(&row);\n"
      "   |                     "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " this value is of type Pointer[Slice[Int]]\n"
      "   | \x1B[1;36mhelp\x1B[0m: the first value between the parentheses "
      "must be a map\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Maps_Has_In_A_List) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable ligne []entier;
      afficher(maps::has(ligne, 1));
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: maps::has a besoin d'une map\n"
      "  --> swa_source:5:26\n"
      "   |\n"
      " 5 |       afficher(maps::has(ligne, 1));\n"
      "   |                          "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " cette valeur est de type tableau[entier]\n"
      "   | \x1B[1;36maide\x1B[0m: la première valeur entre les parenthèses "
      "doit être une map\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Maps_Has_With_Another_Key_Type) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      print(maps::has(ages, 1));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n"
      "  --> swa_source:6:29\n"
      "   |\n"
      " 6 |       print(maps::has(ages, 1));\n"
      "   |                             "
      "\x1B[1;31m^\x1B[0m"
      " Expected String but got Int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Maps_Remove_With_Another_Key_Type) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      if maps::remove(&ages, 1) != zero {
        return 1;
      }
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n"
      "  --> swa_source:6:30\n"
      "   |\n"
      " 6 |       if maps::remove(&ages, 1) != zero {\n"
      "   |                              "
      "\x1B[1;31m^\x1B[0m"
      " Expected String but got Int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Maps_Has_Without_A_Key) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      print(maps::has(ages));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Wrong number of arguments\n"
      "  --> swa_source:6:13\n"
      "   |\n"
      " 6 |       print(maps::has(ages));\n"
      "   |             "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " Function 'maps::has' expects 2 argument(s) but got 1\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Maps_Release_With_A_Key) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      maps::release(&ages, "Awa");
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Wrong number of arguments\n"
      "  --> swa_source:6:7\n"
      "   |\n"
      " 6 |       maps::release(&ages, \"Awa\");\n"
      "   |       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " Function 'maps::release' expects 1 argument(s) but got 2\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Maps_Remove_Without_Checking) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      maps::remove(&ages, "Awa");
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The error of maps::remove is never "
      "checked\n"
      "  --> swa_source:6:7\n"
      "   |\n"
      " 6 |       maps::remove(&ages, \"Awa\");\n"
      "   |       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " a failure would go unnoticed\n"
      "   | \x1B[1;36mhelp\x1B[0m: check it, such as: if maps::remove(...) != "
      "zero { ... }\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Maps_Release_A_Parameter) {
  std::string program = R"(
    dialect:english;
    func forget(ages map[string]int) {
      maps::release(&ages);
    }
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      forget(ages);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The map ages is borrowed\n"
      "  --> swa_source:4:21\n"
      "   |\n"
      " 4 |       maps::release(&ages);\n"
      "   |                     "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " a map parameter can only be read, measured or passed to a function\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change the map itself, take a pointer to "
      "it as parameter\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Maps_Release_A_Given_Map) {
  std::string program = R"(
    dialect:english;
    start() int {
      let person map[string]any;
      let value any := person;
      maps::release(&person);
      print(value);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The map person was given away\n"
      "  --> swa_source:6:21\n"
      "   |\n"
      " 6 |       maps::release(&person);\n"
      "   |                     "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " it now belongs to what it was stored in\n"
      "   | \x1B[1;36mhelp\x1B[0m: finish the map before storing it, or store "
      "a copy\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Maps_Release_A_Map_Read_From_A_Map) {
  std::string program = R"(
    dialect:english;
    start() int {
      let table map[string]map[string]int;
      let row map[string]int, err error := table["a"];
      print(err);
      maps::release(&row);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The map row is borrowed\n"
      "  --> swa_source:7:21\n"
      "   |\n"
      " 7 |       maps::release(&row);\n"
      "   |                     "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " it was read from a map, which still owns it\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change the map, make a copy of it first\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Maps_Unknown_Function) {
  std::string program = R"(
    dialect:english;
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      maps::clear(&ages);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: maps::clear does not exist\n"
      "  --> swa_source:6:7\n"
      "   |\n"
      " 6 |       maps::clear(&ages);\n"
      "   |       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(CliTest, Maps_Functions_With_A_Module_Named_Maps) {
  writeSource("maps.swa", R"swa(
    dialect:english;
    func has(level int) int {
      return level + 1;
    }
  )swa");
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let ages map[string]int;
      ages["Awa"] := 36;
      print(maps::has(2), size(ages));
      return 0;
    }
  )swa");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 0) << err;
  EXPECT_EQ(out, "3 1");
}

TEST_F(CliTest, Maps_Functions_In_A_Release_Build) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let squares map[int]int;
      let i int := 0;
      while i < 100 {
        squares[i] := i * i;
        i := i + 1;
      }
      i := 0;
      while i < 99 {
        if maps::remove(&squares, i) != zero {
          return 1;
        }
        i := i + 1;
      }
      print(size(squares), maps::has(squares, 99));
      maps::release(&squares);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--release"}, out, err), 0)
      << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "1 true");
}
