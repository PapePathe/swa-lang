#include <compiler/compiler.h>

#include <gtest/gtest.h>

#include <cstdio>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace {

enum class Mode { Run, Test };

std::string compileAndCapture(Mode mode, const std::string &program) {
  testing::internal::CaptureStdout();

  try {
    SwaCompiler swa;
    if (mode == Mode::Run) {
      swa.Run(program);
    } else {
      swa.Test(program);
    }
  } catch (const std::exception &e) {
    std::cout << e.what();
  }

  std::fflush(nullptr);
  return testing::internal::GetCapturedStdout();
}

std::string repeatedList(int value, size_t count) {
  std::string list;
  for (size_t i = 0; i < count; ++i) {
    if (i > 0) {
      list += ", ";
    }
    list += std::to_string(value);
  }
  return list;
}

std::string readFile(const std::filesystem::path &path) {
  std::ifstream file(path);
  std::stringstream content;
  content << file.rdbuf();
  return content.str();
}

[[noreturn]] void exitWithResult(bool passed, const std::string &expected,
                                 const std::string &actual) {
  if (!passed) {
    std::cerr << "\nexpected: [" << expected << "]\nactual:   [" << actual
              << "]\n";
  }
  std::_Exit(passed ? EXIT_SUCCESS : EXIT_FAILURE);
}

[[noreturn]] void checkOutput(Mode mode, const std::string &program,
                              const std::string &expected) {
  const std::string actual = compileAndCapture(mode, program);
  exitWithResult(actual == expected, expected, actual);
}

[[noreturn]] void checkOutputContains(const std::string &program,
                                      const std::string &expected) {
  const std::string actual = compileAndCapture(Mode::Run, program);
  exitWithResult(actual.find(expected) != std::string::npos, expected, actual);
}

std::string passedTest(const std::string &name) {
  return "[RUN] swa_test_" + name + "\n  -> \x1B[32m[PASS]\x1B[0m\n";
}

[[noreturn]] void checkRunDoesNotThrow(const std::string &program) {
  testing::internal::CaptureStdout();
  try {
    SwaCompiler swa;
    swa.Run(program);
  } catch (const std::exception &e) {
    testing::internal::GetCapturedStdout();
    std::cerr << "\nexception escaped Run: " << e.what() << "\n";
    std::_Exit(EXIT_FAILURE);
  }
  testing::internal::GetCapturedStdout();
  std::_Exit(EXIT_SUCCESS);
}

[[noreturn]] void checkBuiltProgramOutput(const std::filesystem::path &dir,
                                          const std::string &program,
                                          const std::string &expected) {
  std::filesystem::create_directories(dir);
  std::filesystem::current_path(dir);

  SwaCompiler swa;
  swa.Build(program);

  if (std::system("./output > stdout.txt") != 0) {
    exitWithResult(false, expected, "<built program failed to run>");
  }

  const std::string actual = readFile(dir / "stdout.txt");
  exitWithResult(actual == expected, expected, actual);
}

} // namespace

class RegressionTest : public ::testing::Test {
protected:
  void SetUp() override { GTEST_FLAG_SET(death_test_style, "threadsafe"); }

  void expectOutput(const std::string &program, const std::string &expected) {
    EXPECT_EXIT(checkOutput(Mode::Run, program, expected),
                ::testing::ExitedWithCode(EXIT_SUCCESS), "");
  }

  void expectOutputContains(const std::string &program,
                            const std::string &expected) {
    EXPECT_EXIT(checkOutputContains(program, expected),
                ::testing::ExitedWithCode(EXIT_SUCCESS), "");
  }

  void expectTestOutput(const std::string &program,
                        const std::string &expected) {
    EXPECT_EXIT(checkOutput(Mode::Test, program, expected),
                ::testing::ExitedWithCode(EXIT_SUCCESS), "");
  }

  void expectRunDoesNotThrow(const std::string &program) {
    EXPECT_EXIT(checkRunDoesNotThrow(program),
                ::testing::ExitedWithCode(EXIT_SUCCESS), "");
  }

  void expectBuiltProgramOutput(const std::string &program,
                                const std::string &expected) {
    const auto dir =
        std::filesystem::temp_directory_path() / "swa_regression_build";
    std::filesystem::remove_all(dir);

    EXPECT_EXIT(checkBuiltProgramOutput(dir, program, expected),
                ::testing::ExitedWithCode(EXIT_SUCCESS), "");

    std::filesystem::remove_all(dir);
  }
};

TEST_F(RegressionTest, ReturnLocalVariable) {
  const std::string program = R"(
    dialect:english;
    func get() int {
      let x int := 5;
      return x;
    }
    start() int {
      print(get());
      return 0;
    }
  )";

  expectOutput(program, "5");
}

TEST_F(RegressionTest, ReturnArrayElement) {
  const std::string program = R"(
    dialect:english;
    func second() int {
      let a [2]int := [1, 2];
      return a[1];
    }
    start() int {
      print(second());
      return 0;
    }
  )";

  expectOutput(program, "2");
}

TEST_F(RegressionTest, ArrayElementInBinaryExpr) {
  const std::string program = R"(
    dialect:english;
    start() int {
      let a [2]int := [1, 2];
      let b int := 1;
      print(a[0] + b);
      return 0;
    }
  )";

  expectOutput(program, "2");
}

TEST_F(RegressionTest, ArrayElementsInArithmetic) {
  const std::string program = R"(
    dialect:english;
    start() int {
      let a [3]int := [6, 3, 2];
      let b int := 10;
      print(b - a[1], a[0] * a[2], a[0] / a[1]);
      return 0;
    }
  )";

  expectOutput(program, "7 12 2");
}

TEST_F(RegressionTest, ArrayElementAsCallArgument) {
  const std::string program = R"(
    dialect:english;
    func inc(v int) int {
      return v + 1;
    }
    start() int {
      let a [2]int := [1, 2];
      print(inc(a[1]));
      return 0;
    }
  )";

  expectOutput(program, "3");
}

TEST_F(RegressionTest, ArrayParameterKeepsDeclaredSize) {
  const std::string program = R"(
    dialect:english;
    func takes_three(a [3]int) int {
      return 1;
    }
    start() int {
      let x [3]int := [7, 8, 9];
      print(takes_three(x));
      return 0;
    }
  )";

  expectOutput(program, "1");
}

TEST_F(RegressionTest, IfTrueBranchExecutes) {
  const std::string program = R"(
    dialect:english;
    start() int {
      if 1 < 2 {
        print("yes\n");
      }
      print("after\n");
      return 0;
    }
  )";

  expectOutput(program, "yes\nafter\n");
}

TEST_F(RegressionTest, IfElseBranchExecutes) {
  const std::string program = R"(
    dialect:english;
    start() int {
      if 2 < 1 {
        print("then\n");
      } else {
        print("else\n");
      }
      return 0;
    }
  )";

  expectOutput(program, "else\n");
}

TEST_F(RegressionTest, ComparisonOperators) {
  const std::string program = R"(
    dialect:english;
    start() int {
      print(1 < 2, 2 > 1, 2 >= 2, 3 <= 2);
      return 0;
    }
  )";

  expectOutput(program, "true true true false");
}

TEST_F(RegressionTest, EqualityOperator) {
  const std::string program = R"(
    dialect:english;
    start() int {
      print(1 = 1);
      return 0;
    }
  )";

  expectOutput(program, "true");
}

TEST_F(RegressionTest, NotEqualOperator) {
  const std::string program = R"(
    dialect:english;
    start() int {
      let x int := 3;
      let a [2]int := [3, 5];
      let f float := 1.5;
      let b bool := true;
      print(1 != 2, x != a[0], a[1] != x, f != 1.5, b != false);
      return 0;
    }
  )";

  expectOutput(program, "true false true false true");
}

TEST_F(RegressionTest, NotEqualInIfCondition) {
  const std::string program = R"(
    dialect:english;
    start() int {
      let x int := 4;
      if x != 4 {
        print("different\n");
      } else {
        print("same\n");
      }
      return 0;
    }
  )";

  expectOutput(program, "same\n");
}

TEST_F(RegressionTest, NotEqualOnStringsIsReported) {
  const std::string program = R"(
    dialect:english;
    start() int {
      let s bool := "a" != "b";
      return 0;
    }
  )";

  expectOutputContains(program,
                       "The '!=' operator is not supported for type 'String'");
}

TEST_F(RegressionTest, PrintFloat) {
  const std::string program = R"(
    dialect:english;
    start() int {
      print(1.5);
      return 0;
    }
  )";

  expectOutput(program, "1.500000");
}

TEST_F(RegressionTest, FloatAddition) {
  const std::string program = R"(
    dialect:english;
    start() int {
      let x float := 1.5;
      let y float := 2.5;
      print(x + y);
      return 0;
    }
  )";

  expectOutput(program, "4.000000");
}

TEST_F(RegressionTest, UnaryNot) {
  const std::string program = R"(
    dialect:english;
    start() int {
      let b bool := !true;
      print(b);
      return 0;
    }
  )";

  expectOutput(program, "false");
}

TEST_F(RegressionTest, UnaryNotVariable) {
  const std::string program = R"(
    dialect:english;
    start() int {
      let a bool := false;
      let b bool := !a;
      print(b);
      return 0;
    }
  )";

  expectOutput(program, "true");
}

TEST_F(RegressionTest, UnaryNotOnIntIsReported) {
  const std::string program = R"(
    dialect:english;
    start() int {
      let b bool := !5;
      return 0;
    }
  )";

  expectOutputContains(program,
                       "The '!' operator cannot be applied to type 'Int'.");
}

TEST_F(RegressionTest, UnaryMinusVariable) {
  const std::string program = R"(
    dialect:english;
    start() int {
      let x int := 5;
      print(-x);
      return 0;
    }
  )";

  expectOutput(program, "-5");
}

TEST_F(RegressionTest, UnaryMinusFloatVariable) {
  const std::string program = R"(
    dialect:english;
    start() int {
      let x float := 1.5;
      print(-x);
      return 0;
    }
  )";

  expectOutput(program, "-1.500000");
}

TEST_F(RegressionTest, ReturnTypeMismatchIsReported) {
  const std::string program = R"(
    dialect:english;
    func f() int {
      return "not an int";
    }
    start() int {
      print(f());
      return 0;
    }
  )";

  expectOutputContains(program, "type check error");
}

TEST_F(RegressionTest, CallArgumentCountIsChecked) {
  const std::string program = R"(
    dialect:english;
    func add(a int, b int) int {
      return a + b;
    }
    start() int {
      print(add(1));
      return 0;
    }
  )";

  expectOutputContains(program, "type check error");
}

TEST_F(RegressionTest, CallArgumentCountIsCheckedBeforeDefinition) {
  const std::string program = R"(
    dialect:english;
    start() int {
      print(add(1));
      return 0;
    }
    func add(a int, b int) int {
      return a + b;
    }
  )";

  expectOutputContains(program,
                       "Function 'add' expects 2 argument(s) but got 1");
}

TEST_F(RegressionTest, DistinctStructTypesAreIncompatible) {
  const std::string program = R"(
    dialect:english;
    struct A {
      x int,
    }
    struct B {
      x int,
    }
    start() int {
      let a A;
      let b B := a;
      return 0;
    }
  )";

  expectOutputContains(program, "type check error");
}

TEST_F(RegressionTest, MultiplicationErrorIsLabelledMultiplication) {
  const std::string program = R"(
    dialect:english;
    start() int {
      let a int := 1 * "x";
      return 0;
    }
  )";

  expectOutputContains(program, "Type mismatch in multiplication");
}

TEST_F(RegressionTest, DivisionErrorIsLabelledDivision) {
  const std::string program = R"(
    dialect:english;
    start() int {
      let a int := 1 / "x";
      return 0;
    }
  )";

  expectOutputContains(program, "Type mismatch in division");
}

TEST_F(RegressionTest, LargeVariableInsideIf) {
  const std::string program = R"(
    dialect:english;
    start() int {
      if 1 < 2 {
        let big [20000]int;
        print("inside\n");
      }
      print("after\n");
      return 0;
    }
  )";

  expectOutput(program, "inside\nafter\n");
}

TEST_F(RegressionTest, LargeVariableInsideUntakenElse) {
  const std::string program = R"(
    dialect:english;
    start() int {
      if 1 < 2 {
        print("then\n");
      } else {
        let big [20000]int;
        print("else\n");
      }
      return 0;
    }
  )";

  expectOutput(program, "then\n");
}

TEST_F(RegressionTest, LargeVariableInsideIfWithEarlyReturn) {
  const std::string program = R"(
    dialect:english;
    func f() int {
      if 1 < 2 {
        let big [20000]int;
        return 1;
      }
      return 0;
    }
    start() int {
      print(f());
      return 0;
    }
  )";

  expectOutput(program, "1");
}

TEST_F(RegressionTest, LargeVariableInFunctionWithEarlyReturn) {
  const std::string program = R"(
    dialect:english;
    func f() int {
      let big [20000]int;
      if 1 < 2 {
        return 1;
      }
      return 0;
    }
    start() int {
      print(f());
      return 0;
    }
  )";

  expectOutput(program, "1");
}

TEST_F(RegressionTest, LargeVariableKeepsInitializer) {
  const std::string program = R"(
    dialect:english;
    start() int {
      let big [20000]int := [)" + repeatedList(7, 20000) +
                              R"(];
      print(big[0], big[19999]);
      return 0;
    }
  )";

  expectOutput(program, "7 7");
}

TEST_F(RegressionTest, LargeVariableWithNonConstantInitializer) {
  const std::string program = R"(
    dialect:english;
    start() int {
      let k int := 3;
      let big [20000]int := [k, )" + repeatedList(7, 19999) +
                              R"(];
      print(big[0], big[1], big[19999]);
      return 0;
    }
  )";

  expectOutput(program, "3 7 7");
}

TEST_F(RegressionTest, ArrayLiteralWithNonConstantElements) {
  const std::string program = R"(
    dialect:english;
    start() int {
      let x int := 4;
      let a [3]int := [x, x + 1, -2];
      let m [2][2]int := [[x, 2], [3, -x]];
      print(a[0], a[1], a[2], m[0][0], m[0][1], m[1][0], m[1][1]);
      return 0;
    }
  )";

  expectOutput(program, "4 5 -2 4 2 3 -4");
}

TEST_F(RegressionTest, LargeVariableWithoutInitializerIsZeroed) {
  const std::string program = R"(
    dialect:english;
    func dirty() int {
      let used [20000]int := [)" + repeatedList(7, 20000) +
                              R"(];
      return used[0];
    }
    func fresh() int {
      let big [20000]int;
      return big[0] + big[19999];
    }
    start() int {
      print(dirty(), fresh());
      return 0;
    }
  )";

  expectOutput(program, "7 0");
}

TEST_F(RegressionTest, TestModeWithPrint) {
  const std::string program = R"(
    dialect:english;
    test "prints" {
      print("hi\n");
    }
  )";

  expectTestOutput(program,
                   "[RUN] swa_test_prints\nhi\n  -> \x1B[32m[PASS]\x1B[0m\n");
}

TEST_F(RegressionTest, TestModeRunsTestsNotUserMain) {
  const std::string program = R"(
    dialect:english;
    start() int {
      print("user main\n");
      return 0;
    }
    test "runs" {
      print("in test\n");
    }
  )";

  expectTestOutput(program,
                   "[RUN] swa_test_runs\nin test\n  -> \x1B[32m[PASS]\x1B[0m\n");
}

TEST_F(RegressionTest, BuildProducesWorkingExecutable) {
  const std::string program = R"(
    dialect:english;
    start() int {
      print("built\n");
      return 0;
    }
  )";

  expectBuiltProgramOutput(program, "built\n");
}

TEST_F(RegressionTest, ArrayVariableCopy) {
  const std::string program = R"(
    dialect:english;
    start() int {
      let a [3]int := [1, 2, 3];
      let b [3]int := a;
      print(b[0], b[2]);
      return 0;
    }
  )";

  expectOutput(program, "1 3");
}

TEST_F(RegressionTest, StatementAfterReturnIsIgnored) {
  const std::string program = R"(
    dialect:english;
    func f() int {
      return 1;
      print("unreachable");
    }
    start() int {
      print(f());
      return 0;
    }
  )";

  expectOutput(program, "1");
}

TEST_F(RegressionTest, FloatSubtraction) {
  const std::string program = R"(
    dialect:english;
    start() int {
      let x float := 3.0;
      let y float := 2.0;
      print(x - y);
      return 0;
    }
  )";

  expectOutput(program, "1.000000");
}

TEST_F(RegressionTest, FloatMultiplication) {
  const std::string program = R"(
    dialect:english;
    start() int {
      let x float := 3.0;
      let y float := 2.0;
      print(x * y);
      return 0;
    }
  )";

  expectOutput(program, "6.000000");
}

TEST_F(RegressionTest, FloatDivision) {
  const std::string program = R"(
    dialect:english;
    start() int {
      let x float := 3.0;
      let y float := 2.0;
      print(x / y);
      return 0;
    }
  )";

  expectOutput(program, "1.500000");
}

TEST_F(RegressionTest, LogicalAnd) {
  const std::string program = R"(
    dialect:english;
    start() int {
      print(true && false, true && true);
      return 0;
    }
  )";

  expectOutput(program, "false true");
}

TEST_F(RegressionTest, LogicalAndBindsLooserThanComparison) {
  const std::string program = R"(
    dialect:english;
    start() int {
      let x int := 5;
      print(x > 1 && x < 10, x > 1 && x > 9);
      return 0;
    }
  )";

  expectOutput(program, "true false");
}

TEST_F(RegressionTest, LogicalOr) {
  const std::string program = R"(
    dialect:english;
    start() int {
      print(false || true, false || false);
      return 0;
    }
  )";

  expectOutput(program, "true false");
}

TEST_F(RegressionTest, LogicalAndShortCircuits) {
  const std::string program = R"(
    dialect:english;
    func loud() bool {
      print("evaluated\n");
      return true;
    }
    start() int {
      let b bool := false && loud();
      print(b);
      return 0;
    }
  )";

  expectOutput(program, "false");
}

TEST_F(RegressionTest, LogicalOrShortCircuits) {
  const std::string program = R"(
    dialect:english;
    func loud() bool {
      print("evaluated\n");
      return false;
    }
    start() int {
      let b bool := true || loud();
      let x int := 5;
      print(b, x < 0 || x > 1);
      return 0;
    }
  )";

  expectOutput(program, "true true");
}

TEST_F(RegressionTest, GlobalArrayVariable) {
  const std::string program = R"(
    dialect:english;
    let g [2]int := [1, 2];
    start() int {
      print(g[1]);
      return 0;
    }
  )";

  expectOutput(program, "2");
}

TEST_F(RegressionTest, FormattedPrintArrayElement) {
  const std::string program = R"(
    dialect:english;
    start() int {
      let a [2]int := [1, 2];
      print_f("%d\n", a[1]);
      return 0;
    }
  )";

  expectOutput(program, "2\n");
}

TEST_F(RegressionTest, FormattedPrintUndefinedVariableIsReported) {
  const std::string program = R"(
    dialect:english;
    start() int {
      print_f("%d\n", nope);
      return 0;
    }
  )";

  expectOutputContains(program, "nope does not exist");
}

TEST_F(RegressionTest, AssertEqualOnArrayElementInTest) {
  const std::string program = R"(
    dialect:english;
    test "array" {
      let a [2]int := [1, 2];
      assert_equal a[1], 2;
    }
  )";

  expectTestOutput(program, passedTest("array"));
}

TEST_F(RegressionTest, AssertNotEqual) {
  const std::string program = R"(
    dialect:english;
    test "t" {
      assert_not_equal 1, 2;
    }
  )";

  expectTestOutput(program, passedTest("t"));
}

TEST_F(RegressionTest, AssertLessThan) {
  const std::string program = R"(
    dialect:english;
    test "t" {
      assert_less_than 1, 2;
    }
  )";

  expectTestOutput(program, passedTest("t"));
}

TEST_F(RegressionTest, AssertLessThanOrEquals) {
  const std::string program = R"(
    dialect:english;
    test "t" {
      assert_less_than_or_equals 2, 2;
    }
  )";

  expectTestOutput(program, passedTest("t"));
}

TEST_F(RegressionTest, AssertGreaterThan) {
  const std::string program = R"(
    dialect:english;
    test "t" {
      assert_greater_than 2, 1;
    }
  )";

  expectTestOutput(program, passedTest("t"));
}

TEST_F(RegressionTest, AssertGreaterThanOrEquals) {
  const std::string program = R"(
    dialect:english;
    test "t" {
      assert_greater_than_or_equals 2, 2;
    }
  )";

  expectTestOutput(program, passedTest("t"));
}

TEST_F(RegressionTest, EmptySourceReportsMissingMain) {
  expectOutputContains("", "main");
}

TEST_F(RegressionTest, LargeArrayVariableCopy) {
  const std::string program = R"(
    dialect:english;
    start() int {
      let big [20000]int := [)" + repeatedList(5, 20000) +
                              R"(];
      let copy [20000]int := big;
      print(copy[0], copy[19999]);
      return 0;
    }
  )";

  expectOutput(program, "5 5");
}
