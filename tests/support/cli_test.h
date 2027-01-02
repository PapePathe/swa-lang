#pragma once

#include <cli.h>
#include <gtest/gtest.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

class CliTest : public ::testing::Test {
protected:
  const std::string USAGE =
      "Usage: swa run <file> [--emit-llvm] [--debug]\n"
      "       swa test <file> [--sanitize] [--emit-llvm] [--debug]\n"
      "       swa build <file> [-o <output>] [--release | --sanitize] "
      "[--emit-llvm] [--debug]\n"
      "       swa --version\n";

  std::filesystem::path dir;
  std::filesystem::path previousDir;

  void SetUp() override {
    dir = std::filesystem::temp_directory_path() / "swa_cli_test";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir / "examples");
    previousDir = std::filesystem::current_path();
  }

  void TearDown() override {
    std::filesystem::current_path(previousDir);
    std::filesystem::remove_all(dir);
  }

  std::string readFile(const std::string &name) {
    std::ifstream file(name);
    return std::string(std::istreambuf_iterator<char>(file),
                       std::istreambuf_iterator<char>());
  }

  std::string writeSource(const std::string &name, const std::string &code) {
    auto path = dir / "examples" / name;
    std::ofstream(path) << code;
    return path.string();
  }

  void buildTripleLibrary() {
    const auto vendor = dir / "examples" / "vendor";
    std::filesystem::create_directories(vendor);
    std::ofstream(vendor / "triple.c")
        << "int triple(int x) { return 3 * x; }\n";
    const std::string command = "cc -shared -fPIC " +
                                (vendor / "triple.c").string() + " -o " +
                                (vendor / "libtriple.so").string();
    ASSERT_EQ(std::system(command.c_str()), 0);
  }

  std::string underline(size_t width) {
    std::string line;
    for (size_t i = 0; i < width; ++i) {
      line += "\x1B[1;31m^\x1B[0m";
    }
    return line;
  }

  bool isInstalled(const std::string &library) {
    const std::string command = "cc -shared -o " + (dir / "probe").string() +
                                " -l" + library + " > /dev/null 2>&1";
    return std::system(command.c_str()) == 0;
  }

  void assertNoMemoryMistake(const std::string &file) {
    std::filesystem::current_path(dir);
    std::string out, err;
    EXPECT_EQ(
        run({"test", std::string(SWA_SOURCE_DIR) + "/" + file, "--sanitize"},
            out, err),
        0)
        << out << err;
    EXPECT_NE(out.find("[PASS]"), std::string::npos) << out;
  }

  void copyPostgresExample() {
    std::filesystem::copy_file(std::string(SWA_SOURCE_DIR) +
                                   "/examples/postgres/postgres.swa",
                               dir / "examples" / "postgres.swa");
  }

  int run(const std::vector<std::string> &args, std::string &out,
          std::string &err) {
    testing::internal::CaptureStdout();
    testing::internal::CaptureStderr();
    int status = runCli(args);
    out = testing::internal::GetCapturedStdout();
    err = testing::internal::GetCapturedStderr();
    return status;
  }
};
