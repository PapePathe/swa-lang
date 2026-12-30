#include "support/cli_test.h"
#include "support/jit_output_test.h"

#include <cstdlib>
#include <filesystem>
#include <string>
#include <sys/wait.h>

TEST_F(CliTest, Lists_Test_Blocks) {
  std::string out, err;
  EXPECT_EQ(
      run({"test", std::string(SWA_SOURCE_DIR) + "/std/lists.swa"}, out, err),
      0)
      << out << err;
}

TEST_F(JITOutputTest, Lists_Add_Values_Of_Different_Types) {
  std::string program = R"(
    dialect:english;
    start() int {
      let person []any;
      if lists::add(&person, "Awa") != zero { return 1; }
      if lists::add(&person, 36) != zero { return 1; }
      if lists::add(&person, 1.5) != zero { return 1; }
      if lists::add(&person, true) != zero { return 1; }
      if lists::add(&person, zero) != zero { return 1; }
      let all any := person;
      print(all);
      return 0;
    }
  )";

  assertSwaOutput(program, "[\"Awa\", 36, 1.5, true, zero]");
}

TEST_F(JITOutputTest, Lists_Read_A_Value) {
  std::string program = R"(
    dialect:english;
    start() int {
      let person []any;
      if lists::add(&person, "Awa") != zero { return 1; }
      let age int, err error := person[0];
      print(age, err);
      lists::release(&person);
      return 0;
    }
  )";

  assertSwaOutput(program, "0 the value is a string, not an int");
}

TEST_F(JITOutputTest, Lists_In_A_List) {
  std::string program = R"(
    dialect:english;
    start() int {
      let row []any;
      if lists::add(&row, 1) != zero { return 1; }
      if lists::add(&row, "two") != zero { return 1; }
      let table []any;
      if lists::add(&table, row) != zero { return 1; }
      if lists::add(&table, 3) != zero { return 1; }
      let all any := table;
      print(all);
      return 0;
    }
  )";

  assertSwaOutput(program, "[[1, \"two\"], 3]");
}

TEST_F(JITOutputTest, Lists_Remove_A_List_And_Read_It) {
  std::string program = R"(
    dialect:english;
    start() int {
      let row []any;
      if lists::add(&row, 1) != zero { return 1; }
      let table []any;
      if lists::add(&table, row) != zero { return 1; }
      let last any, err error := lists::remove_last(&table);
      lists::release(&table);
      print(last, err, "", size(table));
      return 0;
    }
  )";

  assertSwaOutput(program, "[1] no error  0");
}

TEST_F(JITOutputTest, Lists_Add_In_A_Struct) {
  std::string program = R"(
    dialect:english;
    struct Shop { name string, items []any }
    func fill(shop *Shop) error {
      let i int := 0;
      while i < 1000 {
        let err error := lists::add(&shop.items, i);
        if err != zero { return err; }
        i := i + 1;
      }
      return zero;
    }
    start() int {
      let shop Shop := Shop{name: "Dakar"};
      print(fill(&shop), "", size(shop.items), shop.items[999]);
      lists::release(&shop.items);
      return 0;
    }
  )";

  assertSwaOutput(program, "no error  1000 999");
}

TEST_F(JITOutputTest, Lists_From_French) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable personne []any;
      si lists::add(&personne, "Awa") != zero {
        retourner 1;
      }
      si lists::add(&personne, 36) != zero {
        retourner 1;
      }
      afficher(taille(personne), personne[0], personne[1]);
      retourner 0;
    }
  )";

  assertSwaOutput(program, "2 Awa 36");
}

TEST_F(JITOutputTest, Error_Lists_Add_The_Same_List_Twice) {
  std::string program = R"(
    dialect:english;
    start() int {
      let row []any;
      let table []any;
      if lists::add(&table, row) != zero { return 1; }
      if lists::add(&table, row) != zero { return 1; }
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row was given away\n"
      "  --> swa_source:7:29\n"
      "   |\n"
      " 7 |       if lists::add(&table, row) != zero { return 1; }\n"
      "   |                             "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " it now belongs to what it was stored in\n"
      "   | \x1B[1;36mhelp\x1B[0m: finish the list before storing it, or store "
      "a copy\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Lists_Release_A_List_In_A_List) {
  std::string program = R"(
    dialect:english;
    start() int {
      let row []any;
      let table []any;
      if lists::add(&table, row) != zero { return 1; }
      lists::release(&row);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row was given away\n"
      "  --> swa_source:7:22\n"
      "   |\n"
      " 7 |       lists::release(&row);\n"
      "   |                      "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " it now belongs to what it was stored in\n"
      "   | \x1B[1;36mhelp\x1B[0m: finish the list before storing it, or store "
      "a copy\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(CliTest, Lists_In_A_Release_Build) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let person []any;
      if lists::add(&person, "Awa") != zero { return 1; }
      if lists::add(&person, 36) != zero { return 1; }
      let other []any, err error := lists::copy(person);
      lists::release(&person);
      print(other[0], other[1], err);
      lists::release(&other);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--release"}, out, err), 0)
      << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "Awa 36 no error");
}

TEST_F(CliTest, Lists_Resize_Without_Memory_Keeps_The_List) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let list []any;
      if lists::add(&list, "Awa") != zero {
        return 1;
      }
      let err error := lists::resize(&list, 2147483647);
      print(err, "", size(list), list[0]);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ulimit -v 200000; ./program > out.txt")),
            0);
  EXPECT_EQ(readFile("out.txt"), "there is no memory left  1 Awa");
}

TEST_F(CliTest, Lists_Add_Without_Memory_Keeps_The_List) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let list []any;
      if lists::add(&list, 7) != zero {
        return 1;
      }
      while lists::resize(&list, size(list) + 100000) = zero {}
      while lists::resize(&list, size(list) + 100) = zero {}
      let count int := size(list);
      let err error := lists::add(&list, 1);
      while err = zero {
        count := count + 1;
        err := lists::add(&list, 1);
      }
      print(err, "", size(list) = count, list[0]);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ulimit -v 200000; ./program > out.txt")),
            0);
  EXPECT_EQ(readFile("out.txt"), "there is no memory left  true 7");
}

TEST_F(CliTest, Lists_Copy_Without_Memory_Returns_An_Error) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let list []any;
      if lists::resize(&list, 8000000) != zero {
        return 1;
      }
      let other []any, err error := lists::copy(list);
      print(err, "", size(list), size(other));
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ulimit -v 200000; ./program > out.txt")),
            0);
  EXPECT_EQ(readFile("out.txt"), "there is no memory left  8000000 0");
}
