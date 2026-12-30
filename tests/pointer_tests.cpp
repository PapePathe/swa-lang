#include "support/jit_output_test.h"

#include <cstdlib>
#include <string>

TEST_F(JITOutputTest, Address_Of_Out_Parameters) {
  std::string program = R"(
    dialect:english;
    dep "m" {
      func frexpf(x float, exponent *int) float;
    }
    dep "c" {
      func strtol(text string, end *string, base int) int;
    }
    start() int {
      let exponent int := 0;
      let fraction float := frexpf(8.0, &exponent);
      let rest string := "";
      let number int := strtol("42abc", &rest, 10);
      print(fraction, exponent, number, rest);
      return 0;
    }
  )";

  assertSwaOutput(program, "0.5 4 42 abc");
}

TEST_F(JITOutputTest, Zero_Is_A_Null_Pointer) {
  std::string program = R"(
    dialect:english;
    dep "c" {
      func strtol(text string, end *string, base int) int;
      func getenv(name string) *byte;
    }
    start() int {
      let missing *byte := getenv("SWA_TEST_NO_SUCH_VARIABLE");
      let path *byte := getenv("SWA_ROOT");
      print(strtol("7", zero, 10), missing = zero, path != zero, zero = path);
      return 0;
    }
  )";

  assertSwaOutput(program, "7 true true false");
}

TEST_F(JITOutputTest, Address_Of_Function) {
  std::string program = R"(
    dialect:english;
    func f() int {
      return 1;
    }
    start() int {
      let p *int := &f;
      return 0;
    }
  )";

  std::string output = runAndCapture([&]() {
    SwaCompiler swa;
    swa.Run(program);
  });
  EXPECT_NE(output.find("Cannot take the address of f"), std::string::npos)
      << output;
}

TEST_F(JITOutputTest, Address_Of_Wrong_Pointer_Type) {
  std::string program = R"(
    dialect:english;
    start() int {
      let x int := 1;
      let p *float := &x;
      return 0;
    }
  )";

  std::string output = runAndCapture([&]() {
    SwaCompiler swa;
    swa.Run(program);
  });
  EXPECT_NE(output.find("Expected Pointer[Float] but got Pointer[Int]"),
            std::string::npos)
      << output;
}

TEST_F(JITOutputTest, Zero_Is_Not_An_Int) {
  std::string program = R"(
    dialect:english;
    start() int {
      let n int := zero;
      return 0;
    }
  )";

  std::string output = runAndCapture([&]() {
    SwaCompiler swa;
    swa.Run(program);
  });
  EXPECT_NE(output.find("Expected Int but got Pointer[Void]"),
            std::string::npos)
      << output;
}
