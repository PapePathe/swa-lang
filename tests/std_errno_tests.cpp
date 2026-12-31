#include "support/cli_test.h"
#include "support/jit_output_test.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

#ifdef __APPLE__
const std::string SYSTEM = "macos";
const std::string OTHER_SYSTEM = "linux";
#else
const std::string SYSTEM = "linux";
const std::string OTHER_SYSTEM = "macos";
#endif

class SystemModuleTest : public CliTest {
protected:
  std::string previousRoot;

  void SetUp() override {
    CliTest::SetUp();
    previousRoot = std::getenv("SWA_ROOT");
    setenv("SWA_ROOT", dir.c_str(), 1);
  }

  void TearDown() override {
    setenv("SWA_ROOT", previousRoot.c_str(), 1);
    CliTest::TearDown();
  }

  void writeModule(const std::filesystem::path &path, const std::string &text) {
    std::filesystem::create_directories((dir / path).parent_path());
    std::ofstream(dir / path)
        << "dialect:english;\n"
        << "func name() string { return \"" << text << "\"; }\n";
  }

  std::string writeMain() {
    return writeSource("main.swa", R"(
      dialect:english;
      start() int {
        print(place::name());
        return 0;
      }
    )");
  }
};

TEST_F(SystemModuleTest, Module_Of_This_System) {
  writeModule("std/" + SYSTEM + "/place.swa", "this system");
  writeModule("std/" + OTHER_SYSTEM + "/place.swa", "other system");
  std::string out, err;
  EXPECT_EQ(run({"run", writeMain()}, out, err), 0) << err;
  EXPECT_EQ(out, "this system");
}

TEST_F(SystemModuleTest, Module_For_Every_System) {
  writeModule("std/place.swa", "every system");
  std::string out, err;
  EXPECT_EQ(run({"run", writeMain()}, out, err), 0) << err;
  EXPECT_EQ(out, "every system");
}

TEST_F(SystemModuleTest, Module_Next_To_The_Program_Comes_First) {
  writeModule("std/" + SYSTEM + "/place.swa", "this system");
  writeModule("examples/place.swa", "the program");
  std::string out, err;
  EXPECT_EQ(run({"run", writeMain()}, out, err), 0) << err;
  EXPECT_EQ(out, "the program");
}

TEST_F(SystemModuleTest, Module_Used_By_The_Standard_Library) {
  writeModule("std/" + SYSTEM + "/inner.swa", "this system");
  std::ofstream(dir / "std" / "place.swa")
      << "dialect:english;\n"
      << "func name() string { return inner::name(); }\n";
  std::string out, err;
  EXPECT_EQ(run({"run", writeMain()}, out, err), 0) << err;
  EXPECT_EQ(out, "this system");
}

TEST_F(SystemModuleTest, Module_Of_The_Other_System_Only) {
  writeModule("std/" + OTHER_SYSTEM + "/place.swa", "other system");
  const std::string path = writeMain();
  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 1);
  EXPECT_EQ(
      out,
      "\x1B[1;31merror\x1B[0m: unknown module 'place'\n"
      "  --> " +
          path +
          ":4:15\n"
          "   |\n"
          " 4 |         print(place::name());\n"
          "   |               " +
          underline(5) +
          " no place.swa next to this file or in the standard library\n\n");
}

TEST_F(CliTest, Errno_Test_Blocks) {
  std::string out, err;
  EXPECT_EQ(run({"test",
                 std::string(SWA_SOURCE_DIR) + "/std/" + SYSTEM + "/errno.swa"},
                out, err),
            0)
      << out << err;
}

TEST_F(JITOutputTest, Errno_After_A_Missing_File) {
  std::string program = R"(
    dialect:english;
    dep "c" {
      func fopen(path string, mode string) *byte;
    }
    start() int {
      let file *byte := fopen("/nonexistent/notes.txt", "rb");
      let code int := errno::code();
      let reason string, err error := errno::text(code);
      print(file = zero, code, reason, err = zero);
      return 0;
    }
  )";

  assertSwaOutput(program, "true 2 No such file or directory true");
}
