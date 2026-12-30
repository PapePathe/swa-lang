#include <gtest/gtest.h>

#include <cstdlib>

class SwaRootEnvironment : public ::testing::Environment {
public:
  void SetUp() override { setenv("SWA_ROOT", SWA_SOURCE_DIR, 1); }
};

int main(int argc, char *argv[]) {
  testing::InitGoogleTest(&argc, argv);
  testing::AddGlobalTestEnvironment(new SwaRootEnvironment);
  return RUN_ALL_TESTS();
}
