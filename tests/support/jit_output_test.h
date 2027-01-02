#pragma once

#include <compiler/compiler.h>
#include <gtest/gtest.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <unistd.h>

class JITOutputTest : public ::testing::Test {
protected:
  const std::filesystem::path folder =
      std::filesystem::temp_directory_path() /
      ("swa_sanitized_" + std::to_string(getpid()));

  void TearDown() override { std::filesystem::remove_all(folder); }

  std::string readOutput(const std::string &name) {
    std::ifstream file(folder / name);
    return std::string(std::istreambuf_iterator<char>(file),
                       std::istreambuf_iterator<char>());
  }

  std::string runAndCapture(std::function<void()> func) {
    testing::internal::CaptureStdout();

    try {
      func();

      return testing::internal::GetCapturedStdout();
    } catch (std::runtime_error e) {
      std::cout << e.what();

      return testing::internal::GetCapturedStdout();
    }
  }

  void assertSwaOutput(const std::string &code, const std::string &expected) {
    testing::internal::CaptureStdout();

    try {
      SwaCompiler swa;
      swa.Run(code);
    } catch (const std::exception &e) {
      std::cout << e.what();
    }

    std::string output = testing::internal::GetCapturedStdout();
    ASSERT_EQ(output, expected);
  }

  void assertSanitizedOutput(const std::string &code,
                             const std::string &expected) {
    std::filesystem::create_directories(folder);
    SwaCompiler swa;
    swa.Sanitize = true;
    swa.EmitDebugInfo = true;
    testing::internal::CaptureStdout();
    EXPECT_NO_THROW(
        swa.Build(code, "program.swa", (folder / "program").string()));
    const std::string messages = testing::internal::GetCapturedStdout();
    ASSERT_TRUE(std::filesystem::exists(folder / "program")) << messages;

#ifdef __APPLE__
    const std::string options = "detect_leaks=0";
#else
    const std::string options = "detect_leaks=1";
#endif
    const std::string command = "cd '" + folder.string() +
                                "' && ASAN_OPTIONS=" + options +
                                " ./program > out.txt 2> err.txt";
    const int status = std::system(command.c_str());
    ASSERT_EQ(readOutput("err.txt"), "");
    ASSERT_EQ(readOutput("out.txt"), expected);
    ASSERT_EQ(status, 0);

    assertSwaOutput(code, expected);
  }

  void assertSwaTestOutput(const std::string &code,
                           const std::string &expected) {
    testing::internal::CaptureStdout();

    try {
      SwaCompiler swa;
      swa.Test(code);
    } catch (const std::exception &e) {
      std::cout << e.what();
    }

    std::string output = testing::internal::GetCapturedStdout();
    ASSERT_EQ(output, expected);
  }
};
