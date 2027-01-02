#include "support/cli_test.h"
#include "support/jit_output_test.h"

#include <string>

TEST_F(CliTest, Random_Test_Blocks) {
  std::string out, err;
  EXPECT_EQ(
      run({"test", std::string(SWA_SOURCE_DIR) + "/std/random.swa"}, out, err),
      0)
      << out << err;
}

TEST_F(CliTest, Random_Example) {
  std::string out, err;
  EXPECT_EQ(
      run({"run", std::string(SWA_SOURCE_DIR) + "/examples/random/des.swa"},
          out, err),
      0)
      << out << err;
}

TEST_F(JITOutputTest, French_Random_Between) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable de entier, err erreur := random::between(3, 3);
      afficher(de, err);
      retourner 0;
    }
  )";

  assertSwaOutput(program, "3 no error");
}

TEST_F(JITOutputTest, French_Random_Between_With_The_Biggest_Number_First) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable de entier, err erreur := random::between(6, 1);
      afficher(de, err);
      retourner 0;
    }
  )";

  assertSwaOutput(program,
                  "0 the first number must not be bigger than the second one");
}
