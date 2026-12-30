#include "support/jit_output_test.h"

#include <string>

TEST_F(JITOutputTest, French_Error_Break_Without_Semicolon) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      arreter
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur\x1B[0m: 'arreter' doit se terminer par un "
      "point-virgule\n"
      "  --> swa_source:4:7\n"
      "   |\n"
      " 4 |       arreter\n"
      "   |       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\n"
      "   | \x1B[1;36maide\x1B[0m: ajoutez ; après 'arreter'\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Break_Outside_A_Loop) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      arreter;
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: arreter mal placé\n"
      "  --> swa_source:4:7\n"
      "   |\n"
      " 4 |       arreter;\n"
      "   |       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m 'arreter' ne peut être utilisé que "
      "dans une boucle 'tantque'\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Missing_Return_After_While) {
  std::string program = R"(
    dialect:english;
    func f(x int) int {
      while x < 3 {
        return x;
      }
    }
    start() int {
      print(f(0));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Missing return\n"
      "  --> swa_source:7:5\n"
      "   |\n"
      " 7 |     }\n"
      "   |     \x1B[1;31m^\x1B[0m Every path must return Int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Missing_Return_After_Break) {
  std::string program = R"(
    dialect:english;
    func f(x int) int {
      while true {
        if x > 3 {
          break;
        }
        x := x + 1;
      }
    }
    start() int {
      print(f(0));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Missing return\n"
      "  --> swa_source:10:5\n"
      "   |\n"
      " 10 |     }\n"
      "   |     \x1B[1;31m^\x1B[0m Every path must return Int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Return_Inside_Endless_Loop) {
  std::string program = R"(
    dialect:english;
    func f(x int) int {
      while true {
        x := x + 1;
        while true {
          break;
        }
        if x > 4 {
          return x;
        }
      }
    }
    start() int {
      print(f(0));
      return 0;
    }
  )";

  assertSwaOutput(program, "5");
}

TEST_F(JITOutputTest, While_Loop) {
  std::string program = R"(
    dialect:english;
    start() int {
      let i int := 0;
      let sum int := 0;
      while i < 5 {
        sum := sum + i;
        i := i + 1;
      }
      print(i, sum);
      return 0;
    }
  )";

  assertSwaOutput(program, "5 10");
}

TEST_F(JITOutputTest, While_Loop_Never_Entered) {
  std::string program = R"(
    dialect:english;
    start() int {
      while false {
        print("never");
      }
      print("done");
      return 0;
    }
  )";

  assertSwaOutput(program, "done");
}

TEST_F(JITOutputTest, Nested_While_Loops) {
  std::string program = R"(
    dialect:english;
    start() int {
      let row int := 0;
      while row < 3 {
        let col int := 0;
        while col < 3 {
          print_f("%d", row * col);
          col := col + 1;
        }
        row := row + 1;
      }
      return 0;
    }
  )";

  assertSwaOutput(program, "000012024");
}

TEST_F(JITOutputTest, Return_From_While_Loop) {
  std::string program = R"(
    dialect:english;
    func first_square_over(n int) int {
      let i int := 0;
      while true {
        if i * i > n {
          return i;
        }
        i := i + 1;
      }
      return -1;
    }
    start() int {
      print(first_square_over(50));
      return 0;
    }
  )";

  assertSwaOutput(program, "8");
}

TEST_F(JITOutputTest, While_Break_And_Continue) {
  std::string program = R"(
    dialect:english;
    start() int {
      let i int := 0;
      let sum int := 0;
      while i < 10 {
        i := i + 1;
        if i = 3 {
          continue;
        }
        if i = 7 {
          break;
        }
        sum := sum + i;
      }
      print(i, sum);
      return 0;
    }
  )";

  assertSwaOutput(program, "7 18");
}

TEST_F(JITOutputTest, Break_Leaves_Only_The_Inner_Loop) {
  std::string program = R"(
    dialect:english;
    start() int {
      let j int := 0;
      while true {
        let k int := 0;
        while true {
          k := k + 1;
          if k = 2 {
            break;
          }
        }
        j := j + k;
        if j > 5 {
          break;
        }
      }
      print(j);
      return 0;
    }
  )";

  assertSwaOutput(program, "6");
}

TEST_F(JITOutputTest, Break_And_Continue_Free_Heap_Variables) {
  std::string program = R"(
    dialect:english;
    start() int {
      let i int := 0;
      while i < 100 {
        let big [100000]int;
        i := i + 1;
        if i < 50 {
          let inner [100000]int;
          continue;
        }
        break;
      }
      print(i);
      return 0;
    }
  )";

  assertSwaOutput(program, "50");
}

TEST_F(JITOutputTest, Break_Outside_Loop) {
  std::string program = R"(
    dialect:english;
    start() int {
      break;
      return 0;
    }
  )";

  assertSwaOutput(
      program,
      "\x1B[1;31mtype check error\x1B[0m: Invalid break\n  --> swa_source:4:7\n"
      "   |\n 4 |       break;\n   |       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m 'break' can only be used "
      "inside a 'while' loop\n\n");
}

TEST_F(JITOutputTest, Continue_Outside_Loop) {
  std::string program = R"(
    dialect:english;
    func f() {
      if true {
        continue;
      }
    }
    start() int {
      f();
      return 0;
    }
  )";

  assertSwaOutput(
      program,
      "\x1B[1;31mtype check error\x1B[0m: Invalid continue\n  --> "
      "swa_source:5:9\n   |\n 5 |         continue;\n   |         "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m 'continue' can only be used "
      "inside a 'while' loop\n\n");
}

TEST_F(JITOutputTest, While_Loop_Declarations_Reuse_Stack) {
  std::string program = R"(
    dialect:english;
    start() int {
      let i int := 0;
      let total int := 0;
      while i < 1000000 {
        let buffer [256]int;
        let pair [2]int := [i, 1];
        total := total + buffer[0] + pair[1];
        i := i + 1;
      }
      print(total);
      return 0;
    }
  )";

  assertSwaOutput(program, "1000000");
}

TEST_F(JITOutputTest, While_Condition_Must_Be_Bool) {
  std::string program = R"(
    dialect:english;
    start() int {
      while 1 {
      }
      return 0;
    }
  )";

  std::string output = runAndCapture([&]() {
    SwaCompiler swa;
    swa.Run(program);
  });
  EXPECT_NE(output.find("The condition of a 'while' must be of type 'Bool' "
                        "but got 'Int'."),
            std::string::npos)
      << output;
}
