#include "support/cli_test.h"
#include "support/jit_output_test.h"

#include <string>

TEST_F(CliTest, Paths_Test_Blocks) {
  std::string out, err;
  EXPECT_EQ(
      run({"test", std::string(SWA_SOURCE_DIR) + "/std/paths.swa"}, out, err),
      0)
      << out << err;
}

TEST_F(JITOutputTest, Paths_Join) {
  std::string program = R"(
    dialect:english;
    start() int {
      let path string, err error := paths::join("photos/", "awa.jpg");
      print(path, err = zero);
      return 0;
    }
  )";

  assertSwaOutput(program, "photos/awa.jpg true");
}

TEST_F(JITOutputTest, Paths_Name) {
  std::string program = R"(
    dialect:english;
    start() int {
      let name string, err error := paths::name("photos/été.jpg");
      print(name, err = zero);
      return 0;
    }
  )";

  assertSwaOutput(program, "été.jpg true");
}

TEST_F(JITOutputTest, Paths_Extension) {
  std::string program = R"(
    dialect:english;
    start() int {
      let extension string, err error := paths::extension("photos/awa.jpg");
      print(extension, err = zero);
      return 0;
    }
  )";

  assertSwaOutput(program, ".jpg true");
}

TEST_F(JITOutputTest, Paths_Folder) {
  std::string program = R"(
    dialect:english;
    start() int {
      let folder string, err error := paths::folder("/home/awa/notes.txt");
      print(folder, err = zero);
      return 0;
    }
  )";

  assertSwaOutput(program, "/home/awa true");
}
