#include "support/cli_test.h"

#include <string>

TEST_F(CliTest, Maps_Test_Blocks) {
  std::string out, err;
  EXPECT_EQ(
      run({"test", std::string(SWA_SOURCE_DIR) + "/std/maps.swa"}, out, err), 0)
      << out << err;
}

TEST_F(CliTest, Memory_Test_Blocks) {
  std::string out, err;
  EXPECT_EQ(
      run({"test", std::string(SWA_SOURCE_DIR) + "/std/memory.swa"}, out, err),
      0)
      << out << err;
}
