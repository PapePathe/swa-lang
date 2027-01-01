#include "support/cli_test.h"
#include "support/jit_output_test.h"

#include <cstdlib>
#include <filesystem>
#include <string>
#include <sys/wait.h>

TEST_F(CliTest, Json_Test_Blocks) {
  std::string out, err;
  EXPECT_EQ(
      run({"test", std::string(SWA_SOURCE_DIR) + "/tests/std/json_tests.swa"},
          out, err),
      0)
      << out << err;
}

TEST_F(JITOutputTest, Json_Parse_Every_Kind_Of_Value) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let value any, err error := json::parse("[\"Awa\", 36, 9007199254740993, 1.5, true, false, null, [1, 2]]");
      print(value, err);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "[\"Awa\", 36, 9007199254740993, 1.5, true, false, "
                           "zero, [1, 2]] no error");
}

TEST_F(JITOutputTest, French_Json_Parse_Map) {
  std::string program = R"swa(
    dialecte:french;
    demarrer() entier {
      variable eleve map[chaine]any, err erreur := json::parse_map("{\"nom\": \"Awa\", \"age\": 36}");
      si err != zero {
        afficher(err);
        retourner 1;
      }
      variable nom chaine, err erreur := eleve["nom"];
      si err != zero {
        afficher(err);
        retourner 1;
      }
      variable age entier, err erreur := eleve["age"];
      si err != zero {
        afficher(err);
        retourner 1;
      }
      afficher(nom, age);
      retourner 0;
    }
  )swa";

  assertSwaOutput(program, "Awa 36");
}

TEST_F(JITOutputTest, French_Json_Parse_Array_With_A_Mistake) {
  std::string program = R"swa(
    dialecte:french;
    demarrer() entier {
      variable notes []any, err erreur := json::parse_array("[12, oops]");
      afficher(taille(notes), err);
      retourner 0;
    }
  )swa";

  assertSwaOutput(program, "0 line 1, column 9: invalid token near 'oops'");
}

TEST_F(CliTest, Build_Program_With_Json) {
  auto path = writeSource("city.swa", R"swa(
    dialect:english;
    start() int {
      let places []any, err error := json::parse_array("[\"Dakar\"]");
      if err != zero {
        print(err);
        return 1;
      }
      let city any := places[0];
      print(city);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path}, out, err), 0) << out << err;
  EXPECT_EQ(WEXITSTATUS(std::system("test \"$(./city)\" = Dakar")), 0);
}
