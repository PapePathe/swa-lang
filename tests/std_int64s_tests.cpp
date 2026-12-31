#include "support/cli_test.h"
#include "support/jit_output_test.h"

#include <string>

TEST_F(CliTest, Int64s_Test_Blocks) {
  std::string out, err;
  EXPECT_EQ(
      run({"test", std::string(SWA_SOURCE_DIR) + "/std/int64s.swa"}, out, err),
      0)
      << out << err;
}

TEST_F(JITOutputTest, Int64s_From_Int) {
  std::string program = R"(
    dialect:english;
    start() int {
      let small int := 2147483647;
      print(int64s::from_int(small) + 1, int64s::from_int(-5));
      return 0;
    }
  )";

  assertSwaOutput(program, "2147483648 -5");
}

TEST_F(JITOutputTest, Int64s_From_Int_Of_A_Size) {
  std::string program = R"(
    dialect:english;
    start() int {
      let numbers [3]int := [1, 2, 3];
      let bytes int64 := int64s::from_int(size(numbers)) * 4;
      print(bytes);
      return 0;
    }
  )";

  assertSwaOutput(program, "12");
}

TEST_F(JITOutputTest, Int64s_To_Int) {
  std::string program = R"(
    dialect:english;
    start() int {
      let number int, err error := int64s::to_int(42);
      if err != zero {
        return 1;
      }
      print(number);
      return 0;
    }
  )";

  assertSwaOutput(program, "42");
}

TEST_F(JITOutputTest, Int64s_To_Int_Too_Big) {
  std::string program = R"(
    dialect:english;
    start() int {
      let number int, err error := int64s::to_int(5000000000);
      print(number, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "0 the number does not fit in an int");
}

TEST_F(JITOutputTest, French_Int64s) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable petit entier := 7;
      variable grand entier64 := int64s::from_int(petit) * 1000000000;
      variable nombre entier, probleme erreur := int64s::to_int(grand);
      afficher(grand, nombre, probleme);
      retourner 0;
    }
  )";

  assertSwaOutput(program, "7000000000 0 the number does not fit in an int");
}

TEST_F(JITOutputTest, Int64s_Divide) {
  std::string program = R"(
    dialect:english;
    start() int {
      let share int64, err error := int64s::divide(10000000000, 4);
      if err != zero {
        return 1;
      }
      print(share);
      return 0;
    }
  )";

  assertSwaOutput(program, "2500000000");
}

TEST_F(JITOutputTest, Int64s_Divide_By_Zero) {
  std::string program = R"(
    dialect:english;
    start() int {
      let share int64, err error := int64s::divide(10000000000, 0);
      print(share, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "0 cannot divide by zero");
}

TEST_F(JITOutputTest, Int64s_Divide_Each_Changes_The_Array) {
  std::string program = R"(
    dialect:english;
    start() int {
      let distances [2]int64 := [10000000000, 9];
      let speeds [2]int64 := [4, 2];
      if int64s::divide_each(distances, speeds) != zero {
        return 1;
      }
      print(distances);
      return 0;
    }
  )";

  assertSwaOutput(program, "[2500000000, 4]");
}
