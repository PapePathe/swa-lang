#include "support/jit_output_test.h"

#include <string>
#include <unistd.h>

TEST_F(JITOutputTest, French_Error_Formatted_Print_Of_An_Error) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      afficher_f("%s", erreur("a"));
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: afficher_f ne peut pas utiliser cet "
      "argument\n"
      "  --> swa_source:4:24\n"
      "   |\n"
      " 4 |       afficher_f(\"%s\", erreur(\"a\"));\n"
      "   |                        "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m impossible de formater une valeur "
      "de type erreur\n"
      "   | \x1B[1;36maide\x1B[0m: Utilisez chaine pour obtenir le message "
      "d'une erreur.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Never_Checked) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := "36";
      let age int, err error := x;
      print(age + 1);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The error err is never checked\n"
      "  --> swa_source:5:20\n"
      "   |\n"
      " 5 |       let age int, err error := x;\n"
      "   |                    \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m a failure would go unnoticed\n"
      "   | \x1B[1;36mhelp\x1B[0m: check it, such as: if err != zero { ... }\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Never_Checked_After_One_Value) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let numbers []int;
      let err error := ints::add(&numbers, 1);
      print(size(numbers));
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The error err is never checked\n"
      "  --> swa_source:5:7\n"
      "   |\n"
      " 5 |       let err error := ints::add(&numbers, 1);\n"
      "   |       \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m a failure would go unnoticed\n"
      "   | \x1B[1;36mhelp\x1B[0m: check it, such as: if err != zero { ... }\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Never_Checked_After_A_Second_Assignment) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := 36;
      let age int, err error := x;
      age, err := x;
      err := zero;
      print(age);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The error err is never checked\n"
      "  --> swa_source:5:20\n"
      "   |\n"
      " 5 |       let age int, err error := x;\n"
      "   |                    \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m a failure would go unnoticed\n"
      "   | \x1B[1;36mhelp\x1B[0m: check it, such as: if err != zero { ... }\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Never_Checked_With_The_Same_Name) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := 36;
      let first int, err error := x;
      let second int, err error := x;
      print(first, second, err);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The error err is never checked\n"
      "  --> swa_source:5:22\n"
      "   |\n"
      " 5 |       let first int, err error := x;\n"
      "   |                      \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m a failure would go unnoticed\n"
      "   | \x1B[1;36mhelp\x1B[0m: check it, such as: if err != zero { ... }\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Never_Checked_In_An_Inner_Block) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := 36;
      let age int, err error := x;
      if age > 1 {
        let other int, err error := x;
        print(other);
      }
      print(err);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The error err is never checked\n"
      "  --> swa_source:7:24\n"
      "   |\n"
      " 7 |         let other int, err error := x;\n"
      "   |                        \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m a failure would go unnoticed\n"
      "   | \x1B[1;36mhelp\x1B[0m: check it, such as: if err != zero { ... }\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Never_Checked_Waits_For_The_Other_Errors) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := 36;
      let age int, err error := x;
      print(agee);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: agee does not exist\n"
      "  --> swa_source:6:13\n"
      "   |\n"
      " 6 |       print(agee);\n"
      "   |             \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Never_Checked) {
  std::string program = R"swa(
    dialecte:french;
    demarrer() entier {
      variable x any := "36";
      variable age entier, err erreur := x;
      afficher(age);
      retourner 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: l'erreur err n'est jamais vérifiée\n"
      "  --> swa_source:5:28\n"
      "   |\n"
      " 5 |       variable age entier, err erreur := x;\n"
      "   |                            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m un échec passerait inaperçu\n"
      "   | \x1B[1;36maide\x1B[0m: vérifiez-la, comme : si err != zero { ... }\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Checked_In_Each_Way) {
  std::string program = R"swa(
    dialect:english;
    struct Answer {
      problem error
    }
    func read(x any) (int, error) {
      let n int, err error := x;
      return n, err;
    }
    func show(err error) {
      print(err, "");
    }
    func forget(err error) {
      print("forgotten", "");
    }
    func change(err *error) {
      print("address", "");
    }
    start() int {
      let a int, err1 error := read("a");
      if err1 != zero {
        print("compared", "");
      }
      let b int, err2 error := read("a");
      show(err2);
      let c int, err3 error := read(1);
      let answer Answer := Answer{problem: err3};
      print(answer.problem, "");
      let d int, err4 error := read(1);
      print(string(err4), "");
      let e int, err5 error := read(1);
      change(&err5);
      forget(err1);
      return 0;
    }
  )swa";

  assertSwaOutput(program,
                  "compared the value is a string, not an int no error no "
                  "error address forgotten ");
}

TEST_F(JITOutputTest, Error_Checked_By_A_Loop) {
  std::string program = R"swa(
    dialect:english;
    func next(n int) (int, error) {
      if n = 3 {
        return n, error("the end");
      }
      return n + 1, zero;
    }
    start() int {
      let n int, err error := next(0);
      while err = zero {
        n, err := next(n);
      }
      print(n);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "3");
}

TEST_F(JITOutputTest, Error_Thrown_Away) {
  std::string program = R"swa(
    dialect:english;
    func check(n int) error {
      if n < 0 {
        return error("too small");
      }
      return zero;
    }
    start() int {
      check(1);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The error of check is never checked\n"
      "  --> swa_source:10:7\n"
      "   |\n"
      " 10 |       check(1);\n"
      "   |       \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m a failure would go unnoticed\n"
      "   | \x1B[1;36mhelp\x1B[0m: check it, such as: if check(...) != zero { ... }\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Thrown_Away_With_Values) {
  std::string program = R"swa(
    dialect:english;
    func divide(a int, b int) (int, error) {
      if b = 0 {
        return 0, error("cannot divide by zero");
      }
      return ints::divide(a, b);
    }
    start() int {
      divide(4, 2);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The error of divide is never checked\n"
      "  --> swa_source:10:7\n"
      "   |\n"
      " 10 |       divide(4, 2);\n"
      "   |       \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m a failure would go unnoticed\n"
      "   | \x1B[1;36mhelp\x1B[0m: store the results and check the error, such as: let value int, err error := divide(...);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Thrown_Away_From_The_Library) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let numbers []int;
      ints::add(&numbers, 1);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The error of ints::add is never checked\n"
      "  --> swa_source:5:7\n"
      "   |\n"
      " 5 |       ints::add(&numbers, 1);\n"
      "   |       \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m a failure would go unnoticed\n"
      "   | \x1B[1;36mhelp\x1B[0m: check it, such as: if ints::add(...) != zero { ... }\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Thrown_Away_In_A_Loop) {
  std::string program = R"swa(
    dialect:english;
    func check(n int) error {
      if n < 0 {
        return error("too small");
      }
      return zero;
    }
    start() int {
      let i int := 0;
      while i < 3 {
        if i > 1 {
          check(i);
        }
        i := i + 1;
      }
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The error of check is never checked\n"
      "  --> swa_source:13:11\n"
      "   |\n"
      " 13 |           check(i);\n"
      "   |           \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m a failure would go unnoticed\n"
      "   | \x1B[1;36mhelp\x1B[0m: check it, such as: if check(...) != zero { ... }\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Thrown_Away_Then_Never_Checked) {
  std::string program = R"swa(
    dialect:english;
    func check(n int) error {
      if n < 0 {
        return error("too small");
      }
      return zero;
    }
    start() int {
      check(1);
      let err error := check(2);
      check(3);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The error of check is never checked\n"
      "  --> swa_source:10:7\n"
      "   |\n"
      " 10 |       check(1);\n"
      "   |       \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m a failure would go unnoticed\n"
      "   | \x1B[1;36mhelp\x1B[0m: check it, such as: if check(...) != zero { ... }\n"
      "\n"
      "\x1B[1;31mtype check error\x1B[0m: The error err is never checked\n"
      "  --> swa_source:11:7\n"
      "   |\n"
      " 11 |       let err error := check(2);\n"
      "   |       \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m a failure would go unnoticed\n"
      "   | \x1B[1;36mhelp\x1B[0m: check it, such as: if err != zero { ... }\n"
      "\n"
      "\x1B[1;31mtype check error\x1B[0m: The error of check is never checked\n"
      "  --> swa_source:12:7\n"
      "   |\n"
      " 12 |       check(3);\n"
      "   |       \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m a failure would go unnoticed\n"
      "   | \x1B[1;36mhelp\x1B[0m: check it, such as: if check(...) != zero { ... }\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Thrown_Away_Waits_For_The_Other_Errors) {
  std::string program = R"swa(
    dialect:english;
    func check(n int) error {
      if n < 0 {
        return error("too small");
      }
      return zero;
    }
    start() int {
      check(1);
      print(agee);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: agee does not exist\n"
      "  --> swa_source:11:13\n"
      "   |\n"
      " 11 |       print(agee);\n"
      "   |             \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Thrown_Away_In_Test_Block) {
  std::string program = R"swa(
    dialect:english;
    func check(n int) error {
      if n < 0 {
        return error("too small");
      }
      return zero;
    }
    test "check" {
      check(1);
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The error of check is never checked\n"
      "  --> swa_source:10:7\n"
      "   |\n"
      " 10 |       check(1);\n"
      "   |       \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m a failure would go unnoticed\n"
      "   | \x1B[1;36mhelp\x1B[0m: check it, such as: if check(...) != zero { ... }\n"
      "\n";

  assertSwaTestOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Thrown_Away) {
  std::string program = R"swa(
    dialecte:french;
    fonction verifier(n entier) erreur {
      si n < 0 {
        retourner erreur("trop petit");
      }
      retourner zero;
    }
    demarrer() entier {
      verifier(1);
      retourner 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: l'erreur de verifier n'est jamais vérifiée\n"
      "  --> swa_source:10:7\n"
      "   |\n"
      " 10 |       verifier(1);\n"
      "   |       \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m un échec passerait inaperçu\n"
      "   | \x1B[1;36maide\x1B[0m: vérifiez-la, comme : si verifier(...) != zero { ... }\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Thrown_Away_With_Values) {
  std::string program = R"swa(
    dialecte:french;
    fonction diviser(a entier, b entier) (entier, erreur) {
      si b = 0 {
        retourner 0, erreur("division par zero");
      }
      retourner ints::divide(a, b);
    }
    demarrer() entier {
      diviser(4, 2);
      retourner 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: l'erreur de diviser n'est jamais vérifiée\n"
      "  --> swa_source:10:7\n"
      "   |\n"
      " 10 |       diviser(4, 2);\n"
      "   |       \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m un échec passerait inaperçu\n"
      "   | \x1B[1;36maide\x1B[0m: gardez les résultats et vérifiez l'erreur, comme : variable valeur entier, err erreur := diviser(...);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Of_A_Call_Used_Directly) {
  std::string program = R"swa(
    dialect:english;
    func check(n int) error {
      if n < 0 {
        return error("too small");
      }
      return zero;
    }
    func show(err error) {
      print(err, "");
    }
    start() int {
      if check(-1) != zero {
        print("failed", "");
      }
      while check(1) != zero {
        print("never");
      }
      print(check(-1), "");
      show(check(1));
      print(string(check(-1)));
      return 0;
    }
  )swa";

  assertSwaOutput(program, "failed too small no error too small");
}

TEST_F(JITOutputTest, Error_In_The_Middle_Of_The_Results) {
  std::string program = R"swa(
    dialect:english;
    func measure(n int) (int, error, int) {
      return n, zero, 2;
    }
    start() int {
      measure(1);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The error must be the last value\n"
      "  --> swa_source:3:31\n"
      "   |\n"
      " 3 |     func measure(n int) (int, error, int) {\n"
      "   |                               \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this error is in position 2 of 3\n"
      "   | \x1B[1;36mhelp\x1B[0m: return the other values first, then one error, such as: (int, error)\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Before_The_Result) {
  std::string program = R"swa(
    dialect:english;
    func measure(n int) (error, int) {
      return zero, n;
    }
    start() int {
      let err error, n int := measure(1);
      print(n, err);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The error must be the last value\n"
      "  --> swa_source:3:26\n"
      "   |\n"
      " 3 |     func measure(n int) (error, int) {\n"
      "   |                          \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this error is in position 1 of 2\n"
      "   | \x1B[1;36mhelp\x1B[0m: return the other values first, then one error, such as: (int, error)\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Twice_In_The_Results) {
  std::string program = R"swa(
    dialect:english;
    func measure() (error, error) {
      return zero, zero;
    }
    start() int {
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The error must be the last value\n"
      "  --> swa_source:3:21\n"
      "   |\n"
      " 3 |     func measure() (error, error) {\n"
      "   |                     \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this error is in position 1 of 2\n"
      "   | \x1B[1;36mhelp\x1B[0m: return the other values first, then one error, such as: (int, error)\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Before_The_Result) {
  std::string program = R"swa(
    dialecte:french;
    fonction mesurer(n entier) (erreur, entier) {
      retourner zero, n;
    }
    demarrer() entier {
      retourner 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: l'erreur doit être la dernière valeur\n"
      "  --> swa_source:3:33\n"
      "   |\n"
      " 3 |     fonction mesurer(n entier) (erreur, entier) {\n"
      "   |                                 \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m cette erreur est en position 1 sur 2\n"
      "   | \x1B[1;36maide\x1B[0m: retournez d'abord les autres valeurs, puis une seule erreur, comme : (entier, erreur)\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Type_Returned_From_Function) {
  std::string program = R"(
    dialect:english;
    func check(age int) error {
      if age < 0 {
        return error("age cannot be negative");
      }
      return zero;
    }
    start() int {
      let err error := check(-1);
      if err != zero {
        print(err);
      }
      return 0;
    }
  )";

  assertSwaOutput(program, "age cannot be negative");
}

TEST_F(JITOutputTest, Error_Type_Zero_Means_No_Error) {
  std::string program = R"(
    dialect:english;
    func check(age int) error {
      if age < 0 {
        return error("age cannot be negative");
      }
      return zero;
    }
    start() int {
      if check(5) = zero {
        print("fine");
      }
      return 0;
    }
  )";

  assertSwaOutput(program, "fine");
}

TEST_F(JITOutputTest, Error_Type_Print_Without_Error) {
  std::string program = R"(
    dialect:english;
    start() int {
      let err error := zero;
      print(err);
      return 0;
    }
  )";

  assertSwaOutput(program, "no error");
}

TEST_F(JITOutputTest, Error_Type_Starts_As_Zero) {
  std::string program = R"(
    dialect:english;
    let last error;
    start() int {
      let err error;
      print(last, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "no error no error");
}

TEST_F(JITOutputTest, Error_Type_Global) {
  std::string program = R"(
    dialect:english;
    let last error := error("start");
    start() int {
      print(last);
      last := zero;
      print(last);
      return 0;
    }
  )";

  assertSwaOutput(program, "startno error");
}

TEST_F(JITOutputTest, Error_Type_Empty_Message_Is_An_Error) {
  std::string program = R"(
    dialect:english;
    start() int {
      let err error := error("");
      print(err = zero);
      return 0;
    }
  )";

  assertSwaOutput(program, "false");
}

TEST_F(JITOutputTest, Error_Type_Assignment) {
  std::string program = R"(
    dialect:english;
    start() int {
      let err error := error("no file");
      err := error("no space");
      print(err);
      err := zero;
      print(err);
      return 0;
    }
  )";

  assertSwaOutput(program, "no spaceno error");
}

TEST_F(JITOutputTest, Error_Type_As_Argument) {
  std::string program = R"(
    dialect:english;
    func show(err error) {
      print("<", err, ">");
    }
    start() int {
      show(error("late"));
      show(zero);
      return 0;
    }
  )";

  assertSwaOutput(program, "< late >< no error >");
}

TEST_F(JITOutputTest, Error_Type_To_String) {
  std::string program = R"(
    dialect:english;
    start() int {
      let err error := error("no file");
      print_f("%s!", string(err));
      return 0;
    }
  )";

  assertSwaOutput(program, "no file!");
}

TEST_F(JITOutputTest, Error_Type_In_Array) {
  std::string program = R"(
    dialect:english;
    start() int {
      let all [2]error := [error("a"), zero];
      print(all);
      return 0;
    }
  )";

  assertSwaOutput(program, "[a, no error]");
}

TEST_F(JITOutputTest, Error_Type_Keeps_A_Copy_Of_The_Message) {
  std::string program = R"(
    dialect:english;
    dep "c" {
      func strcpy(to *byte, from string) string;
    }
    start() int {
      let buffer [20]byte;
      let err error := error(strcpy(buffer, "first"));
      strcpy(buffer, "second");
      print(err);
      return 0;
    }
  )";

  assertSwaOutput(program, "first");
}

TEST_F(JITOutputTest, Error_Type_In_Wolof) {
  std::string program = R"(
    làkk:wolof;
    tàmbali() lëmm {
      dencukaay err njumte := njumte("xaalis bi doyul");
      sudee err != tus {
        wone(mbind(err));
      }
      delloo 0;
    }
  )";

  assertSwaOutput(program, "xaalis bi doyul");
}

TEST_F(JITOutputTest, Error_Error_From_Text) {
  std::string program = R"(
    dialect:english;
    start() int {
      let err error := "no file";
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n"
      "  --> swa_source:4:24\n"
      "   |\n"
      " 4 |       let err error := \"no file\";\n"
      "   |                        "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " Expected Error but got String\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Error_Message_Is_Not_Text) {
  std::string program = R"(
    dialect:english;
    start() int {
      let err error := error(5);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible argument type\n"
      "  --> swa_source:4:30\n"
      "   |\n"
      " 4 |       let err error := error(5);\n"
      "   |                              "
      "\x1B[1;31m^\x1B[0m"
      " the message of an error must be a String but got Int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Error_Without_Message) {
  std::string program = R"(
    dialect:english;
    start() int {
      let err error := error();
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: Expected expression but got )\n"
      "  --> swa_source:4:30\n"
      "   |\n"
      " 4 |       let err error := error();\n"
      "   |                              "
      "\x1B[1;31m^\x1B[0m"
      "\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Error_Returned_As_Int) {
  std::string program = R"(
    dialect:english;
    func f(err error) int {
      return err;
    }
    start() int {
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible return type\n"
      "  --> swa_source:4:14\n"
      "   |\n"
      " 4 |       return err;\n"
      "   |              "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " Expected Int but got Error\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Error_As_Condition) {
  std::string program = R"(
    dialect:english;
    start() int {
      let err error := error("no file");
      if err {
        print(err);
      }
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type Error\n"
      "  --> swa_source:5:10\n"
      "   |\n"
      " 5 |       if err {\n"
      "   |          "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " The condition of an 'if' must be of type 'Bool' but got 'Error'.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Error_Compared_With_Error) {
  std::string program = R"(
    dialect:english;
    start() int {
      let err error := error("no file");
      print(err = error("no file"));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Invalid Comparison\n"
      "  --> swa_source:5:13\n"
      "   |\n"
      " 5 |       print(err = error(\"no file\"));\n"
      "   |             "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " Cannot compare Error with Error using '='\n"
      "   | \x1B[1;36mhelp\x1B[0m: An error can only be equal (=) or not equal "
      "(!=) to zero.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Error_Less_Than_Zero) {
  std::string program = R"(
    dialect:english;
    start() int {
      let err error := error("no file");
      print(err < zero);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Invalid Comparison\n"
      "  --> swa_source:5:13\n"
      "   |\n"
      " 5 |       print(err < zero);\n"
      "   |             "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " Cannot compare Error with Pointer[Void] using '<'\n"
      "   | \x1B[1;36mhelp\x1B[0m: An error can only be equal (=) or not equal "
      "(!=) to zero.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Error_Added) {
  std::string program = R"(
    dialect:english;
    start() int {
      let err error := error("no file");
      print(err + err);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Invalid Operation\n"
      "  --> swa_source:5:13\n"
      "   |\n"
      " 5 |       print(err + err);\n"
      "   |             "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " Operator '+' is not supported for types 'Error' and 'Error'.\n"
      "   | \x1B[1;36mhelp\x1B[0m: Check your types or use the appropriate "
      "library function for this operation.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Error_Negated) {
  std::string program = R"(
    dialect:english;
    start() int {
      let err error := error("no file");
      print(-err);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type Error\n"
      "  --> swa_source:5:13\n"
      "   |\n"
      " 5 |       print(-err);\n"
      "   |             "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " The '-' operator cannot be applied to type 'Error'.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Error_In_Print_F) {
  std::string program = R"(
    dialect:english;
    start() int {
      let err error := error("no file");
      print_f("%s", err);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Unsupported print_f argument\n"
      "  --> swa_source:5:21\n"
      "   |\n"
      " 5 |       print_f(\"%s\", err);\n"
      "   |                     "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " Cannot format a value of type Error\n"
      "   | \x1B[1;36mhelp\x1B[0m: Use string to get the message of an error.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_String_Of_Int) {
  std::string program = R"(
    dialect:english;
    start() int {
      print(string(5));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible argument type\n"
      "  --> swa_source:4:20\n"
      "   |\n"
      " 4 |       print(string(5));\n"
      "   |                    "
      "\x1B[1;31m^\x1B[0m"
      " string works on errors but got Int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}
