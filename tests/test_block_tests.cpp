#include "support/jit_output_test.h"

#include <string>

TEST_F(JITOutputTest, TestFrameworkAssertEqual) {
  std::string program = R"(
    dialect:english;

    func add_not_impl(a int, b int)int {
      return -1;
    }

    func add(a int, b int)int {
      return a + b;
    }

    test "assert equal success" {
      let result int := add(5, 5);

      assert_equal result, 10;
      assert_equal result, 11;
    }
  )";

  assertSwaTestOutput(
      program,
      "[RUN] swa_test_assert_equal_success\n  -> \x1B[31m[FAIL]\x1B[0m "
      "Expected 11, but got 10\n");
}

TEST_F(JITOutputTest, TestFrameworkAssertTrue) {
  std::string program = R"(
    dialect:english;
    test "assert true" {
      let b bool := false;
      assert_true 1 < 2;
      assert_true b;
    }
  )";

  assertSwaTestOutput(program,
                      "[RUN] swa_test_assert_true\n  -> \x1B[31m[FAIL]\x1B[0m "
                      "Expected true, but got false\n");
}

TEST_F(JITOutputTest, TestFrameworkAssertTrueOnInt) {
  std::string program = R"(
    dialect:english;
    test "t" {
      assert_true 3;
    }
  )";

  assertSwaTestOutput(
      program, "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n  --> "
               "swa_source:4:19\n   |\n 4 |       assert_true 3;\n   |         "
               "          \x1B[1;31m^\x1B[0m assert_true "
               "expects Bool but got Int\n\n");
}

TEST_F(JITOutputTest, TestFrameworkAssertFalse) {
  std::string program = R"(
    dialect:english;
    test "passes" {
      assert_false 2 < 1;
    }
    test "fails" {
      let b bool := true;
      assert_false b;
    }
  )";

  assertSwaTestOutput(program,
                      "[RUN] swa_test_passes\n  -> \x1B[32m[PASS]\x1B[0m\n"
                      "[RUN] swa_test_fails\n  -> \x1B[31m[FAIL]\x1B[0m "
                      "Expected false, but got true\n");
}

TEST_F(JITOutputTest, TestFrameworkAssertFalseOnInt) {
  std::string program = R"(
    dialect:english;
    test "t" {
      assert_false 3;
    }
  )";

  assertSwaTestOutput(
      program, "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n  --> "
               "swa_source:4:20\n   |\n 4 |       assert_false 3;\n   |        "
               "            \x1B[1;31m^\x1B[0m assert_false "
               "expects Bool but got Int\n\n");
}

TEST_F(JITOutputTest, TestFrameworkComparisonAsserts) {
  std::string program = R"(
    dialect:english;
    test "passes" {
      let x int := 2;
      let f float := 1.5;
      assert_not_equal 1, x;
      assert_less_than 1, x;
      assert_less_than_or_equals x, 2;
      assert_greater_than x, 1;
      assert_greater_than_or_equals 2, x;
      assert_less_than f, 2.5;
      assert_not_equal true, false;
    }
    test "fails" {
      let x int := 2;
      let f float := 1.5;
      assert_not_equal x, 2;
      assert_less_than 3, x;
      assert_less_than_or_equals 3, x;
      assert_greater_than 1, x;
      assert_greater_than_or_equals 1, x;
      assert_greater_than f, 2.5;
      assert_not_equal false, false;
    }
  )";

  assertSwaTestOutput(
      program, "[RUN] swa_test_passes\n  -> \x1B[32m[PASS]\x1B[0m\n"
               "[RUN] swa_test_fails\n"
               "  -> \x1B[31m[FAIL]\x1B[0m Expected 2 != 2\n"
               "  -> \x1B[31m[FAIL]\x1B[0m Expected 3 < 2\n"
               "  -> \x1B[31m[FAIL]\x1B[0m Expected 3 <= 2\n"
               "  -> \x1B[31m[FAIL]\x1B[0m Expected 1 > 2\n"
               "  -> \x1B[31m[FAIL]\x1B[0m Expected 1 >= 2\n"
               "  -> \x1B[31m[FAIL]\x1B[0m Expected 1.500000 > 2.500000\n"
               "  -> \x1B[31m[FAIL]\x1B[0m Expected false != false\n");
}

TEST_F(JITOutputTest, TestFrameworkComparisonAssertTypeMismatch) {
  std::string program = R"(
    dialect:english;
    test "t" {
      assert_less_than 1, 2.5;
    }
  )";

  assertSwaTestOutput(
      program,
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in comparison\n  --> "
      "swa_source:4:7\n   |\n 4 |       assert_less_than 1, 2.5;\n   |       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m Cannot compare Int with Float\n\n");
}

TEST_F(JITOutputTest, TestFrameworkAssertEqualFloatsStringsAndBools) {
  std::string program = R"(
    dialect:english;
    test "passes" {
      let f float := 1.5;
      let s string := "abc";
      let p *int := zero;
      assert_equal f, 1.5;
      assert_equal s, "abc";
      assert_equal true, true;
      assert_equal p, zero;
      assert_not_equal s, "abd";
    }
    test "fails" {
      let f float := 1.5;
      let s string := "abc";
      assert_equal f, 2.5;
      assert_equal s, "abd";
      assert_equal true, false;
      assert_not_equal s, "abc";
    }
  )";

  assertSwaTestOutput(
      program,
      "[RUN] swa_test_passes\n  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_fails\n"
      "  -> \x1B[31m[FAIL]\x1B[0m Expected 2.500000, but got 1.500000\n"
      "  -> \x1B[31m[FAIL]\x1B[0m Expected \"abd\", but got \"abc\"\n"
      "  -> \x1B[31m[FAIL]\x1B[0m Expected false, but got true\n"
      "  -> \x1B[31m[FAIL]\x1B[0m Expected \"abc\" != \"abc\"\n");
}

TEST_F(JITOutputTest, TestFrameworkAssertEqualTypeMismatch) {
  std::string program = R"(
    dialect:english;
    test "t" {
      assert_equal "a", 1;
    }
  )";

  assertSwaTestOutput(
      program,
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in comparison\n  --> "
      "swa_source:4:7\n   |\n 4 |       assert_equal \"a\", 1;\n   |       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m Cannot compare String with Int\n\n");
}

TEST_F(JITOutputTest, TestFrameworkFailingTestIsNotReportedAsPassed) {
  std::string program = R"(
    dialect:english;
    test "fails" {
      assert_equal 1, 2;
    }
    test "passes" {
      assert_equal 2, 2;
    }
  )";

  assertSwaTestOutput(program,
                      "[RUN] swa_test_fails\n  -> \x1B[31m[FAIL]\x1B[0m "
                      "Expected 2, but got 1\n[RUN] swa_test_passes\n  -> "
                      "\x1B[32m[PASS]\x1B[0m\n");
}

TEST_F(JITOutputTest, TestFrameworkExitStatus) {
  std::string failing = R"(
    dialect:english;
    test "fails" {
      assert_equal 1, 2;
    }
    test "passes" {
      assert_equal 2, 2;
    }
  )";
  std::string passing = R"(
    dialect:english;
    test "passes" {
      assert_equal 2, 2;
    }
  )";
  std::string invalid = R"(
    dialect:english;
    test "t" {
      assert_true 3;
    }
  )";

  testing::internal::CaptureStdout();
  SwaCompiler swa;
  int failingStatus = swa.Test(failing);
  int passingStatus = swa.Test(passing);
  int invalidStatus = swa.Test(invalid);
  testing::internal::GetCapturedStdout();

  EXPECT_EQ(failingStatus, 1);
  EXPECT_EQ(passingStatus, 0);
  EXPECT_EQ(invalidStatus, 1);
}
