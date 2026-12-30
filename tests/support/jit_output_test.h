#pragma once

#include <compiler/compiler.h>
#include <gtest/gtest.h>

#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>

class JITOutputTest : public ::testing::Test {
protected:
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
