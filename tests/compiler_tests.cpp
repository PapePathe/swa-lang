#include <unistd.h>

#include <cli.h>
#include <compiler/codegen.h>
#include <compiler/compiler.h>
#include <cstdlib>
#include <errors/error.h>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <gtest/gtest.h>
#include <iterator>
#include <lexer/keywords.h>
#include <regex>
#include <set>
#include <stdexcept>
#include <string>
#include <sys/wait.h>
#include <vector>

class SwaRootEnvironment : public ::testing::Environment {
public:
  void SetUp() override { setenv("SWA_ROOT", SWA_SOURCE_DIR, 1); }
};

const auto *swaRootEnvironment =
    ::testing::AddGlobalTestEnvironment(new SwaRootEnvironment);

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

TEST_F(JITOutputTest, ParseMinimalProgram2) {
  std::string output = runAndCapture([&]() {
    std::string program =
        "dialect:english; main()int { print(\"1 + 3 = 4\"); return 0; }";
    SwaCompiler swa;
    swa.Run(program);
  });

  ASSERT_EQ(output, "1 + 3 = 4");
}

TEST_F(JITOutputTest, ParseMinimalProgram) {
  std::string output = runAndCapture([&]() {
    std::string program =
        "dialect:english; main()int { print(\"Salam\"); return 0;}";
    SwaCompiler swa = SwaCompiler();
    swa.Run(program);
  });

  ASSERT_EQ(output, "Salam");
}

TEST_F(JITOutputTest, English_Program) {
  std::string program = R"(
    dialect:english;
    func sum(n int) int {
      let total int := 0;
      let i int := 0;
      while i < n {
        i := i + 1;
        if i = 2 {
          continue;
        }
        if i > 4 {
          break;
        }
        total := total + i;
      }
      return total;
    }
    start() int {
      if sum(9) > 100 {
        print("big");
      } else {
        print(sum(9));
      }
      return 0;
    }
  )";

  assertSwaOutput(program, "8");
}

TEST_F(JITOutputTest, French_Program) {
  std::string program = R"(
    dialecte:french;
    fonction sum(n entier) entier {
      variable total entier := 0;
      variable i entier := 0;
      tantque i < n {
        i := i + 1;
        si i = 2 {
          continuer;
        }
        si i > 4 {
          arreter;
        }
        total := total + i;
      }
      retourner total;
    }
    demarrer() entier {
      si sum(9) > 100 {
        afficher("big");
      } sinon {
        afficher(sum(9));
      }
      retourner 0;
    }
  )";

  assertSwaOutput(program, "8");
}

TEST_F(JITOutputTest, Malinke_Program) {
  std::string program = R"(
    kan:malinke;
    baara sum(n jate) jate {
      atö total jate := 0;
      atö i jate := 0;
      tuma i < n {
        i := i + 1;
        ni i = 2 {
          taanye;
        }
        ni i > 4 {
          lo;
        }
        total := total + i;
      }
      segin total;
    }
    daminen() jate {
      ni sum(9) > 100 {
        yira("big");
      } wala {
        yira(sum(9));
      }
      segin 0;
    }
  )";

  assertSwaOutput(program, "8");
}

TEST_F(JITOutputTest, Soussou_Program) {
  std::string program = R"(
    khuien:soussou;
    wali sum(n konti) konti {
      kouicé total konti := 0;
      kouicé i konti := 0;
      be i < n {
        i := i + 1;
        xa i = 2 {
          siga;
        }
        xa i > 4 {
          ti;
        }
        total := total + i;
      }
      gbilen total;
    }
    sodé() konti {
      xa sum(9) > 100 {
        masen("big");
      } xamuara {
        masen(sum(9));
      }
      gbilen 0;
    }
  )";

  assertSwaOutput(program, "8");
}

TEST_F(JITOutputTest, Wolof_Program) {
  std::string program = R"(
    làkk:wolof;
    doxalin sum(n lëmm) lëmm {
      dencukaay total lëmm := 0;
      dencukaay i lëmm := 0;
      feek i < n {
        i := i + 1;
        sudee i = 2 {
          wéy;
        }
        sudee i > 4 {
          taxaw;
        }
        total := total + i;
      }
      delloo total;
    }
    tàmbali() lëmm {
      sudee sum(9) > 100 {
        wone("big");
      } sudul {
        wone(sum(9));
      }
      delloo 0;
    }
  )";

  assertSwaOutput(program, "8");
}

TEST_F(JITOutputTest, Igbo_Program) {
  std::string program = R"(
    oluasusu:igbo;
    oru sum(n onuogugu) onuogugu {
      ka total onuogugu := 0;
      ka i onuogugu := 0;
      dika i < n {
        i := i + 1;
        oburu i = 2 {
          gaba;
        }
        oburu i > 4 {
          kwụsị;
        }
        total := total + i;
      }
      weghachi total;
    }
    mbido() onuogugu {
      oburu sum(9) > 100 {
        deputa("big");
      } maobu {
        deputa(sum(9));
      }
      weghachi 0;
    }
  )";

  assertSwaOutput(program, "8");
}

TEST_F(JITOutputTest, Swahili_Program) {
  std::string program = R"(
    lahaja:swahili;
    kazi sum(n namba) namba {
      acha total namba := 0;
      acha i namba := 0;
      wakati i < n {
        i := i + 1;
        kama i = 2 {
          endelea;
        }
        kama i > 4 {
          sitisha;
        }
        total := total + i;
      }
      rudisha total;
    }
    anza() namba {
      kama sum(9) > 100 {
        chapisha("big");
      } sivyo {
        chapisha(sum(9));
      }
      rudisha 0;
    }
  )";

  assertSwaOutput(program, "8");
}

TEST_F(JITOutputTest, Yoruba_Program) {
  std::string program = R"(
    èdè:yoruba;
    iṣẹ́ sum(n nọ́mbà) nọ́mbà {
      jẹ́ total nọ́mbà := 0;
      jẹ́ i nọ́mbà := 0;
      nígbàtí i < n {
        i := i + 1;
        bí i = 2 {
          tẹ̀síwájú;
        }
        bí i > 4 {
          dúró;
        }
        total := total + i;
      }
      padà total;
    }
    bẹ̀rẹ̀() nọ́mbà {
      bí sum(9) > 100 {
        tẹ̀jáde("big");
      } míràn {
        tẹ̀jáde(sum(9));
      }
      padà 0;
    }
  )";

  assertSwaOutput(program, "8");
}

TEST_F(JITOutputTest, Error_Empty_Source) {
  std::string program = "";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: missing dialect line\n"
      "  --> swa_source:1:1\n"
      "   |\n"
      " 1 | \n"
      "   | \x1B[1;31m^\x1B[0m\n"
      "   | \x1B[1;36mhelp\x1B[0m: start the file with a line such as "
      "dialect:english;\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Missing_Dialect_Line) {
  std::string program = "start() int { return 0; }";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: missing dialect line\n"
      "  --> swa_source:1:1\n"
      "   |\n"
      " 1 | start() int { return 0; }\n"
      "   | "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n"
      "   | \x1B[1;36mhelp\x1B[0m: start the file with a line such as "
      "dialect:english;\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Dialect_Line_Only_Without_Semicolon) {
  std::string program = "dialect:english";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: missing dialect line\n"
      "  --> swa_source:1:1\n"
      "   |\n"
      " 1 | dialect:english\n"
      "   | "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\n"
      "   | \x1B[1;36mhelp\x1B[0m: start the file with a line such as "
      "dialect:english;\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Dialect_Line_Without_Colon) {
  std::string program = "dialect english; start() int { return 0; }";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: missing dialect line\n"
      "  --> swa_source:1:1\n"
      "   |\n"
      " 1 | dialect english; start() int { return 0; }\n"
      "   | "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\n"
      "   | \x1B[1;36mhelp\x1B[0m: start the file with a line such as "
      "dialect:english;\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Dialect_Line_Without_Semicolon) {
  std::string program = "dialect:english\nstart() int { return 0; }";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: missing dialect line\n"
      "  --> swa_source:1:1\n"
      "   |\n"
      " 1 | dialect:english\n"
      "   | "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\n"
      "   | \x1B[1;36mhelp\x1B[0m: start the file with a line such as "
      "dialect:english;\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Unknown_Dialect) {
  std::string program = "dialect:klingon; start() int { return 0; }";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: unknown dialect 'klingon'\n"
      "  --> swa_source:1:9\n"
      "   |\n"
      " 1 | dialect:klingon; start() int { return 0; }\n"
      "   |         "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Dialect_Keyword_Of_Another_Dialect) {
  std::string program = R"(dialect:french; demarrer() entier { retourner 0; })";

  std::string expected_diagnostic =
      "\x1B[1;31merreur\x1B[0m: mauvais mot-clé pour le dialecte french\n"
      "  --> swa_source:1:1\n"
      "   |\n"
      " 1 | dialect:french; demarrer() entier { retourner 0; }\n"
      "   | "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\n"
      "   | \x1B[1;36maide\x1B[0m: écrivez dialecte:french;\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Unknown_Module) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      retourner nope::f();
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur\x1B[0m: module inconnu 'nope'\n"
      "  --> swa_source:4:17\n"
      "   |\n"
      " 4 |       retourner nope::f();\n"
      "   |                 "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m nope.swa n'est ni à côté de ce fichier ni dans la "
      "bibliothèque standard\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Without_A_Translation_Is_In_English) {
  std::string program = R"(
    làkk:wolof;
    tàmbali() lëmm {
      delloo nope::f();
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: unknown module 'nope'\n"
      "  --> swa_source:4:14\n"
      "   |\n"
      " 4 |       delloo nope::f();\n"
      "   |              "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m no nope.swa next to this file or in the standard "
      "library\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_End_Of_File_Shows_The_Missing_Symbol) {
  std::string program = R"(dialect:english; start() int { return 0;)";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: Unexpected end of file. Expected: '}'\n"
      "  --> swa_source:1:41\n"
      "   |\n"
      " 1 | dialect:english; start() int { return 0;\n"
      "   |                                         "
      "\x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_End_Of_File_Shows_The_Missing_Name) {
  std::string program = R"(dialect:english; func)";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: Unexpected end of file. Expected: a name\n"
      "  --> swa_source:1:22\n"
      "   |\n"
      " 1 | dialect:english; func\n"
      "   |                      "
      "\x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_End_Of_File_Shows_The_Missing_Symbol) {
  std::string program = R"(dialecte:french; demarrer() entier { retourner 0;)";

  std::string expected_diagnostic =
      "\x1B[1;31merreur\x1B[0m: fin de fichier inattendue, il manque '}'\n"
      "  --> swa_source:1:50\n"
      "   |\n"
      " 1 | dialecte:french; demarrer() entier { retourner 0;\n"
      "   |                                                  "
      "\x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_End_Of_File_Shows_The_Missing_Name) {
  std::string program = R"(dialecte:french; fonction)";

  std::string expected_diagnostic =
      "\x1B[1;31merreur\x1B[0m: fin de fichier inattendue, il manque un nom\n"
      "  --> swa_source:1:26\n"
      "   |\n"
      " 1 | dialecte:french; fonction\n"
      "   |                          "
      "\x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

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

TEST_F(JITOutputTest, French_Error_Print_Without_Semicolon) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      afficher(1)
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur\x1B[0m: l'instruction afficher doit se terminer par un "
      "point-virgule\n"
      "  --> swa_source:4:17\n"
      "   |\n"
      " 4 |       afficher(1)\n"
      "   |                 "
      "\x1B[1;31m^\x1B[0m\n"
      "   | \x1B[1;36maide\x1B[0m: ajoutez ; après l'instruction afficher\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Unclosed_Call) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      f(1, 2;
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur\x1B[0m: l'appel de fonction n'est pas fermé\n"
      "  --> swa_source:4:12\n"
      "   |\n"
      " 4 |       f(1, 2;\n"
      "   |            "
      "\x1B[1;31m^\x1B[0m il manque une ')' pour fermer la parenthèse ouverte\n"
      "   | \x1B[1;36maide\x1B[0m: ajoutez une parenthèse fermante après les "
      "arguments\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Missing_Expression) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      afficher(1 + );
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur\x1B[0m: une expression est attendue, mais on trouve )\n"
      "  --> swa_source:4:20\n"
      "   |\n"
      " 4 |       afficher(1 + );\n"
      "   |                    "
      "\x1B[1;31m^\x1B[0m\n"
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

TEST_F(JITOutputTest, French_Error_Unknown_Name) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      afficher(note);
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: note n'existe pas\n"
      "  --> swa_source:4:16\n"
      "   |\n"
      " 4 |       afficher(note);\n"
      "   |                "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Incompatible_Type) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable x entier := "a";
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: type incompatible\n"
      "  --> swa_source:4:28\n"
      "   |\n"
      " 4 |       variable x entier := \"a\";\n"
      "   |                            "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m entier est "
      "attendu, mais on trouve chaine\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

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

TEST_F(JITOutputTest, French_Error_Wrong_Argument_Count) {
  std::string program = R"(
    dialecte:french;
    fonction f(a octet, b []chaine) (entier, decimal) {
      retourner 1, 2.0;
    }
    demarrer() entier {
      f(1);
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: mauvais nombre d'arguments\n"
      "  --> swa_source:7:7\n"
      "   |\n"
      " 7 |       f(1);\n"
      "   |       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m la fonction 'f' attend 2 argument(s), mais en reçoit "
      "1\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Names_The_Types_Inside_Types) {
  std::string program = R"(
    dialecte:french;
    fonction f(a *octet, b []chaine) {
    }
    demarrer() entier {
      f(zero, [[1.0, 2.0]]);
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: type d'argument incompatible\n"
      "  --> swa_source:6:15\n"
      "   |\n"
      " 6 |       f(zero, [[1.0, 2.0]]);\n"
      "   |               "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m l'argument 2 de "
      "'f' attend tableau[chaine], mais on trouve tableau[1 * tableau[2 * "
      "decimal]]\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Missing_Return) {
  std::string program = R"(
    dialecte:french;
    fonction notes() [3]decimal {
    }
    demarrer() entier { retourner 0; }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: il manque un retour\n"
      "  --> swa_source:4:5\n"
      "   |\n"
      " 4 |     }\n"
      "   |     "
      "\x1B[1;31m^\x1B[0m chaque chemin doit retourner tableau[3 * decimal]\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest,
       Error_Without_A_Translation_Quotes_The_Keywords_Of_The_Dialect) {
  std::string program = R"(
    làkk:wolof;
    tàmbali() lëmm {
      taxaw;
      delloo 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Invalid taxaw\n"
      "  --> swa_source:4:7\n"
      "   |\n"
      " 4 |       taxaw;\n"
      "   |       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m 'taxaw' can only "
      "be used inside a 'feek' loop\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Several_Errors_Keep_Their_Order) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      afficher(note, 1 + "a", age);
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: note n'existe pas\n"
      "  --> swa_source:4:16\n"
      "   |\n"
      " 4 |       afficher(note, 1 + \"a\", age);\n"
      "   |                "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\n"
      "\n"
      "\x1B[1;31merreur de type\x1B[0m: types incompatibles dans l'addition\n"
      "  --> swa_source:4:22\n"
      "   |\n"
      " 4 |       afficher(note, 1 + \"a\", age);\n"
      "   |                      "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m impossible de faire entier + chaine\n"
      "\n"
      "\x1B[1;31merreur de type\x1B[0m: age n'existe pas\n"
      "  --> swa_source:4:31\n"
      "   |\n"
      " 4 |       afficher(note, 1 + \"a\", age);\n"
      "   |                               "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Index_Out_Of_Bounds) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable notes [3]entier := [12, 15, 9];
      afficher(notes[3]);
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: indice en dehors du tableau\n"
      "  --> swa_source:5:22\n"
      "   |\n"
      " 5 |       afficher(notes[3]);\n"
      "   |                      "
      "\x1B[1;31m^\x1B[0m l'indice 3 n'existe pas\n"
      "   | \x1B[1;36maide\x1B[0m: La taille du tableau est 3, et ses indices "
      "vont de 0 à 2\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Mismatched_Comparison) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      si 1 = 2.0 { }
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: comparaison impossible\n"
      "  --> swa_source:4:10\n"
      "   |\n"
      " 4 |       si 1 = 2.0 { }\n"
      "   |          "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m impossible de comparer entier et decimal\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Not_Of_An_Int) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      si !1 { }
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: opération impossible\n"
      "  --> swa_source:4:10\n"
      "   |\n"
      " 4 |       si !1 { }\n"
      "   |          "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m l'opérateur '!' ne marche pas avec "
      "le type 'entier'\n"
      "   | \x1B[1;36maide\x1B[0m: L'opérateur '!' marche seulement avec un "
      "booleen.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Strings_In_Array_Maths) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable noms [2]chaine := ["Awa", "Moussa"];
      noms := noms + noms;
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: opération impossible\n"
      "  --> swa_source:5:15\n"
      "   |\n"
      " 5 |       noms := noms + noms;\n"
      "   |               "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m l'opérateur '+' ne marche pas avec "
      "le type 'tableau[2 * chaine]'\n"
      "   | \x1B[1;36maide\x1B[0m: Le calcul sur les tableaux marche avec "
      "entier, decimal ou octet.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Call_Of_A_Variable) {
  std::string program = R"(
    dialect:english;
    start() int {
      let age int := 7; age();
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Cannot call age\n"
      "  --> swa_source:4:25\n"
      "   |\n"
      " 4 |       let age int := 7; age();\n"
      "   |                         "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m only functions "
      "can be called\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Call_Of_A_Variable_That_Hides_A_Function) {
  std::string program = R"(
    dialect:english;
    dep "c" { func abs(x int) int; }
    start() int {
      let abs int := 1; print(abs(2));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Cannot call abs\n"
      "  --> swa_source:5:31\n"
      "   |\n"
      " 5 |       let abs int := 1; print(abs(2));\n"
      "   |                               "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m only functions "
      "can be called\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Call_Of_An_Array_Element) {
  std::string program = R"(
    dialect:english;
    start() int {
      let marks [2]int; marks[0](1);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Cannot call this expression\n"
      "  --> swa_source:4:30\n"
      "   |\n"
      " 4 |       let marks [2]int; marks[0](1);\n"
      "   |                              "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m only functions "
      "can be called\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Call_Of_A_Variable) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable age entier := 7; age();
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: impossible d'appeler age\n"
      "  --> swa_source:4:33\n"
      "   |\n"
      " 4 |       variable age entier := 7; age();\n"
      "   |                                 "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m seule une "
      "fonction peut être appelée\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Undefined_Struct) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable p Personne;
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de génération de code\x1B[0m: la structure Personne "
      "n'existe pas\n"
      "  --> swa_source:4:18\n"
      "   |\n"
      " 4 |       variable p Personne;\n"
      "   |                  "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Recursive_Struct) {
  std::string program = R"(
    dialecte:french;
    structure Noeud { suivant Noeud }
    demarrer() entier { retourner 0; }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de génération de code\x1B[0m: la structure 'Noeud' ne "
      "peut pas se contenir elle-même sans pointeur\n"
      "  --> swa_source:3:5\n"
      "   |\n"
      " 3 |     structure Noeud { suivant Noeud }\n"
      "   |     "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

static std::set<std::string> placeholdersIn(const Message &message) {
  const std::string text = message.title + message.label + message.help;
  const std::regex pattern("\\{[^}]*\\}");
  return {std::sregex_token_iterator(text.begin(), text.end(), pattern),
          std::sregex_token_iterator()};
}

TEST(MessagesTest, Translations_Use_The_English_Placeholders) {
  const auto &english = MESSAGES.at("english").errors;
  for (const auto &[dialect, messages] : MESSAGES) {
    for (const auto &[id, message] : messages.errors) {
      ASSERT_EQ(english.count(id), 1u) << dialect << ": " << message.title;
      EXPECT_EQ(placeholdersIn(message), placeholdersIn(english.at(id)))
          << dialect << ": " << message.title;
    }
  }
}

TEST(MessagesTest, Placeholders_Are_Filled_Once) {
  EXPECT_EQ(
      fillPlaceholders("{a} and {b}", {{"a", "{b}"}, {"b", "two"}}, "english"),
      "{b} and two");
}

TEST_F(JITOutputTest, Error_Dialect_Keyword_Of_Another_Dialect) {
  std::string program = "dialect:wolof; tàmbali() lëmm { delloo 0; }";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: wrong keyword for the wolof dialect\n"
      "  --> swa_source:1:1\n"
      "   |\n"
      " 1 | dialect:wolof; tàmbali() lëmm { delloo 0; }\n"
      "   | "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\n"
      "   | \x1B[1;36mhelp\x1B[0m: write làkk:wolof;\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Print) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      start() int {
        print_f("10 = %d", 10);
        return 0;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  ASSERT_EQ(output, "10 = 10");
}

TEST_F(JITOutputTest, Print1) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      start() int {
        print_f("10 - 3 - 2 = %d", 10 - 3 - 2);
        return 0;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  ASSERT_EQ(output, "10 - 3 - 2 = 5");
}

TEST_F(JITOutputTest, Print2) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      start() int {
        print_f("16 / 4 / 2 = %d", 16 / 4 / 2);
        return 0;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  ASSERT_EQ(output, "16 / 4 / 2 = 2");
}

TEST_F(JITOutputTest, Print3) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      start() int {
        print_f("5 + 3 * 2 - 8 / 4 = %d", 5 + 3 * 2 - 8 / 4);
        return 0;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  ASSERT_EQ(output, "5 + 3 * 2 - 8 / 4 = 9");
}

TEST_F(JITOutputTest, Print4) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      start() int {
        print_f("7 / 2 = %d", 7/2);
        return 0;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  ASSERT_EQ(output, "7 / 2 = 3");
}

TEST_F(JITOutputTest, Print5) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      start() int {
        print_f("12 * 3 / 4 = %d", 12 * 3 / 4);
        return 0;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  ASSERT_EQ(output, "12 * 3 / 4 = 9");
}

TEST_F(JITOutputTest, Print6) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      start() int {
        print_f("5 - 3 + 2 = %d", 5 - 3 + 2);
        return 0;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  ASSERT_EQ(output, "5 - 3 + 2 = 4");
}

TEST_F(JITOutputTest, Print7) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      start() int {
        print_f("- 5 = %d", - 5);
        return 0;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  ASSERT_EQ(output, "- 5 = -5");
}

TEST_F(JITOutputTest, Print8) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      start() int {
        print_f("-(3 + 4) = %d", -(3 + 4));
        return 0;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  ASSERT_EQ(output, "-(3 + 4) = -7");
}

TEST_F(JITOutputTest, Print9) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      start() int {
        print_f("5 - (-3) = %d", 5 - (-3));
        return 0;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  ASSERT_EQ(output, "5 - (-3) = 8");
}

TEST_F(JITOutputTest, Print10) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      start() int {
        print_f("-4 * 6 = %d", -4 * 6);
        return 0;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  ASSERT_EQ(output, "-4 * 6 = -24");
}

TEST_F(JITOutputTest, Print11) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      start() int {
        print_f("-15 / 4 = %d", -15 / 4);
        return 0;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  ASSERT_EQ(output, "-15 / 4 = -3");
}

TEST_F(JITOutputTest, Print12) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      start() int {
        print_f("-(-5) = %d", -(-5));
        return 0;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  ASSERT_EQ(output, "-(-5) = 5");
}

TEST_F(JITOutputTest, Print13) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      start() int {
        print_f("-7 / 2 = %d", -7 / 2);
        return 0;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  ASSERT_EQ(output, "-7 / 2 = -3");
}

TEST_F(JITOutputTest, Print14) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      start() int {
        print_f("7 / -2 = %d", 7 / -2);
        return 0;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  ASSERT_EQ(output, "7 / -2 = -3");
}

TEST_F(JITOutputTest, Print15) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      start() int {
        print_f("-7 / -2 = %d", -7 / -2);
        return 0;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  ASSERT_EQ(output, "-7 / -2 = 3");
}

TEST_F(JITOutputTest, Print16) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      start() int {
        print_f("-(3 * 4) = %d", -(3 * 4));
        return 0;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  ASSERT_EQ(output, "-(3 * 4) = -12");
}

TEST_F(JITOutputTest, Print17) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      start() int {
        print_f("- -5 = %d", - -5);
        return 0;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  ASSERT_EQ(output, "- -5 = 5");
}

TEST_F(JITOutputTest, Print18) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      start() int {
        print_f("(-3) * (-4) = %d", (-3) * (-4));
        return 0;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  ASSERT_EQ(output, "(-3) * (-4) = 12");
}

TEST_F(JITOutputTest, Print19) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      start() int {
        print_f("-(2 + 3 * 4 - 5) = %d", -(2 + 3 * 4 - 5));
        return 0;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  ASSERT_EQ(output, "-(2 + 3 * 4 - 5) = -9");
}

TEST_F(JITOutputTest, MainReturnZero) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      start() int {
        return 0;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  // FIXME assert exit code is success
  ASSERT_EQ(output, "");
}

TEST_F(JITOutputTest, MainReturnNonZero) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      start() int {
        return 1;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  // FIXME assert exit code is error
  ASSERT_EQ(output, "");
}

TEST_F(JITOutputTest, MainReturnInvalidStatus) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      start() int {
        return 404;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  // FIXME assert exit code is error
  ASSERT_EQ(output, "");
}

TEST_F(JITOutputTest, PrintLocalSymbol) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      start() int {
        let x int := 3;
        print_f("x = %d", x);
        return 0;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  ASSERT_EQ(output, "x = 3");
}

TEST_F(JITOutputTest, PrintLocalSymbolCompositeAdd) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      start() int {
        let x int := 3;
        let y int := x + 3;
        print_f("x = %d, y = %d", x, y);
        return 0;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  ASSERT_EQ(output, "x = 3, y = 6");
}

TEST_F(JITOutputTest, PrintLocalSymbolCompositeSub) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      start() int {
        let x int := 3;
        let y int := x - 3;
        print_f("x = %d, y = %d", x, y);
        return 0;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  ASSERT_EQ(output, "x = 3, y = 0");
}

TEST_F(JITOutputTest, PrintLocalSymbolCompositeMul) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      start() int {
        let x int := 3;
        let y int := x * 3;
        print_f("x = %d, y = %d", x, y);
        return 0;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  ASSERT_EQ(output, "x = 3, y = 9");
}

TEST_F(JITOutputTest, PrintLocalSymbolCompositeDiv) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      start() int {
        let x int := 3;
        let y int := x / 3;
        print_f("x = %d, y = %d", x, y);
        return 0;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  ASSERT_EQ(output, "x = 3, y = 1");
}

TEST_F(JITOutputTest, PrintFGlocalSymbol) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      let x int := 3;
      start() int {
        print_f("x = %d", x);
        return 0;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  ASSERT_EQ(output, "x = 3");
}

TEST_F(JITOutputTest, PrintFFloat) {
  std::string program = R"(
    dialect:english;
    start() int {
      let f float := 1.5;
      print_f("%d %f %f", 3, f, 2.25);
      return 0;
    }
  )";

  assertSwaOutput(program, "3 1.500000 2.250000");
}

TEST_F(JITOutputTest, PrintGlocalSymbol) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      let x int := 3;
      start() int {
        print("x =", x);
        return 0;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  ASSERT_EQ(output, "x = 3");
}

TEST_F(JITOutputTest, Global_Initialized_With_Arithmetic_On_Literals) {
  std::string program = R"(
    dialect:english;
    let minutes int := 2 * 60 + -1;
    let half float := 1.5 / 3.0;
    let name string := "swa";
    let ready bool := true;
    let values [3]int := [1, 2 + 3, -4];
    start() int {
      print(minutes, half, name, ready, values[1], values[2]);
      return 0;
    }
  )";

  assertSwaOutput(program, "119 0.5 swa true 5 -4");
}

TEST_F(JITOutputTest, Global_Initialized_With_Function_Call) {
  std::string program = R"(
    dialect:english;
    func three() int {
      return 3;
    }
    let g int := three();
    start() int {
      print(g);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Global variable initializers must be "
      "constant\n"
      "  --> swa_source:6:18\n"
      "   |\n"
      " 6 |     let g int := three();\n"
      "   |                  "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m use a literal "
      "or arithmetic on literals\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Global_Initialized_With_Another_Global) {
  std::string program = R"(
    dialect:english;
    let g int := 3;
    let h int := g;
    start() int {
      print(h);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Global variable initializers must be "
      "constant\n"
      "  --> swa_source:4:18\n"
      "   |\n"
      " 4 |     let h int := g;\n"
      "   |                  \x1B[1;31m^\x1B[0m use a "
      "literal or arithmetic on literals\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Global_Declared_After_Main) {
  std::string program = R"(
    dialect:english;
    func twice() int {
      return limit * 2;
    }
    start() int {
      print(limit, twice());
      return 0;
    }
    let limit int := 21;
  )";

  assertSwaOutput(program, "21 42");
}

TEST_F(JITOutputTest, Global_Used_In_Test_Block) {
  std::string program = R"(
    dialect:english;
    test "global" {
      assert_equal limit, 21;
    }
    let limit int := 21;
  )";

  assertSwaTestOutput(program,
                      "[RUN] swa_test_global\n  -> \x1B[32m[PASS]\x1B[0m\n");
}

TEST_F(JITOutputTest, PrintManyDataTypes) {
  std::string output = runAndCapture([&]() {
    std::string program = R"(
      dialect:english;
      let x int := 3;
      start() int {
        print(true, false, x, "a string");
        return 0;
      }
    )";
    SwaCompiler swa;
    swa.Run(program);
  });

  ASSERT_EQ(output, "true false 3 a string");
}

TEST_F(JITOutputTest, PrintArgc) {
  std::string program = R"(
    dialect:english;
    start(argc int, argv []string) int {
      let x int := 3;
      print_f("argc = %d", argc);
      return 0;
    }
  )";

  assertSwaOutput(program, "argc = 0");
}

TEST_F(JITOutputTest, Slice_Variable_Copy) {
  std::string program = R"(
    dialect:english;
    start() int {
      let s []int;
      let t []int := s;
      print("ok");
      return 0;
    }
  )";

  assertSwaOutput(program, "ok");
}

TEST_F(JITOutputTest, Borrowed_Slice_Can_Be_Used) {
  std::string program = R"(
    dialect:english;
    func last(s []int) int {
      return s[size(s) - 1];
    }
    func f(s []int) int {
      s[1] := 5;
      let first *int := &s[0];
      let copy int := s[0];
      return last(s) + copy;
    }
    start() int {
      print(f([1, 2]));
      return 0;
    }
  )";

  assertSwaOutput(program, "6");
}

TEST_F(JITOutputTest, Own_Slice_Can_Be_Kept) {
  std::string program = R"(
    dialect:english;
    struct List { items []int }
    func count(items *[]int, list *List) int {
      return size(list.items);
    }
    func f(s []int) int {
      if size(s) > 0 {
        let s []int;
        let t []int := s;
        let list List := List{items: t};
        let empty []int;
        return count(&empty, &list);
      }
      return 1;
    }
    start() int {
      print(f([1, 2]));
      return 0;
    }
  )";

  assertSwaOutput(program, "0");
}

TEST_F(JITOutputTest, Error_Address_Of_Borrowed_Slice) {
  std::string program = R"(
    dialect:english;
    func grow(items *[]int) {
    }
    func f(s []int) int {
      grow(&s);
      return 0;
    }
    start() int {
      print(f([1, 2]));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The slice s is borrowed\n"
      "  --> swa_source:6:12\n"
      "   |\n"
      " 6 |       grow(&s);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m a slice parameter can only be indexed, measured or passed to a function\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change the slice itself, take a pointer to it as parameter\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Return_Borrowed_Slice) {
  std::string program = R"(
    dialect:english;
    func f(s []int) []int {
      return s;
    }
    start() int {
      print(size(f([1, 2])));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The slice s is borrowed\n"
      "  --> swa_source:4:14\n"
      "   |\n"
      " 4 |       return s;\n"
      "   |              \x1B[1;31m^\x1B[0m a slice parameter can only be indexed, measured or passed to a function\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change the slice itself, take a pointer to it as parameter\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Return_Borrowed_Slice_With_Error) {
  std::string program = R"(
    dialect:english;
    func f(s []int) ([]int, error) {
      return s, zero;
    }
    start() int {
      let t []int, err error := f([1, 2]);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The slice s is borrowed\n"
      "  --> swa_source:4:14\n"
      "   |\n"
      " 4 |       return s, zero;\n"
      "   |              \x1B[1;31m^\x1B[0m a slice parameter can only be indexed, measured or passed to a function\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change the slice itself, take a pointer to it as parameter\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Copy_Borrowed_Slice) {
  std::string program = R"(
    dialect:english;
    func f(s []int) int {
      let t []int := s;
      return 0;
    }
    start() int {
      print(f([1, 2]));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The slice s is borrowed\n"
      "  --> swa_source:4:22\n"
      "   |\n"
      " 4 |       let t []int := s;\n"
      "   |                      \x1B[1;31m^\x1B[0m a slice parameter can only be indexed, measured or passed to a function\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change the slice itself, take a pointer to it as parameter\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Copy_Borrowed_Slice_To_Same_Name) {
  std::string program = R"(
    dialect:english;
    func f(s []int) int {
      let s []int := s;
      return 0;
    }
    start() int {
      print(f([1, 2]));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The slice s is borrowed\n"
      "  --> swa_source:4:22\n"
      "   |\n"
      " 4 |       let s []int := s;\n"
      "   |                      \x1B[1;31m^\x1B[0m a slice parameter can only be indexed, measured or passed to a function\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change the slice itself, take a pointer to it as parameter\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Assign_Borrowed_Slice) {
  std::string program = R"(
    dialect:english;
    func f(s []int) int {
      let t []int;
      t := s;
      return 0;
    }
    start() int {
      print(f([1, 2]));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The slice s is borrowed\n"
      "  --> swa_source:5:12\n"
      "   |\n"
      " 5 |       t := s;\n"
      "   |            \x1B[1;31m^\x1B[0m a slice parameter can only be indexed, measured or passed to a function\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change the slice itself, take a pointer to it as parameter\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Borrowed_Slice_In_Struct) {
  std::string program = R"(
    dialect:english;
    struct List { items []int }
    func f(s []int) int {
      let list List := List{items: s};
      return 0;
    }
    start() int {
      print(f([1, 2]));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The slice s is borrowed\n"
      "  --> swa_source:5:36\n"
      "   |\n"
      " 5 |       let list List := List{items: s};\n"
      "   |                                    \x1B[1;31m^\x1B[0m a slice parameter can only be indexed, measured or passed to a function\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change the slice itself, take a pointer to it as parameter\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Borrowed_Slice_In_Array) {
  std::string program = R"(
    dialect:english;
    func f(s []int) int {
      let all [1][]int := [s];
      return 0;
    }
    start() int {
      print(f([1, 2]));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The slice s is borrowed\n"
      "  --> swa_source:4:28\n"
      "   |\n"
      " 4 |       let all [1][]int := [s];\n"
      "   |                            \x1B[1;31m^\x1B[0m a slice parameter can only be indexed, measured or passed to a function\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change the slice itself, take a pointer to it as parameter\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Return_Borrowed_Slice) {
  std::string program = R"(
    dialecte:french;
    fonction f(s []entier) []entier {
      retourner s;
    }
    demarrer() entier {
      afficher(taille(f([1, 2])));
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: le tableau s est emprunté\n"
      "  --> swa_source:4:17\n"
      "   |\n"
      " 4 |       retourner s;\n"
      "   |                 \x1B[1;31m^\x1B[0m un tel paramètre peut seulement être indexé, mesuré ou passé à une fonction\n"
      "   | \x1B[1;36maide\x1B[0m: pour changer le tableau lui-même, prenez un pointeur en paramètre\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Given_List_Can_Be_Read) {
  std::string program = R"(
    dialect:english;
    start() int {
      let row []int;
      let other []int := row;
      print(size(row), size(other));
      return 0;
    }
  )";

  assertSwaOutput(program, "0 0");
}

TEST_F(JITOutputTest, Error_Grow_List_Given_To_Variable) {
  std::string program = R"(
    dialect:english;
    func grow(list *[]int) {
    }
    start() int {
      let row []int;
      let other []int := row;
      grow(&row);
      print(size(other));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row was given away\n"
      "  --> swa_source:8:12\n"
      "   |\n"
      " 8 |       grow(&row);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it was stored on line 7\n"
      "   | \x1B[1;36mhelp\x1B[0m: change row before storing it, or store a copy:\n"
      "   |     let copy []int, err error := ints::copy(row);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Grow_List_Given_To_Any) {
  std::string program = R"(
    dialect:english;
    func grow(list *[]any) {
    }
    start() int {
      let row []any;
      let x any := row;
      grow(&row);
      print(x);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row was given away\n"
      "  --> swa_source:8:12\n"
      "   |\n"
      " 8 |       grow(&row);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it was stored on line 7\n"
      "   | \x1B[1;36mhelp\x1B[0m: change row before storing it, or store a copy:\n"
      "   |     let copy []any, err error := lists::copy(row);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Grow_List_Given_To_Assigned_Variable) {
  std::string program = R"(
    dialect:english;
    func grow(list *[]int) {
    }
    start() int {
      let row []int;
      let other []int;
      other := row;
      grow(&row);
      print(size(other));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row was given away\n"
      "  --> swa_source:9:12\n"
      "   |\n"
      " 9 |       grow(&row);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it was stored on line 8\n"
      "   | \x1B[1;36mhelp\x1B[0m: change row before storing it, or store a copy:\n"
      "   |     let copy []int, err error := ints::copy(row);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Grow_List_Given_To_Struct) {
  std::string program = R"(
    dialect:english;
    struct Box { items []int }
    func grow(list *[]int) {
    }
    start() int {
      let row []int;
      let box Box := Box{items: row};
      grow(&row);
      print(size(box.items));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row was given away\n"
      "  --> swa_source:9:12\n"
      "   |\n"
      " 9 |       grow(&row);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it was stored on line 8\n"
      "   | \x1B[1;36mhelp\x1B[0m: change row before storing it, or store a copy:\n"
      "   |     let copy []int, err error := ints::copy(row);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Grow_List_Given_To_Field) {
  std::string program = R"(
    dialect:english;
    struct Box { items []int }
    func grow(list *[]int) {
    }
    start() int {
      let row []int;
      let box Box;
      box.items := row;
      grow(&row);
      print(size(box.items));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row was given away\n"
      "  --> swa_source:10:12\n"
      "   |\n"
      " 10 |       grow(&row);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it was stored on line 9\n"
      "   | \x1B[1;36mhelp\x1B[0m: change row before storing it, or store a copy:\n"
      "   |     let copy []int, err error := ints::copy(row);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Grow_List_Given_To_Array) {
  std::string program = R"(
    dialect:english;
    func grow(list *[]int) {
    }
    start() int {
      let row []int;
      let rows [1][]int := [row];
      grow(&row);
      print(size(rows[0]));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row was given away\n"
      "  --> swa_source:8:12\n"
      "   |\n"
      " 8 |       grow(&row);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it was stored on line 7\n"
      "   | \x1B[1;36mhelp\x1B[0m: change row before storing it, or store a copy:\n"
      "   |     let copy []int, err error := ints::copy(row);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Grow_List_Given_To_Any_Parameter) {
  std::string program = R"(
    dialect:english;
    func same(x any) any {
      return x;
    }
    func grow(list *[]any) {
    }
    start() int {
      let row []any;
      let kept any := same(row);
      print(kept);
      grow(&row);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row was given away\n"
      "  --> swa_source:12:12\n"
      "   |\n"
      " 12 |       grow(&row);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it was stored on line 10\n"
      "   | \x1B[1;36mhelp\x1B[0m: change row before storing it, or store a copy:\n"
      "   |     let copy []any, err error := lists::copy(row);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_List_Stored_In_Itself) {
  std::string program = R"(
    dialect:english;
    func add(list *[]any, value any) {
    }
    start() int {
      let row []any;
      add(&row, row);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: row is changed and read by the same call\n"
      "  --> swa_source:7:11\n"
      "   |\n"
      " 7 |       add(&row, row);\n"
      "   |           \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m the call could move row while it reads it\n"
      "   | \x1B[1;36mhelp\x1B[0m: pass only the pointer, or read a copy of row\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_List_Given_Twice) {
  std::string program = R"(
    dialect:english;
    start() int {
      let row []int;
      let first []int := row;
      let second []int := row;
      print(size(first), size(second));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row was given away\n"
      "  --> swa_source:6:27\n"
      "   |\n"
      " 6 |       let second []int := row;\n"
      "   |                           \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it was stored on line 5\n"
      "   | \x1B[1;36mhelp\x1B[0m: change row before storing it, or store a copy:\n"
      "   |     let copy []int, err error := ints::copy(row);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_List_Returned_Twice) {
  std::string program = R"(
    dialect:english;
    func both() ([]int, []int) {
      let row []int;
      return row, row;
    }
    start() int {
      let a []int, b []int := both();
      print(size(a), size(b));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row was given away\n"
      "  --> swa_source:5:19\n"
      "   |\n"
      " 5 |       return row, row;\n"
      "   |                   \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it was stored on line 5\n"
      "   | \x1B[1;36mhelp\x1B[0m: change row before storing it, or store a copy:\n"
      "   |     let copy []int, err error := ints::copy(row);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, List_Lent_To_Function_Can_Grow) {
  std::string program = R"(
    dialect:english;
    func count(list []int) int {
      return size(list);
    }
    func grow(list *[]int) {
    }
    start() int {
      let row []int;
      print(count(row));
      grow(&row);
      print(size(row));
      return 0;
    }
  )";

  assertSwaOutput(program, "00");
}

TEST_F(JITOutputTest, Given_Variable_With_New_List_Can_Grow) {
  std::string program = R"(
    dialect:english;
    func make() []int {
      let list []int;
      return list;
    }
    func grow(list *[]int) {
    }
    start() int {
      let row []int;
      let other []int := row;
      row := make();
      grow(&row);
      print(size(row), size(other));
      return 0;
    }
  )";

  assertSwaOutput(program, "0 0");
}

TEST_F(JITOutputTest, Error_List_Given_In_One_Branch) {
  std::string program = R"(
    dialect:english;
    func grow(list *[]int) {
    }
    start() int {
      let row []int;
      let other []int;
      if size(row) = 0 {
        other := row;
      }
      grow(&row);
      print(size(other));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row was given away\n"
      "  --> swa_source:11:12\n"
      "   |\n"
      " 11 |       grow(&row);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it was stored on line 9\n"
      "   | \x1B[1;36mhelp\x1B[0m: change row before storing it, or store a copy:\n"
      "   |     let copy []int, err error := ints::copy(row);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, List_Given_In_Branch_That_Returns) {
  std::string program = R"(
    dialect:english;
    func grow(list *[]int) {
    }
    func pick(early bool) []int {
      let row []int;
      if early {
        return row;
      }
      grow(&row);
      return row;
    }
    start() int {
      print(size(pick(true)), size(pick(false)));
      return 0;
    }
  )";

  assertSwaOutput(program, "0 0");
}

TEST_F(JITOutputTest, Error_List_Given_In_Loop) {
  std::string program = R"(
    dialect:english;
    start() int {
      let row []int;
      let other []int;
      let i int := 0;
      while i < 2 {
        other := row;
        i := i + 1;
      }
      print(size(other));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row would be given away twice\n"
      "  --> swa_source:8:18\n"
      "   |\n"
      " 8 |         other := row;\n"
      "   |                  \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m the loop can store the same list again\n"
      "   | \x1B[1;36mhelp\x1B[0m: declare the list inside the loop, to have a new one each time\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, List_Declared_In_Loop_Can_Be_Given) {
  std::string program = R"(
    dialect:english;
    func grow(list *[]int) {
    }
    start() int {
      let other []int;
      let i int := 0;
      while i < 2 {
        let row []int;
        grow(&row);
        other := row;
        i := i + 1;
      }
      print(size(other));
      return 0;
    }
  )";

  assertSwaOutput(program, "0");
}

TEST_F(JITOutputTest, List_Given_Before_Break) {
  std::string program = R"(
    dialect:english;
    start() int {
      let row []int;
      let other []int;
      while true {
        other := row;
        break;
      }
      print(size(other));
      return 0;
    }
  )";

  assertSwaOutput(program, "0");
}

TEST_F(JITOutputTest, Error_Grow_List_Given_Before_Break) {
  std::string program = R"(
    dialect:english;
    func grow(list *[]int) {
    }
    start() int {
      let row []int;
      let other []int;
      while true {
        other := row;
        break;
      }
      grow(&row);
      print(size(other));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row was given away\n"
      "  --> swa_source:12:12\n"
      "   |\n"
      " 12 |       grow(&row);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it was stored on line 9\n"
      "   | \x1B[1;36mhelp\x1B[0m: change row before storing it, or store a copy:\n"
      "   |     let copy []int, err error := ints::copy(row);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_List_Given_Before_Continue) {
  std::string program = R"(
    dialect:english;
    start() int {
      let row []int;
      let other []int;
      let i int := 0;
      while i < 2 {
        i := i + 1;
        if i = 1 {
          other := row;
          continue;
        }
      }
      print(size(other));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row would be given away twice\n"
      "  --> swa_source:10:20\n"
      "   |\n"
      " 10 |           other := row;\n"
      "   |                    \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m the loop can store the same list again\n"
      "   | \x1B[1;36mhelp\x1B[0m: declare the list inside the loop, to have a new one each time\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, List_Renewed_In_Loop_Can_Be_Given) {
  std::string program = R"(
    dialect:english;
    func make() []int {
      let list []int;
      return list;
    }
    func grow(list *[]int) {
    }
    start() int {
      let row []int;
      let other []int;
      let i int := 0;
      while i < 2 {
        row := make();
        grow(&row);
        other := row;
        i := i + 1;
      }
      print(size(other));
      return 0;
    }
  )";

  assertSwaOutput(program, "0");
}

TEST_F(JITOutputTest, List_Read_From_Any_Can_Be_Read) {
  std::string program = R"(
    dialect:english;
    start() int {
      let source []any;
      let x any := source;
      let row []any, err error := x;
      print(size(row), err);
      return 0;
    }
  )";

  assertSwaOutput(program, "0 no error");
}

TEST_F(JITOutputTest, Error_Grow_List_Read_From_Any) {
  std::string program = R"(
    dialect:english;
    func grow(list *[]any) {
    }
    start() int {
      let source []any;
      let x any := source;
      let row []any, err error := x;
      grow(&row);
      print(err);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row is borrowed\n"
      "  --> swa_source:9:12\n"
      "   |\n"
      " 9 |       grow(&row);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it was read from another value on line 8\n"
      "   | \x1B[1;36mhelp\x1B[0m: use a copy instead:\n"
      "   |     let copy []any, err error := lists::copy(row);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Store_List_Read_From_Any) {
  std::string program = R"(
    dialect:english;
    start() int {
      let source []any;
      let x any := source;
      let row []any;
      let err error;
      row, err := x;
      let y any := row;
      print(y, err);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row is borrowed\n"
      "  --> swa_source:9:20\n"
      "   |\n"
      " 9 |       let y any := row;\n"
      "   |                    \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it was read from another value on line 8\n"
      "   | \x1B[1;36mhelp\x1B[0m: use a copy instead:\n"
      "   |     let copy []any, err error := lists::copy(row);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_List_Read_From_Any_Grows_In_Next_Turn) {
  std::string program = R"(
    dialect:english;
    func grow(list *[]any) {
    }
    start() int {
      let source []any;
      let x any := source;
      let row []any;
      let i int := 0;
      while i < 2 {
        grow(&row);
        let err error;
        row, err := x;
        print(err);
        i := i + 1;
      }
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row is borrowed\n"
      "  --> swa_source:11:14\n"
      "   |\n"
      " 11 |         grow(&row);\n"
      "   |              \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it was read from another value on line 13\n"
      "   | \x1B[1;36mhelp\x1B[0m: use a copy instead:\n"
      "   |     let copy []any, err error := lists::copy(row);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Grow_Given_List) {
  std::string program = R"(
    dialecte:french;
    fonction agrandir(liste *[]entier) {
    }
    demarrer() entier {
      variable notes []entier;
      variable b []entier := notes;
      agrandir(&notes);
      afficher(taille(b));
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: la liste notes a été donnée\n"
      "  --> swa_source:8:16\n"
      "   |\n"
      " 8 |       agrandir(&notes);\n"
      "   |                \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m elle a été rangée à la ligne 7\n"
      "   | \x1B[1;36maide\x1B[0m: changez notes avant de la ranger, ou rangez une copie :\n"
      "   |     variable copie []entier, err erreur := ints::copy(notes);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_List_Given_In_Loop) {
  std::string program = R"(
    dialecte:french;
    fonction agrandir(liste *[]entier) {
    }
    demarrer() entier {
      variable notes []entier;
      variable b []entier;
      variable i entier := 0;
      tantque i < 2 {
        b := notes;
        i := i + 1;
      }
      afficher(taille(b));
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: la liste notes serait donnée deux fois\n"
      "  --> swa_source:10:14\n"
      "   |\n"
      " 10 |         b := notes;\n"
      "   |              \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m la boucle peut ranger la même liste à nouveau\n"
      "   | \x1B[1;36maide\x1B[0m: déclarez la liste dans la boucle, pour en avoir une nouvelle à chaque tour\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Grow_List_Read_From_Any) {
  std::string program = R"(
    dialecte:french;
    fonction agrandir(liste *[]any) {
    }
    demarrer() entier {
      variable a []any;
      variable x any := a;
      variable b []any, err erreur := x;
      agrandir(&b);
      afficher(err);
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: la liste b est empruntée\n"
      "  --> swa_source:9:16\n"
      "   |\n"
      " 9 |       agrandir(&b);\n"
      "   |                \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m elle a été lue dans une autre valeur à la ligne 8\n"
      "   | \x1B[1;36maide\x1B[0m: utilisez plutôt une copie :\n"
      "   |     variable copie []any, err erreur := lists::copy(b);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Return_Value_Of_List) {
  std::string program = R"swa(
    dialect:english;
    func first(row []any) any {
      return row[0];
    }
    start() int {
      let row [1]any := [1];
      print(first(row));
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: This value belongs to row\n"
      "  --> swa_source:4:14\n"
      "   |\n"
      " 4 |       return row[0];\n"
      "   |              \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m if it holds a list, the list would have two owners\n"
      "   | \x1B[1;36mhelp\x1B[0m: read it with its type, such as:\n"
      "   |     let n int, err error := row[0];\n"
      "   |   or store a copy:\n"
      "   |     let copy any, err error := lists::copy_value(row[0]);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Value_Stored_In_Two_Lists) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let a [1]any := [1];
      let b [2]any := [a[0], 2];
      print(a, b);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: This value belongs to a\n"
      "  --> swa_source:5:24\n"
      "   |\n"
      " 5 |       let b [2]any := [a[0], 2];\n"
      "   |                        \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m if it holds a list, the list would have two owners\n"
      "   | \x1B[1;36mhelp\x1B[0m: read it with its type, such as:\n"
      "   |     let n int, err error := a[0];\n"
      "   |   or store a copy:\n"
      "   |     let copy any, err error := lists::copy_value(a[0]);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Value_Of_Field_Stored) {
  std::string program = R"swa(
    dialect:english;
    struct Box { value any }
    start() int {
      let box Box := Box{value: 1};
      let row [1]any := [box.value];
      print(row);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: This value belongs to box\n"
      "  --> swa_source:6:26\n"
      "   |\n"
      " 6 |       let row [1]any := [box.value];\n"
      "   |                          \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m if it holds a list, the list would have two owners\n"
      "   | \x1B[1;36mhelp\x1B[0m: read it with its type, such as:\n"
      "   |     let n int, err error := box.value;\n"
      "   |   or store a copy:\n"
      "   |     let copy any, err error := lists::copy_value(box.value);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Value_Stored_Twice) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := 1;
      let a [1]any := [x];
      let b [1]any := [x];
      print(a, b);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The value x was given away\n"
      "  --> swa_source:6:24\n"
      "   |\n"
      " 6 |       let b [1]any := [x];\n"
      "   |                        \x1B[1;31m^\x1B[0m it was stored on line 5\n"
      "   | \x1B[1;36mhelp\x1B[0m: store a copy instead:\n"
      "   |     let copy any, err error := lists::copy_value(x);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Value_Read_From_List_Is_Borrowed) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let a [1]any := [1];
      let x any := a[0];
      let b [1]any := [x];
      print(a, b);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The value x is borrowed\n"
      "  --> swa_source:6:24\n"
      "   |\n"
      " 6 |       let b [1]any := [x];\n"
      "   |                        \x1B[1;31m^\x1B[0m it was read from another value on line 5\n"
      "   | \x1B[1;36mhelp\x1B[0m: read it with its type, such as:\n"
      "   |     let n int, err error := x;\n"
      "   |   or store a copy:\n"
      "   |     let copy any, err error := lists::copy_value(x);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Value_Of_List_Can_Be_Named) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let a [2]any := [1, "b"];
      let x any := a[0];
      print(x, "");
      x := a[1];
      print(x);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "1 b");
}

TEST_F(JITOutputTest, Error_Value_Given_In_Loop) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := 1;
      let row [2]any := [0, 0];
      let i int := 0;
      while i < 2 {
        row[i] := x;
        i := i + 1;
      }
      print(row);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The value x would be given away twice\n"
      "  --> swa_source:8:19\n"
      "   |\n"
      " 8 |         row[i] := x;\n"
      "   |                   \x1B[1;31m^\x1B[0m the loop can store the same value again\n"
      "   | \x1B[1;36mhelp\x1B[0m: declare x inside the loop, or store a copy:\n"
      "   |     let copy any, err error := lists::copy_value(x);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Store_Global_Value) {
  std::string program = R"swa(
    dialect:english;
    let price any := 3;
    start() int {
      let row [1]any := [price];
      print(row);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: This value belongs to the global variable price\n"
      "  --> swa_source:5:26\n"
      "   |\n"
      " 5 |       let row [1]any := [price];\n"
      "   |                          \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m if it holds a list, the list would have two owners\n"
      "   | \x1B[1;36mhelp\x1B[0m: read it with its type, such as:\n"
      "   |     let n int, err error := price;\n"
      "   |   or store a copy:\n"
      "   |     let copy any, err error := lists::copy_value(price);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Function_That_Reads_Only_Borrows) {
  std::string program = R"swa(
    dialect:english;
    func show(x any) {
      print(size_of(x), "");
    }
    func size_of(x any) int {
      let row []any, err error := x;
      if err != zero {
        return -1;
      }
      return size(row);
    }
    func grow(list *[]any) {
    }
    start() int {
      let row []any;
      show(row);
      grow(&row);
      let x any := row;
      show(x);
      show(x);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "0 0 0 ");
}

TEST_F(JITOutputTest, Error_Function_Keeps_Through_Another) {
  std::string program = R"swa(
    dialect:english;
    struct Box { value any }
    func first(x any, n int) {
      if n > 0 {
        second(n - 1, x);
      }
    }
    func second(n int, x any) {
      if n = 0 {
        let box Box := Box{value: x};
        print(box.value);
      } else {
        first(x, n);
      }
    }
    func grow(list *[]any) {
    }
    start() int {
      let row []any;
      first(row, 2);
      grow(&row);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row was given away\n"
      "  --> swa_source:22:12\n"
      "   |\n"
      " 22 |       grow(&row);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it was stored on line 21\n"
      "   | \x1B[1;36mhelp\x1B[0m: change row before storing it, or store a copy:\n"
      "   |     let copy []any, err error := lists::copy(row);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Function_Keeps_The_Address) {
  std::string program = R"swa(
    dialect:english;
    func reset(x *any) {
    }
    func clear(x any) {
      reset(&x);
    }
    func grow(list *[]any) {
    }
    start() int {
      let row []any;
      clear(row);
      grow(&row);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row was given away\n"
      "  --> swa_source:13:12\n"
      "   |\n"
      " 13 |       grow(&row);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it was stored on line 12\n"
      "   | \x1B[1;36mhelp\x1B[0m: change row before storing it, or store a copy:\n"
      "   |     let copy []any, err error := lists::copy(row);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_List_Changed_While_Read) {
  std::string program = R"swa(
    dialect:english;
    func add_all(list *[]int, others []int) {
    }
    start() int {
      let row []int;
      add_all(&row, row);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: row is changed and read by the same call\n"
      "  --> swa_source:7:15\n"
      "   |\n"
      " 7 |       add_all(&row, row);\n"
      "   |               \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m the call could move row while it reads it\n"
      "   | \x1B[1;36mhelp\x1B[0m: pass only the pointer, or read a copy of row\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_List_Read_From_Struct_Is_Borrowed) {
  std::string program = R"swa(
    dialect:english;
    struct Box { items []int }
    func grow(list *[]int) {
    }
    start() int {
      let box Box;
      let row []int := box.items;
      grow(&row);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row is borrowed\n"
      "  --> swa_source:9:12\n"
      "   |\n"
      " 9 |       grow(&row);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it was read from another value on line 8\n"
      "   | \x1B[1;36mhelp\x1B[0m: use a copy instead:\n"
      "   |     let copy []int, err error := ints::copy(row);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Return_List_Of_Struct) {
  std::string program = R"swa(
    dialect:english;
    struct Box { items []float }
    func items(box *Box) []float {
      return box.items;
    }
    start() int {
      let box Box;
      print(size(items(&box)));
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: This list belongs to box\n"
      "  --> swa_source:5:14\n"
      "   |\n"
      " 5 |       return box.items;\n"
      "   |              \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m a list can only have one owner\n"
      "   | \x1B[1;36mhelp\x1B[0m: store a copy instead:\n"
      "   |     let copy []float, err error := floats::copy(box.items);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_List_Of_Structs_Has_No_Copy) {
  std::string program = R"swa(
    dialect:english;
    struct Person { age int }
    struct Team { all []Person }
    start() int {
      let people []Person;
      let team Team := Team{all: people};
      let other Team := Team{all: people};
      print(size(team.all), size(other.all));
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list people was given away\n"
      "  --> swa_source:8:35\n"
      "   |\n"
      " 8 |       let other Team := Team{all: people};\n"
      "   |                                   \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it was stored on line 7\n"
      "   | \x1B[1;36mhelp\x1B[0m: store people only once, after the last change\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Return_List_Of_Structs) {
  std::string program = R"swa(
    dialect:english;
    struct Person { age int }
    struct Team { all []Person }
    func all(team *Team) []Person {
      return team.all;
    }
    start() int {
      let team Team;
      print(size(all(&team)));
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: This list belongs to team\n"
      "  --> swa_source:6:14\n"
      "   |\n"
      " 6 |       return team.all;\n"
      "   |              \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m a list can only have one owner\n"
      "   | \x1B[1;36mhelp\x1B[0m: read the list from team each time\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_List_Of_Structs_Is_Borrowed) {
  std::string program = R"swa(
    dialect:english;
    struct Person { age int }
    struct Team { all []Person }
    func grow(people *[]Person) {
    }
    start() int {
      let team Team;
      let people []Person := team.all;
      grow(&people);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list people is borrowed\n"
      "  --> swa_source:10:12\n"
      "   |\n"
      " 10 |       grow(&people);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it was read from another value on line 9\n"
      "   | \x1B[1;36mhelp\x1B[0m: change the list where it is stored\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, List_Of_Function_Result_Can_Grow) {
  std::string program = R"swa(
    dialect:english;
    struct Box { items []int }
    func make() any {
      let row []any;
      return row;
    }
    func box() Box {
      let new Box;
      return new;
    }
    func grow(list *[]any) {
    }
    start() int {
      let row []any, err error := make();
      grow(&row);
      print(size(row), err);
      let items []int := box().items;
      print("", size(items));
      return 0;
    }
  )swa";

  assertSwaOutput(program, "0 no error 0");
}

TEST_F(JITOutputTest, Error_Grow_Given_List_Of_Floats) {
  std::string program = R"swa(
    dialect:english;
    func grow(list *[]float) {
    }
    start() int {
      let row []float;
      let other []float := row;
      grow(&row);
      print(size(other));
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row was given away\n"
      "  --> swa_source:8:12\n"
      "   |\n"
      " 8 |       grow(&row);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it was stored on line 7\n"
      "   | \x1B[1;36mhelp\x1B[0m: change row before storing it, or store a copy:\n"
      "   |     let copy []float, err error := floats::copy(row);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Grow_Given_List_Of_Bytes) {
  std::string program = R"swa(
    dialect:english;
    func grow(list *[]byte) {
    }
    start() int {
      let row []byte;
      let other []byte := row;
      grow(&row);
      print(size(other));
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row was given away\n"
      "  --> swa_source:8:12\n"
      "   |\n"
      " 8 |       grow(&row);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it was stored on line 7\n"
      "   | \x1B[1;36mhelp\x1B[0m: change row before storing it, or store a copy:\n"
      "   |     let copy []byte, err error := bytes::copy(row);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Grow_Given_List_Of_Strings) {
  std::string program = R"swa(
    dialect:english;
    func grow(list *[]string) {
    }
    start() int {
      let row []string;
      let other []string := row;
      grow(&row);
      print(size(other));
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row was given away\n"
      "  --> swa_source:8:12\n"
      "   |\n"
      " 8 |       grow(&row);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it was stored on line 7\n"
      "   | \x1B[1;36mhelp\x1B[0m: change row before storing it, or store a copy:\n"
      "   |     let copy []string, err error := string_lists::copy(row);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Suggested_Copies_Compile) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let a []int;
      let b []float;
      let c []byte;
      let d []string;
      let a2 []int, err1 error := ints::copy(a);
      let b2 []float, err2 error := floats::copy(b);
      let c2 []byte, err3 error := bytes::copy(c);
      let d2 []string, err4 error := string_lists::copy(d);
      print(size(a2), size(b2), size(c2), size(d2), err1, err2, err3, err4);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "0 0 0 0 no error no error no error no error");
}

TEST_F(JITOutputTest, French_Error_Value_Of_List) {
  std::string program = R"swa(
    dialecte:french;
    demarrer() entier {
      variable a [1]any := [1];
      variable b [1]any := [a[0]];
      afficher(a, b);
      retourner 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: cette valeur appartient à a\n"
      "  --> swa_source:5:29\n"
      "   |\n"
      " 5 |       variable b [1]any := [a[0]];\n"
      "   |                             \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m si elle contient une liste, celle-ci aurait deux propriétaires\n"
      "   | \x1B[1;36maide\x1B[0m: lisez-la avec son type, comme :\n"
      "   |     variable n entier, err erreur := a[0];\n"
      "   |   ou rangez une copie :\n"
      "   |     variable copie any, err erreur := lists::copy_value(a[0]);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Value_Given_In_Loop) {
  std::string program = R"swa(
    dialecte:french;
    demarrer() entier {
      variable x any := 1;
      variable a [2]any := [0, 0];
      variable i entier := 0;
      tantque i < 2 {
        a[i] := x;
        i := i + 1;
      }
      afficher(a);
      retourner 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: la valeur x serait donnée deux fois\n"
      "  --> swa_source:8:17\n"
      "   |\n"
      " 8 |         a[i] := x;\n"
      "   |                 \x1B[1;31m^\x1B[0m la boucle peut ranger la même valeur à nouveau\n"
      "   | \x1B[1;36maide\x1B[0m: déclarez x dans la boucle, ou rangez une copie :\n"
      "   |     variable copie any, err erreur := lists::copy_value(x);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Value_Stored_Twice) {
  std::string program = R"swa(
    dialecte:french;
    demarrer() entier {
      variable x any := 1;
      variable a [1]any := [x];
      variable b [1]any := [x];
      afficher(a, b);
      retourner 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: la valeur x a été donnée\n"
      "  --> swa_source:6:29\n"
      "   |\n"
      " 6 |       variable b [1]any := [x];\n"
      "   |                             \x1B[1;31m^\x1B[0m elle a été rangée à la ligne 5\n"
      "   | \x1B[1;36maide\x1B[0m: rangez plutôt une copie :\n"
      "   |     variable copie any, err erreur := lists::copy_value(x);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Store_Global_Value) {
  std::string program = R"swa(
    dialecte:french;
    variable prix any := 3;
    demarrer() entier {
      variable a [1]any := [prix];
      afficher(a);
      retourner 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: cette valeur appartient à la variable globale prix\n"
      "  --> swa_source:5:29\n"
      "   |\n"
      " 5 |       variable a [1]any := [prix];\n"
      "   |                             \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m si elle contient une liste, celle-ci aurait deux propriétaires\n"
      "   | \x1B[1;36maide\x1B[0m: lisez-la avec son type, comme :\n"
      "   |     variable n entier, err erreur := prix;\n"
      "   |   ou rangez une copie :\n"
      "   |     variable copie any, err erreur := lists::copy_value(prix);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_List_Of_Struct) {
  std::string program = R"swa(
    dialecte:french;
    structure Boite { notes []entier }
    fonction notes(b *Boite) []entier {
      retourner b.notes;
    }
    demarrer() entier {
      variable b Boite;
      afficher(taille(notes(&b)));
      retourner 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: cette liste appartient à b\n"
      "  --> swa_source:5:17\n"
      "   |\n"
      " 5 |       retourner b.notes;\n"
      "   |                 \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m une liste ne peut avoir qu'un seul propriétaire\n"
      "   | \x1B[1;36maide\x1B[0m: rangez plutôt une copie :\n"
      "   |     variable copie []entier, err erreur := ints::copy(b.notes);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, List_In_Code_That_Never_Runs_Is_Ignored) {
  std::string program = R"swa(
    dialect:english;
    func grow(list *[]int) {
    }
    func pick() []int {
      let row []int;
      return row;
      grow(&row);
      return row;
    }
    start() int {
      print(size(pick()));
      return 0;
    }
  )swa";

  assertSwaOutput(program, "0");
}

TEST_F(JITOutputTest, Slice_Accepts_Arrays_Of_Any_Size) {
  std::string program = R"(
    dialect:english;
    func sum(a []int) int {
      let total int := 0;
      let i int := 0;
      while i < size(a) {
        total := total + a[i];
        i := i + 1;
      }
      return total;
    }
    start() int {
      let few [2]int := [1, 2];
      let many [5]int := [1, 2, 3, 4, 5];
      print(sum(few), sum(many));
      return 0;
    }
  )";

  assertSwaOutput(program, "3 15");
}

TEST_F(JITOutputTest, Slice_Accepts_Array_Values) {
  std::string program = R"(
    dialect:english;
    func made() [2]int {
      return [50, 60];
    }
    func sum(a []int) int {
      let total int := 0;
      let i int := 0;
      while i < size(a) {
        total := total + a[i];
        i := i + 1;
      }
      return total;
    }
    start() int {
      let a [3]int := [1, 2, 3];
      print(sum([7, 8]), sum(a * a), sum(made()));
      return 0;
    }
  )";

  assertSwaOutput(program, "15 14 110");
}

TEST_F(JITOutputTest, Slice_Accepts_Matrix_Row) {
  std::string program = R"(
    dialect:english;
    func sum(a []int) int {
      let total int := 0;
      let i int := 0;
      while i < size(a) {
        total := total + a[i];
        i := i + 1;
      }
      return total;
    }
    start() int {
      let m [2][2]int := [[1, 2], [3, 4]];
      print(sum(m[1]));
      return 0;
    }
  )";

  assertSwaOutput(program, "7");
}

TEST_F(JITOutputTest, Slice_Of_Empty_Array) {
  std::string program = R"(
    dialect:english;
    func sum(a []int) int {
      let total int := 0;
      let i int := 0;
      while i < size(a) {
        total := total + a[i];
        i := i + 1;
      }
      return total;
    }
    start() int {
      let a [0]int;
      print(sum(a));
      return 0;
    }
  )";

  assertSwaOutput(program, "0");
}

TEST_F(JITOutputTest, Slice_Changes_The_Callers_Array) {
  std::string program = R"(
    dialect:english;
    func double(a []int) {
      let i int := 0;
      while i < size(a) {
        a[i] := a[i] * 2;
        i := i + 1;
      }
    }
    start() int {
      let a [3]int := [1, 2, 3];
      double(a);
      print(a);
      return 0;
    }
  )";

  assertSwaOutput(program, "[2, 4, 6]");
}

TEST_F(JITOutputTest, Slice_Passed_To_Another_Function) {
  std::string program = R"(
    dialect:english;
    func sum(a []int) int {
      let total int := 0;
      let i int := 0;
      while i < size(a) {
        total := total + a[i];
        i := i + 1;
      }
      return total;
    }
    func average(a []int) int {
      return sum(a) / size(a);
    }
    start() int {
      print(average([10, 20, 30]));
      return 0;
    }
  )";

  assertSwaOutput(program, "20");
}

TEST_F(JITOutputTest, Slice_Of_Rows) {
  std::string program = R"(
    dialect:english;
    func corner(a [][2]int) int {
      return a[size(a) - 1][1];
    }
    start() int {
      print(corner([[1, 2], [3, 4], [5, 6]]));
      return 0;
    }
  )";

  assertSwaOutput(program, "6");
}

TEST_F(JITOutputTest, Slice_Of_Floats_And_Strings) {
  std::string program = R"(
    dialect:english;
    func last(a []float) float {
      return a[size(a) - 1];
    }
    func first(a []string) string {
      return a[0];
    }
    start() int {
      print(last([1.5, 2.5]), first(["Awa", "Moussa"]));
      return 0;
    }
  )";

  assertSwaOutput(program, "2.5 Awa");
}

TEST_F(JITOutputTest, Size_Of_Array) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [5]int;
      let m [2][3]int;
      print(size(a), size(m), size(m[0]), size([1, 2]));
      return 0;
    }
  )";

  assertSwaOutput(program, "5 2 3 2");
}

TEST_F(JITOutputTest, Error_Variable_Named_Size) {
  std::string program = R"(
    dialect:english;
    start() int {
      let size int := 5;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: Unexpected token: ```size```\n"
      "  --> swa_source:4:11\n"
      "   |\n"
      " 4 |       let size int := 5;\n"
      "   |           "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Size_In_French) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable a [5]entier;
      afficher(taille(a));
      retourner 0;
    }
  )";

  assertSwaOutput(program, "5");
}

TEST_F(JITOutputTest, Size_In_Wolof) {
  std::string program = R"(
    làkk:wolof;
    tàmbali() lëmm {
      dencukaay a [5]lëmm;
      wone(dayo(a));
      delloo 0;
    }
  )";

  assertSwaOutput(program, "5");
}

TEST_F(JITOutputTest, Error_Slice_Of_Another_Type) {
  std::string program = R"(
    dialect:english;
    func first(a []int) int {
      return a[0];
    }
    start() int {
      return first([1.5]);
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible argument type\n"
      "  --> swa_source:7:20\n"
      "   |\n"
      " 7 |       return first([1.5]);\n"
      "   |                    "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " Argument 1 of 'first' expects Slice[Int] but got Array[1 * Float]\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Slice_As_Global_Variable) {
  std::string program = R"(
    dialect:english;
    let a []int;
    start() int {
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Unsupported global variable\n"
      "  --> swa_source:3:5\n"
      "   |\n"
      " 3 |     let a []int;\n"
      "   |     "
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
      " a global variable cannot be of type Slice[Int]\n"
      "   | \x1B[1;36mhelp\x1B[0m: give the array a size, for example [10]int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_Maths_On_Slice) {
  std::string program = R"(
    dialect:english;
    func f(a []int) int {
      print(size(a + 1));
      return 0;
    }
    start() int {
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Invalid Operation\n"
      "  --> swa_source:4:18\n"
      "   |\n"
      " 4 |       print(size(a + 1));\n"
      "   |                  "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " Operator '+' is not supported for type 'Slice[Int]'\n"
      "   | \x1B[1;36mhelp\x1B[0m: Array maths works on arrays of Int, Float "
      "or Byte.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Size_Of_Number) {
  std::string program = R"(
    dialect:english;
    start() int {
      return size(3);
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible argument type\n"
      "  --> swa_source:4:19\n"
      "   |\n"
      " 4 |       return size(3);\n"
      "   |                   "
      "\x1B[1;31m^\x1B[0m"
      " size works on arrays but got Int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Size_Without_Argument) {
  std::string program = R"(
    dialect:english;
    start() int {
      return size();
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: Expected expression but got )\n"
      "  --> swa_source:4:19\n"
      "   |\n"
      " 4 |       return size();\n"
      "   |                   "
      "\x1B[1;31m^\x1B[0m"
      "\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Function_Named_Size) {
  std::string program = R"(
    dialect:english;
    func size() {
    }
    start() int {
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: Unexpected token: ```size```\n"
      "  --> swa_source:3:10\n"
      "   |\n"
      " 3 |     func size() {\n"
      "   |          "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Slices_Of_Different_Types_Are_Incompatible) {
  std::string program = R"(
    dialect:english;
    start() int {
      let s []int;
      let t []string := s;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n"
      "  --> swa_source:5:25\n"
      "   |\n"
      " 5 |       let t []string := s;\n"
      "   |                         \x1B[1;31m^\x1B[0m "
      "Expected Slice[String] but got Slice[Int]\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Call_Function_That_Does_Not_Exist) {
  std::string program = R"(
    dialect:english;
    start() int {
      print("Result", my_func());
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: my_func does not exist\n  --> "
      "swa_source:4:23\n   |\n 4 |       print(\"Result\", my_func());\n   |   "
      "                    "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Call_Function_With_Wrong_Argument_Type) {
  std::string program = R"(
    dialect:english;
    func add(a int, b int) int {
      return a + b;
    }
    start() int {
      print(add(1, "x"));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible argument type\n"
      "  --> swa_source:7:20\n"
      "   |\n"
      " 7 |       print(add(1, \"x\"));\n"
      "   |                    "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Argument 2 of "
      "'add' expects Int but got String\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, FunctionCalls1) {
  std::string program = R"(
    dialect:english;
    func my_func()int {
      return 21;
    }
    start() int {
      print("Result", my_func());
      return 0;
    }
  )";

  assertSwaOutput(program, "Result 21");
}

TEST_F(JITOutputTest, FunctionCalls2) {
  std::string program = R"(
    dialect:english;
    func add(a int, b int)int {
      return a + b;
    }
    func sub(a int, b int)int {
      return a - b;
    }
    func mul(a int, b int)int {
      return a * b;
    }
    func div(a int, b int)int {
      return a / b;
    }
    start() int {
      print("Add", add(4,2), "\n");
      print("Sub", sub(4,2), "\n");
      print("Mul", mul(4,2), "\n");
      print("Div", div(4,2), "\n");
      return 0;
    }
  )";

  assertSwaOutput(program, "Add 6 \nSub 2 \nMul 8 \nDiv 2 \n");
}

TEST_F(JITOutputTest, MissingSemiColonVarDecl) {
  std::string program = R"(
    dialect:english;
    start() int {
      let x int := 10
      return 0;
    }
  )";

  assertSwaOutput(program,
                  "\x1B[1;31merror\x1B[0m: expected variable declaration to "
                  "end with a semicolon\n  --> swa_source:4:20\n   |\n 4 |     "
                  "  let x int := 10\n   |                    "
                  "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n\n");
}

TEST_F(JITOutputTest, MissingSemiColonReturnStmt) {
  std::string program = R"(
    dialect:english;
    start() int {
      let x int := 10;
      return 0
    }
  )";

  assertSwaOutput(
      program, "\x1B[1;31merror\x1B[0m: return statement must be terminated by "
               "a semi colon\n  --> swa_source:5:14\n   |\n 5 |       return "
               "0\n   |              \x1B[1;31m^\x1B[0m\n   "
               "| \x1B[1;36mhelp\x1B[0m: add ; after the return statement\n\n");
}

TEST_F(JITOutputTest, MissingSemiColonPrintStmt) {
  std::string program = R"(
    dialect:english;
    start() int {
      print("test")
    }
  )";

  assertSwaOutput(
      program,
      "\x1B[1;31merror\x1B[0m: print statement must be terminated by a semi "
      "colon\n  --> swa_source:4:19\n   |\n 4 |       print(\"test\")\n   |    "
      "               \x1B[1;31m^\x1B[0m\n   | "
      "\x1B[1;36mhelp\x1B[0m: add ; after the print statement\n\n");
}

TEST_F(JITOutputTest, MissingSemiColonPrintfStmt) {
  std::string program = R"(
    dialect:english;
    start() int {
      print_f("test %d", x)
    }
  )";

  assertSwaOutput(
      program, "\x1B[1;31merror\x1B[0m: formatted print statement must be "
               "terminated by a semi colon\n  --> swa_source:4:27\n   |\n 4 |  "
               "     print_f(\"test %d\", x)\n   |                           "
               "\x1B[1;31m^\x1B[0m\n   | "
               "\x1B[1;36mhelp\x1B[0m: add ; after the print_f statement\n\n");
}

TEST_F(JITOutputTest, MissingCloseParentInFunctionCall) {
  std::string program = R"(
    dialect:english;
    start() int {
      call("test %d", x;
    }
  )";

  assertSwaOutput(
      program,
      "\x1B[1;31merror\x1B[0m: unclosed function call parameter block\n  --> "
      "swa_source:4:23\n   |\n 4 |       call(\"test %d\", x;\n   |            "
      "           \x1B[1;31m^\x1B[0m expected a closing ')' "
      "to match the open parenthesis\n   | \x1B[1;36mhelp\x1B[0m: add a "
      "closing parenthesis to terminate the call parameters list\n\n");
}

TEST_F(JITOutputTest, FunctionCalls3) {
  std::string program = R"(
    dialect:english;
    func mul_three(a int)int {
      return 3 * a;
    }
    func mul_two(a int)int {
      return 2 * a;
    }
    func add(a int, b int)int {
      return a + b;
    }
    start() int {
      print("Result", mul_three(mul_two(add(2, 3))));
      return 0;
    }
  )";

  assertSwaOutput(program, "Result 30");
}

TEST_F(JITOutputTest, FunctionCallsVoid) {
  std::string program = R"(
    dialect:english;
    func greet(n int) {
      print("Hello", n);
    }
    start() int {
      greet(7);
      return 0;
    }
  )";

  assertSwaOutput(program, "Hello 7");
}

TEST_F(JITOutputTest, Print_Array_Of_Ints) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [4]int := [11, 22, 33, 44];
      print(a);
      return 0;
    }
  )";

  assertSwaOutput(program, "[11, 22, 33, 44]");
}

TEST_F(JITOutputTest, Print_Array_Of_Strings) {
  std::string program = R"(
    dialect:english;
    start() int {
      let fruits [2]string := ["mango", "100%"];
      print(fruits);
      return 0;
    }
  )";

  assertSwaOutput(program, "[\"mango\", \"100%\"]");
}

TEST_F(JITOutputTest, Print_Array_Of_Floats) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [2]float := [30.5, 0.25];
      print(a);
      return 0;
    }
  )";

  assertSwaOutput(program, "[30.5, 0.25]");
}

TEST_F(JITOutputTest, Print_Float_Without_Extra_Decimals) {
  std::string program = R"(
    dialect:english;
    start() int {
      print(87.8, 0.5, -2.5, 0.001);
      return 0;
    }
  )";

  assertSwaOutput(program, "87.8 0.5 -2.5 0.001");
}

TEST_F(JITOutputTest, Print_Whole_Float_Keeps_One_Decimal) {
  std::string program = R"(
    dialect:english;
    start() int {
      print(4.0, 0.0, 1000000.0);
      return 0;
    }
  )";

  assertSwaOutput(program, "4.0 0.0 1000000.0");
}

TEST_F(JITOutputTest, Print_Float_Hides_Rounding_Noise) {
  std::string program = R"(
    dialect:english;
    start() int {
      print(31.0 * 1.8 + 32.0, 34.5 * 1.8 + 32.0, 0.1 + 0.2);
      return 0;
    }
  )";

  assertSwaOutput(program, "87.8 94.1 0.3");
}

TEST_F(JITOutputTest, Print_Float_That_Never_Ends) {
  std::string program = R"(
    dialect:english;
    start() int {
      print(1.0 / 3.0);
      return 0;
    }
  )";

  assertSwaOutput(program, "0.3333333");
}

TEST_F(JITOutputTest, Print_Float_Infinity) {
  std::string program = R"(
    dialect:english;
    start() int {
      let nothing float := 0.0;
      print(1.0 / nothing, -1.0 / nothing);
      return 0;
    }
  )";

  assertSwaOutput(program, "inf -inf");
}

TEST_F(JITOutputTest, Print_Array_Of_Bools) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [2]bool := [true, false];
      print(a);
      return 0;
    }
  )";

  assertSwaOutput(program, "[true, false]");
}

TEST_F(JITOutputTest, Print_Matrix) {
  std::string program = R"(
    dialect:english;
    start() int {
      let grid [2][3]int := [[1, 2, 3], [4, 5, 6]];
      print(grid, grid[1]);
      return 0;
    }
  )";

  assertSwaOutput(program, "[[1, 2, 3], [4, 5, 6]] [4, 5, 6]");
}

TEST_F(JITOutputTest, Print_Array_Between_Other_Values) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [2]int := [1, 2];
      print("list", a, 5, true);
      return 0;
    }
  )";

  assertSwaOutput(program, "list [1, 2] 5 true");
}

TEST_F(JITOutputTest, Print_Array_Of_One_Or_Zero_Elements) {
  std::string program = R"(
    dialect:english;
    start() int {
      let one [1]int := [7];
      let none [0]int;
      print(one, none);
      return 0;
    }
  )";

  assertSwaOutput(program, "[7] []");
}

TEST_F(JITOutputTest, Print_Array_From_Function) {
  std::string program = R"(
    dialect:english;
    func evens() [3]int {
      return [2, 4, 6];
    }
    start() int {
      print(evens(), [9, 8]);
      return 0;
    }
  )";

  assertSwaOutput(program, "[2, 4, 6] [9, 8]");
}

TEST_F(JITOutputTest, Print_F_Byte_Array) {
  std::string program = R"(
    dialect:english;
    dep "c" {
      func strcpy(to *byte, from string) *byte;
    }
    start() int {
      let name [20]byte;
      strcpy(name, "Awa");
      print_f("hello %s, %d", name, 7);
      return 0;
    }
  )";

  assertSwaOutput(program, "hello Awa, 7");
}

TEST_F(JITOutputTest, Print_F_Global_Byte_Array) {
  std::string program = R"(
    dialect:english;
    dep "c" {
      func strcpy(to *byte, from string) *byte;
    }
    let name [20]byte;
    start() int {
      strcpy(name, "Awa");
      print_f("hello %s", name);
      return 0;
    }
  )";

  assertSwaOutput(program, "hello Awa");
}

TEST_F(JITOutputTest, Print_F_Row_Of_Byte_Matrix) {
  std::string program = R"(
    dialect:english;
    dep "c" {
      func strcpy(to *byte, from string) *byte;
    }
    start() int {
      let names [2][20]byte;
      strcpy(names[0], "Awa");
      strcpy(names[1], "Moussa");
      print_f("%s and %s", names[0], names[1]);
      return 0;
    }
  )";

  assertSwaOutput(program, "Awa and Moussa");
}

TEST_F(JITOutputTest, Error_Print_F_Array_Of_Ints) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [3]int := [7, 8, 9];
      print_f("%d", a);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Unsupported print_f argument\n"
      "  --> swa_source:5:21\n"
      "   |\n"
      " 5 |       print_f(\"%d\", a);\n"
      "   |                     \x1B[1;31m^\x1B[0m Cannot format a value of "
      "type Array[3 * Int]\n"
      "   | \x1B[1;36mhelp\x1B[0m: Use print to show an array, or print_f with "
      "one element.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Byte_Literal) {
  std::string program = R"(
    dialect:english;
    start() int {
      let letter byte := 'a';
      print(letter);
      return 0;
    }
  )";

  assertSwaOutput(program, "97");
}

TEST_F(JITOutputTest, Byte_Literal_Escapes) {
  std::string program = R"(
    dialect:english;
    start() int {
      print('\n', '\t', '\r', '\\', '\'', '\"', '\0');
      return 0;
    }
  )";

  assertSwaOutput(program, "10 9 13 92 39 34 0");
}

TEST_F(JITOutputTest, Byte_Literal_Quotes_And_Spaces) {
  std::string program = R"(
    dialect:english;
    start() int {
      print('"', ' ', ';');
      return 0;
    }
  )";

  assertSwaOutput(program, "34 32 59");
}

TEST_F(JITOutputTest, Byte_Literal_Compared_With_A_Letter) {
  std::string program = R"(
    dialect:english;
    start() int {
      print(strings::letter("a,b", 1) = ',', 'a' < 'b', 'a' != 'a');
      return 0;
    }
  )";

  assertSwaOutput(program, "true true false");
}

TEST_F(JITOutputTest, Byte_Literal_In_Maths) {
  std::string program = R"(
    dialect:english;
    func upper(letter byte) byte {
      return letter - ' ';
    }
    start() int {
      print_f("%c %d", upper('q'), strings::code('z') + 1);
      return 0;
    }
  )";

  assertSwaOutput(program, "Q 123");
}

TEST_F(JITOutputTest, Byte_Literal_In_A_Struct) {
  std::string program = R"(
    dialect:english;
    struct Key { name byte, count int }
    start() int {
      let key Key := Key{name: 'k', count: 2};
      print(key.name, key.count);
      return 0;
    }
  )";

  assertSwaOutput(program, "107 2");
}

TEST_F(JITOutputTest, Byte_Literal_In_A_Changing_Text) {
  std::string program = R"(
    dialect:english;
    start() int {
      let word [4]byte := ['A', 'w', 'a', '\0'];
      word[0] := 'E';
      print_f("%s", word);
      return 0;
    }
  )";

  assertSwaOutput(program, "Ewa");
}

TEST_F(JITOutputTest, Byte_Global) {
  std::string program = R"(
    dialect:english;
    let last byte := 'z';
    let letters [2]byte := ['a', 'b'];
    start() int {
      print(last, letters);
      return 0;
    }
  )";

  assertSwaOutput(program, "122 [97, 98]");
}

TEST_F(JITOutputTest, Constant_Byte) {
  std::string program = R"(
    dialect:english;
    const COMMA byte := ',';
    const AFTER byte := COMMA + '\n';
    const MARKS [2]byte := [COMMA, ';'];
    start() int {
      print(COMMA, AFTER, MARKS);
      return 0;
    }
  )";

  assertSwaOutput(program, "44 54 [44, 59]");
}

TEST_F(JITOutputTest, Print_Byte_Above_127) {
  std::string program = R"(
    dialect:english;
    start() int {
      print(strings::letter("é", 0), strings::from_code(255));
      return 0;
    }
  )";

  assertSwaOutput(program, "195 255");
}

TEST_F(JITOutputTest, Print_Array_Of_Bytes) {
  std::string program = R"(
    dialect:english;
    start() int {
      let empty [2]byte;
      let grid [2][2]byte := [['a', 'b'], ['c', 'd']];
      print(empty, grid);
      return 0;
    }
  )";

  assertSwaOutput(program, "[0, 0] [[97, 98], [99, 100]]");
}

TEST_F(JITOutputTest, Single_Quote_In_A_String) {
  std::string program = R"(
    dialect:english;
    start() int {
      print("it's");
      return 0;
    }
  )";

  assertSwaOutput(program, "it's");
}

TEST_F(JITOutputTest, Byte_Literal_From_French) {
  std::string program = R"(
    dialecte:french;
    constante VIRGULE octet := ',';
    demarrer() entier {
      afficher(VIRGULE);
      retourner 0;
    }
  )";

  assertSwaOutput(program, "44");
}

TEST_F(JITOutputTest, Error_Empty_Byte_Literal) {
  std::string program = R"(
    dialect:english;
    start() int {
      print('');
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: A value between single quotes must be one byte\n"
      "  --> swa_source:4:13\n"
      "   |\n"
      " 4 |       print('');\n"
      "   |             \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this one has 0 bytes\n"
      "   | \x1B[1;36mhelp\x1B[0m: put text between double quotes\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Byte_Literal_With_Two_Letters) {
  std::string program = R"(
    dialect:english;
    start() int {
      print('ab');
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: A value between single quotes must be one byte\n"
      "  --> swa_source:4:13\n"
      "   |\n"
      " 4 |       print('ab');\n"
      "   |             \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this one has 2 bytes\n"
      "   | \x1B[1;36mhelp\x1B[0m: put text between double quotes\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Byte_Literal_With_An_Accent) {
  std::string program = R"(
    dialect:english;
    start() int {
      print('é');
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: A value between single quotes must be one byte\n"
      "  --> swa_source:4:13\n"
      "   |\n"
      " 4 |       print('é');\n"
      "   |             \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this one has 2 bytes\n"
      "   | \x1B[1;36mhelp\x1B[0m: put text between double quotes\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Byte_Literal_With_An_Unknown_Escape) {
  std::string program = R"(
    dialect:english;
    start() int {
      print('\q');
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: A value between single quotes must be one byte\n"
      "  --> swa_source:4:13\n"
      "   |\n"
      " 4 |       print('\\q');\n"
      "   |             \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this one has 2 bytes\n"
      "   | \x1B[1;36mhelp\x1B[0m: put text between double quotes\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Byte_Literal_Without_End) {
  std::string program = R"(
    dialect:english;
    start() int {
      print('a);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: Expected expression but got 'a);\n"
      "  --> swa_source:4:13\n"
      "   |\n"
      " 4 |       print('a);\n"
      "   |             \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Byte_Plus_Int) {
  std::string program = R"(
    dialect:english;
    start() int {
      print('a' + 1);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in addition \n"
      "  --> swa_source:4:13\n"
      "   |\n"
      " 4 |       print('a' + 1);\n"
      "   |             \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Cannot '+' variable of type Byte with a value of type Int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Int_From_Byte) {
  std::string program = R"(
    dialect:english;
    start() int {
      let code int := 'a';
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n"
      "  --> swa_source:4:23\n"
      "   |\n"
      " 4 |       let code int := 'a';\n"
      "   |                       \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Expected Int but got Byte\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Print_Array_Of_Pointers) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [2]*int;
      print(a);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Unsupported print argument\n"
      "  --> swa_source:5:13\n"
      "   |\n"
      " 5 |       print(a);\n"
      "   |             \x1B[1;31m^\x1B[0m Cannot print a value of type Array[2 * Pointer[Int]]\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Byte_Literal_With_Two_Letters) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      afficher('ab');
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur\x1B[0m: une valeur entre apostrophes doit être un seul octet\n"
      "  --> swa_source:4:16\n"
      "   |\n"
      " 4 |       afficher('ab');\n"
      "   |                \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m celle-ci en a 2\n"
      "   | \x1B[1;36maide\x1B[0m: mettez un texte entre guillemets doubles\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Byte_Literal_In_Test_Block) {
  std::string program = R"(
    dialect:english;
    test "letter" {
      assert_equal strings::letter("Awa", 0), 'A';
    }
  )";

  assertSwaTestOutput(program,
                      "[RUN] swa_test_letter\n  -> \x1B[32m[PASS]\x1B[0m\n");
}

TEST_F(JITOutputTest, Any_Holds_Each_Type) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := 36;
      print(x, "");
      x := 2.5;
      print(x, "");
      x := "Awa";
      print(x, "");
      x := true;
      print(x, "");
      x := 'a';
      print(x, "");
      x := zero;
      print(x);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "36 2.5 Awa true 97 zero");
}

TEST_F(JITOutputTest, Any_Read_With_The_Right_Type) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let a any := -36;
      let b any := -2.5;
      let c any := "Awa";
      let d any := true;
      let e any := 'z';
      let n int, err1 error := a;
      let f float, err2 error := b;
      let s string, err3 error := c;
      let t bool, err4 error := d;
      let z byte, err5 error := e;
      print(n, f, s, t, z, "");
      print(err1 = zero, err2 = zero, err3 = zero, err4 = zero, err5 = zero);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "-36 -2.5 Awa true 122 true true true true true");
}

TEST_F(JITOutputTest, Any_Read_With_The_Wrong_Type) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := "Awa";
      let n int, err1 error := x;
      let f float, err2 error := x;
      let t bool, err3 error := x;
      let b byte, err4 error := x;
      let list []any, err5 error := x;
      print(n, err1, "");
      print(f, err2, "");
      print(t, err3, "");
      print(b, err4, "");
      print(size(list), err5);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "0 the value is a string, not an int 0.0 the value is a string, not a float false the value is a string, not a bool 0 the value is a string, not a byte 0 the value is a string, not a list");
}

TEST_F(JITOutputTest, Any_Wrong_String_Is_Empty) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := 36;
      let s string, err error := x;
      print(s, "|", err);
      return 0;
    }
  )swa";

  assertSwaOutput(program, " | the value is an int, not a string");
}

TEST_F(JITOutputTest, Any_Int_Is_Not_A_Float) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := 36;
      let f float, err error := x;
      print(f, err);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "0.0 the value is an int, not a float");
}

TEST_F(JITOutputTest, Any_Read_Into_Existing_Variables) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := "one";
      let n int, err error := x;
      print(n, err, "");
      x := 1;
      n, err := x;
      print(n, err);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "0 the value is a string, not an int 1 no error");
}

TEST_F(JITOutputTest, Any_Without_Value_Is_Zero) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any;
      let n int, err error := x;
      print(x, x = zero, zero != x, err);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "zero true false the value is zero, not an int");
}

TEST_F(JITOutputTest, Any_Global) {
  std::string program = R"swa(
    dialect:english;
    let count any := 36;
    let name any := "Awa";
    let price any := -2.5;
    let nothing any;
    let row [4]any := [1, "two", zero, -3.5];
    start() int {
      let n int, err error := count;
      print(n, err, name, price, nothing, row);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "36 no error Awa -2.5 zero [1, \"two\", zero, -3.5]");
}

TEST_F(JITOutputTest, Any_From_A_Constant) {
  std::string program = R"swa(
    dialect:english;
    const LIMIT int := 100;
    const NAME string := "Awa";
    let start_value any := LIMIT + 1;
    start() int {
      let x any := LIMIT;
      let y any := NAME;
      print(x, y, start_value);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "100 Awa 101");
}

TEST_F(JITOutputTest, Any_Parameter) {
  std::string program = R"swa(
    dialect:english;
    func show(value any) {
      print(value, "");
    }
    start() int {
      show(36);
      show("Awa");
      show([true, false][1]);
      let x any := 2.5;
      show(x);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "36 Awa false 2.5 ");
}

TEST_F(JITOutputTest, Any_Returned) {
  std::string program = R"swa(
    dialect:english;
    func find(n int) any {
      if n = 0 {
        return "Awa";
      }
      if n = 1 {
        return n;
      }
      return zero;
    }
    start() int {
      print(find(0), find(1), find(2));
      return 0;
    }
  )swa";

  assertSwaOutput(program, "Awa 1 zero");
}

TEST_F(JITOutputTest, Any_Returned_With_An_Error) {
  std::string program = R"swa(
    dialect:english;
    func find(n int) (any, error) {
      if n = 0 {
        return zero, error("nothing here");
      }
      return "Awa", zero;
    }
    start() int {
      let x any, err error := find(1);
      print(x, err, "");
      x, err := find(0);
      print(x, err);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "Awa no error zero nothing here");
}

TEST_F(JITOutputTest, Any_In_An_Array) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let row [4]any := [36, "Awa", true, zero];
      let age int, err error := row[0];
      row[3] := age;
      row[0] := 'a';
      let name string, wrong error := row[1];
      print(row, name, err, wrong);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "[97, \"Awa\", true, 36] Awa no error no error");
}

TEST_F(JITOutputTest, Any_In_A_Nested_Array) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let n int := 5;
      let grid [2][2]any := [[n, "a"], [zero, n + 1]];
      print(grid);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "[[5, \"a\"], [zero, 6]]");
}

TEST_F(JITOutputTest, Any_In_A_Struct) {
  std::string program = R"swa(
    dialect:english;
    struct Pair {
      name string,
      value any,
      both [2]any
    }
    start() int {
      let p Pair := Pair{name: "age", value: 36, both: [1, "x"]};
      print(p.value, p.both, "");
      let text string, err error := p.both[1];
      p.value := text;
      p.both[0] := 2.5;
      print(p.value, p.both, err);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "36 [1, \"x\"] x [2.5, \"x\"] no error");
}

TEST_F(JITOutputTest, Any_Slice_Parameter) {
  std::string program = R"swa(
    dialect:english;
    func change(row []any) {
      row[size(row) - 1] := "last";
    }
    func first(row []any) bool {
      let value bool, err error := row[0];
      return value && err = zero;
    }
    start() int {
      let row [3]any := [1, "b", 3];
      change(row);
      print(row, first([true, 2]));
      return 0;
    }
  )swa";

  assertSwaOutput(program, "[1, \"b\", \"last\"] true");
}

TEST_F(JITOutputTest, Any_Holds_A_List) {
  std::string program = R"swa(
    dialect:english;
    struct View {
      data *any,
      count int
    }
    dep "c" {
      func memcpy(to *[]any, from *View, count int) *byte;
    }
    func total(value any) int {
      let n int, not_int error := value;
      if not_int = zero {
        return n;
      }
      let items []any, not_list error := value;
      if not_list != zero {
        return 0;
      }
      let sum int := 0;
      let i int := 0;
      while i < size(items) {
        sum := sum + total(items[i]);
        i := i + 1;
      }
      return sum;
    }
    start() int {
      let row [3]any := [1, "a", 40];
      let view View := View{data: &row[0], count: 3};
      let list []any;
      memcpy(&list, &view, 16);
      let x any := list;
      let nested [2]any := [x, 2];
      let items []any, err error := x;
      items[1] := zero;
      print(nested, total(x), size(items), err);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "[[1, zero, 40], 2] 41 3 no error");
}

TEST_F(JITOutputTest, Any_Behind_A_Pointer) {
  std::string program = R"swa(
    dialect:english;
    func change(x *any) {
      let p *any := x;
      replace(p);
    }
    dep "c" {
      func memcpy(to *any, from *any, count int) *byte;
    }
    func replace(x *any) {
      let y any := "new";
      memcpy(x, &y, 16);
    }
    start() int {
      let x any := 1;
      change(&x);
      print(x);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "new");
}

TEST_F(JITOutputTest, Any_In_A_Loop) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := 0;
      let i int := 0;
      while i < 3 {
        let n int, err error := x;
        x := n + i;
        print(err, "");
        i := i + 1;
      }
      print(x);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "no error no error no error 3");
}

TEST_F(JITOutputTest, Any_From_French) {
  std::string program = R"swa(
    dialecte:french;
    demarrer() entier {
      variable x any := 36;
      variable n entier, err erreur := x;
      si x != zero {
        afficher(n, x, err);
      }
      retourner 0;
    }
  )swa";

  assertSwaOutput(program, "36 36 no error");
}

TEST_F(JITOutputTest, Any_From_Wolof) {
  std::string program = R"swa(
    làkk:wolof;
    tàmbali() lëmm {
      dencukaay x any := "Awa";
      wone(x);
      delloo 0;
    }
  )swa";

  assertSwaOutput(program, "Awa");
}

TEST_F(JITOutputTest, Error_Any_Read_Without_Error) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := 36;
      let n int := x;
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Reading a value from Any can fail\n"
      "  --> swa_source:5:20\n"
      "   |\n"
      " 5 |       let n int := x;\n"
      "   |                    \x1B[1;31m^\x1B[0m this may not be of type Int\n"
      "   | \x1B[1;36mhelp\x1B[0m: write a second variable for the error, such as: let value int, err error := x;\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Any_Assigned_To_Int) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := 36;
      let n int := 0;
      n := x;
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Reading a value from Any can fail\n"
      "  --> swa_source:6:12\n"
      "   |\n"
      " 6 |       n := x;\n"
      "   |            \x1B[1;31m^\x1B[0m this may not be of type Int\n"
      "   | \x1B[1;36mhelp\x1B[0m: write a second variable for the error, such as: let value int, err error := x;\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Any_Passed_As_Int) {
  std::string program = R"swa(
    dialect:english;
    func show(n int) {
      print(n);
    }
    start() int {
      let x any := 36;
      show(x);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Reading a value from Any can fail\n"
      "  --> swa_source:8:12\n"
      "   |\n"
      " 8 |       show(x);\n"
      "   |            \x1B[1;31m^\x1B[0m this may not be of type Int\n"
      "   | \x1B[1;36mhelp\x1B[0m: write a second variable for the error, such as: let value int, err error := x;\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Any_Returned_As_Int) {
  std::string program = R"swa(
    dialect:english;
    func find() int {
      let x any := 36;
      return x;
    }
    start() int {
      print(find());
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Reading a value from Any can fail\n"
      "  --> swa_source:5:14\n"
      "   |\n"
      " 5 |       return x;\n"
      "   |              \x1B[1;31m^\x1B[0m this may not be of type Int\n"
      "   | \x1B[1;36mhelp\x1B[0m: write a second variable for the error, such as: let value int, err error := x;\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Any_In_Maths) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := 36;
      print(x + 1);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: This value is still an Any\n"
      "  --> swa_source:5:13\n"
      "   |\n"
      " 5 |       print(x + 1);\n"
      "   |             \x1B[1;31m^\x1B[0m its type is only known at run time\n"
      "   | \x1B[1;36mhelp\x1B[0m: read it first, such as: let value int, err error := x;\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Any_Minus) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := 36;
      print(-x);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: This value is still an Any\n"
      "  --> swa_source:5:14\n"
      "   |\n"
      " 5 |       print(-x);\n"
      "   |              \x1B[1;31m^\x1B[0m its type is only known at run time\n"
      "   | \x1B[1;36mhelp\x1B[0m: read it first, such as: let value int, err error := x;\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Any_Compared_With_Int) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := 36;
      print(x = 36);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: This value is still an Any\n"
      "  --> swa_source:5:13\n"
      "   |\n"
      " 5 |       print(x = 36);\n"
      "   |             \x1B[1;31m^\x1B[0m its type is only known at run time\n"
      "   | \x1B[1;36mhelp\x1B[0m: read it first, such as: let value int, err error := x;\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Any_Less_Than_Zero) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := 36;
      print(x < zero);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: This value is still an Any\n"
      "  --> swa_source:5:13\n"
      "   |\n"
      " 5 |       print(x < zero);\n"
      "   |             \x1B[1;31m^\x1B[0m its type is only known at run time\n"
      "   | \x1B[1;36mhelp\x1B[0m: read it first, such as: let value int, err error := x;\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Any_In_Formatted_Print) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := 36;
      print_f("%d", x);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: This value is still an Any\n"
      "  --> swa_source:5:21\n"
      "   |\n"
      " 5 |       print_f(\"%d\", x);\n"
      "   |                     \x1B[1;31m^\x1B[0m its type is only known at run time\n"
      "   | \x1B[1;36mhelp\x1B[0m: read it first, such as: let value int, err error := x;\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Any_From_Struct) {
  std::string program = R"swa(
    dialect:english;
    struct Point {
      x int
    }
    start() int {
      let p Point := Point{x: 1};
      let a any := p;
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Any cannot hold this value\n"
      "  --> swa_source:8:20\n"
      "   |\n"
      " 8 |       let a any := p;\n"
      "   |                    \x1B[1;31m^\x1B[0m a value of type Struct Point cannot go into Any\n"
      "   | \x1B[1;36mhelp\x1B[0m: Any holds a bool, a byte, an int, a float, a string, zero or a slice of Any\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Any_From_Array_Argument) {
  std::string program = R"swa(
    dialect:english;
    func show(value any) {
      print(value);
    }
    start() int {
      show([1, 2]);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Any cannot hold this value\n"
      "  --> swa_source:7:12\n"
      "   |\n"
      " 7 |       show([1, 2]);\n"
      "   |            \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m a value of type Array[2 * Int] cannot go into Any\n"
      "   | \x1B[1;36mhelp\x1B[0m: Any holds a bool, a byte, an int, a float, a string, zero or a slice of Any\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Any_From_Error) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let err error := error("bad");
      let x any := err;
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Any cannot hold this value\n"
      "  --> swa_source:5:20\n"
      "   |\n"
      " 5 |       let x any := err;\n"
      "   |                    \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m a value of type Error cannot go into Any\n"
      "   | \x1B[1;36mhelp\x1B[0m: Any holds a bool, a byte, an int, a float, a string, zero or a slice of Any\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Any_Array_With_Struct) {
  std::string program = R"swa(
    dialect:english;
    struct Point {
      x int
    }
    start() int {
      let p Point := Point{x: 1};
      let row [2]any := [1, p];
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Any cannot hold this value\n"
      "  --> swa_source:8:29\n"
      "   |\n"
      " 8 |       let row [2]any := [1, p];\n"
      "   |                             \x1B[1;31m^\x1B[0m a value of type Struct Point cannot go into Any\n"
      "   | \x1B[1;36mhelp\x1B[0m: Any holds a bool, a byte, an int, a float, a string, zero or a slice of Any\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Any_Read_As_Struct) {
  std::string program = R"swa(
    dialect:english;
    struct Point {
      x int
    }
    start() int {
      let x any := 1;
      let p Point, err error := x;
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Any cannot hold this value\n"
      "  --> swa_source:8:33\n"
      "   |\n"
      " 8 |       let p Point, err error := x;\n"
      "   |                                 \x1B[1;31m^\x1B[0m a value of type Struct Point cannot go into Any\n"
      "   | \x1B[1;36mhelp\x1B[0m: Any holds a bool, a byte, an int, a float, a string, zero or a slice of Any\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Any_Read_Into_Two_Ints) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let x any := 1;
      let a int, b int := x;
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Wrong number of values\n"
      "  --> swa_source:5:27\n"
      "   |\n"
      " 5 |       let a int, b int := x;\n"
      "   |                           \x1B[1;31m^\x1B[0m Expected 2 values but got Any\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Any_From_Borrowed_Slice) {
  std::string program = R"swa(
    dialect:english;
    func keep(row []any) {
      show(row);
    }
    func show(value any) {
      print(value);
    }
    start() int {
      let row [2]any := [1, 2];
      keep(row);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "[1, 2]");
}

TEST_F(JITOutputTest, Error_Any_Constant) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      const X any := 1;
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Unsupported constant\n"
      "  --> swa_source:4:15\n"
      "   |\n"
      " 4 |       const X any := 1;\n"
      "   |               \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m a constant cannot be of type Any\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Mixed_Array_Without_Any) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let row [2]int := [1, "a"];
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Mixed datatatypes in array initialization\n"
      "  --> swa_source:4:29\n"
      "   |\n"
      " 4 |       let row [2]int := [1, \"a\"];\n"
      "   |                             \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n"
      "   | \x1B[1;36mhelp\x1B[0m: Use only one datatype\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Any_Read_Without_Error) {
  std::string program = R"swa(
    dialecte:french;
    demarrer() entier {
      variable x any := 36;
      variable n entier := x;
      retourner 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: lire une valeur dans any peut échouer\n"
      "  --> swa_source:5:28\n"
      "   |\n"
      " 5 |       variable n entier := x;\n"
      "   |                            \x1B[1;31m^\x1B[0m elle n'est peut-être pas de type entier\n"
      "   | \x1B[1;36maide\x1B[0m: ajoutez une variable pour l'erreur, comme : variable valeur entier, err erreur := x;\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Any_In_Maths) {
  std::string program = R"swa(
    dialecte:french;
    demarrer() entier {
      variable x any := 36;
      afficher(x + 1);
      retourner 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: cette valeur est encore de type any\n"
      "  --> swa_source:5:16\n"
      "   |\n"
      " 5 |       afficher(x + 1);\n"
      "   |                \x1B[1;31m^\x1B[0m son type n'est connu qu'à l'exécution\n"
      "   | \x1B[1;36maide\x1B[0m: lisez-la d'abord, comme : variable valeur entier, err erreur := x;\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Any_From_Array) {
  std::string program = R"swa(
    dialecte:french;
    demarrer() entier {
      variable t [2]entier := [1, 2];
      variable x any := t;
      retourner 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: any ne peut pas contenir cette valeur\n"
      "  --> swa_source:5:25\n"
      "   |\n"
      " 5 |       variable x any := t;\n"
      "   |                         \x1B[1;31m^\x1B[0m une valeur de type tableau[2 * entier] n'entre pas dans any\n"
      "   | \x1B[1;36maide\x1B[0m: any contient un booleen, un octet, un entier, un decimal, une chaine, zero ou un tableau de any\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Any_In_Test_Block) {
  std::string program = R"swa(
    dialect:english;
    test "nothing" {
      let x any;
      assert_equal x, zero;
      x := 1;
      assert_not_equal zero, x;
      assert_equal x, zero;
    }
  )swa";

  assertSwaTestOutput(program, "[RUN] swa_test_nothing\n"
                               "  -> \x1B[31m[FAIL]\x1B[0m Expected zero, but got "
                               "another value\n");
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

TEST_F(JITOutputTest, Error_Constant_Without_Use) {
  std::string program = R"swa(
    dialect:english;
    let last error := zero;
    start() int {
      const FULL error := error("full");
      print("ok");
      return 0;
    }
  )swa";

  assertSwaOutput(program, "ok");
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
      return a / b, zero;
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
      retourner a / b, zero;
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

TEST_F(JITOutputTest, Array_Maths_Add) {
  std::string program = R"(
    dialect:english;
    start() int {
      let monday [4]int := [1, 2, 3, 4];
      let tuesday [4]int := [10, 20, 30, 40];
      let total [4]int := monday + tuesday;
      print(total[0], total[1], total[2], total[3]);
      return 0;
    }
  )";

  assertSwaOutput(program, "11 22 33 44");
}

TEST_F(JITOutputTest, Array_Maths_Two_Groups_And_Leftovers) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [19]int := [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19];
      print(a * 2);
      return 0;
    }
  )";

  assertSwaOutput(program, "[2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, "
                           "28, 30, 32, 34, 36, 38]");
}

TEST_F(JITOutputTest, Array_Maths_Printed_Directly) {
  std::string program = R"(
    dialect:english;
    start() int {
      let celsius [3]float := [31.0, 32.5, 34.5];
      print(celsius * 1.8 + 32.0, [1, 2] + [3, 4]);
      return 0;
    }
  )";

  assertSwaOutput(program, "[87.8, 90.5, 94.1] [4, 6]");
}

TEST_F(JITOutputTest, Array_Maths_Subtract_Multiply_Divide) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [3]int := [10, 20, 30];
      let b [3]int := [2, 5, 7];
      let less [3]int := a - b;
      let times [3]int := a * b;
      let shared [3]int := a / b;
      print(less[0], less[1], less[2]);
      print("", times[0], times[1], times[2]);
      print("", shared[0], shared[1], shared[2]);
      return 0;
    }
  )";

  assertSwaOutput(program, "8 15 23 20 100 210 5 4 4");
}

TEST_F(JITOutputTest, Array_Maths_With_One_Number) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [3]int := [1, 2, 3];
      let double [3]int := a * 2;
      let left [3]int := 10 - a;
      print(double[0], double[1], double[2], left[0], left[1], left[2]);
      return 0;
    }
  )";

  assertSwaOutput(program, "2 4 6 9 8 7");
}

TEST_F(JITOutputTest, Array_Maths_Long_Expression) {
  std::string program = R"(
    dialect:english;
    start() int {
      let maths [2]float := [12.0, 15.5];
      let reading [2]float := [14.0, 17.5];
      let science [2]float := [13.0, 12.0];
      let average [2]float := (maths + reading + science) / 3.0;
      print_f("%.1f %.1f", average[0], average[1]);
      return 0;
    }
  )";

  assertSwaOutput(program, "13.0 15.0");
}

TEST_F(JITOutputTest, Array_Maths_Size_Not_Multiple_Of_Four) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [11]int := [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11];
      let b [11]int := a * a;
      let i int := 0;
      while i < 11 {
        print_f("%d ", b[i]);
        i := i + 1;
      }
      return 0;
    }
  )";

  assertSwaOutput(program, "1 4 9 16 25 36 49 64 81 100 121 ");
}

TEST_F(JITOutputTest, Array_Maths_One_Element) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [1]int := [20];
      let b [1]int := a + a + 2;
      print(b[0]);
      return 0;
    }
  )";

  assertSwaOutput(program, "42");
}

TEST_F(JITOutputTest, Array_Maths_Bytes) {
  std::string program = R"(
    dialect:english;
    func fill(row [19]byte, value byte) [19]byte {
      let i int := 0;
      while i < 19 {
        row[i] := value;
        i := i + 1;
      }
      return row;
    }
    func same(row [19]byte, value byte) bool {
      let i int := 0;
      while i < 19 {
        if row[i] != value {
          return false;
        }
        i := i + 1;
      }
      return true;
    }
    start() int {
      let empty [19]byte;
      let bytes [2]byte;
      let result [19]byte := empty + bytes[0];
      print(same(result, bytes[1]));
      return 0;
    }
  )";

  assertSwaOutput(program, "true");
}

TEST_F(JITOutputTest, Array_Maths_Reuses_Its_Target) {
  std::string program = R"(
    dialect:english;
    start() int {
      let position [5]int := [0, 0, 5, 40, 1];
      let speed [5]int := [8, 7, 6, 1, 0];
      let second int := 0;
      while second < 5 {
        position := position + speed;
        second := second + 1;
      }
      print(position[0], position[1], position[2], position[3], position[4]);
      return 0;
    }
  )";

  assertSwaOutput(program, "40 35 35 45 1");
}

TEST_F(JITOutputTest, Array_Maths_In_Functions) {
  std::string program = R"(
    dialect:english;
    func add(a [6]int, b [6]int) [6]int {
      return a + b;
    }
    func last(a [6]int) int {
      return a[5];
    }
    start() int {
      let a [6]int := [1, 2, 3, 4, 5, 6];
      let b [6]int := add(a, a) * add(a, a);
      print(b[0], b[5], last(a + a), last(a - [1, 1, 1, 1, 1, 1]));
      return 0;
    }
  )";

  assertSwaOutput(program, "4 144 12 5");
}

TEST_F(JITOutputTest, Array_Maths_On_Global_Arrays) {
  std::string program = R"(
    dialect:english;
    let prices [5]int := [1, 2, 3, 4, 5];
    start() int {
      prices := prices * 10;
      let more [5]int := prices + 1;
      print(prices[4], more[0]);
      return 0;
    }
  )";

  assertSwaOutput(program, "50 11");
}

TEST_F(JITOutputTest, Array_Maths_On_Matrix_Rows) {
  std::string program = R"(
    dialect:english;
    start() int {
      let grid [2][5]int := [[1, 2, 3, 4, 5], [10, 20, 30, 40, 50]];
      let both [5]int := grid[0] + grid[1];
      grid[0] := grid[0] * 3;
      print(both[0], both[4], grid[0][0], grid[0][4], grid[1][0]);
      return 0;
    }
  )";

  assertSwaOutput(program, "11 55 3 15 10");
}

TEST_F(JITOutputTest, Array_Maths_On_Large_Arrays) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [100003]int;
      a[0] := 1;
      a[100002] := 7;
      let b [100003]int := a * 6 + 1;
      a := b + a;
      print(b[0], b[1], b[100002], a[100002]);
      return 0;
    }
  )";

  assertSwaOutput(program, "7 1 43 50");
}

TEST_F(JITOutputTest, Array_Maths_In_If_And_While) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [5]int := [1, 1, 1, 1, 1];
      let i int := 0;
      while i < 3 {
        if i = 1 {
          a := a * 10;
        } else {
          a := a + 1;
        }
        i := i + 1;
      }
      print(a[0], a[4]);
      return 0;
    }
  )";

  assertSwaOutput(program, "21 21");
}

TEST_F(JITOutputTest, Error_Array_Maths_Different_Sizes) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [3]int := [1, 2, 3];
      let b [2]int := [1, 2];
      let c [3]int := a + b;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in addition \n"
      "  --> swa_source:6:23\n"
      "   |\n"
      " 6 |       let c [3]int := a + b;\n"
      "   |                       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " Cannot '+' variable of type Array[3 * Int] with a value of type "
      "Array[2 * Int]\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_Maths_Different_Number_Types) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [2]int := [1, 2];
      let b [2]int := a * 1.5;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in multiplication \n"
      "  --> swa_source:5:23\n"
      "   |\n"
      " 5 |       let b [2]int := a * 1.5;\n"
      "   |                       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " Cannot '*' variable of type Array[2 * Int] with a value of type Float\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_Maths_On_Strings) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [2]string := ["x", "y"];
      let b [2]string := a + a;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Invalid Operation\n"
      "  --> swa_source:5:26\n"
      "   |\n"
      " 5 |       let b [2]string := a + a;\n"
      "   |                          "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " Operator '+' is not supported for type 'Array[2 * String]'\n"
      "   | \x1B[1;36mhelp\x1B[0m: Array maths works on arrays of Int, Float "
      "or Byte.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Array_Maths_Negate_Ints) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [5]int := [1, -2, 3, 0, 5];
      print(-a);
      return 0;
    }
  )";

  assertSwaOutput(program, "[-1, 2, -3, 0, -5]");
}

TEST_F(JITOutputTest, Array_Maths_Negate_Floats) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [3]float := [1.5, -2.5, 3.0];
      let b [3]float := -a;
      print(b);
      return 0;
    }
  )";

  assertSwaOutput(program, "[-1.5, 2.5, -3.0]");
}

TEST_F(JITOutputTest, Array_Maths_Negate_In_Formula) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [4]int := [1, 2, 3, 4];
      let b [4]int := [10, 10, 10, 10];
      print(-a * 2 + b, b - -a, -(a + b));
      return 0;
    }
  )";

  assertSwaOutput(program,
                  "[8, 6, 4, 2] [11, 12, 13, 14] [-11, -12, -13, -14]");
}

TEST_F(JITOutputTest, Array_Maths_Negate_In_Place) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [5]int := [1, 2, 3, 4, 5];
      a := -a;
      print(a);
      return 0;
    }
  )";

  assertSwaOutput(program, "[-1, -2, -3, -4, -5]");
}

TEST_F(JITOutputTest, Error_Array_Maths_Negate_Strings) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [2]string := ["x", "y"];
      let b [2]string := -a;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Invalid Operation\n"
      "  --> swa_source:5:26\n"
      "   |\n"
      " 5 |       let b [2]string := -a;\n"
      "   |                          "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " Operator '-' is not supported for type 'Array[2 * String]'\n"
      "   | \x1B[1;36mhelp\x1B[0m: Array maths works on arrays of Int, Float "
      "or Byte.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_Maths_On_Matrices) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [2][2]int := [[1, 2], [3, 4]];
      let b [2][2]int := a + a;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Invalid Operation\n"
      "  --> swa_source:5:26\n"
      "   |\n"
      " 5 |       let b [2][2]int := a + a;\n"
      "   |                          "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " Operator '+' is not supported for type 'Array[2 * Array[2 * Int]]'\n"
      "   | \x1B[1;36mhelp\x1B[0m: Array maths works on arrays of Int, Float "
      "or Byte.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_Maths_In_Global_Initializer) {
  std::string program = R"(
    dialect:english;
    let a [2]int := [1, 2] + [3, 4];
    start() int {
      print(a[0]);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Global variable initializers must be "
      "constant\n"
      "  --> swa_source:3:21\n"
      "   |\n"
      " 3 |     let a [2]int := [1, 2] + [3, 4];\n"
      "   |                     "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
      " use a literal or arithmetic on literals\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, FunctionCallsVoidEarlyReturn) {
  std::string program = R"(
    dialect:english;
    func maybe(x int) {
      if x > 0 {
        return;
      }
      print("non-positive");
    }
    start() int {
      maybe(1);
      maybe(0);
      return 0;
    }
  )";

  assertSwaOutput(program, "non-positive");
}

TEST_F(JITOutputTest, Error_Missing_Return_After_If) {
  std::string program = R"(
    dialect:english;
    func f(x int) int {
      if x > 0 {
        return 1;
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

TEST_F(JITOutputTest, Error_Missing_Return_In_Else) {
  std::string program = R"(
    dialect:english;
    func f(x int) string {
      if x > 0 {
        return "positive";
      } else {
        print("other");
      }
    }
    start() int {
      print(f(0));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Missing return\n"
      "  --> swa_source:9:5\n"
      "   |\n"
      " 9 |     }\n"
      "   |     \x1B[1;31m^\x1B[0m Every path must return String\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Missing_Return_In_Empty_Function) {
  std::string program = R"(
    dialect:english;
    func f(x int) int {
    }
    start() int {
      print(f(0));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Missing return\n"
      "  --> swa_source:4:5\n"
      "   |\n"
      " 4 |     }\n"
      "   |     \x1B[1;31m^\x1B[0m Every path must return Int\n"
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

TEST_F(JITOutputTest, Error_Missing_Return_In_Start) {
  std::string program = R"(
    dialect:english;
    start() int {
      print("hello");
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Missing return\n"
      "  --> swa_source:5:5\n"
      "   |\n"
      " 5 |     }\n"
      "   |     \x1B[1;31m^\x1B[0m Every path must return Int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Return_In_If_And_Else) {
  std::string program = R"(
    dialect:english;
    func f(x int) int {
      if x > 0 {
        return 1;
      } else {
        if x < 0 {
          return 2;
        } else {
          return 3;
        }
      }
    }
    start() int {
      print(f(0));
      return 0;
    }
  )";

  assertSwaOutput(program, "3");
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

TEST_F(JITOutputTest, Return_Not_Needed_In_Void_Function) {
  std::string program = R"(
    dialect:english;
    func greet() {
      print("hello");
    }
    start() int {
      greet();
      return 0;
    }
  )";

  assertSwaOutput(program, "hello");
}

TEST_F(JITOutputTest, Return_Without_Value_In_Function_With_Return_Type) {
  std::string program = R"(
    dialect:english;
    func answer() int {
      return;
    }
    start() int {
      print(answer());
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Missing return value\n"
      "  --> swa_source:4:7\n"
      "   |\n"
      " 4 |       return;\n"
      "   |       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Expected Int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Call_Functions_That_Are_Defined_After_Main) {
  std::string program = R"(
    dialect:english;

    func add(a int, b int)int {
      return a + b;
    }

    func mul_two(a int)int {
      return 2 * a;
    }
    start() int {
      print("Result", mul_three(mul_two(add(2, 3))));
      return 0;
    }

    func mul_three(a int)int {
      return 3 * a;
    }

  )";

  assertSwaOutput(program, "Result 30");
}

TEST_F(JITOutputTest, Call_Inner_Functions_That_Are_Defined_After_Main) {
  std::string program = R"(
     dialect:english;

     func mul_two_add(a int, b int)int {
       return 2 * add(a,b);
     }

     start() int {
       print("Result", mul_three(mul_two_add(2, 3)));
       return 0;
     }

     func mul_three(a int)int {
       return 3 * a;
     }

     func add(a int, b int)int {
       return a + b;
     }
   )";

  assertSwaOutput(program, "Result 30");
}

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

TEST_F(JITOutputTest, Self_Referencing_Struct) {
  std::string program = R"(
    dialect:english;
    struct Node {
      value int,
      prev *Node,
      next *Node,
    }
    func new_node(value int, left Node, right Node) int {
      return 0;
    }
    start() int {
      let n Node;
      print("TODO");
      return 0;
    }
  )";

  assertSwaOutput(program, "TODO");
}

TEST_F(JITOutputTest, Self_Referencing_Struct_Without_pointer) {
  std::string program = R"(
     dialect:english;
     struct Node {
       value int,
       prev Node,
       next Node,
     }
     start() int {
      let n Node;
       return 0;
     }
   )";

  assertSwaOutput(
      program,
      "\x1B[1;31mcode generation error\x1B[0m: Compile Error: Invalid "
      "recursive type. Struct 'Node' cannot directly contain itself without a "
      "pointer.\n  --> swa_source:3:6\n   |\n 3 |      struct Node {\n   |     "
      " \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\n\n");
}

TEST_F(JITOutputTest, Function_Parameter_Struct_by_Pointer) {
  std::string program = R"(
    dialect:english;
    struct Node {
      value int,
    }
    func new_node(value int, left *Node, right *Node) int {
      return 0;
    }
    start() int {
      let n Node;
      print("TODO");
      return 0;
    }
  )";

  assertSwaOutput(program, "TODO");
}

TEST_F(JITOutputTest, Pointers_To_Different_Structs_Are_Incompatible) {
  std::string program = R"(
    dialect:english;
    struct A {
      x int,
    }
    struct B {
      x int,
    }
    start() int {
      let p *A;
      let q *B := p;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n"
      "  --> swa_source:11:19\n"
      "   |\n"
      " 11 |       let q *B := p;\n"
      "   |                   \x1B[1;31m^\x1B[0m Expected "
      "Pointer[Struct B] but got Pointer[Struct A]\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Print_Struct_Is_Reported) {
  std::string program = R"(
    dialect:english;
    struct Node {
      value int,
    }
    start() int {
      let n Node;
      print(n);
      return 0;
    }
  )";

  assertSwaOutput(
      program, "\x1B[1;31mtype check error\x1B[0m: Unsupported print "
               "argument\n  --> swa_source:8:13\n   |\n 8 |       print(n);\n  "
               " |             \x1B[1;31m^\x1B[0m Cannot "
               "print a value of type Struct Node\n\n");
}

TEST_F(JITOutputTest, Reference_To_Undefined_Struct) {
  std::string program = R"(
    dialect:english;
    func new_node(value int, left Node, right Node) int {
      return 0;
    }
    start() int {
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mcode generation error\x1B[0m: Undefined struct Node\n  --> "
      "swa_source:3:35\n   |\n 3 |     func new_node(value int, left Node, "
      "right Node) int {\n   |                                   "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\n\n";
  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Struct_Fields) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    start() int {
      let p Point;
      p.x := 3;
      p.y := p.x + 1;
      print(p.x, p.y);
      return 0;
    }
  )";

  assertSwaOutput(program, "3 4");
}

TEST_F(JITOutputTest, Struct_Literal) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    start() int {
      let p Point := Point{x: 1, y: 2};
      p := Point{x: p.y, y: p.x};
      print(p.x, p.y);
      return 0;
    }
  )";

  assertSwaOutput(program, "2 1");
}

TEST_F(JITOutputTest, Struct_Literal_Missing_Fields_Are_Zero) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    start() int {
      let p Point := Point{y: 2};
      print(p.x, p.y);
      return 0;
    }
  )";

  assertSwaOutput(program, "0 2");
}

TEST_F(JITOutputTest, Struct_Fields_Through_A_Pointer) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    func move(p *Point, by int) {
      p.x := p.x + by;
    }
    start() int {
      let p Point := Point{x: 1, y: 2};
      move(&p, 10);
      print(p.x, p.y);
      return 0;
    }
  )";

  assertSwaOutput(program, "11 2");
}

TEST_F(JITOutputTest, Struct_Address_Of_Field) {
  std::string program = R"(
    dialect:english;
    struct Line { from Point, to Point }
    struct Point { x int, y int }
    start() int {
      let line Line;
      let end *Point := &line.to;
      end.y := 5;
      print(line.from.y, line.to.y);
      return 0;
    }
  )";

  assertSwaOutput(program, "0 5");
}

TEST_F(JITOutputTest, Struct_Nested_Fields_And_Arrays) {
  std::string program = R"(
    dialect:english;
    struct Pupil { name string, marks [3]int }
    struct Class { best Pupil, pupils [2]Pupil }
    start() int {
      let class Class := Class{best: Pupil{name: "Awa", marks: [1, 2, 3]}};
      class.pupils[1] := class.best;
      class.pupils[1].marks[0] := 20;
      print(class.pupils[1].name, class.pupils[1].marks, class.best.marks);
      return 0;
    }
  )";

  assertSwaOutput(program, "Awa [20, 2, 3] [1, 2, 3]");
}

TEST_F(JITOutputTest, Struct_Linked_List) {
  std::string program = R"(
    dialect:english;
    struct Node { value int, next *Node }
    start() int {
      let last Node := Node{value: 2};
      let first Node := Node{value: 1, next: &last};
      first.next.value := 20;
      let node *Node := &first;
      while node != zero {
        print(node.value, "");
        node := node.next;
      }
      return 0;
    }
  )";

  assertSwaOutput(program, "1 20 ");
}

TEST_F(JITOutputTest, Struct_Argument_Is_A_Copy) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    func moved(p Point) Point {
      p.x := 100;
      return p;
    }
    start() int {
      let p Point := Point{x: 1, y: 2};
      print(moved(p).x, p.x);
      p := moved(p);
      print("", p.x, p.y);
      return 0;
    }
  )";

  assertSwaOutput(program, "100 1 100 2");
}

TEST_F(JITOutputTest, Struct_Returned_With_An_Error) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    func read() (Point, error) {
      return Point{x: 1, y: 2}, error("half");
    }
    start() int {
      let p Point, err error := read();
      print(p.y, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "2 half");
}

TEST_F(JITOutputTest, Struct_Huge) {
  std::string program = R"(
    dialect:english;
    struct Table { numbers [100000]int, last int }
    func ending(table Table) int {
      return table.numbers[99999] + table.last;
    }
    start() int {
      let table Table;
      table.numbers[99999] := 6;
      table.last := 5;
      let copy Table := table;
      table.last := 0;
      print(ending(copy), ending(table));
      return 0;
    }
  )";

  assertSwaOutput(program, "11 6");
}

TEST_F(JITOutputTest, Struct_Global) {
  std::string program = R"(
    dialect:english;
    let home Point;
    struct Point { x int, y int }
    start() int {
      home := Point{x: 1, y: 2};
      home.x := 7;
      print(home.x, home.y);
      return 0;
    }
  )";

  assertSwaOutput(program, "7 2");
}

TEST_F(JITOutputTest, Struct_Field_In_A_Condition) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    start() int {
      let p Point;
      while p.x < 3 {
        p.x := p.x + 1;
      }
      if p.y = p.x {
        print("same");
      }
      print(p.x);
      return 0;
    }
  )";

  assertSwaOutput(program, "3");
}

TEST_F(JITOutputTest, Error_Struct_Unknown_Field) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    start() int {
      let p Point;
      print(p.z);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Unknown field\n"
      "  --> swa_source:6:15\n"
      "   |\n"
      " 6 |       print(p.z);\n"
      "   |               \x1B[1;31m^\x1B[0m Point does not have a field named z\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Struct_Literal_Unknown_Field) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    start() int {
      let p Point := Point{z: 1};
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Unknown field\n"
      "  --> swa_source:5:28\n"
      "   |\n"
      " 5 |       let p Point := Point{z: 1};\n"
      "   |                            \x1B[1;31m^\x1B[0m Point does not have a field named z\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Struct_Literal_Wrong_Type) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    start() int {
      let p Point := Point{x: "a"};
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n"
      "  --> swa_source:5:31\n"
      "   |\n"
      " 5 |       let p Point := Point{x: \"a\"};\n"
      "   |                               \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Expected Int but got String\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Struct_Literal_Repeats_A_Field) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    start() int {
      let p Point := Point{x: 1, x: 2};
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Field defined twice\n"
      "  --> swa_source:5:34\n"
      "   |\n"
      " 5 |       let p Point := Point{x: 1, x: 2};\n"
      "   |                                  \x1B[1;31m^\x1B[0m there is already a field named x\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Struct_Literal_Undefined_Struct) {
  std::string program = R"(
    dialect:english;

    start() int {
      let p Point := Point{x: 1};
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Undefined struct Point\n"
      "  --> swa_source:5:22\n"
      "   |\n"
      " 5 |       let p Point := Point{x: 1};\n"
      "   |                      \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Field_Of_A_Number) {
  std::string program = R"(
    dialect:english;

    start() int {
      let n int;
      print(n.x);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Cannot read a field of this value\n"
      "  --> swa_source:6:13\n"
      "   |\n"
      " 6 |       print(n.x);\n"
      "   |             \x1B[1;31m^\x1B[0m only a struct has fields but got Int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Assign_Field_Of_A_Call) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    func make() Point { return Point{x: 1}; }
    start() int {
      make().x := 2;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Cannot assign to this expression\n"
      "  --> swa_source:6:7\n"
      "   |\n"
      " 6 |       make().x := 2;\n"
      "   |       \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m only variables and array elements can be assigned\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Address_Of_Field_Of_A_Call) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    func make() Point { return Point{x: 1}; }
    start() int {
      let x *int := &make().x;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Cannot take the address of this expression\n"
      "  --> swa_source:6:21\n"
      "   |\n"
      " 6 |       let x *int := &make().x;\n"
      "   |                     \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m only variables, their fields and their elements have an address\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Constant_Global) {
  std::string program = R"(
    dialect:english;
    const LIMIT int := 100;
    start() int {
      print(LIMIT, LIMIT + 1);
      return 0;
    }
  )";

  assertSwaOutput(program, "100 101");
}

TEST_F(JITOutputTest, Constant_Local) {
  std::string program = R"(
    dialect:english;
    start() int {
      const STEP int := 5;
      print(STEP * 2);
      return 0;
    }
  )";

  assertSwaOutput(program, "10");
}

TEST_F(JITOutputTest, Constant_Int) {
  std::string program = R"(
    dialect:english;
    const COUNT int := -3 * 2;
    start() int {
      print(COUNT);
      return 0;
    }
  )";

  assertSwaOutput(program, "-6");
}

TEST_F(JITOutputTest, Constant_Float) {
  std::string program = R"(
    dialect:english;
    const HALF float := 1.0 / 2.0;
    start() int {
      print(HALF);
      return 0;
    }
  )";

  assertSwaOutput(program, "0.5");
}

TEST_F(JITOutputTest, Constant_Bool) {
  std::string program = R"(
    dialect:english;
    const DEBUG bool := true;
    start() int {
      if DEBUG {
        print("debug");
      }
      return 0;
    }
  )";

  assertSwaOutput(program, "debug");
}

TEST_F(JITOutputTest, Constant_String) {
  std::string program = R"(
    dialect:english;
    const NAME string := "Awa";
    start() int {
      print(NAME, strings::length(NAME));
      return 0;
    }
  )";

  assertSwaOutput(program, "Awa 3");
}

TEST_F(JITOutputTest, Constant_Error) {
  std::string program = R"(
    dialect:english;
    const MISSING error := error("no file");
    func open() error {
      return MISSING;
    }
    start() int {
      print(open());
      return 0;
    }
  )";

  assertSwaOutput(program, "no file");
}

TEST_F(JITOutputTest, Constant_Array) {
  std::string program = R"(
    dialect:english;
    const COLORS [3]int := [1, 2, 3];
    start() int {
      print(COLORS, COLORS[1], size(COLORS));
      return 0;
    }
  )";

  assertSwaOutput(program, "[1, 2, 3] 2 3");
}

TEST_F(JITOutputTest, Constant_Array_Of_Strings) {
  std::string program = R"(
    dialect:english;
    const NAMES [2]string := ["Awa", "Moussa"];
    start() int {
      print(NAMES, NAMES[1]);
      return 0;
    }
  )";

  assertSwaOutput(program, "[\"Awa\", \"Moussa\"] Moussa");
}

TEST_F(JITOutputTest, Constant_Array_Of_Constant_Arrays) {
  std::string program = R"(
    dialect:english;
    const ROW [2]int := [1, 2];
    const GRID [2][2]int := [ROW, [3, 4]];
    const SAME [2][2]int := GRID;
    start() int {
      print(SAME);
      return 0;
    }
  )";

  assertSwaOutput(program, "[[1, 2], [3, 4]]");
}

TEST_F(JITOutputTest, Constant_Local_Array) {
  std::string program = R"(
    dialect:english;
    start() int {
      const SIZES [2]int := [1, 2];
      print(SIZES[0], SIZES);
      return 0;
    }
  )";

  assertSwaOutput(program, "1 [1, 2]");
}

TEST_F(JITOutputTest, Constant_Uses_Another_Constant) {
  std::string program = R"(
    dialect:english;
    const LIMIT int := 100;
    const DOUBLE int := LIMIT * 2;
    start() int {
      const MORE int := DOUBLE + 1;
      print(DOUBLE, MORE);
      return 0;
    }
  )";

  assertSwaOutput(program, "200 201");
}

TEST_F(JITOutputTest, Constant_Declared_After_Its_Use) {
  std::string program = R"(
    dialect:english;
    const DOUBLE int := LIMIT * 2;
    const LIMIT int := 100;
    start() int {
      print(DOUBLE);
      return 0;
    }
  )";

  assertSwaOutput(program, "200");
}

TEST_F(JITOutputTest, Constant_In_A_Global_Variable) {
  std::string program = R"(
    dialect:english;
    let counter int := LIMIT + 1;
    const LIMIT int := 100;
    start() int {
      counter := counter + 1;
      print(counter, LIMIT);
      return 0;
    }
  )";

  assertSwaOutput(program, "102 100");
}

TEST_F(JITOutputTest, Constant_Hidden_By_Local_Names) {
  std::string program = R"(
    dialect:english;
    const LIMIT int := 100;
    func parameter(LIMIT int) int {
      LIMIT := LIMIT + 1;
      return LIMIT;
    }
    start() int {
      print(parameter(1), LIMIT);
      let LIMIT int := 3;
      LIMIT := 4;
      print("", LIMIT);
      return 0;
    }
  )";

  assertSwaOutput(program, "2 100 4");
}

TEST_F(JITOutputTest, Constant_Array_Argument_Is_A_Copy) {
  std::string program = R"(
    dialect:english;
    const COLORS [2]int := [1, 2];
    func change(colors [2]int) int {
      colors[0] := 9;
      return colors[0];
    }
    start() int {
      print(change(COLORS), COLORS);
      return 0;
    }
  )";

  assertSwaOutput(program, "9 [1, 2]");
}

TEST_F(JITOutputTest, Constant_Array_Copied_To_A_Variable) {
  std::string program = R"(
    dialect:english;
    const COLORS [2]int := [1, 2];
    start() int {
      let colors [2]int := COLORS;
      colors[0] := 9;
      print(ints::sum(colors), COLORS);
      return 0;
    }
  )";

  assertSwaOutput(program, "11 [1, 2]");
}

TEST_F(JITOutputTest, Constant_From_French) {
  std::string program = R"(
    dialecte:french;
    constante LIMITE entier := 100;
    demarrer() entier {
      afficher(LIMITE);
      retourner 0;
    }
  )";

  assertSwaOutput(program, "100");
}

TEST_F(JITOutputTest, Constant_From_Wolof) {
  std::string program = R"(
    làkk:wolof;
    sax LIMIT lëmm := 100;
    tàmbali() lëmm {
      wone(LIMIT);
      delloo 0;
    }
  )";

  assertSwaOutput(program, "100");
}

TEST_F(JITOutputTest, Error_Constant_Without_A_Value) {
  std::string program = R"(
    dialect:english;
    const LIMIT int;
    start() int {
      print(1);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: The constant LIMIT needs a value\n"
      "  --> swa_source:3:5\n"
      "   |\n"
      " 3 |     const LIMIT int;\n"
      "   |     \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n"
      "   | \x1B[1;36mhelp\x1B[0m: write the value after the type, for example := 100\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Constant_Set_By_A_Function) {
  std::string program = R"(
    dialect:english;
    func count() int {
      return 1;
    }
    const LIMIT int := count();
    start() int {
      print(LIMIT);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The value of a constant must be known before the program runs\n"
      "  --> swa_source:6:24\n"
      "   |\n"
      " 6 |     const LIMIT int := count();\n"
      "   |                        \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m use a literal, another constant, or arithmetic on them\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Constant_Set_By_A_Variable) {
  std::string program = R"(
    dialect:english;
    start() int {
      let count int := 1;
      const LIMIT int := count;
      print(LIMIT);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The value of a constant must be known before the program runs\n"
      "  --> swa_source:5:26\n"
      "   |\n"
      " 5 |       const LIMIT int := count;\n"
      "   |                          \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m use a literal, another constant, or arithmetic on them\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Constant_Changed) {
  std::string program = R"(
    dialect:english;
    const LIMIT int := 100;
    start() int {
      LIMIT := 5;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: LIMIT is a constant\n"
      "  --> swa_source:5:7\n"
      "   |\n"
      " 5 |       LIMIT := 5;\n"
      "   |       \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m its value cannot change\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Local_Constant_Changed) {
  std::string program = R"(
    dialect:english;
    start() int {
      const LIMIT int := 100;
      LIMIT := 5;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: LIMIT is a constant\n"
      "  --> swa_source:5:7\n"
      "   |\n"
      " 5 |       LIMIT := 5;\n"
      "   |       \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m its value cannot change\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Constant_Array_Element_Changed) {
  std::string program = R"(
    dialect:english;
    const COLORS [2]int := [1, 2];
    start() int {
      COLORS[0] := 5;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: COLORS is a constant\n"
      "  --> swa_source:5:7\n"
      "   |\n"
      " 5 |       COLORS[0] := 5;\n"
      "   |       \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m its value cannot change\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Constant_Changed_With_Several_Values) {
  std::string program = R"(
    dialect:english;
    const LIMIT int := 100;
    func f() (int, error) {
      return 1, zero;
    }
    start() int {
      let err error;
      LIMIT, err := f();
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: LIMIT is a constant\n"
      "  --> swa_source:9:7\n"
      "   |\n"
      " 9 |       LIMIT, err := f();\n"
      "   |       \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m its value cannot change\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Address_Of_Constant) {
  std::string program = R"(
    dialect:english;
    const LIMIT int := 100;
    start() int {
      let p *int := &LIMIT;
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: LIMIT is a constant\n"
      "  --> swa_source:5:21\n"
      "   |\n"
      " 5 |       let p *int := &LIMIT;\n"
      "   |                     \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m its value could be changed through this\n"
      "   | \x1B[1;36mhelp\x1B[0m: copy it to a variable first\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Address_Of_Constant_Array_Element) {
  std::string program = R"(
    dialect:english;
    const COLORS [2]int := [1, 2];
    start() int {
      let p *int := &COLORS[0];
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: COLORS is a constant\n"
      "  --> swa_source:5:21\n"
      "   |\n"
      " 5 |       let p *int := &COLORS[0];\n"
      "   |                     \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m its value could be changed through this\n"
      "   | \x1B[1;36mhelp\x1B[0m: copy it to a variable first\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Constant_Array_As_Slice) {
  std::string program = R"(
    dialect:english;
    const COLORS [2]int := [1, 2];
    start() int {
      print(ints::sum(COLORS));
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: COLORS is a constant\n"
      "  --> swa_source:5:23\n"
      "   |\n"
      " 5 |       print(ints::sum(COLORS));\n"
      "   |                       \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m its value could be changed through this\n"
      "   | \x1B[1;36mhelp\x1B[0m: copy it to a variable first\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Constant_Array_Given_To_C) {
  std::string program = R"(
    dialect:english;
    const COLORS [2]int := [1, 2];
    dep "c" {
      func memset(numbers *int, value int, bytes int) *int;
    }
    start() int {
      memset(COLORS, 0, 8);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: COLORS is a constant\n"
      "  --> swa_source:8:14\n"
      "   |\n"
      " 8 |       memset(COLORS, 0, 8);\n"
      "   |              \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m its value could be changed through this\n"
      "   | \x1B[1;36mhelp\x1B[0m: copy it to a variable first\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Constants_Need_Each_Other) {
  std::string program = R"(
    dialect:english;
    const A int := B;
    const B int := A;
    start() int {
      print(A);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The value of the constant A depends on itself\n"
      "  --> swa_source:4:20\n"
      "   |\n"
      " 4 |     const B int := A;\n"
      "   |                    \x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Constant_Slice) {
  std::string program = R"(
    dialect:english;
    func f(numbers []int) {
      const SAME []int := numbers;
    }
    start() int {
      print(1);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Unsupported constant\n"
      "  --> swa_source:4:18\n"
      "   |\n"
      " 4 |       const SAME []int := numbers;\n"
      "   |                  \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m a constant cannot be of type Slice[Int]\n"
      "\n"
      "\x1B[1;31mtype check error\x1B[0m: The slice numbers is borrowed\n"
      "  --> swa_source:4:27\n"
      "   |\n"
      " 4 |       const SAME []int := numbers;\n"
      "   |                           \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m a slice parameter can only be indexed, measured or passed to a function\n"
      "   | \x1B[1;36mhelp\x1B[0m: to change the slice itself, take a pointer to it as parameter\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Constant_Struct) {
  std::string program = R"(
    dialect:english;
    struct Point { x int }
    const ORIGIN Point := Point{x: 1};
    start() int {
      print(1);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Unsupported constant\n"
      "  --> swa_source:4:18\n"
      "   |\n"
      " 4 |     const ORIGIN Point := Point{x: 1};\n"
      "   |                  \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m a constant cannot be of type Struct Point\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Constant_Of_Another_Type) {
  std::string program = R"(
    dialect:english;
    const LIMIT int := "a";
    start() int {
      print(LIMIT);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n"
      "  --> swa_source:3:24\n"
      "   |\n"
      " 3 |     const LIMIT int := \"a\";\n"
      "   |                        \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Expected Int but got String\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Constant_Without_A_Value) {
  std::string program = R"(
    dialecte:french;
    constante LIMITE entier;
    demarrer() entier {
      afficher(1);
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur\x1B[0m: la constante LIMITE doit avoir une valeur\n"
      "  --> swa_source:3:5\n"
      "   |\n"
      " 3 |     constante LIMITE entier;\n"
      "   |     \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n"
      "   | \x1B[1;36maide\x1B[0m: écrivez la valeur après le type, par exemple := 100\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Constant_Set_By_A_Function) {
  std::string program = R"(
    dialecte:french;
    fonction compter() entier {
      retourner 1;
    }
    constante LIMITE entier := compter();
    demarrer() entier {
      afficher(LIMITE);
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: la valeur d'une constante doit être connue avant l'exécution\n"
      "  --> swa_source:6:32\n"
      "   |\n"
      " 6 |     constante LIMITE entier := compter();\n"
      "   |                                \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m utilisez une valeur simple, une autre constante ou un calcul sur elles\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Constant_Changed) {
  std::string program = R"(
    dialecte:french;
    constante LIMITE entier := 100;
    demarrer() entier {
      LIMITE := 5;
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: LIMITE est une constante\n"
      "  --> swa_source:5:7\n"
      "   |\n"
      " 5 |       LIMITE := 5;\n"
      "   |       \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m sa valeur ne peut pas changer\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Address_Of_Constant) {
  std::string program = R"(
    dialecte:french;
    constante LIMITE entier := 100;
    demarrer() entier {
      variable p *entier := &LIMITE;
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: LIMITE est une constante\n"
      "  --> swa_source:5:29\n"
      "   |\n"
      " 5 |       variable p *entier := &LIMITE;\n"
      "   |                             \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m sa valeur pourrait être changée de cette façon\n"
      "   | \x1B[1;36maide\x1B[0m: copiez-la d'abord dans une variable\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Constants_Need_Each_Other) {
  std::string program = R"(
    dialecte:french;
    constante A entier := B;
    constante B entier := A;
    demarrer() entier {
      afficher(A);
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: la valeur de la constante A dépend d'elle-même\n"
      "  --> swa_source:4:27\n"
      "   |\n"
      " 4 |     constante B entier := A;\n"
      "   |                           \x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Constant_Struct) {
  std::string program = R"(
    dialecte:french;
    structure Point { x entier }
    constante ORIGINE Point := Point{x: 1};
    demarrer() entier {
      afficher(1);
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: constante impossible\n"
      "  --> swa_source:4:23\n"
      "   |\n"
      " 4 |     constante ORIGINE Point := Point{x: 1};\n"
      "   |                       \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m une constante ne peut pas être de type structure Point\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Constant_Used_In_Test_Block) {
  std::string program = R"(
    dialect:english;
    const LIMIT int := 21;
    test "constant" {
      const HALF int := LIMIT / 2;
      assert_equal LIMIT, 21;
      assert_equal HALF, 10;
    }
  )";

  assertSwaTestOutput(
      program, "[RUN] swa_test_constant\n  -> \x1B[32m[PASS]\x1B[0m\n");
}

TEST_F(JITOutputTest, Error_Global_Defined_Twice) {
  std::string program = R"(
    dialect:english;
    let limit int := 1;
    let limit int := 2;
    start() int {
      print(limit);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Global variable defined twice\n"
      "  --> swa_source:4:5\n"
      "   |\n"
      " 4 |     let limit int := 2;\n"
      "   |     \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m there is already a global variable named limit\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, French_Error_Global_Defined_Twice) {
  std::string program = R"(
    dialecte:french;
    variable limite entier := 1;
    variable limite entier := 2;
    demarrer() entier {
      afficher(limite);
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: variable globale définie deux fois\n"
      "  --> swa_source:4:5\n"
      "   |\n"
      " 4 |     variable limite entier := 2;\n"
      "   |     \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m il y a déjà une variable globale nommée limite\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Struct_Defined_Twice) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, y int }
    struct Point { z int }
    start() int {
      print(1);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Struct defined twice\n"
      "  --> swa_source:4:5\n"
      "   |\n"
      " 4 |     struct Point { z int }\n"
      "   |     \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m there is already a struct named Point\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Struct_With_A_Repeated_Field) {
  std::string program = R"(
    dialect:english;
    struct Point { x int, x int }
    start() int {
      print(1);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Field defined twice\n"
      "  --> swa_source:3:29\n"
      "   |\n"
      " 3 |     struct Point { x int, x int }\n"
      "   |                             \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m there is already a field named x\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Structs_Containing_Each_Other) {
  std::string program = R"(
    dialect:english;
    struct A { b B }
    struct B { a A }
    start() int {
      print(1);
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mcode generation error\x1B[0m: Compile Error: Invalid recursive type. Struct 'A' cannot directly contain itself without a pointer.\n"
      "  --> swa_source:3:5\n"
      "   |\n"
      " 3 |     struct A { b B }\n"
      "   |     \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Structs_Containing_Each_Other_Through_A_Pointer) {
  std::string program = R"(
    dialect:english;
    struct A { n int, b *B }
    struct B { n int, a A }
    start() int {
      let b B;
      b.n := 7;
      let a A := A{n: 1, b: &b};
      print(a.b.n, a.n);
      return 0;
    }
  )";

  assertSwaOutput(program, "7 1");
}

TEST_F(JITOutputTest, French_Error_Unknown_Field) {
  std::string program = R"(
    dialecte:french;
    structure Point { x entier }
    demarrer() entier {
      variable p Point;
      afficher(p.y);
      retourner 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merreur de type\x1B[0m: champ inconnu\n"
      "  --> swa_source:6:18\n"
      "   |\n"
      " 6 |       afficher(p.y);\n"
      "   |                  \x1B[1;31m^\x1B[0m Point n'a pas de champ nommé y\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, ThrowsErrorOnInvalidMainSignature) {
  std::string input = R"(dialect:english;
    start(argc int, argv int) int {
      return 0;
    }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: second argument of main should "
      "be a slice of strings\n  --> swa_source:2:26\n   |\n 2 |     start(argc "
      "int, argv int) int {\n   |                          "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n\n";

  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, ThrowsErrorOnInvalidMainSignature2) {
  std::string input = R"(dialect:english;
    start(argc string) int {
      return 0;
    }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: first argument of main should "
      "be of TypeInt\n  --> swa_source:2:16\n   |\n 2 |     start(argc string) "
      "int {\n   |                "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n\n";

  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, ThrowsErrorOnInvalidMainSignature3) {
  std::string input = R"(dialect:english;
    start(a int, b []string, c []string) int {
      return 0;
    }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: main should have at most 2 "
      "arguments\n"
      "  --> swa_source:2:5\n"
      "   |\n"
      " 2 |     start(a int, b []string, c []string) int {\n"
      "   |     "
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
      "\n\n";

  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, ThrowsErrorOnInvalidMainSignature4) {
  std::string input = R"(dialect:english;
    start(a int, b []string, c []string, d int) int {
      return 0;
    }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: main should have at most 2 "
      "arguments\n"
      "  --> swa_source:2:5\n"
      "   |\n"
      " 2 |     start(a int, b []string, c []string, d int) int {\n"
      "   |     "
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
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\n\n";

  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, ThrowsErrorOnInvalidMainSignature5) {
  std::string input = R"(dialect:english;
    start() string{
      return 0;
    }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: return value of main should be "
      "TypeInt\n  --> swa_source:2:13\n   |\n 2 |     start() string{\n   |    "
      "         "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n\n"
      "\x1B[1;31mtype check error\x1B[0m: Incompatible return type\n  --> "
      "swa_source:3:14\n   |\n 3 |       return 0;\n   |              "
      "\x1B[1;31m^\x1B[0m Expected String but got Int\n\n";

  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_AddIntString) {
  std::string input = "dialect:english;\n"
                      "let a int := 10 + \"10\";";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in addition \n  --> "
      "swa_source:2:14\n   |\n 2 | let a int := 10 + \"10\";\n   |             "
      " \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m Cannot '+' variable of type Int "
      "with a value of type String\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_NestedMathMismatch) {
  std::string input = "dialect:english;\n"
                      "let x int := (10 + (20 + (30 + \"40\")));";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in addition \n  --> "
      "swa_source:2:26\n   |\n 2 | let x int := (10 + (20 + (30 + \"40\")));\n "
      "  |                          "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Cannot '+' "
      "variable of type Int with a value of type "
      "String\n\n\x1B[1;31mtype check error\x1B[0m: Type mismatch in addition "
      "\n  --> swa_source:2:20\n   |\n 2 | let x int := (10 + (20 + (30 + "
      "\"40\")));\n   |                    "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Cannot '+' "
      "variable of type Int with a value of type Dirty(TypeChecking "
      "failed)\n\n\x1B[1;31mtype check error\x1B[0m: Type mismatch in addition "
      "\n  --> swa_source:2:14\n   |\n 2 | let x int := (10 + (20 + (30 + "
      "\"40\")));\n   |              "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m Cannot '+' variable of type Int "
      "with a value of type Dirty(TypeChecking failed)\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_AddBooleans) {
  std::string input = "dialect:english;\n"
                      "let a bool := true + false;";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type Error\n  --> swa_source:2:15\n  "
      " |\n 2 | let a bool := true + false;\n   |               "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m The '+'  operator cannot be applied to type "
      "'Bool'.\n   | \x1B[1;36mhelp\x1B[0m: Consider using logical operators "
      "like '&&' or '||' if you intended to perform a logical operation.\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_AssignStringToInt) {
  std::string input = "dialect:english;\n"
                      "let a int := \"hello world\";";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n  --> "
      "swa_source:2:14\n   |\n 2 | let a int := \"hello world\";\n   |         "
      "     "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m Expected Int but got String\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_AddStringsNotSupported) {
  std::string input = "dialect:english;\n"
                      "let a string := \"hello\" + \"world\";";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Invalid Operation\n  --> "
      "swa_source:2:17\n   |\n 2 | let a string := \"hello\" + \"world\";\n   "
      "|                 "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m Operator '+' is not supported "
      "for types 'String' and 'String'.\n   | \x1B[1;36mhelp\x1B[0m: Check "
      "your types or use the appropriate library function for this "
      "operation.\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_VariableTypeMismatch) {
  std::string input = "dialect:english;\n"
                      "let x int := 10; let y string := x + 5;";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n  --> "
      "swa_source:2:34\n   |\n 2 | let x int := 10; let y string := x + 5;\n   "
      "|                                  "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m Expected String but got Int\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_IntMultiplyString) {
  std::string input = "dialect:english;\n"
                      "let x int := 10 * \"5\";";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in multiplication \n  "
      "--> "
      "swa_source:2:14\n   |\n 2 | let x int := 10 * \"5\";\n   |              "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m Cannot '*' variable of type Int with a value of "
      "type String\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_BoolDivideInt) {
  std::string input = "dialect:english;\n"
                      "let x int := true / 2;";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in division \n  --> "
      "swa_source:2:14\n   |\n 2 | let x int := true / 2;\n   |              "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m Cannot '/' variable of type Bool with a value of "
      "type Int\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_ComplexNestedArithmeticMismatch) {
  std::string input = "dialect:english;\n"
                      "let x int := (5 * (10 - 2)) + (\"invalid\" / 2);";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in division \n  --> "
      "swa_source:2:31\n   |\n 2 | let x int := (5 * (10 - 2)) + (\"invalid\" "
      "/ 2);\n   |                               "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Cannot '/' "
      "variable of type String with a value of type "
      "Int\n\n\x1B[1;31mtype check error\x1B[0m: Type mismatch in addition \n  "
      "--> swa_source:2:14\n   |\n 2 | let x int := (5 * (10 - 2)) + "
      "(\"invalid\" / 2);\n   |              "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m Cannot '+' variable of type Int with a value of "
      "type Dirty(TypeChecking failed)\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_AssignBoolToString) {
  std::string input = "dialect:english;\n"
                      "let x string := true;";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n  --> "
      "swa_source:2:17\n   |\n 2 | let x string := true;\n   |                 "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m Expected String but got Bool\n\n";
  assertSwaOutput(input, expected_diagnostic);
}
// Operator Precedence/Grouping Errors
// Tests if the compiler correctly types the intermediate result of a
// sub-expression
TEST_F(JITOutputTest, Error_OperatorPrecedenceMismatch) {
  // Programmer expects 10 + 20 then * "3", compiler should catch String type in
  // multiplication
  std::string input = "dialect:english;\n"
                      "let x int := 10 + 20 * \"3\";";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in multiplication \n  "
      "--> "
      "swa_source:2:19\n   |\n 2 | let x int := 10 + 20 * \"3\";\n   |         "
      "          "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m Cannot '*' variable of type Int with a value of "
      "type String\n\n\x1B[1;31mtype check error\x1B[0m: Type mismatch in "
      "addition \n  --> swa_source:2:14\n   |\n 2 | let x int := 10 + 20 * "
      "\"3\";\n   |              "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m Cannot '+' variable of type Int "
      "with a value of type Dirty(TypeChecking failed)\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

// Type "Shadowing" / Variable Drift
// Tests if the compiler resolves the type of a variable correctly within a
// nested scope
TEST_F(JITOutputTest, Error_VariableTypeDrift) {
  std::string input =
      "dialect:english;\n"
      "let x int := 10; { let x string := \"hello\"; let y int := x + 5; }";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in addition \n  --> "
      "swa_source:2:58\n   |\n 2 | let x int := 10; { let x string := "
      "\"hello\"; let y int := x + 5; }\n   |                                  "
      "                        "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m Cannot '+' variable of type "
      "String with a value of type Int\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

// Chain of Operation Failure
// Errors often occur at the "leaf" of a complex tree; this ensures the error
// bubbles up
TEST_F(JITOutputTest, Error_DeepExpressionTypeCollision) {
  std::string input = "dialect:english;\n"
                      "let a int := 1; let b int := 2; let c int := (a + (b * "
                      "(10 / (a + \"str\"))));";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in addition \n  --> "
      "swa_source:2:62\n   |\n 2 | let a int := 1; let b int := 2; let c int "
      ":= (a + (b * (10 / (a + \"str\"))));\n   |                              "
      "                                "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Cannot '+' "
      "variable of type Int with a value of type "
      "String\n\n\x1B[1;31mtype check error\x1B[0m: Type mismatch in "
      "division \n  --> swa_source:2:56\n   |\n 2 | let a int := 1; let b int "
      ":= 2; let c int "
      ":= (a + (b * (10 / (a + \"str\"))));\n   |                              "
      "                          "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Cannot '/' "
      "variable of type Int with a value of type Dirty(TypeChecking "
      "failed)\n\n\x1B[1;31mtype check error\x1B[0m: Type mismatch in "
      "multiplication "
      "\n  --> swa_source:2:51\n   |\n 2 | let a int := 1; let b int := 2; let "
      "c int := (a + (b * (10 / (a + \"str\"))));\n   |                        "
      "                           "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m Cannot '*' variable of type Int with a value of "
      "type Dirty(TypeChecking failed)\n\n\x1B[1;31mtype check error\x1B[0m: "
      "Type mismatch in addition \n  --> swa_source:2:46\n   |\n 2 | let a int "
      ":= 1; let b int := 2; let c int := (a + (b * (10 / (a + \"str\"))));\n  "
      " |                                              "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Cannot '+' "
      "variable of type Int with a value of type Dirty(TypeChecking "
      "failed)\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

// Mixed Arithmetic/Boolean Logic
// A classic "logical error" where a user mixes up numeric comparison and
// boolean logic
TEST_F(JITOutputTest, Error_BooleanNumericMixedOp) {
  std::string input =
      "dialect:english;\n"
      "let a int := 5; let b bool := true; let res int := a + (b * 10);";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in multiplication \n  "
      "--> "
      "swa_source:2:56\n   |\n 2 | let a int := 5; let b bool := true; let res "
      "int := a + (b * 10);\n   |                                              "
      "          "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m Cannot '*' variable of type Bool with a value of "
      "type Int\n\n\x1B[1;31mtype check error\x1B[0m: Type mismatch in "
      "addition \n  --> swa_source:2:52\n   |\n 2 | let a int := 5; let b bool "
      ":= true; let res int := a + (b * 10);\n   |                             "
      "                       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m Cannot '+' variable of type Int with a value of "
      "type Dirty(TypeChecking failed)\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

//  Implicit Type Conversion Attempt
// Modern compilers are strict; this tests the rejection of "loose" coding
// styles
TEST_F(JITOutputTest, Error_StringAdditionAttempt) {
  std::string input = "dialect:english;\n"
                      "let a string := \"val\" + 5;";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in addition \n  --> "
      "swa_source:2:17\n   |\n 2 | let a string := \"val\" + 5;\n   |          "
      "       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m Cannot '+' variable of type "
      "String with a value of type Int\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_MultiplyStringWithInt) {
  std::string input = "dialect:english;\n"
                      "let x string := \"hello\"; let y int := x * 5;";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in multiplication \n  "
      "--> "
      "swa_source:2:39\n   |\n 2 | let x string := \"hello\"; let y int := x * "
      "5;\n   |                                       "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m Cannot '*' variable of type "
      "String with a value of type Int\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_DivideBoolWithBool) {
  std::string input = "dialect:english;\n"
                      "let x bool := true / false;";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type Error\n  --> swa_source:2:15\n  "
      " |\n 2 | let x bool := true / false;\n   |               "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m The '/'  operator cannot be applied to type "
      "'Bool'.\n   | \x1B[1;36mhelp\x1B[0m: Consider using logical operators "
      "like '&&' or '||' if you intended to perform a logical operation.\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_SubtractIntAndString) {
  std::string input = "dialect:english;\n"
                      "let x int := 10 - \"5\";";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in subtraction \n  --> "
      "swa_source:2:14\n   |\n 2 | let x int := 10 - \"5\";\n   |              "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m Cannot '-' variable of type Int with a value of "
      "type String\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_DeclarationMismatch) {
  std::string input = "dialect:english;\n"
                      "let x int := \"not an int\";";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n  --> "
      "swa_source:2:14\n   |\n 2 | let x int := \"not an int\";\n   |          "
      "    "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m Expected Int but got String\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_ComplexArithmeticMixingTypes) {
  std::string input =
      "dialect:english;\n"
      "let x int := 10; let y int := 20; let z int := (x + y) - \"string\";";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in subtraction \n  --> "
      "swa_source:2:48\n   |\n 2 | let x int := 10; let y int := 20; let z int "
      ":= (x + y) - \"string\";\n   |                                          "
      "      "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Cannot '-' "
      "variable of type Int with a value of type String\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Valid_BasicArithmetic) {
  std::string input =
      "dialect:english; start() int{let x int := 10 + 20 * 5;return 0;}";
  std::string expected_diagnostic = "";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Valid_NestedArithmetic) {
  std::string input = "dialect:english; start() int{let x int := (10 + 20) * "
                      "(30 - 5);return 0;}";
  std::string expected_diagnostic = "";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Valid_VariableReassignmentInBlock) {
  // Tests that scoping works and doesn't trigger false error on shadowing
  std::string input = "dialect:english; start() int{let x int := 10; { let x "
                      "int := 20; let y int := x + 5; }return 0;}";
  std::string expected_diagnostic = "";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Valid_ComplexArithmeticWithVariables) {
  std::string input = "dialect:english; start() int{let a int := 1; let b int "
                      ":= 2; let c int := 3; "
                      "let res int := a + (b * c) - (a / b);return 0;}";
  std::string expected_diagnostic = "";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Valid_DeeplyNestedValidArithmetic) {
  std::string input = "dialect:english; start() int{let res int := (1 + (2 * "
                      "(3 - (4 / 2))));return 0;}";
  std::string expected_diagnostic = "";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Valid_MultipleDeclarations) {
  std::string input = "dialect:english; start() int{let a int := 10; let b int "
                      ":= a + 5; let c int := b * 2;return 0;}";
  std::string expected_diagnostic = "";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Program_Valid_ScopeIsolation) {
  std::string input = R"(
        dialect:english;
        start() int {
            let x int := 10;
            {
                let x int := 20;
                let y int := x + 5;
            }
            let z int := x + 5;
            return 0;
        }
    )";
  std::string expected_diagnostic = "";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Program_Valid_OperatorPrecedence) {
  std::string input = R"(
        dialect:english;
        start() int {
            let a int := 10 + 5 * 2;
            let b int := (10 + 5) * 2;
            let c int := a + b * 0;
            return 0;
        }
    )";
  std::string expected_diagnostic = "";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Program_Valid_DeeplyNestedArithmetic) {
  std::string input = R"(
        dialect:english;
        start() int {
            let a int := 1;
            let b int := 2;
            let c int := 3;
            let d int := (a + (b * (c - (a + b))));
            return 0;
        }
    )";
  std::string expected_diagnostic = "";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Program_Error_ScopeBoundaryViolation) {
  std::string input = R"(
        dialect:english;
        start() int {
            let x int := 10;
            {
                let y int := 20;
            }
            let z int := y + 5;
            return 0;
        }
    )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: y does not exist\n  --> "
      "swa_source:8:26\n   |\n 8 |             let z int := y + 5;\n   |       "
      "                   "
      "\x1B[1;31m^\x1B[0m\n\n\x1B[1;31mtype check "
      "error\x1B[0m: Type mismatch in addition \n  --> swa_source:8:26\n   |\n "
      "8 |             let z int := y + 5;\n   |                          "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m Cannot '+' variable of type "
      "Dirty(TypeChecking failed) with a value of type Int\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Program_Error_SelfReferencingInitializer) {
  std::string input = R"(
        dialect:english;
        start() int {
            let x int := x;
            return 0;
        }
    )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: x does not exist\n  --> "
      "swa_source:4:26\n   |\n 4 |             let x int := x;\n   |           "
      "               \x1B[1;31m^\x1B[0m\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Program_Error_TypeMismatchInExpression) {
  std::string input = R"(
        dialect:english;
        start() int {
            let a int := 10;
            let b string := "20";
            let c int := a + b;
            return 0;
        }
    )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in addition \n  --> "
      "swa_source:6:26\n   |\n 6 |             let c int := a + b;\n   |       "
      "                   "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m Cannot '+' variable of type Int "
      "with a value of type String\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Program_Error_ComplexNestedMismatch) {
  std::string input = R"(
        dialect:english;
        start() int {
            let a int := 1;
            let b int := 2;
            let c int := (a * b) + (a - "invalid");
            return 0;
        }
    )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type mismatch in subtraction \n  --> "
      "swa_source:6:36\n   |\n 6 |             let c int := (a * b) + (a - "
      "\"invalid\");\n   |                                    "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Cannot '-' "
      "variable of type Int with a value of type "
      "String\n\n\x1B[1;31mtype check error\x1B[0m: Type mismatch in addition "
      "\n  --> swa_source:6:26\n   |\n 6 |             let c int := (a * b) + "
      "(a - \"invalid\");\n   |                          "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m Cannot '+' variable of type Int "
      "with a value of type Dirty(TypeChecking failed)\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

// Ensures that shadowing a variable in an inner block does not break the
// outer variable's integrity once the block scope is popped.
TEST_F(JITOutputTest, Program_Scope_ShadowingIntegrity) {
  std::string input = R"(
dialect:english;
start() int {
    let x int := 10;
    {
        let x int := 20;
        let y int := x + 5;
    }
    let z int := x + 5;
    return 0;
}
    )";
  std::string expected_diagnostic = "";
  assertSwaOutput(input, expected_diagnostic);
}

// Tests if the TypeChecker correctly evaluates types based on tree structure
// rather than linear order. 10 + 5 * 2 should be parsed as 10 + (5 * 2).
TEST_F(JITOutputTest, Program_Precedence_StandardOrder) {
  std::string input = R"(
dialect:english;
start() int {
    let val int := 10 + 5 * 2;
    let check int := 20;
    return 0;
}
    )";
  std::string expected_diagnostic = "";
  assertSwaOutput(input, expected_diagnostic);
}

// Stress-tests the Visitor's ability to propagate types up from a deep leaf
// to a root node without dropping or mislabeling the datatype.
TEST_F(JITOutputTest, Program_Boundary_DeepArithmeticLeaf) {
  std::string input = R"(
dialect:english;
start() int {
    let a int := 1;
    let b int := (a + (a + (a + (a + (a + (a + (a + (a + 1))))))));
    return 0;
}
    )";
  std::string expected_diagnostic = "";
  assertSwaOutput(input, expected_diagnostic);
}

// A common real-world bug: attempting to access a variable initialized only
// within an inner block scope.
TEST_F(JITOutputTest, Program_Error_ScopeLeakage) {
  std::string input = R"(
dialect:english;
start() int {
    let a int := 10;
    {
        let b int := 20;
    }
    let c int := a + b;
    return 0;
}
    )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: b does not exist\n  --> "
      "swa_source:8:22\n   |\n 8 |     let c int := a + b;\n   |               "
      "       \x1B[1;31m^\x1B[0m\n\n\x1B[1;31mtype check "
      "error\x1B[0m: Type mismatch in addition \n  --> swa_source:8:18\n   |\n "
      "8 |     let c int := a + b;\n   |                  "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m Cannot '+' variable of type Int "
      "with a value of type Dirty(TypeChecking failed)\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_Type_Mismatch) {
  std::string input = R"(
      dialect:english;
      start() int {
          let arr [2]int := [1.5, 2.5];
          return 0;
      }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n  --> "
      "swa_source:4:29\n   |\n 4 |           let arr [2]int := [1.5, 2.5];\n   "
      "|                             "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Expected "
      "Array[2 * Int] but got Array[2 * Float]\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_SizeMismatch) {
  std::string input = R"(
      dialect:english;
      start() int {
          let arr [2]int := [1, 2, 3];
          return 0;
      }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n  --> "
      "swa_source:4:29\n   |\n 4 |           let arr [2]int := [1, 2, 3];\n   "
      "|                             "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m Expected Array[2 * Int] but got "
      "Array[3 * Int]\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_TypeMismatch) {
  std::string input = R"(
      dialect:english;
      start() int {
          let arr [2]int := [1, "string"];
          return 0;
      }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Mixed datatatypes in array "
      "initialization\n  --> swa_source:4:33\n   |\n 4 |           let arr "
      "[2]int := [1, \"string\"];\n   |                                 "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\n   | \x1B[1;36mhelp\x1B[0m: Use only one "
      "datatype\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_OutOfBounds_Constant) {
  std::string input = R"(
      dialect:english;
      start() int {
          let arr [2]int := [1, 2];
          print(arr[5]);
          return 0;
      }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Out of bounds array access\n  --> "
      "swa_source:5:21\n   |\n 5 |           print(arr[5]);\n   |              "
      "       \x1B[1;31m^\x1B[0m Index 5 is out of bounds\n  "
      " | \x1B[1;36mhelp\x1B[0m: Array contains 2 values and valid indexes go "
      "from 0 to 1\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_InvalidIndexType) {
  std::string input = R"(
      dialect:english;
      start() int {
          let arr [2]int := [1, 2];
          print(arr[1.5]);
          return 0;
      }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Array index must be of type int\n  "
      "--> swa_source:5:21\n   |\n 5 |           print(arr[1.5]);\n   |        "
      "             "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_InvalidIndexType_Expression) {
  std::string input = R"(
      dialect:english;
      start() int {
          let arr [2]int := [1, 2];
          let idx string := "index";
          print(arr[idx]);
          return 0;
      }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Array index must be of type int\n  "
      "--> swa_source:6:21\n   |\n 6 |           print(arr[idx]);\n   |        "
      "             "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_InvalidIndexType_Function) {
  std::string input = R"(
      dialect:english;
      func get_index() float { return 1.5; }
      start() int {
          let arr [2]int := [1, 2];
          print(arr[get_index()]);
          return 0;
      }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Array index must be of type int\n  "
      "--> swa_source:6:21\n   |\n 6 |           print(arr[get_index()]);\n   "
      "|                     "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_NegativeIndex) {
  std::string input = R"(
      dialect:english;
      start() int {
          let arr [2]int := [1, 2];
          print(arr[-1]);
          return 0;
      }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Array index must be positive\n  --> "
      "swa_source:5:21\n   |\n 5 |           print(arr[-1]);\n   |             "
      "        \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_OutOfBounds_Exact) {
  std::string input = R"(
      dialect:english;
      start() int {
          let arr [2]int := [1, 2];
          print(arr[2]);
          return 0;
      }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Out of bounds array access\n  --> "
      "swa_source:5:21\n   |\n 5 |           print(arr[2]);\n   |              "
      "       \x1B[1;31m^\x1B[0m Index 2 is out of bounds\n  "
      " | \x1B[1;36mhelp\x1B[0m: Array contains 2 values and valid indexes go "
      "from 0 to 1\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_Access_EmptyArray) {
  std::string input = R"(
      dialect:english;
      start() int {
          let arr [0]int := [];
          return arr[0];
      }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Array initialization must have "
      "values\n  --> swa_source:4:29\n   |\n 4 |           let arr [0]int := "
      "[];\n   |                             "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n   | "
      "\x1B[1;36mhelp\x1B[0m: Add values to the array\n\n"
      "\x1B[1;31mtype check error\x1B[0m: Out of bounds array access\n  --> "
      "swa_source:5:22\n   |\n 5 |           return arr[0];\n   |          "
      "            \x1B[1;31m^\x1B[0m Index 0 is out of "
      "bounds\n   | \x1B[1;36mhelp\x1B[0m: Array is empty and has no valid "
      "indexes\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_NestedDimensionMismatch) {
  std::string input = R"(
      dialect:english;
      start() int {
          let arr [2][2]int := [[1], [3]];
          return 0;
      }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n  --> "
      "swa_source:4:32\n   |\n 4 |           let arr [2][2]int := [[1], "
      "[3]];\n   |                                "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m Expected "
      "Array[2 * Array[2 * Int]] but got Array[2 * Array[1 * Int]]\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_NestedDimensionMismatch_2) {
  std::string input = R"(
      dialect:english;
      start() int {
          let arr [2][2]int := [[1], [3, 4]];
          return 0;
      }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Mixed datatatypes in array "
      "initialization\n  --> swa_source:4:38\n   |\n 4 |           let arr "
      "[2][2]int := [[1], [3, 4]];\n   |                                      "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B["
      "0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n   | "
      "\x1B[1;36mhelp\x1B[0m: Use only one datatype\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Array_Nested_Access) {
  std::string input = R"(
      dialect:english;
      start() int {
        let matrix [2][2]int := [[1, 2], [3, 4]];
        print(matrix[1][0]);
        return 0;
      }
  )";
  std::string expected_diagnostic = "3";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Array_Access) {
  std::string input = R"(
      dialect:english;
      start() int {
        let arr [2]int := [10, 20];
        print(arr[1]);
        return 0;
      }
  )";
  std::string expected_diagnostic = "20";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Array_Access_With_Non_Array_Variable) {
  std::string input = R"(
      dialect:english;
      start() int {
        let arr int := 10;
        print(arr[1]);
        return 0;
      }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Cannot index a non-array value\n  "
      "--> swa_source:5:15\n   |\n 5 |         print(arr[1]);\n   |            "
      "   "
      "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m the expression  "
      "has type 'Int', but an 'Array' is required\n   | "
      "\x1B[1;36mhelp\x1B[0m: Ensure the expression is declared as an array "
      "before attempting to index it\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Array_With_Index_Identifier) {
  std::string input = R"(
      dialect:english;
      start() int {
        let arr [2]int := [10, 20];
        let x int := 1;
        print(arr[x-1], arr[x]);
        return 0;
      }
  )";
  std::string expected_diagnostic = "10 20";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Array_With_Index_Identifier_Out_Of_Bounds) {
  std::string input = R"(
      dialect:english;
      start() int {
        let arr [2]int := [10, 20];
        let x int := 5;
        print(arr[x]);
        return 0;
      }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Out of bounds array access\n  --> "
      "swa_source:6:19\n   |\n 6 |         print(arr[x]);\n   |                "
      "   \x1B[1;31m^\x1B[0m Index 5 is out of bounds\n   | "
      "\x1B[1;36mhelp\x1B[0m: Array contains 2 values and valid indexes go "
      "from 0 to 1\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Array_With_Index_Identifier_Negative) {
  std::string input = R"(
      dialect:english;
      start() int {
        let arr [2]int := [10, 20];
        let x int := 5;
        print(arr[-x]);
        return 0;
      }
  )";
  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Array index must be positive\n  --> "
      "swa_source:6:19\n   |\n 6 |         print(arr[-x]);\n   |               "
      "    \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Array_DeepIndex_OutOfBounds) {
  // Indexing second dimension out of bounds
  std::string input = R"(
       dialect:english;
       start() int {
         let arr [2][2]int := [[1, 2], [3, 4]];
         print(arr[0][5]);
         return 0;
       }
   )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Out of bounds array access\n  --> "
      "swa_source:5:23\n   |\n 5 |          print(arr[0][5]);\n   |            "
      "           \x1B[1;31m^\x1B[0m Index 5 is out of "
      "bounds\n   | \x1B[1;36mhelp\x1B[0m: Array contains 2 values and valid "
      "indexes go from 0 to 1\n\n";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Array_Index_Expression_Evaluation) {
  std::string input = R"(
       dialect:english;
       start() int {
         let arr [2]int := [10, 20];
         let x int := 1;
         print(arr[x * 1 + 0]);
         return 0;
       }
   )";
  std::string expected_diagnostic = "20";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Array_Dynamic_Initialization) {
  std::string input = R"(
       dialect:english;
       start() int {
         let x int := 5;
         let arr [2]int := [x, x * 2];
         print(arr[0], arr[1]);
         return 0;
       }
   )";
  assertSwaOutput(input, "5 10");
}

TEST_F(JITOutputTest, Array_Dynamic_Initialization_With_Array_Access_Expr) {
  std::string input = R"(
       dialect:english;
       start() int {
         let x int := 5;
         let zeros [2]int := [0, 1];
         let arr [2]int := [zeros[1], x * 2];
         print(arr[0], arr[1]);
         return 0;
       }
   )";
  assertSwaOutput(input, "1 10");
}

TEST_F(JITOutputTest, Global_Array_First_Element) {
  std::string input = R"(
    dialect:english;
    let g [3]int := [5, 6, 7];
    let f [2]float := [1.5, 2.5];
    func first() int {
      return g[0];
    }
    start() int {
      print(g[0], f[0], first(), 9);
      return 0;
    }
  )";

  assertSwaOutput(input, "5 1.5 5 9");
}

TEST_F(JITOutputTest, Global_Array_Of_Strings) {
  std::string program = R"(
    dialect:english;
    let names [3]string := ["Awa", "Moussa", "Awa"];
    start() int {
      print(names[1]);
      print(names);
      return 0;
    }
  )";

  assertSwaOutput(program, R"(Moussa["Awa", "Moussa", "Awa"])");
}

TEST_F(JITOutputTest, Global_Array_Of_Strings_Changes_One_Element) {
  std::string program = R"(
    dialect:english;
    let names [3]string := ["Awa", "Moussa", "Awa"];
    start() int {
      names[0] := "Fatou";
      print(names);
      return 0;
    }
  )";

  assertSwaOutput(program, R"(["Fatou", "Moussa", "Awa"])");
}

TEST_F(JITOutputTest, Global_Nested_Array_Of_Strings) {
  std::string program = R"(
    dialect:english;
    let grid [2][2]string := [["a", "b"], ["c", "d"]];
    start() int {
      print(grid[1][0]);
      print(grid);
      return 0;
    }
  )";

  assertSwaOutput(program, R"(c[["a", "b"], ["c", "d"]])");
}

TEST_F(JITOutputTest, Global_Array_Of_Errors) {
  std::string program = R"(
    dialect:english;
    let problems [2]error := [error("no file"), zero];
    start() int {
      print(problems);
      return 0;
    }
  )";

  assertSwaOutput(program, "[no file, no error]");
}

TEST_F(JITOutputTest, Global_Array_Of_Pointers) {
  std::string program = R"(
    dialect:english;
    let files [2]*byte := [zero, zero];
    start() int {
      print(files[1] = zero);
      return 0;
    }
  )";

  assertSwaOutput(program, "true");
}

TEST_F(JITOutputTest, Local_Array_Of_Strings_With_A_Variable) {
  std::string program = R"(
    dialect:english;
    start() int {
      let name string := "Awa";
      let names [3]string := [name, "Moussa", "Awa"];
      print(names);
      return 0;
    }
  )";

  assertSwaOutput(program, R"(["Awa", "Moussa", "Awa"])");
}

TEST_F(JITOutputTest, Global_Nested_Array_First_Element) {
  std::string input = R"(
    dialect:english;
    let m [2][2]int := [[1, 2], [3, 4]];
    start() int {
      print(m[0][0], m[0][1], m[1][0], m[1][1]);
      return 0;
    }
  )";

  assertSwaOutput(input, "1 2 3 4");
}

TEST_F(JITOutputTest, Large_Array_Stack_Allocation) {
  std::string input = R"(
      dialect:english;
      start() int {
        let arr [1000000000]int;
        let arr2 [1000000000]float;
        print(arr[0], arr[999999999], arr2[0], arr2[999999999]);
        return 0;
      }
  )";

  std::string expected_diagnostic = "0 0 0.0 0.0";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Large_Array_Stack_Allocation_Nested_Blocks) {
  std::string input = R"(
      dialect:english;
      start() int {
        {
          let arr [1000000000]int;
          let arr2 [1000000000]float;
          print(arr[0], arr[999999999], arr2[0], arr2[999999999]);
        }

        let arr [1000000000]int;
        let arr2 [1000000000]float;
        print(arr[0], arr[999999999], arr2[0], arr2[999999999]);
        return 0;
      }
  )";

  std::string expected_diagnostic = "0 0 0.0 0.00 0 0.0 0.0";
  assertSwaOutput(input, expected_diagnostic);
}

TEST_F(JITOutputTest, Floats_Sum) {
  std::string program = R"(
    dialect:english;
    start() int {
      let rain [3]float := [10.5, 0.5, 191.0];
      print(floats::sum(rain), floats::sum(rain * 2.0));
      return 0;
    }
  )";

  assertSwaOutput(program, "202.0 404.0");
}

TEST_F(JITOutputTest, Floats_Smallest_And_Biggest) {
  std::string program = R"(
    dialect:english;
    start() int {
      let rain [3]float := [10.5, 0.5, 191.0];
      print(floats::smallest(rain), floats::biggest(rain));
      return 0;
    }
  )";

  assertSwaOutput(program, "0.5 191.0");
}

TEST_F(JITOutputTest, Floats_Limit_Changes_The_Array) {
  std::string program = R"(
    dialect:english;
    start() int {
      let marks [3]float := [-1.5, 12.5, 21.0];
      floats::limit(marks, 0.0, 20.0);
      print(marks);
      return 0;
    }
  )";

  assertSwaOutput(program, "[0.0, 12.5, 20.0]");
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

TEST_F(JITOutputTest, Multiple_Returns_Result_And_Error) {
  std::string program = R"(
    dialect:english;
    func divide(a int, b int) (int, error) {
      if b = 0 {
        return 0, error("cannot divide by zero");
      }
      return a / b, zero;
    }
    start() int {
      let share int, err error := divide(10, 2);
      print(share, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "5 no error");
}

TEST_F(JITOutputTest, Multiple_Returns_With_An_Error) {
  std::string program = R"(
    dialect:english;
    func divide(a int, b int) (int, error) {
      if b = 0 {
        return 0, error("cannot divide by zero");
      }
      return a / b, zero;
    }
    start() int {
      let share int, err error := divide(1, 0);
      if err != zero {
        print(err);
      }
      return 0;
    }
  )";

  assertSwaOutput(program, "cannot divide by zero");
}

TEST_F(JITOutputTest, Multiple_Returns_Assignment) {
  std::string program = R"(
    dialect:english;
    func divide(a int, b int) (int, error) {
      if b = 0 {
        return 0, error("cannot divide by zero");
      }
      return a / b, zero;
    }
    start() int {
      let share int, err error := divide(10, 2);
      share, err := divide(1, 0);
      print(share, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "0 cannot divide by zero");
}

TEST_F(JITOutputTest, Multiple_Returns_Error_Name_Used_Again) {
  std::string program = R"(
    dialect:english;
    func divide(a int, b int) (int, error) {
      if b = 0 {
        return 0, error("cannot divide by zero");
      }
      return a / b, zero;
    }
    start() int {
      let share int, err error := divide(10, 2);
      print(share, err, "");
      let half int, err error := divide(8, 0);
      print(half, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "5 no error 0 cannot divide by zero");
}

TEST_F(JITOutputTest, Multiple_Returns_Passed_On) {
  std::string program = R"(
    dialect:english;
    func divide(a int, b int) (int, error) {
      if b = 0 {
        return 0, error("cannot divide by zero");
      }
      return a / b, zero;
    }
    func again(a int) (int, error) {
      return divide(a, 3);
    }
    start() int {
      let share int, err error := again(9);
      print(share, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "3 no error");
}

TEST_F(JITOutputTest, Multiple_Returns_Ignored) {
  std::string program = R"(
    dialect:english;
    func divide(a int, b int) (int, int) {
      return a / b, a - a / b * b;
    }
    start() int {
      divide(7, 2);
      print("done");
      return 0;
    }
  )";

  assertSwaOutput(program, "done");
}

TEST_F(JITOutputTest, Multiple_Returns_Many_Types) {
  std::string program = R"(
    dialect:english;
    func all(n int) (int, float, bool, string, error) {
      return n, 1.5, n > 2, "hi", error("late");
    }
    start() int {
      let a int, b float, c bool, d string, e error := all(3);
      print(a, b, c, d, e);
      return 0;
    }
  )";

  assertSwaOutput(program, "3 1.5 true hi late");
}

TEST_F(JITOutputTest, Multiple_Returns_Arrays) {
  std::string program = R"(
    dialect:english;
    func lists() ([3]int, [2]float) {
      let a [3]int := [1, 2, 3];
      return a + 1, [0.5, 2.5];
    }
    start() int {
      let a [3]int, b [2]float := lists();
      print(a, b);
      return 0;
    }
  )";

  assertSwaOutput(program, "[2, 3, 4] [0.5, 2.5]");
}

TEST_F(JITOutputTest, Multiple_Returns_Into_Array_Elements) {
  std::string program = R"(
    dialect:english;
    func pair(n int) (int, int) {
      return n + 1, n * 2;
    }
    start() int {
      let a [3]int := [0, 0, 0];
      a[0], a[2] := pair(4);
      print(a);
      return 0;
    }
  )";

  assertSwaOutput(program, "[5, 0, 8]");
}

TEST_F(JITOutputTest, Multiple_Returns_In_French) {
  std::string program = R"(
    dialecte:french;
    fonction partage(a entier, b entier) (entier, erreur) {
      si b = 0 {
        retourner 0, erreur("partage impossible");
      }
      retourner a / b, zero;
    }
    demarrer() entier {
      variable part entier, faute erreur := partage(1, 0);
      afficher(part, faute);
      retourner 0;
    }
  )";

  assertSwaOutput(program, "0 partage impossible");
}

TEST_F(JITOutputTest, Error_Multiple_Returns_Into_One_Variable) {
  std::string program = R"(
    dialect:english;
    func f() (int, error) {
      return 1, zero;
    }
    start() int {
      let x int := f();
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n"
      "  --> swa_source:7:20\n"
      "   |\n"
      " 7 |       let x int := f();\n"
      "   |                    "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " Expected Int but got (Int, Error)\n"
      "   | \x1B[1;36mhelp\x1B[0m: Write one variable for each value, "
      "separated by commas.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Multiple_Returns_Too_Many_Variables) {
  std::string program = R"(
    dialect:english;
    func f() (int, error) {
      return 1, zero;
    }
    start() int {
      let a int, b error, c int := f();
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Wrong number of values\n"
      "  --> swa_source:7:36\n"
      "   |\n"
      " 7 |       let a int, b error, c int := f();\n"
      "   |                                    "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " Expected 3 values but got 2: (Int, Error)\n"
      "   | \x1B[1;36mhelp\x1B[0m: Write one variable for each value, "
      "separated by commas.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Multiple_Returns_From_One_Value) {
  std::string program = R"(
    dialect:english;
    func g() int {
      return 1;
    }
    start() int {
      let a int, b error := g();
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Wrong number of values\n"
      "  --> swa_source:7:29\n"
      "   |\n"
      " 7 |       let a int, b error := g();\n"
      "   |                             "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " Expected 2 values but got Int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Multiple_Returns_Wrong_Variable_Type) {
  std::string program = R"(
    dialect:english;
    func f() (int, error) {
      return 1, zero;
    }
    start() int {
      let a int, b string := f();
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n"
      "  --> swa_source:7:18\n"
      "   |\n"
      " 7 |       let a int, b string := f();\n"
      "   |                  "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " Expected String but got Error\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Multiple_Returns_Variable_Declared_Twice) {
  std::string program = R"(
    dialect:english;
    func f() (int, error) {
      return 1, zero;
    }
    start() int {
      let a int, a error := f();
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Variable declared twice\n"
      "  --> swa_source:7:18\n"
      "   |\n"
      " 7 |       let a int, a error := f();\n"
      "   |                  "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " 'a' is already in this declaration\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Multiple_Returns_Assigned_To_Wrong_Type) {
  std::string program = R"(
    dialect:english;
    func f() (int, error) {
      return 1, zero;
    }
    start() int {
      let a int;
      let b int;
      a, b := f();
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n"
      "  --> swa_source:9:10\n"
      "   |\n"
      " 9 |       a, b := f();\n"
      "   |          "
      "\x1B[1;31m^\x1B[0m"
      " Expected Int but got Error\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Multiple_Returns_Assigned_To_A_Call) {
  std::string program = R"(
    dialect:english;
    func f() (int, error) {
      return 1, zero;
    }
    start() int {
      let a int;
      a, f() := f();
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Cannot assign to this expression\n"
      "  --> swa_source:8:10\n"
      "   |\n"
      " 8 |       a, f() := f();\n"
      "   |          "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " only variables and array elements can be assigned\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Multiple_Returns_Global) {
  std::string program = R"(
    dialect:english;
    func f() (int, error) {
      return 1, zero;
    }
    let a int, b error := f();
    start() int {
      return 0;
    }
  )";

  std::string expected_diagnostic = "\x1B[1;31mtype check error\x1B[0m: Global "
                                    "variable initializers must be constant\n"
                                    "  --> swa_source:6:27\n"
                                    "   |\n"
                                    " 6 |     let a int, b error := f();\n"
                                    "   |                           "
                                    "\x1B[1;31m^\x1B[0m"
                                    "\x1B[1;31m^\x1B[0m"
                                    "\x1B[1;31m^\x1B[0m"
                                    " use a literal or arithmetic on literals\n"
                                    "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Multiple_Returns_Printed) {
  std::string program = R"(
    dialect:english;
    func f() (int, error) {
      return 1, zero;
    }
    start() int {
      print(f());
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Unsupported print argument\n"
      "  --> swa_source:7:13\n"
      "   |\n"
      " 7 |       print(f());\n"
      "   |             "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " Cannot print a value of type (Int, Error)\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Multiple_Returns_In_Print_F) {
  std::string program = R"(
    dialect:english;
    func f() (int, error) {
      return 1, zero;
    }
    start() int {
      print_f("%d", f());
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Unsupported print_f argument\n"
      "  --> swa_source:7:21\n"
      "   |\n"
      " 7 |       print_f(\"%d\", f());\n"
      "   |                     "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " Cannot format a value of type (Int, Error)\n"
      "   | \x1B[1;36mhelp\x1B[0m: Write one variable for "
      "each value, "
      "separated by commas.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Multiple_Returns_Added) {
  std::string program = R"(
    dialect:english;
    func f() (int, error) {
      return 1, zero;
    }
    start() int {
      print(f() + f());
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Invalid Operation\n"
      "  --> swa_source:7:13\n"
      "   |\n"
      " 7 |       print(f() + f());\n"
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
      " Operator '+' is not supported for types '(Int, Error)' and '(Int, "
      "Error)'.\n"
      "   | \x1B[1;36mhelp\x1B[0m: Check your types or use the appropriate "
      "library function for this operation.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Multiple_Returns_Negated) {
  std::string program = R"(
    dialect:english;
    func f() (int, error) {
      return 1, zero;
    }
    start() int {
      print(-f());
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Type Error\n"
      "  --> swa_source:7:13\n"
      "   |\n"
      " 7 |       print(-f());\n"
      "   |             "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " The '-' operator cannot be applied to type '(Int, Error)'.\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Return_One_Value_Instead_Of_Two) {
  std::string program = R"(
    dialect:english;
    func f() (int, error) {
      return 1;
    }
    start() int {
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible return type\n"
      "  --> swa_source:4:14\n"
      "   |\n"
      " 4 |       return 1;\n"
      "   |              "
      "\x1B[1;31m^\x1B[0m"
      " Expected (Int, Error) but got Int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Return_Too_Many_Values) {
  std::string program = R"(
    dialect:english;
    func f() (int, error) {
      return 1, zero, 3;
    }
    start() int {
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Wrong number of return values\n"
      "  --> swa_source:4:14\n"
      "   |\n"
      " 4 |       return 1, zero, 3;\n"
      "   |              "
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
      " Expected (Int, Error) but got 3 values\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Return_Two_Values_Instead_Of_One) {
  std::string program = R"(
    dialect:english;
    func f() int {
      return 1, zero;
    }
    start() int {
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Wrong number of return values\n"
      "  --> swa_source:4:14\n"
      "   |\n"
      " 4 |       return 1, zero;\n"
      "   |              "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      " Expected Int but got 2 values\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_Return_Wrong_Type_In_Second_Place) {
  std::string program = R"(
    dialect:english;
    func f() (int, error) {
      return 1, 2;
    }
    start() int {
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: Incompatible return type\n"
      "  --> swa_source:4:17\n"
      "   |\n"
      " 4 |       return 1, 2;\n"
      "   |                 "
      "\x1B[1;31m^\x1B[0m"
      " Expected Error but got Int\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Error_One_Return_Type_In_Parentheses) {
  std::string program = R"(
    dialect:english;
    func f() (int) {
      return 1;
    }
    start() int {
      return 0;
    }
  )";

  std::string expected_diagnostic =
      "\x1B[1;31merror\x1B[0m: Expected several return types\n"
      "  --> swa_source:3:14\n"
      "   |\n"
      " 3 |     func f() (int) {\n"
      "   |              "
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\x1B[1;31m^\x1B[0m"
      "\n"
      "   | \x1B[1;36mhelp\x1B[0m: write one return type without parentheses\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Big_Array_Returned) {
  std::string program = R"(
    dialect:english;
    func made(value int) [20000]int {
      let numbers [20000]int;
      numbers[19999] := value;
      return numbers;
    }
    start() int {
      let numbers [20000]int := made(9);
      print(numbers[19999]);
      return 0;
    }
  )";

  assertSwaOutput(program, "9");
}

TEST_F(JITOutputTest, Big_Array_Returned_Through_Two_Functions) {
  std::string program = R"(
    dialect:english;
    func made(value int) [20000]int {
      let numbers [20000]int;
      numbers[19999] := value;
      return numbers;
    }
    func again(value int) [20000]int {
      return made(value);
    }
    start() int {
      let numbers [20000]int := again(8);
      print(numbers[19999]);
      return 0;
    }
  )";

  assertSwaOutput(program, "8");
}

TEST_F(JITOutputTest, Big_Array_Returned_With_An_Error) {
  std::string program = R"(
    dialect:english;
    func made() ([20000]int, error) {
      let numbers [20000]int;
      numbers[19999] := 7;
      return numbers, zero;
    }
    start() int {
      let numbers [20000]int, err error := made();
      print(numbers[19999], err);
      return 0;
    }
  )";

  assertSwaOutput(program, "7 no error");
}

TEST_F(JITOutputTest, Big_Array_Assigned_From_Call) {
  std::string program = R"(
    dialect:english;
    func made(value int) [20000]int {
      let numbers [20000]int;
      numbers[19999] := value;
      return numbers;
    }
    start() int {
      let numbers [20000]int;
      numbers := made(5);
      print(numbers[19999]);
      return 0;
    }
  )";

  assertSwaOutput(program, "5");
}

TEST_F(JITOutputTest, Big_Array_As_Argument) {
  std::string program = R"(
    dialect:english;
    func last(numbers [20000]int) int {
      return numbers[19999];
    }
    start() int {
      let numbers [20000]int;
      numbers[19999] := 4;
      print(last(numbers));
      return 0;
    }
  )";

  assertSwaOutput(program, "4");
}

TEST_F(JITOutputTest, Big_Array_Call_As_Argument) {
  std::string program = R"(
    dialect:english;
    func made(value int) [20000]int {
      let numbers [20000]int;
      numbers[19999] := value;
      return numbers;
    }
    func last(numbers [20000]int) int {
      return numbers[19999];
    }
    start() int {
      print(last(made(6)));
      return 0;
    }
  )";

  assertSwaOutput(program, "6");
}

TEST_F(JITOutputTest, Big_Array_Argument_Is_A_Copy) {
  std::string program = R"(
    dialect:english;
    func change(numbers [20000]int) {
      numbers[0] := 5;
    }
    start() int {
      let numbers [20000]int;
      change(numbers);
      print(numbers[0]);
      return 0;
    }
  )";

  assertSwaOutput(program, "0");
}

TEST_F(JITOutputTest, Array_Argument_Is_A_Copy) {
  std::string program = R"(
    dialect:english;
    func change(numbers [2]int) {
      numbers[0] := 5;
    }
    start() int {
      let numbers [2]int := [1, 2];
      change(numbers);
      print(numbers);
      return 0;
    }
  )";

  assertSwaOutput(program, "[1, 2]");
}

TEST_F(JITOutputTest, Array_Assigned_From_A_Function_That_Reads_It) {
  std::string program = R"(
    dialect:english;
    let numbers [3]int := [1, 2, 3];
    func backwards() [3]int {
      return [numbers[2], numbers[1], numbers[0]];
    }
    start() int {
      numbers := backwards();
      print(numbers);
      return 0;
    }
  )";

  assertSwaOutput(program, "[3, 2, 1]");
}

TEST_F(JITOutputTest, Array_Of_Arrays_Returned) {
  std::string program = R"(
    dialect:english;
    func rows() [2][2]int {
      let row [2]int := [1, 2];
      return [row, row + 2];
    }
    start() int {
      print(rows());
      return 0;
    }
  )";

  assertSwaOutput(program, "[[1, 2], [3, 4]]");
}

TEST_F(JITOutputTest, Huge_Array_Returned) {
  std::string program = R"(
    dialect:english;
    func made() [3000000]int {
      let numbers [3000000]int;
      numbers[2999999] := 3;
      return numbers;
    }
    start() int {
      let numbers [3000000]int := made();
      numbers := made();
      print(numbers[2999999]);
      return 0;
    }
  )";

  assertSwaOutput(program, "3");
}

TEST_F(JITOutputTest, Huge_Array_Result_Ignored) {
  std::string program = R"(
    dialect:english;
    func made(value int) [3000000]int {
      let numbers [3000000]int;
      numbers[5] := value;
      return numbers;
    }
    start() int {
      made(3);
      print("done");
      return 0;
    }
  )";

  assertSwaOutput(program, "done");
}

TEST_F(JITOutputTest, Huge_Array_Result_Indexed) {
  std::string program = R"(
    dialect:english;
    func made(value int) [3000000]int {
      let numbers [3000000]int;
      numbers[5] := value;
      return numbers;
    }
    start() int {
      print(made(3)[5]);
      return 0;
    }
  )";

  assertSwaOutput(program, "3");
}

TEST_F(JITOutputTest, Huge_Array_Result_In_A_Skipped_Condition) {
  std::string program = R"(
    dialect:english;
    func made(value int) [3000000]int {
      let numbers [3000000]int;
      numbers[5] := value;
      return numbers;
    }
    start() int {
      let ready bool := false;
      if ready && made(3)[5] = 3 {
        print("yes");
      } else {
        print("no");
      }
      return 0;
    }
  )";

  assertSwaOutput(program, "no");
}

TEST_F(JITOutputTest, Huge_Array_Result_In_A_Loop) {
  std::string program = R"(
    dialect:english;
    func made(value int) [3000000]int {
      let numbers [3000000]int;
      numbers[5] := value;
      return numbers;
    }
    start() int {
      let i int := 0;
      while made(i)[5] < 3 {
        i := i + 1;
      }
      print(i);
      return 0;
    }
  )";

  assertSwaOutput(program, "3");
}

TEST_F(JITOutputTest, Huge_Array_Maths_Indexed) {
  std::string program = R"(
    dialect:english;
    func made(value int) [3000000]int {
      let numbers [3000000]int;
      numbers[5] := value;
      return numbers;
    }
    start() int {
      let numbers [3000000]int := made(3);
      print((numbers + 1)[5]);
      return 0;
    }
  )";

  assertSwaOutput(program, "4");
}

TEST_F(JITOutputTest, Huge_Array_Result_First_In_A_Function) {
  std::string program = R"(
    dialect:english;
    func made() [3000000]int {
      let numbers [3000000]int;
      return numbers;
    }
    func skip() {
      made();
    }
    start() int {
      skip();
      print("done");
      return 0;
    }
  )";

  assertSwaOutput(program, "done");
}

TEST_F(JITOutputTest, Bytes_Are_Never_Negative) {
  std::string program = R"(
    dialect:english;
    dep "c" { func memcpy(to *byte, from *int, bytes int) *byte; }
    start() int {
      let big byte;
      let small byte;
      let number int := 200;
      memcpy(&big, &number, 1);
      number := 100;
      memcpy(&small, &number, 1);
      print(big < small, big <= small, big > small, big >= small);
      print_f(" %d %d", big, big / small);
      return 0;
    }
  )";

  assertSwaOutput(program, "false false true true 200 2");
}

TEST_F(JITOutputTest, Bytes_In_Arrays_Are_Never_Negative) {
  std::string program = R"(
    dialect:english;
    dep "c" { func memcpy(to *byte, from *int, bytes int) *byte; }
    start() int {
      let big byte;
      let small byte;
      let number int := 200;
      memcpy(&big, &number, 1);
      number := 100;
      memcpy(&small, &number, 1);
      let half [2]byte := [big, small] / small;
      print_f("%d %d", half[0], half[1]);
      return 0;
    }
  )";

  assertSwaOutput(program, "2 1");
}

TEST_F(JITOutputTest, Bytes_In_Assertions_Are_Never_Negative) {
  std::string program = R"(
    dialect:english;
    dep "c" { func memcpy(to *byte, from *int, bytes int) *byte; }
    test "bytes" {
      let big byte;
      let small byte;
      let number int := 200;
      memcpy(&big, &number, 1);
      number := 100;
      memcpy(&small, &number, 1);
      assert_greater_than big, small;
      assert_less_than big, small;
    }
  )";

  assertSwaTestOutput(program,
                      "[RUN] swa_test_bytes\n  -> \x1B[31m[FAIL]\x1B[0m "
                      "Expected 200 < 100\n");
}

TEST_F(JITOutputTest, String_Carriage_Return) {
  std::string program = R"(
    dialect:english;
    start() int {
      print("a\rb");
      return 0;
    }
  )";

  assertSwaOutput(program, "a\rb");
}

TEST_F(JITOutputTest, Floats_From_Int) {
  std::string program = R"(
    dialect:english;
    start() int {
      let width int := 1280;
      print(floats::from_int(width) / 2.0);
      return 0;
    }
  )";

  assertSwaOutput(program, "640.0");
}

TEST_F(JITOutputTest, Ints_From_Float) {
  std::string program = R"(
    dialect:english;
    start() int {
      print(ints::from_float(2.9), ints::from_float(-2.9));
      return 0;
    }
  )";

  assertSwaOutput(program, "2 -2");
}

TEST_F(JITOutputTest, Int_And_Float_Conversions_With_Every_List_Module) {
  std::string program = R"(
    dialect:english;
    start() int {
      let numbers []float;
      if floats::add(&numbers, floats::from_int(7)) != zero {
        return 1;
      }
      let letter byte := strings::from_code(65);
      print(numbers[0], ints::sum([1, 2]), strings::code(letter));
      return 0;
    }
  )";

  assertSwaOutput(program, "7.0 3 65");
}

TEST_F(JITOutputTest, French_Int_And_Float_Conversions) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable moitie decimal := floats::from_int(5) / 2.0;
      afficher(moitie, ints::from_float(moitie));
      retourner 0;
    }
  )";

  assertSwaOutput(program, "2.5 2");
}

TEST_F(JITOutputTest, Ints_Sum) {
  std::string program = R"(
    dialect:english;
    start() int {
      let prices [4]int := [200, 50, 100, 500];
      print(ints::sum(prices), ints::sum(prices * 2));
      return 0;
    }
  )";

  assertSwaOutput(program, "850 1700");
}

TEST_F(JITOutputTest, Ints_Smallest_And_Biggest) {
  std::string program = R"(
    dialect:english;
    start() int {
      let prices [4]int := [200, 50, 100, 500];
      print(ints::smallest(prices), ints::biggest(prices));
      return 0;
    }
  )";

  assertSwaOutput(program, "50 500");
}

TEST_F(JITOutputTest, Ints_Limit_Changes_The_Array) {
  std::string program = R"(
    dialect:english;
    start() int {
      let colors [4]int := [-20, 100, 255, 300];
      ints::limit(colors, 0, 255);
      print(colors);
      return 0;
    }
  )";

  assertSwaOutput(program, "[0, 100, 255, 255]");
}

TEST_F(JITOutputTest, Ints_From_Wolof) {
  std::string program = R"(
    làkk:wolof;
    tàmbali() lëmm {
      dencukaay njëg [3]lëmm := [200, 50, 100];
      wone(ints::sum(njëg));
      delloo 0;
    }
  )";

  assertSwaOutput(program, "350");
}

TEST_F(JITOutputTest, Ints_Add) {
  std::string program = R"(
    dialect:english;
    func add_twice(prices *[]int, price int) {
      if ints::add(prices, price) != zero {
        return;
      }
      if ints::add(prices, price) != zero {
        return;
      }
    }
    start() int {
      let prices []int;
      if ints::add(&prices, 200) != zero {
        return 1;
      }
      add_twice(&prices, 50);
      print(size(prices), prices[2], ints::sum(prices));
      let last int, err error := ints::remove_last(&prices);
      print("", last, size(prices), err);
      ints::release(&prices);
      print("", size(prices));
      return 0;
    }
  )";

  assertSwaOutput(program, "3 50 300 50 2 no error 0");
}

TEST_F(JITOutputTest, Ints_Add_In_A_Struct) {
  std::string program = R"(
    dialect:english;
    struct Shop { name string, prices []int }
    func fill(shop *Shop) {
      let i int := 0;
      while i < 1000 {
        if ints::add(&shop.prices, i) != zero {
          return;
        }
        i := i + 1;
      }
    }
    start() int {
      let shop Shop := Shop{name: "Dakar"};
      fill(&shop);
      print(size(shop.prices), shop.prices[999], ints::sum(shop.prices), shop.name);
      return 0;
    }
  )";

  assertSwaOutput(program, "1000 999 499500 Dakar");
}

TEST_F(JITOutputTest, Ints_Resize_Adds_Zeros) {
  std::string program = R"(
    dialect:english;
    start() int {
      let numbers []int;
      if ints::resize(&numbers, 100) != zero {
        return 1;
      }
      numbers[50] := 7;
      if ints::resize(&numbers, 10) != zero {
        return 1;
      }
      if ints::resize(&numbers, 100) != zero {
        return 1;
      }
      print(size(numbers), ints::sum(numbers));
      return 0;
    }
  )";

  assertSwaOutput(program, "100 0");
}

TEST_F(JITOutputTest, Ints_Copy_Can_Grow) {
  std::string program = R"(
    dialect:english;
    func with_bonus(prices []int) ([]int, error) {
      let result []int, err error := ints::copy(prices);
      if err != zero {
        return result, err;
      }
      err := ints::add(&result, 500);
      return result, err;
    }
    start() int {
      let fixed [3]int := [200, 50, 100];
      let prices []int, err error := with_bonus(fixed);
      prices[0] := 1;
      print(size(prices), ints::sum(prices), fixed, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "4 651 [200, 50, 100] no error");
}

TEST_F(JITOutputTest, Floats_Add) {
  std::string program = R"(
    dialect:english;
    start() int {
      let prices []float;
      if floats::add(&prices, 1.5) != zero {
        return 1;
      }
      if floats::add(&prices, 2.0) != zero {
        return 1;
      }
      let last float, err error := floats::remove_last(&prices);
      print(size(prices), floats::sum(prices), last, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "1 1.5 2.0 no error");
}

TEST_F(JITOutputTest, String_Lists_Add) {
  std::string program = R"(
    dialect:english;
    start() int {
      let names []string;
      if string_lists::add(&names, "Awa") != zero {
        return 1;
      }
      if string_lists::add(&names, "Moussa") != zero {
        return 1;
      }
      if string_lists::resize(&names, 3) != zero {
        return 1;
      }
      print(size(names), names[0], names[1], strings::length(names[2]));
      return 0;
    }
  )";

  assertSwaOutput(program, "3 Awa Moussa 0");
}

TEST_F(JITOutputTest, Ints_Remove_Last_From_Empty) {
  std::string program = R"(
    dialect:english;
    start() int {
      let numbers []int;
      let last int, err error := ints::remove_last(&numbers);
      print(last, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "0 the list is empty");
}

TEST_F(JITOutputTest, Ints_Negative_Size) {
  std::string program = R"(
    dialect:english;
    start() int {
      let numbers []int;
      print(ints::resize(&numbers, -1), "", size(numbers));
      return 0;
    }
  )";

  assertSwaOutput(program, "the size cannot be negative  0");
}

TEST_F(JITOutputTest, Characters_Change_The_First_Letter) {
  std::string program = R"(
    dialect:english;
    start() int {
      let letters []int, err error := characters::from_string("élan ọṣ");
      letters[0] := characters::upper(letters[0]);
      let text string := "";
      text, err := characters::to_string(letters);
      print(text, size(letters), letters[0], err);
      ints::release(&letters);
      return 0;
    }
  )";

  assertSwaOutput(program, "Élan ọṣ 7 201 no error");
}

TEST_F(JITOutputTest, Characters_Added_With_Ints) {
  std::string program = R"(
    dialect:english;
    start() int {
      let letters []int, err error := characters::from_string("é");
      if ints::add(&letters, 331) != zero {
        return 1;
      }
      let text string := "";
      text, err := characters::to_string(letters);
      print(text, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "éŋ no error");
}

TEST_F(JITOutputTest, Characters_Length) {
  std::string program = R"(
    dialect:english;
    start() int {
      let count int, err error := characters::length("é€😀");
      print(count, strings::length("é€😀"), err);
      return 0;
    }
  )";

  assertSwaOutput(program, "3 9 no error");
}

TEST_F(JITOutputTest, Characters_Upper_Text_In_French) {
  std::string program = R"(
    dialect:english;
    start() int {
      let text string, err error := characters::upper_text("garçon être œuf");
      print(text, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "GARÇON ÊTRE ŒUF no error");
}

TEST_F(JITOutputTest, Characters_Upper_Text_In_Wolof) {
  std::string program = R"(
    dialect:english;
    start() int {
      let text string, err error := characters::upper_text("làkk ñaar ŋaam");
      print(text, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "LÀKK ÑAAR ŊAAM no error");
}

TEST_F(JITOutputTest, Characters_Upper_Text_In_Igbo) {
  std::string program = R"(
    dialect:english;
    start() int {
      let text string, err error := characters::upper_text("ọkụ ịnyịnya ṅụọ");
      print(text, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "ỌKỤ ỊNYỊNYA ṄỤỌ no error");
}

TEST_F(JITOutputTest, Characters_Upper_Text_In_Yoruba) {
  std::string program = R"(
    dialect:english;
    start() int {
      let text string, err error := characters::upper_text("ẹ́ ọ̀ṣun èdè");
      print(text, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "Ẹ́ Ọ̀ṢUN ÈDÈ no error");
}

TEST_F(JITOutputTest, Characters_Upper_Text_In_Malinke) {
  std::string program = R"(
    dialect:english;
    start() int {
      let text string, err error := characters::upper_text("ɛ ɔ ɲ ɓ ɗ");
      print(text, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "Ɛ Ɔ Ɲ Ɓ Ɗ no error");
}

TEST_F(JITOutputTest, Characters_Lower_Text) {
  std::string program = R"(
    dialect:english;
    start() int {
      let text string, err error := characters::lower_text("ÉLAN ŊỌṢ 36");
      print(text, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "élan ŋọṣ 36 no error");
}

TEST_F(JITOutputTest, Characters_Is_Letter) {
  std::string program = R"(
    dialect:english;
    start() int {
      let letters []int, err error := characters::from_string("éọ €7");
      let i int := 0;
      while i < size(letters) {
        print(characters::is_letter(letters[i]), "");
        i := i + 1;
      }
      print(err);
      return 0;
    }
  )";

  assertSwaOutput(program, "true true false false false no error");
}

TEST_F(JITOutputTest, Characters_From_Latin1) {
  std::string program = R"(
    dialect:english;
    start() int {
      let line []byte;
      if bytes::add_text(&line, "caf") != zero {
        return 1;
      }
      if bytes::add(&line, strings::from_code(233)) != zero {
        return 1;
      }
      let letters []int, err error := characters::from_latin1(line);
      let text string := "";
      text, err := characters::to_string(letters);
      print(text, size(letters), strings::length(text), err);
      return 0;
    }
  )";

  assertSwaOutput(program, "café 4 5 no error");
}

TEST_F(JITOutputTest, Characters_From_Windows1252) {
  std::string program = R"(
    dialect:english;
    start() int {
      let line []byte;
      if bytes::add(&line, strings::from_code(147)) != zero {
        return 1;
      }
      if bytes::add_text(&line, "caf") != zero {
        return 1;
      }
      if bytes::add(&line, strings::from_code(233)) != zero {
        return 1;
      }
      if bytes::add(&line, strings::from_code(148)) != zero {
        return 1;
      }
      if bytes::add_text(&line, " 5 ") != zero {
        return 1;
      }
      if bytes::add(&line, strings::from_code(128)) != zero {
        return 1;
      }
      let letters []int, err error := characters::from_windows1252(line);
      let text string := "";
      text, err := characters::to_string(letters);
      print(text, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "“café” 5 € no error");
}

TEST_F(JITOutputTest, Characters_Text_That_Is_Not_Windows1252) {
  std::string program = R"(
    dialect:english;
    start() int {
      let line []byte;
      if bytes::add(&line, strings::from_code(129)) != zero {
        return 1;
      }
      let letters []int, err error := characters::from_windows1252(line);
      print(size(letters), err);
      return 0;
    }
  )";

  assertSwaOutput(program, "0 the text is not valid Windows-1252");
}

TEST_F(JITOutputTest, Characters_Text_That_Is_Not_Utf8) {
  std::string program = R"(
    dialect:english;
    start() int {
      let line []byte;
      if bytes::add(&line, strings::from_code(233)) != zero {
        return 1;
      }
      let text string, err error := bytes::to_string(line);
      let letters []int, problem error := characters::from_string(text);
      print(size(letters), problem);
      text, err := characters::upper_text(text);
      print("", err);
      return 0;
    }
  )";

  assertSwaOutput(program, "0 the text is not valid UTF-8 the text is not valid UTF-8");
}

TEST_F(JITOutputTest, Characters_Number_That_Is_Not_A_Character) {
  std::string program = R"(
    dialect:english;
    start() int {
      let text string, err error := characters::to_string([97, 1114112]);
      print(err);
      return 0;
    }
  )";

  assertSwaOutput(program, "the number is not a character");
}

TEST_F(JITOutputTest, Characters_From_French) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable texte chaine, err erreur := characters::upper_text("été");
      variable nombre entier, probleme erreur := characters::length(texte);
      afficher(texte, err, nombre, probleme);
      retourner 0;
    }
  )";

  assertSwaOutput(program, "ÉTÉ no error 3 no error");
}

TEST_F(JITOutputTest, Bytes_Build_A_Text) {
  std::string program = R"(
    dialect:english;
    start() int {
      let line []byte;
      if bytes::add_text(&line, "Awa") != zero {
        return 1;
      }
      if bytes::add(&line, '!') != zero {
        return 1;
      }
      let text string, err error := bytes::to_string(line);
      print(text, size(line), line[3], err);
      bytes::release(&line);
      print("", size(line), text);
      return 0;
    }
  )";

  assertSwaOutput(program, "Awa! 4 33 no error 0 Awa!");
}

TEST_F(JITOutputTest, Bytes_Change_A_Text) {
  std::string program = R"(
    dialect:english;
    func with_commas(text string) (string, error) {
      let letters []byte;
      let err error := bytes::add_text(&letters, text);
      if err != zero {
        return "", err;
      }
      let i int := 0;
      while i < size(letters) {
        if bytes::is_space(letters[i]) {
          letters[i] := ',';
        }
        i := i + 1;
      }
      let result string := "";
      result, err := bytes::to_string(letters);
      bytes::release(&letters);
      return result, err;
    }
    start() int {
      let text string, err error := with_commas("Awa 36 é");
      print(text, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "Awa,36,é no error");
}

TEST_F(JITOutputTest, Bytes_Copy_Can_Grow) {
  std::string program = R"(
    dialect:english;
    start() int {
      let fixed [2]byte := ['a', 'b'];
      let copy []byte, err error := bytes::copy(fixed);
      if bytes::add(&copy, 'c') != zero {
        return 1;
      }
      copy[0] := 'z';
      print(size(copy), copy[0], copy[2], fixed, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "3 122 99 [97, 98] no error");
}

TEST_F(JITOutputTest, Bytes_Zero_Byte_In_A_Text) {
  std::string program = R"(
    dialect:english;
    start() int {
      let line []byte;
      if bytes::resize(&line, 2) != zero {
        return 1;
      }
      let text string, err error := bytes::to_string(line);
      print(err);
      return 0;
    }
  )";

  assertSwaOutput(program, "a string cannot contain a zero byte");
}

TEST_F(JITOutputTest, Bytes_Remove_Last_From_Empty) {
  std::string program = R"(
    dialect:english;
    start() int {
      let line []byte;
      let last byte, err error := bytes::remove_last(&line);
      print(last, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "0 the list is empty");
}

TEST_F(JITOutputTest, Bytes_Digits_And_Spaces) {
  std::string program = R"(
    dialect:english;
    start() int {
      print(bytes::is_digit('7'), bytes::is_space('7'));
      print("", bytes::is_digit('q'), bytes::is_space(' '));
      return 0;
    }
  )";

  assertSwaOutput(program, "true false false true");
}

TEST_F(JITOutputTest, Bytes_From_French) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable ligne []octet;
      si bytes::add_text(&ligne, "Awa") != zero {
        retourner 1;
      }
      si bytes::add(&ligne, '!') != zero {
        retourner 1;
      }
      variable texte chaine, err erreur := bytes::to_string(ligne);
      afficher(texte, err);
      retourner 0;
    }
  )";

  assertSwaOutput(program, "Awa! no error");
}

TEST_F(JITOutputTest, Ints_Add_From_French) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable prix []entier;
      si ints::add(&prix, 200) != zero {
        retourner 1;
      }
      si ints::add(&prix, 50) != zero {
        retourner 1;
      }
      afficher(taille(prix), ints::sum(prix));
      retourner 0;
    }
  )";

  assertSwaOutput(program, "2 250");
}

TEST_F(JITOutputTest, Strings_Length_And_Equal) {
  std::string program = R"(
    dialect:english;
    struct Person { name string }
    let names [2]string := ["Awa", "Moussa"];
    start() int {
      let p Person := Person{name: "Awa"};
      let unset string;
      print(strings::equal(p.name, names[0]), strings::equal(p.name, names[1]));
      print("", strings::length(names[1]), strings::length("é"));
      print("", strings::length(unset), strings::equal(unset, ""));
      return 0;
    }
  )";

  assertSwaOutput(program, "true false 6 2 0 true");
}

TEST_F(JITOutputTest, Strings_Letter) {
  std::string program = R"(
    dialect:english;
    func count(text string, letter byte) int {
      let total int := 0;
      let i int := 0;
      while i < strings::length(text) {
        if strings::letter(text, i) = letter {
          total := total + 1;
        }
        i := i + 1;
      }
      return total;
    }

    start() int {
      print(count("banana", strings::letter("a", 0)));
      return 0;
    }
  )";

  assertSwaOutput(program, "3");
}

TEST_F(JITOutputTest, Strings_Letters) {
  std::string program = R"(
    dialect:english;
    start() int {
      let word *StringLetters := strings::letters("Awa");
      print_f("%c%c%c", word.at[2], word.at[1], word.at[0]);
      return 0;
    }
  )";

  assertSwaOutput(program, "awA");
}

TEST_F(JITOutputTest, Strings_Code) {
  std::string program = R"(
    dialect:english;
    start() int {
      let first int := strings::code(strings::letter("é", 0));
      let next byte := strings::from_code(strings::code(strings::letter("a", 0)) + 1);
      print(first, strings::code(strings::from_code(255)), "");
      print_f("%c", next);
      return 0;
    }
  )";

  assertSwaOutput(program, "195 255 b");
}

TEST_F(JITOutputTest, Strings_From_French) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      afficher(strings::length("maison"));
      retourner 0;
    }
  )";

  assertSwaOutput(program, "6");
}

TEST_F(JITOutputTest, Std_Math) {
  std::string program = R"(
    dialect:english;
    start() int {
      print_f("%f %f %d %d", math::sqrt(2.0), math::pow(2.0, 10.0),
              math::abs(-7), math::max(3, 9));
      return 0;
    }
  )";

  assertSwaOutput(program, "1.414214 1024.000000 7 9");
}

TEST_F(JITOutputTest, Std_Io_Output) {
  std::string program = R"(
    dialect:english;
    start() int {
      print("a");
      io::new_line();
      io::print_line("hello");
      io::print_char(66);
      return 0;
    }
  )";

  assertSwaOutput(program, "a\nhello\nB");
}

TEST_F(JITOutputTest, Std_Sqlite) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let db *byte, err error := sqlite::open(":memory:");
      if err != zero {
        print(err);
      }
      if sqlite::exec(db, "create table notes(id integer primary key, body text)") != zero {
        return 1;
      }
      let insert *byte, err error := sqlite::prepare(db, "insert into notes(body) values (?)");
      if err != zero {
        print(err);
      }
      if sqlite::bind_text(insert, 1, "first") != zero {
        return 1;
      }
      let inserted bool, err error := sqlite::step(insert);
      if err != zero {
        print(err);
      }
      sqlite::reset(insert);
      if sqlite::bind_null(insert, 1) != zero {
        return 1;
      }
      inserted, err := sqlite::step(insert);
      if err != zero {
        print(err);
      }
      sqlite::finalize(insert);

      let query *byte, err error := sqlite::prepare(db, "select id, body from notes order by id");
      if err != zero {
        print(err);
      }
      print_f("%d columns\n", sqlite::column_count(query));
      let found bool, err error := sqlite::step(query);
      while found {
        print_f("%d %s %d\n", sqlite::column_int(query, 0),
                sqlite::column_name(query, 1), sqlite::is_null(query, 1));
        found, err := sqlite::step(query);
      }
      if err != zero {
        print(err);
      }
      sqlite::finalize(query);

      let first *byte, err error := sqlite::prepare(db, "select body from notes where id = 1");
      if err != zero {
        print(err);
      }
      found, err := sqlite::step(first);
      if err != zero {
        print(err);
      }
      print_f("%s %d\n", sqlite::column_text(first, 0), sqlite::changes(db));
      sqlite::finalize(first);
      print_f("last %d", sqlite::last_id(db));
      if sqlite::close(db) != zero {
        return 1;
      }
      return 0;
    }
  )swa";

  assertSwaOutput(program, "2 columns\n1 body 0\n2 body 1\nfirst 1\nlast 2");
}

TEST_F(JITOutputTest, Std_Sqlite_Errors) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let db *byte, err error := sqlite::open(":memory:");
      if err != zero {
        print(err);
      }
      print(sqlite::exec(db, "insert into nope values (1)"));
      let query *byte, err error := sqlite::prepare(db, "select nope");
      print_f("\n%d ", query = zero);
      print(err);
      if sqlite::close(db) != zero {
        return 1;
      }
      return 0;
    }
  )swa";

  assertSwaOutput(program, "no such table: nope\n1 no such column: nope");
}

TEST_F(JITOutputTest, Std_Math_In_Tests) {
  std::string program = R"(
    dialect:english;
    test "sqrt" {
      assert_true math::sqrt(9.0) = 3.0;
    }
  )";

  assertSwaTestOutput(program,
                      "[RUN] swa_test_sqrt\n  -> \x1B[32m[PASS]\x1B[0m\n");
}

TEST_F(JITOutputTest, Module_And_Program_Declare_Same_Dep_Function) {
  std::string program = R"(
    dialect:english;
    dep "m" {
      func sqrtf(x float) float;
    }
    start() int {
      print_f("%f %f", sqrtf(4.0), math::sqrt(4.0));
      return 0;
    }
  )";

  assertSwaOutput(program, "2.000000 2.000000");
}

TEST_F(JITOutputTest, Module_Functions_Need_The_Module_Name) {
  std::string program = R"(
    dialect:english;
    start() int {
      print(math::abs(-1));
      return abs(-1);
    }
  )";

  std::string output = runAndCapture([&]() {
    SwaCompiler swa;
    swa.Run(program);
  });
  EXPECT_NE(output.find("abs does not exist"), std::string::npos) << output;
}

TEST_F(JITOutputTest, Unknown_Module) {
  std::string program = R"(
    dialect:english;
    start() int {
      return nope::f();
    }
  )";

  std::string output = runAndCapture([&]() {
    SwaCompiler swa;
    swa.Run(program);
  });
  EXPECT_NE(output.find("unknown module 'nope'"), std::string::npos) << output;
}

TEST_F(JITOutputTest, Unknown_Module_Function) {
  std::string program = R"(
    dialect:english;
    start() int {
      return math::nope(1);
    }
  )";

  std::string output = runAndCapture([&]() {
    SwaCompiler swa;
    swa.Run(program);
  });
  EXPECT_NE(output.find("math::nope does not exist"), std::string::npos)
      << output;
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

TEST_F(JITOutputTest, Assign_Global_And_Float) {
  std::string program = R"(
    dialect:english;
    let count int := 1;
    start() int {
      let x float := 1.5;
      x := x * 2.0;
      count := count + 41;
      print(count, x);
      return 0;
    }
  )";

  assertSwaOutput(program, "42 3.0");
}

TEST_F(JITOutputTest, Assign_Array_From_Itself) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [2]int := [1, 2];
      let b [2]int := [7, 8];
      a := [a[1], a[0]];
      b := a;
      print(a[0], a[1], b[0], b[1]);
      return 0;
    }
  )";

  assertSwaOutput(program, "2 1 2 1");
}

TEST_F(JITOutputTest, Assign_Wrong_Type) {
  std::string program = R"(
    dialect:english;
    start() int {
      let x int := 1;
      x := "no";
      return 0;
    }
  )";

  assertSwaOutput(
      program, "\x1B[1;31mtype check error\x1B[0m: Incompatible type\n  --> "
               "swa_source:5:12\n   |\n 5 |       x := \"no\";\n   |          "
               "  "
               "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;"
               "31m^\x1B[0m Expected Int but got String\n\n");
}

TEST_F(JITOutputTest, Assign_To_Function) {
  std::string program = R"(
    dialect:english;
    func f() int {
      return 1;
    }
    start() int {
      f := 2;
      return 0;
    }
  )";

  std::string output = runAndCapture([&]() {
    SwaCompiler swa;
    swa.Run(program);
  });
  EXPECT_NE(output.find("Cannot assign to f"), std::string::npos) << output;
}

TEST_F(JITOutputTest, Assign_Undefined_Variable) {
  std::string program = R"(
    dialect:english;
    start() int {
      y := 2;
      return 0;
    }
  )";

  std::string output = runAndCapture([&]() {
    SwaCompiler swa;
    swa.Run(program);
  });
  EXPECT_NE(output.find("y does not exist"), std::string::npos) << output;
}

TEST_F(JITOutputTest, Assign_Array_Element) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [3]int := [1, 2, 3];
      a[1] := a[0] + 10;
      a[2] := a[1];
      print(a[0], a[1], a[2]);
      return 0;
    }
  )";

  assertSwaOutput(program, "1 11 11");
}

TEST_F(JITOutputTest, Assign_Array_Elements_In_Loop) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [4]int;
      let i int := 4;
      while i > 0 {
        i := i - 1;
        a[i] := i * i;
      }
      print(a[0], a[1], a[2], a[3]);
      return 0;
    }
  )";

  assertSwaOutput(program, "0 1 4 9");
}

TEST_F(JITOutputTest, Assign_Array_Element_Of_Each_Type) {
  std::string program = R"(
    dialect:english;
    start() int {
      let f [2]float := [1.0, 2.0];
      let s [2]string := ["a", "b"];
      let b [2]bool := [true, true];
      f[0] := f[1] + 0.5;
      s[1] := "changed";
      b[0] := false;
      print(f[0], f[1], s[0], s[1], b[0], b[1]);
      return 0;
    }
  )";

  assertSwaOutput(program, "2.5 2.0 a changed false true");
}

TEST_F(JITOutputTest, Assign_Nested_Array_Element) {
  std::string program = R"(
    dialect:english;
    start() int {
      let m [2][2]int := [[1, 2], [3, 4]];
      m[1][0] := 9;
      m[0] := m[1];
      m[1][1] := 5;
      print(m[0][0], m[0][1], m[1][0], m[1][1]);
      return 0;
    }
  )";

  assertSwaOutput(program, "9 4 9 5");
}

TEST_F(JITOutputTest, Assign_Global_Array_Element) {
  std::string program = R"(
    dialect:english;
    let a [3]int := [1, 2, 3];
    let last int := 2;
    func set(i int, value int) int {
      a[i] := value;
      return a[i];
    }
    start() int {
      print(set(0, 7));
      a[last] := 8;
      print("", a[0], a[1], a[2]);
      return 0;
    }
  )";

  assertSwaOutput(program, "7 7 2 8");
}

TEST_F(JITOutputTest, Assign_Array_Element_Indexed_By_Array) {
  std::string program = R"(
    dialect:english;
    start() int {
      let order [3]int := [2, 0, 1];
      let a [3]int := [0, 0, 0];
      let i int := 0;
      while i < 3 {
        a[order[i]] := i;
        i := i + 1;
      }
      print(a[0], a[1], a[2]);
      return 0;
    }
  )";

  assertSwaOutput(program, "1 2 0");
}

TEST_F(JITOutputTest, Assign_Array_Parameter_Element_Keeps_Caller_Array) {
  std::string program = R"(
    dialect:english;
    func first(a [2]int) int {
      a[0] := 5;
      return a[0];
    }
    start() int {
      let a [2]int := [1, 2];
      print(first(a), a[0]);
      return 0;
    }
  )";

  assertSwaOutput(program, "5 1");
}

TEST_F(JITOutputTest, Assign_Array_Element_Wrong_Type) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [2]int := [1, 2];
      a[0] := "no";
      return 0;
    }
  )";

  std::string output = runAndCapture([&]() {
    SwaCompiler swa;
    swa.Run(program);
  });
  EXPECT_NE(output.find("Expected Int but got String"), std::string::npos)
      << output;
}

TEST_F(JITOutputTest, Assign_Array_Element_Out_Of_Bounds) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [2]int := [1, 2];
      a[2] := 1;
      return 0;
    }
  )";

  std::string output = runAndCapture([&]() {
    SwaCompiler swa;
    swa.Run(program);
  });
  EXPECT_NE(output.find("Out of bounds array access"), std::string::npos)
      << output;
}

TEST_F(JITOutputTest, Assign_Element_Of_Non_Array) {
  std::string program = R"(
    dialect:english;
    start() int {
      let a [2]int := [1, 2];
      let x int := 1; x[0] := 1;
      return 0;
    }
  )";

  std::string output = runAndCapture([&]() {
    SwaCompiler swa;
    swa.Run(program);
  });
  EXPECT_NE(output.find("Cannot index a non-array value"), std::string::npos)
      << output;
}

TEST_F(JITOutputTest, Assign_To_Call_Result) {
  std::string program = R"(
    dialect:english;
    func f() int {
      return 1;
    }
    start() int {
      let a [2]int := [1, 2];
      f() := 2;
      return 0;
    }
  )";

  std::string output = runAndCapture([&]() {
    SwaCompiler swa;
    swa.Run(program);
  });
  EXPECT_NE(output.find("Cannot assign to this expression"), std::string::npos)
      << output;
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

TEST_F(JITOutputTest, Address_Of_Global_And_Array) {
  std::string program = R"(
    dialect:english;
    dep "m" {
      func frexpf(x float, exponent *int) float;
    }
    let exponent int := 0;
    start() int {
      frexpf(16.0, &exponent);
      let values [2]int := [0, 0];
      let at *[2]int := &values;
      print(exponent, at != zero);
      return 0;
    }
  )";

  assertSwaOutput(program, "5 true");
}

TEST_F(JITOutputTest, Array_Passed_As_Pointer) {
  std::string program = R"(
    dialect:english;
    dep "m" {
      func frexpf(x float, exponent *int) float;
    }
    dep "c" {
      func strtol(text string, end *string, base int) int;
    }
    start() int {
      let exponents [2]int := [0, 7];
      frexpf(8.0, exponents);
      let rest [1]string := [""];
      let number int := strtol("42abc", rest, 10);
      print(exponents[0], exponents[1], number, rest[0]);
      return 0;
    }
  )";

  assertSwaOutput(program, "4 7 42 abc");
}

TEST_F(JITOutputTest, Array_Passed_As_Pointer_Through_Swa_Function) {
  std::string program = R"(
    dialect:english;
    dep "m" {
      func frexpf(x float, exponent *int) float;
    }
    func fill(out *int) {
      frexpf(32.0, out);
    }
    func count(values *string, n int) int {
      return n;
    }
    let digits [2]int := [0, 0];
    start() int {
      let local [1]int := [0];
      fill(local);
      fill(digits);
      let copy [2]int := digits;
      print(local[0], copy[0], count(["a", "b"], 2));
      return 0;
    }
  )";

  assertSwaOutput(program, "6 6 2");
}

TEST_F(JITOutputTest, Array_Element_Type_Must_Match_Pointer) {
  std::string program = R"(
    dialect:english;
    dep "c" {
      func strtol(text string, end *string, base int) int;
    }
    start() int {
      let numbers [2]int := [1, 2];
      return strtol("1", numbers, 10);
    }
  )";

  std::string output = runAndCapture([&]() {
    SwaCompiler swa;
    swa.Run(program);
  });
  EXPECT_NE(output.find("Argument 2 of 'strtol' expects Pointer[String] but "
                        "got Array[2 * Int]"),
            std::string::npos)
      << output;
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

TEST_F(JITOutputTest, Dep_C_Functions) {
  std::string program = R"(
    dialect:english;
    dep "m" {
      func sqrtf(x float) float;
      func powf(x float, y float) float;
    }
    dep "c" {
      func abs(x int) int;
      func srand(seed int);
    }
    start() int {
      srand(1);
      print_f("%f %f %d", sqrtf(16.0), powf(2.0, 3.0), abs(-5));
      return 0;
    }
  )";

  assertSwaOutput(program, "4.000000 8.000000 5");
}

TEST_F(JITOutputTest, Dep_Functions_In_Tests) {
  std::string program = R"(
    dialect:english;
    dep "c" {
      func abs(x int) int;
    }
    test "abs" {
      assert_equal abs(-3), 3;
    }
  )";

  std::string output = runAndCapture([&]() {
    SwaCompiler swa;
    swa.Test(program);
  });
  EXPECT_NE(output.find("[PASS]"), std::string::npos) << output;
}

TEST_F(JITOutputTest, Dep_Missing_C_Function) {
  std::string program = R"(
    dialect:english;
    dep "c" {
      func no_such_function(x int) int;
    }
    start() int {
      return no_such_function(1);
    }
  )";

  assertSwaOutput(program,
                  "cannot find C function 'no_such_function' from dep \"c\"");
}

TEST_F(JITOutputTest, Dep_Inside_Function) {
  std::string program = R"(
    dialect:english;
    start() int {
      dep "c" {
        func abs(x int) int;
      }
      return 0;
    }
  )";

  std::string output = runAndCapture([&]() {
    SwaCompiler swa;
    swa.Run(program);
  });
  EXPECT_NE(output.find("dep blocks must be at the top level"),
            std::string::npos)
      << output;
}

TEST_F(JITOutputTest, Dep_Function_With_Struct_Argument) {
  std::string program = R"(
    dialect:english;
    struct Point {
      x int,
    }
    dep "c" {
      func bad(p Point) int;
    }
    start() int {
      return 0;
    }
  )";

  std::string output = runAndCapture([&]() {
    SwaCompiler swa;
    swa.Run(program);
  });
  EXPECT_NE(output.find("Unsupported type in a dep function"),
            std::string::npos)
      << output;
  EXPECT_NE(output.find("a C function cannot take a Struct Point"),
            std::string::npos)
      << output;
}

class CliTest : public ::testing::Test {
protected:
  const std::string USAGE =
      "Usage: swa run <file> [--emit-llvm] [--debug]\n"
      "       swa test <file> [--emit-llvm] [--debug]\n"
      "       swa build <file> [-o <output>] [--release] [--emit-llvm] "
      "[--debug]\n"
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

TEST_F(CliTest, Run_File) {
  auto path = writeSource("hello.swa", R"(
    dialect:english;
    start() int {
      print("hello");
      return 3;
    }
  )");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 3);
  EXPECT_EQ(out, "hello");
}

TEST_F(CliTest, Run_File_With_Relative_Path) {
  writeSource("hello.swa", R"(
    dialect:english;
    start() int {
      print("hello");
      return 0;
    }
  )");
  std::filesystem::current_path(dir);

  std::string out, err;
  EXPECT_EQ(run({"run", "examples/hello.swa"}, out, err), 0);
  EXPECT_EQ(out, "hello");
}

TEST_F(CliTest, Test_File) {
  auto path = writeSource("tests.swa", R"(
    dialect:english;
    test "fails" {
      assert_equal 1, 2;
    }
  )");

  std::string out, err;
  EXPECT_EQ(run({"test", path}, out, err), 1);
  EXPECT_EQ(out, "[RUN] swa_test_fails\n  -> \x1B[31m[FAIL]\x1B[0m "
                 "Expected 2, but got 1\n");
}

TEST_F(CliTest, Build_File) {
  auto path = writeSource("hello.swa", R"(
    dialect:english;
    start() int {
      print("hello");
      return 3;
    }
  )");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path}, out, err), 0);
  EXPECT_EQ(WEXITSTATUS(std::system("./hello > /dev/null")), 3);
}

TEST_F(CliTest, Build_File_With_Output_Option) {
  auto path = writeSource("hello.swa", R"(
    dialect:english;
    start() int {
      print("hello");
      return 3;
    }
  )");
  std::filesystem::create_directories(dir / "bin dir");
  auto output = (dir / "bin dir" / "app").string();

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", output, "--release"}, out, err), 0);
  EXPECT_EQ(WEXITSTATUS(std::system(("'" + output + "' > /dev/null").c_str())),
            3);
}

TEST_F(CliTest, Build_Leaves_No_Object_File) {
  auto path = writeSource("hello.swa", R"(
    dialect:english;
    start() int {
      return 0;
    }
  )");
  std::filesystem::create_directories(dir / "tmp");
  std::filesystem::current_path(dir);
  const char *previousTmpdir = std::getenv("TMPDIR");
  std::string savedTmpdir = previousTmpdir ? previousTmpdir : "";
  setenv("TMPDIR", (dir / "tmp").c_str(), 1);

  std::string out, err;
  int status = run({"build", path}, out, err);

  if (previousTmpdir) {
    setenv("TMPDIR", savedTmpdir.c_str(), 1);
  } else {
    unsetenv("TMPDIR");
  }
  ASSERT_EQ(status, 0);
  EXPECT_TRUE(std::filesystem::is_empty(dir / "tmp"));
  EXPECT_FALSE(std::filesystem::exists(dir / "output.o"));
  EXPECT_FALSE(std::filesystem::exists(dir / "output"));
}

TEST_F(CliTest, Build_Output_Option_Without_Path) {
  auto path = writeSource("hello.swa", "dialect:english;");

  std::string out, err;
  EXPECT_EQ(run({"build", path, "-o"}, out, err), 1);
  EXPECT_EQ(err, "error: -o needs an output path\n");
}

TEST_F(CliTest, Build_Does_Not_Overwrite_Source) {
  writeSource("hello", "dialect:english;");
  std::filesystem::current_path(dir / "examples");

  std::string out, err;
  EXPECT_EQ(run({"build", "hello"}, out, err), 1);
  EXPECT_EQ(err, "error: the executable would overwrite hello; choose "
                 "another name with -o\n");
}

TEST_F(CliTest, Run_Rejects_Build_Options) {
  auto path = writeSource("hello.swa", "dialect:english;");

  std::string out, err;
  EXPECT_EQ(run({"run", path, "-o", "x"}, out, err), 1);
  EXPECT_EQ(err, "Unknown option: -o\n" + USAGE);
}

TEST_F(CliTest, Run_With_Local_Modules) {
  writeSource("geometry.swa", R"(
    dialect:english;
    func area(w int, h int) int {
      return scale(w) * h;
    }
    func scale(x int) int {
      return shapes::unit() * x;
    }
    test "ignored" {
      assert_equal 1, 2;
    }
  )");
  writeSource("shapes.swa", R"(
    dialect:english;
    func unit() int {
      return 1;
    }
  )");
  auto path = writeSource("main.swa", R"(
    dialect:english;
    func area() int {
      return 0;
    }
    start() int {
      print(geometry::area(3, 4), area());
      return 0;
    }
  )");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 0) << out;
  EXPECT_EQ(out, "12 0");
}

TEST_F(CliTest, Globals_With_The_Same_Name) {
  writeSource("box.swa", R"(
    dialect:english;
    let LIMIT int := 100;
    func limit() int {
      return LIMIT;
    }
  )");
  auto path = writeSource("main.swa", R"(
    dialect:english;
    let LIMIT int := 3;
    start() int {
      LIMIT := 5;
      print(LIMIT, box::limit(), box::LIMIT);
      return 0;
    }
  )");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 0) << out;
  EXPECT_EQ(out, "5 100 100");
}

TEST_F(CliTest, Globals_With_The_Same_Name_And_Other_Types) {
  writeSource("box.swa", R"(
    dialect:english;
    let LIMIT int := 100;
    func limit() int {
      return LIMIT;
    }
  )");
  auto path = writeSource("main.swa", R"(
    dialect:english;
    let LIMIT string := "abc";
    start() int {
      print(LIMIT, box::limit());
      return 0;
    }
  )");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 0) << out;
  EXPECT_EQ(out, "abc 100");
}

TEST_F(CliTest, Global_Of_A_Module_Changed_From_Another_File) {
  writeSource("box.swa", R"(
    dialect:english;
    let LIMIT int := 100;
    func limit() int {
      return LIMIT;
    }
    let sizes [3]int := [1, 2, 3];
  )");
  auto path = writeSource("main.swa", R"(
    dialect:english;
    start() int {
      box::LIMIT := 7;
      box::sizes[1] := box::LIMIT;
      let address *int := &box::LIMIT;
      print(box::limit(), box::sizes, size(box::sizes));
      return 0;
    }
  )");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 0) << out;
  EXPECT_EQ(out, "7 [1, 7, 3] 3");
}

TEST_F(CliTest, Global_Of_A_Module_Hidden_By_Local_Names) {
  writeSource("box.swa", R"(
    dialect:english;
    let LIMIT int := 100;
    func limit() int {
      return LIMIT;
    }
    func parameter(LIMIT int) int {
      return LIMIT;
    }
    func local() int {
      let LIMIT int := 2;
      return LIMIT;
    }
    func inner() int {
      let total int := 0;
      if true {
        let LIMIT int := 3;
        total := LIMIT;
      }
      return total + LIMIT;
    }
  )");
  auto path = writeSource("main.swa", R"(
    dialect:english;
    start() int {
      print(box::parameter(1), box::local(), box::inner(), box::limit());
      return 0;
    }
  )");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 0) << out;
  EXPECT_EQ(out, "1 2 103 100");
}

TEST_F(CliTest, Global_Of_A_Module_Used_By_Another_Module) {
  writeSource("box.swa", R"(
    dialect:english;
    let LIMIT int := 100;
    func limit() int {
      return LIMIT;
    }
  )");
  writeSource("shelf.swa", R"(
    dialect:english;
    let LIMIT int := 10;
    func total() int {
      return LIMIT + box::LIMIT;
    }
  )");
  auto path = writeSource("main.swa", R"(
    dialect:english;
    let LIMIT int := 3;
    start() int {
      print(LIMIT, shelf::total(), box::limit());
      return 0;
    }
  )");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 0) << out;
  EXPECT_EQ(out, "3 110 100");
}

TEST_F(CliTest, Global_Of_A_Module_Used_In_Test_Block) {
  writeSource("box.swa", R"(
    dialect:english;
    let LIMIT int := 100;
    func limit() int {
      return LIMIT;
    }
  )");
  auto path = writeSource("main.swa", R"(
    dialect:english;
    let LIMIT int := 3;
    test "limits" {
      assert_equal LIMIT, 3;
      assert_equal box::LIMIT, 100;
    }
  )");

  std::string out, err;
  EXPECT_EQ(run({"test", path}, out, err), 0) << out;
  EXPECT_EQ(out,
            "[RUN] swa_test_limits\n  -> \x1B[32m[PASS]\x1B[0m\n");
}

TEST_F(CliTest, Error_Global_Of_A_Module_Without_Its_Name) {
  writeSource("box.swa", R"(
    dialect:english;
    let LIMIT int := 100;
    func limit() int {
      return LIMIT;
    }
  )");
  auto path = writeSource("main.swa", R"(
    dialect:english;
    start() int {
      print(box::limit(), LIMIT);
      return 0;
    }
  )");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 1);
  EXPECT_NE(out.find("LIMIT does not exist"), std::string::npos) << out;
  EXPECT_NE(out.find("main.swa:4:27"), std::string::npos) << out;
}

TEST_F(CliTest, Error_Global_Of_The_Program_Used_In_A_Module) {
  writeSource("reader.swa", R"(
    dialect:english;
    func read() int {
      return LIMIT;
    }
  )");
  auto path = writeSource("main.swa", R"(
    dialect:english;
    let LIMIT int := 3;
    start() int {
      print(reader::read());
      return 0;
    }
  )");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 1);
  EXPECT_NE(out.find("LIMIT does not exist"), std::string::npos) << out;
  EXPECT_NE(out.find("reader.swa:4:14"), std::string::npos) << out;
}

TEST_F(CliTest, Constant_Of_A_Module) {
  writeSource("box.swa", R"(
    dialect:english;
    const LIMIT int := BASE * 10;
    const BASE int := 10;
    func limit() int {
      return LIMIT;
    }
  )");
  auto path = writeSource("main.swa", R"(
    dialect:english;
    const LIMIT int := 3;
    const TOTAL int := LIMIT + box::LIMIT;
    start() int {
      print(LIMIT, box::limit(), box::LIMIT, TOTAL);
      return 0;
    }
  )");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 0) << out;
  EXPECT_EQ(out, "3 100 100 103");
}

TEST_F(CliTest, Error_Constant_Of_A_Module_Changed) {
  writeSource("box.swa", R"(
    dialect:english;
    const LIMIT int := BASE * 10;
    const BASE int := 10;
    func limit() int {
      return LIMIT;
    }
  )");
  auto path = writeSource("main.swa", R"(
    dialect:english;
    start() int {
      box::LIMIT := 5;
      return 0;
    }
  )");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 1);
  EXPECT_NE(out.find("box::LIMIT is a constant"), std::string::npos) << out;
  EXPECT_NE(out.find("main.swa:4:7"), std::string::npos) << out;
}

TEST_F(CliTest, Constants_In_A_Debug_Build) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    const LIMIT int := 100;
    const COLORS [2]int := [LIMIT, 2];
    start() int {
      const NAME string := "Awa";
      print(LIMIT, COLORS, NAME);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "100 [100, 2] Awa");
}

TEST_F(CliTest, Constants_In_A_Release_Build) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    const LIMIT int := 100;
    const COLORS [2]int := [LIMIT, 2];
    start() int {
      const NAME string := "Awa";
      print(LIMIT, COLORS, NAME);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--release"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "100 [100, 2] Awa");
}

TEST_F(CliTest, Local_Module_Is_Found_Before_Std) {
  writeSource("math.swa", R"(
    dialect:english;
    func sqrt(x float) float {
      return 42.0;
    }
  )");
  auto path = writeSource("main.swa", R"(
    dialect:english;
    start() int {
      print(math::sqrt(4.0));
      return 0;
    }
  )");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 0) << out;
  EXPECT_EQ(out, "42.0");
}

TEST_F(CliTest, Build_With_Std_Module) {
  auto path = writeSource("root.swa", R"(
    dialect:english;
    start() int {
      print_f("%f", math::sqrt(9.0));
      return 0;
    }
  )");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("test \"$(./root)\" = 3.000000")), 0);
}

TEST_F(CliTest, Build_With_Std_Io_Reads_Input) {
  auto path = writeSource("shout.swa", R"(
    dialect:english;
    func shout() {
      let c int := io::read_char();
      if c != -1 {
        io::print_char(c - 32);
        shout();
      }
    }
    start() int {
      shout();
      return 0;
    }
  )");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("test \"$(printf abc | ./shout)\" = ABC")),
            0);
}

TEST_F(CliTest, Build_With_Std_Sqlite) {
  auto path = writeSource("notes.swa", R"swa(
    dialect:english;
    start() int {
      let db *byte, err error := sqlite::open("notes.db");
      if err != zero {
        print(err);
      }
      if sqlite::exec(db, "create table if not exists notes(body text)") != zero {
        return 1;
      }
      if sqlite::exec(db, "insert into notes values ('hi')") != zero {
        return 1;
      }
      let query *byte, err error := sqlite::prepare(db, "select count(*) from notes");
      if err != zero {
        print(err);
      }
      let found bool, err error := sqlite::step(query);
      if err != zero {
        print(err);
      }
      print(sqlite::column_int(query, 0));
      sqlite::finalize(query);
      if sqlite::close(db) != zero {
        return 1;
      }
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(
                std::system("./notes > /dev/null && test \"$(./notes)\" = 2")),
            0);
}

TEST_F(CliTest, Sqlite_Example) {
  std::string out, err;
  EXPECT_EQ(
      run({"run", std::string(SWA_SOURCE_DIR) + "/examples/sqlite/friends.swa"},
          out, err),
      0)
      << err;
  EXPECT_EQ(out, "create table: no error\n"
                 "first Awa:    no error\n"
                 "second Awa:   UNIQUE constraint failed: friends.name\n"
                 "friends in the table: 1\n");
}

TEST_F(CliTest, Slice_Of_Structs_Example) {
  std::string out, err;
  EXPECT_EQ(
      run({"run", std::string(SWA_SOURCE_DIR) + "/examples/structs/people.swa"},
          out, err),
      0)
      << err;
  EXPECT_EQ(out, "Awa is 36\n"
                 "Moussa is 52\n"
                 "Fatou is 29\n"
                 "Moussa is the oldest\n"
                 "after release: the list is empty\n");
}

TEST_F(CliTest, Slice_Of_Structs_Example_Tests) {
  std::string out, err;
  EXPECT_EQ(run({"test", std::string(SWA_SOURCE_DIR) +
                             "/examples/structs/people.swa"},
                out, err),
            0)
      << err;
  EXPECT_EQ(out, "[RUN] swa_test_add\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_add_many_people\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_release\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_oldest\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_oldest_of_an_empty_list\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n");
}

TEST_F(CliTest, Postgres_Example_Tests) {
  std::string out, err;
  EXPECT_EQ(run({"test", std::string(SWA_SOURCE_DIR) +
                             "/examples/postgres/postgres.swa"},
                out, err),
            0)
      << out;
}

TEST_F(CliTest, Postgres_Example_Is_Not_In_Std) {
  auto path = writeSource("pg.swa", R"swa(
    dialect:english;
    start() int {
      postgres::connect("");
      return 0;
    }
  )swa");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 1);
  EXPECT_NE(out.find("unknown module 'postgres'"), std::string::npos) << out;
}

TEST_F(CliTest, Postgres_Example_Connection_Failure) {
  copyPostgresExample();
  auto path = writeSource("pg.swa", R"swa(
    dialect:english;
    start() int {
      let conn *byte, err error := postgres::connect("host=/nonexistent port=1");
      print(err);
      let result *byte, err error := postgres::query(conn, "select 1");
      print_f("%d %d %d\n", conn = zero, result = zero, err = zero);
      print(postgres::exec(conn, "select 1"));
      return 0;
    }
  )swa");

  std::string out, err;
  ASSERT_EQ(run({"run", path}, out, err), 0) << out;
  EXPECT_EQ(out.find("connection to server on socket "
                     "\"/nonexistent/.s.PGSQL.1\" failed"),
            0)
      << out;
  EXPECT_NE(out.find("1 1 0\nconnection pointer is NULL\n"), std::string::npos)
      << out;
}

TEST_F(CliTest, Postgres_Example_Round_Trip) {
  const char *conninfo = std::getenv("SWA_TEST_POSTGRES");
  if (conninfo == nullptr) {
    GTEST_SKIP() << "set SWA_TEST_POSTGRES to a connection string";
  }

  copyPostgresExample();
  auto path = writeSource("pg.swa", R"swa(
    dialect:english;
    start() int {
      let conn *byte, err error := postgres::connect(")swa" +
                                        std::string(conninfo) + R"swa(");
      postgres::exec(conn, "set client_min_messages = warning");
      postgres::exec(conn, "drop table if exists swa_test_people");
      postgres::exec(conn, "create table swa_test_people(name text, age int)");
      let ada [2]string := ["ada", "36"];
      postgres::exec_params(conn, "insert into swa_test_people values ($1, $2)", 2, ada);
      let bob [1]string := ["bob'); drop table swa_test_people; --"];
      postgres::exec_params(conn, "insert into swa_test_people(name) values ($1)", 1, bob);

      let result *byte, err error := postgres::query(conn, "select name, age from swa_test_people order by name");
      print_f("%d %d %s\n", postgres::rows(result), postgres::columns(result),
              postgres::column_name(result, 1));
      let row int := 0;
      while row < postgres::rows(result) {
        print_f("%s %s %d\n", postgres::value(result, row, 0),
                postgres::value(result, row, 1), postgres::is_null(result, row, 1));
        row := row + 1;
      }
      postgres::clear(result);

      let minimum [1]string := ["30"];
      let older *byte, err error := postgres::query_params(conn, "select name from swa_test_people where age > $1", 1, minimum);
      print_f("%d %s\n", postgres::rows(older), postgres::value(older, 0, 0));
      postgres::clear(older);

      let nothing *byte, err error := postgres::query(conn, "select nope");
      print_f("%d\n", nothing = zero);
      print(err);
      postgres::exec(conn, "drop table swa_test_people");
      postgres::close(conn);
      return 0;
    }
  )swa");

  std::string out, err;
  ASSERT_EQ(run({"run", path}, out, err), 0) << out;
  std::string expected = "2 2 age\nada 36 0\nbob'); drop table "
                         "swa_test_people; --  1\n1 ada\n1\nERROR";
  EXPECT_EQ(out.substr(0, expected.size()), expected) << out;
  EXPECT_NE(out.find("column \"nope\" does not exist"), std::string::npos)
      << out;
}

TEST_F(CliTest, Build_Postgres_Example) {
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(
      run({"build", std::string(SWA_SOURCE_DIR) + "/examples/postgres/main.swa",
           "-o", "pg_example"},
          out, err),
      0)
      << out;
  EXPECT_EQ(
      WEXITSTATUS(std::system("PGHOST=/nonexistent ./pg_example > /dev/null")),
      1);
}

TEST_F(CliTest, Build_Emits_Debug_Info) {
  auto path = writeSource("debugged.swa", R"swa(
    dialect:english;
    struct Point {
      x int,
    }
    let limit int := 42;
    func helper(count int) int {
      let total int := count + limit;
      return total;
    }
    start() int {
      let numbers [3]int := [1, 2, 3];
      let p Point;
      print(helper(numbers[0]), math::sqrt(4.0));
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "--emit-llvm"}, out, err), 0) << out;
  std::ifstream file("debugged.ll");
  std::string ir((std::istreambuf_iterator<char>(file)),
                 std::istreambuf_iterator<char>());

  for (const std::string expected : {
           "!DICompileUnit(language: DW_LANG_C",
           "!DIFile(filename: \"debugged.swa\"",
           "!DIFile(filename: \"math.swa\"",
           "!DISubprogram(name: \"helper\"",
           "!DISubprogram(name: \"math::sqrt\"",
           "!DILocalVariable(name: \"count\", arg: 1",
           "!DILocalVariable(name: \"total\"",
           "!DILocalVariable(name: \"numbers\"",
           "!DIGlobalVariable(name: \"limit\"",
           "!DIBasicType(name: \"int\", size: 32, encoding: DW_ATE_signed)",
           "!DICompositeType(tag: DW_TAG_array_type",
           "!DICompositeType(tag: DW_TAG_structure_type, name: \"Point\"",
           "!DIDerivedType(tag: DW_TAG_member, name: \"x\"",
           "!DILocation(line: 15,",
       }) {
    EXPECT_NE(ir.find(expected), std::string::npos) << expected;
  }
  EXPECT_NE(ir.find("call i32 @helper"), std::string::npos);
  EXPECT_NE(ir.find("\"frame-pointer\"=\"all\""), std::string::npos);
}

TEST_F(CliTest, Any_In_A_Release_Build) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    let price any := -2.5;
    func find(n int) any {
      if n = 0 {
        return "Awa";
      }
      return n;
    }
    start() int {
      let cost float, err0 error := price;
      let row [3]any := [find(0), find(7), cost];
      let name string, err1 error := row[0];
      let n int, err2 error := row[0];
      let f float, err3 error := row[2];
      print(row, name, err1, n, err2, f, err3, err0);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--release"}, out, err), 0)
      << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt")), 0);
  EXPECT_EQ(readFile("out.txt"),
            "[\"Awa\", 7, -2.5] Awa no error 0 the value is a string, not an "
            "int -2.5 no error no error");
}

TEST_F(CliTest, Any_From_Another_File) {
  writeSource("box.swa", R"swa(
    dialecte:french;
    variable contenu any := "vide";
    fonction lire() any {
      variable n entier, err erreur := contenu;
      si err = zero {
        retourner n;
      }
      variable texte chaine, autre erreur := contenu;
      si autre = zero {
        retourner texte;
      }
      retourner zero;
    }
    fonction garder(valeur any) {
      contenu := valeur;
    }
  )swa");
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      print(box::lire(), "");
      box::garder(36);
      let n int, err error := box::lire();
      print(n, err);
      return 0;
    }
  )swa");

  std::string out, err;
  ASSERT_EQ(run({"run", path}, out, err), 0) << out;
  EXPECT_EQ(out, "vide 36 no error");
}

TEST_F(CliTest, Build_Emits_Debug_Info_For_Any) {
  auto path = writeSource("debugged.swa", R"swa(
    dialect:english;
    start() int {
      let x any := 36;
      print(x);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "--emit-llvm"}, out, err), 0) << out;
  std::ifstream file("debugged.ll");
  std::string ir((std::istreambuf_iterator<char>(file)),
                 std::istreambuf_iterator<char>());

  EXPECT_NE(ir.find("!DILocalVariable(name: \"x\""), std::string::npos);
  EXPECT_NE(ir.find("!DICompositeType(tag: DW_TAG_structure_type, name: "
                    "\"any\""),
            std::string::npos);
}

TEST_F(CliTest, Error_Never_Checked_In_Another_File) {
  writeSource("box.swa", R"swa(
    dialect:english;
    func open(x any) int {
      let n int, err error := x;
      return n;
    }
  )swa");
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      print(box::open(1));
      return 0;
    }
  )swa");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 1);
  EXPECT_NE(out.find("The error err is never checked"), std::string::npos)
      << out;
  EXPECT_NE(out.find("box.swa:4:18"), std::string::npos) << out;
}

TEST_F(CliTest, Error_Thrown_Away_In_Another_File) {
  writeSource("box.swa", R"swa(
    dialect:english;
    func check() error {
      return error("the box is empty");
    }
    func open() {
      check();
    }
  )swa");
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      box::open();
      return 0;
    }
  )swa");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 1);
  EXPECT_NE(out.find("The error of box::check is never checked"),
            std::string::npos)
      << out;
  EXPECT_NE(out.find("box.swa:7:7"), std::string::npos) << out;
}

TEST_F(CliTest, Error_Before_The_Result_In_Another_File) {
  writeSource("box.swa", R"swa(
    dialect:english;
    func open() (error, int) {
      return zero, 1;
    }
  )swa");
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let err error, n int := box::open();
      print(n, err);
      return 0;
    }
  )swa");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 1);
  EXPECT_NE(out.find("The error must be the last value"), std::string::npos)
      << out;
  EXPECT_NE(out.find("box.swa:3:18"), std::string::npos) << out;
}

TEST_F(CliTest, Ints_From_Float_Too_Big_Stops) {
  auto path = writeSource("convert.swa", R"(
    dialect:english;
    start() int {
      print(ints::from_float(2147483648.0));
      return 0;
    }
  )");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path}, out, err), 0);
  EXPECT_EQ(WEXITSTATUS(std::system("./convert 2> message")), 1);
  EXPECT_EQ(readFile("message"),
            "ints::from_float: the number does not fit in an int\n");
}

TEST_F(CliTest, Ints_From_Float_Too_Small_Stops) {
  auto path = writeSource("convert.swa", R"(
    dialect:english;
    start() int {
      print(ints::from_float(-2147483904.0));
      return 0;
    }
  )");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path}, out, err), 0);
  EXPECT_EQ(WEXITSTATUS(std::system("./convert 2> message")), 1);
  EXPECT_EQ(readFile("message"),
            "ints::from_float: the number does not fit in an int\n");
}

TEST_F(CliTest, Ints_From_Not_A_Number_Stops) {
  auto path = writeSource("convert.swa", R"(
    dialect:english;
    start() int {
      print(ints::from_float(0.0 / 0.0));
      return 0;
    }
  )");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path}, out, err), 0);
  EXPECT_EQ(WEXITSTATUS(std::system("./convert 2> message")), 1);
  EXPECT_EQ(readFile("message"),
            "ints::from_float: the number does not fit in an int\n");
}

TEST_F(JITOutputTest, Lists_Add) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let row []any;
      if lists::add(&row, 36) != zero || lists::add(&row, "Awa") != zero {
        return 1;
      }
      if lists::add(&row, zero) != zero {
        return 1;
      }
      print(size(row), row[0], row[1], row[2]);
      lists::release(&row);
      print("", size(row));
      return 0;
    }
  )swa";

  assertSwaOutput(program, "3 36 Awa zero 0");
}

TEST_F(JITOutputTest, Lists_Read_A_Value) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let row []any;
      if lists::add(&row, 36) != zero {
        return 1;
      }
      let age int, err error := row[0];
      print(age, err, "");
      let name string, wrong error := row[0];
      print(name, wrong);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "36 no error  the value is an int, not a string");
}

TEST_F(JITOutputTest, Lists_Remove_Last) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let row []any;
      if lists::add(&row, true) != zero {
        return 1;
      }
      let last any, err error := lists::remove_last(&row);
      print(last, err, size(row), "");
      last, err := lists::remove_last(&row);
      print(last, err);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "true no error 0 zero the list is empty");
}

TEST_F(JITOutputTest, Lists_Resize_Adds_Zeros) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let row []any;
      if lists::add(&row, 2.5) != zero || lists::resize(&row, 3) != zero {
        return 1;
      }
      print(size(row), row[0], row[1], row[2], "");
      print(lists::resize(&row, -1), size(row));
      return 0;
    }
  )swa";

  assertSwaOutput(program, "3 2.5 zero zero the size cannot be negative 3");
}

TEST_F(JITOutputTest, Lists_Copy_Can_Grow) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let fixed [2]any := [1, "b"];
      let row []any, err error := lists::copy(fixed);
      row[0] := 'a';
      print(err, lists::add(&row, 2), "");
      let x any := row;
      print(x, fixed);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "no error no error [97, \"b\", 2] [1, \"b\"]");
}

TEST_F(JITOutputTest, Lists_In_A_List) {
  std::string program = R"swa(
    dialect:english;
    func total(value any) int {
      let n int, not_int error := value;
      if not_int = zero {
        return n;
      }
      let items []any, not_list error := value;
      if not_list != zero {
        return 0;
      }
      let sum int := 0;
      let i int := 0;
      while i < size(items) {
        sum := sum + total(items[i]);
        i := i + 1;
      }
      return sum;
    }
    start() int {
      let inner []any;
      if lists::add(&inner, 1) != zero || lists::add(&inner, 2) != zero {
        return 1;
      }
      let outer []any;
      if lists::add(&outer, inner) != zero || lists::add(&outer, 40) != zero {
        return 1;
      }
      print(outer[0], total(outer[0]));
      lists::release(&outer);
      print("", size(outer));
      return 0;
    }
  )swa";

  assertSwaOutput(program, "[1, 2] 3 0");
}

TEST_F(JITOutputTest, Lists_Copy_Every_Level) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let a []any;
      let b []any;
      let c []any;
      if lists::add(&a, 1) != zero || lists::add(&b, a) != zero {
        return 1;
      }
      if lists::add(&c, b) != zero || lists::add(&c, "Awa") != zero {
        return 1;
      }
      let other []any, err error := lists::copy(c);
      lists::release(&c);
      let x any := other;
      print(err, x);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "no error [[[1]], \"Awa\"]");
}

TEST_F(JITOutputTest, Lists_Resize_Drops_Lists) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let inner []any;
      let outer []any;
      if lists::add(&inner, 1) != zero || lists::add(&outer, 2) != zero {
        return 1;
      }
      if lists::add(&outer, inner) != zero || lists::resize(&outer, 1) != zero {
        return 1;
      }
      if lists::resize(&outer, 2) != zero {
        return 1;
      }
      let x any := outer;
      print(x);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "[2, zero]");
}

TEST_F(JITOutputTest, Error_Lists_Add_After_Storing) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let row []any;
      let x any := row;
      print(lists::add(&row, 1), x);
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: The list row was given away\n"
      "  --> swa_source:6:24\n"
      "   |\n"
      " 6 |       print(lists::add(&row, 1), x);\n"
      "   |                        \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m it was stored on line 5\n"
      "   | \x1B[1;36mhelp\x1B[0m: change row before storing it, or store a copy:\n"
      "   |     let copy []any, err error := lists::copy(row);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(JITOutputTest, Lists_From_French) {
  std::string program = R"swa(
    dialecte:french;
    demarrer() entier {
      variable ligne []any;
      si lists::add(&ligne, 36) != zero || lists::add(&ligne, "Awa") != zero {
        retourner 1;
      }
      variable x any := ligne;
      afficher(x);
      retourner 0;
    }
  )swa";

  assertSwaOutput(program, "[36, \"Awa\"]");
}

TEST_F(CliTest, Lists_Resize_Without_Memory_Keeps_The_List) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let list []any;
      if lists::add(&list, "Awa") != zero {
        return 1;
      }
      let err error := lists::resize(&list, 2147483647);
      print(err, "", size(list), list[0]);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ulimit -v 200000; ./program > out.txt")),
            0);
  EXPECT_EQ(readFile("out.txt"), "there is no memory left  1 Awa");
}

TEST_F(CliTest, Lists_Copy_Without_Memory_Returns_An_Error) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let list []any;
      if lists::resize(&list, 8000000) != zero {
        return 1;
      }
      let copy []any, err error := lists::copy(list);
      print(err, size(copy), size(list));
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ulimit -v 200000; ./program > out.txt")),
            0);
  EXPECT_EQ(readFile("out.txt"), "there is no memory left 0 8000000");
}

TEST_F(CliTest, Lists_Copy_Without_Memory_Frees_The_Inner_Copies) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let first []any;
      let second []any;
      if lists::resize(&first, 3000000) != zero {
        return 1;
      }
      if lists::resize(&second, 3000000) != zero {
        return 1;
      }
      let outer [2]any := [first, second];
      let copy []any, err error := lists::copy(outer);
      print(err, size(copy), "");
      print(lists::resize(&copy, 3000000));
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ulimit -v 160000; ./program > out.txt")),
            0);
  EXPECT_EQ(readFile("out.txt"), "there is no memory left 0 no error");
}

TEST_F(CliTest, Lists_In_A_Release_Build) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let list []any;
      let i int := 0;
      while i < 1000 {
        if lists::add(&list, i) != zero {
          return 1;
        }
        i := i + 1;
      }
      let outer []any;
      if lists::add(&outer, list) != zero {
        return 1;
      }
      let found []any, err error := outer[0];
      let last int, wrong error := found[999];
      print(size(found), err, last, wrong);
      lists::release(&outer);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--release"}, out, err), 0)
      << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "1000 no error 999 no error");
}

TEST_F(JITOutputTest, Lists_Copy_Value) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let inner []any;
      let a []any;
      let b []any;
      if lists::add(&inner, 5) != zero || lists::add(&a, inner) != zero {
        return 1;
      }
      let copy any, err error := lists::copy_value(a[0]);
      if err != zero || lists::add(&b, copy) != zero {
        return 1;
      }
      lists::release(&a);
      print(b[0]);
      lists::release(&b);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "[5]");
}

TEST_F(JITOutputTest, Lists_Copy_Value_Of_Each_Type) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let row [6]any := [true, 'a', 36, 2.5, "Awa", zero];
      let i int := 0;
      while i < 6 {
        let copy any, err error := lists::copy_value(row[i]);
        print(copy, err, "");
        i := i + 1;
      }
      return 0;
    }
  )swa";

  assertSwaOutput(program, "true no error 97 no error 36 no error 2.5 no error Awa no error zero no error ");
}

TEST_F(JITOutputTest, Lists_Release_Value) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let row []any;
      if lists::add(&row, 1) != zero {
        return 1;
      }
      let x any := row;
      print(x, "");
      lists::release_value(&x);
      print(x);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "[1] zero");
}

TEST_F(JITOutputTest, Lists_Release_Removed_Value) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let inner []any;
      let row []any;
      if lists::add(&inner, 1) != zero || lists::add(&row, inner) != zero {
        return 1;
      }
      let last any, err error := lists::remove_last(&row);
      print(last, err, size(row), "");
      lists::release_value(&last);
      print(last);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "[1] no error 0 zero");
}

TEST_F(JITOutputTest, Lists_Swap) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let row []any;
      if lists::add(&row, 1) != zero || lists::add(&row, "Awa") != zero {
        return 1;
      }
      print(lists::swap(row, 0, 1), row[0], row[1], "");
      print(lists::swap(row, 0, 0), row[0], "");
      print(lists::swap(row, -1, 0), lists::swap(row, 0, 2));
      return 0;
    }
  )swa";

  assertSwaOutput(program, "no error Awa 1 no error Awa there is no value at this position there is no value at this position");
}

TEST_F(JITOutputTest, Error_Lists_Same_Value_In_Two_Lists) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let a []any;
      let b []any;
      if lists::add(&a, 1) != zero || lists::add(&b, a[0]) != zero {
        return 1;
      }
      let x any := 2;
      if lists::add(&a, x) != zero || lists::add(&b, x) != zero {
        return 1;
      }
      return 0;
    }
  )swa";

  std::string expected_diagnostic =
      "\x1B[1;31mtype check error\x1B[0m: This value belongs to a\n"
      "  --> swa_source:6:54\n"
      "   |\n"
      " 6 |       if lists::add(&a, 1) != zero || lists::add(&b, a[0]) != zero {\n"
      "   |                                                      \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m if it holds a list, the list would have two owners\n"
      "   | \x1B[1;36mhelp\x1B[0m: read it with its type, such as:\n"
      "   |     let n int, err error := a[0];\n"
      "   |   or store a copy:\n"
      "   |     let copy any, err error := lists::copy_value(a[0]);\n"
      "\n"
      "\x1B[1;31mtype check error\x1B[0m: The value x was given away\n"
      "  --> swa_source:10:54\n"
      "   |\n"
      " 10 |       if lists::add(&a, x) != zero || lists::add(&b, x) != zero {\n"
      "   |                                                      \x1B[1;31m^\x1B[0m it was stored on line 10\n"
      "   | \x1B[1;36mhelp\x1B[0m: store a copy instead:\n"
      "   |     let copy any, err error := lists::copy_value(x);\n"
      "\n";

  assertSwaOutput(program, expected_diagnostic);
}

TEST_F(CliTest, Ints_Sum_Too_Big_Stops) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      print("before");
      print(ints::sum([2000000000, 2000000000]));
      print("after");
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "before");
  EXPECT_EQ(readFile("err.txt"),
            "ints::sum: the total is too big for an int\n");
}

TEST_F(CliTest, Ints_Sum_Too_Small_Stops) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      print("before");
      print(ints::sum([-2000000000, -2000000000]));
      print("after");
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "before");
  EXPECT_EQ(readFile("err.txt"),
            "ints::sum: the total is too small for an int\n");
}

TEST_F(CliTest, Ints_Smallest_Of_Empty_List_Stops) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      print("before");
      let nothing [0]int;
      print(ints::smallest(nothing));
      print("after");
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "before");
  EXPECT_EQ(readFile("err.txt"), "ints::smallest: the list is empty\n");
}

TEST_F(CliTest, Ints_Biggest_Of_Empty_List_Stops) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      print("before");
      let nothing [0]int;
      print(ints::biggest(nothing));
      print("after");
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "before");
  EXPECT_EQ(readFile("err.txt"), "ints::biggest: the list is empty\n");
}

TEST_F(CliTest, Ints_Limit_With_Swapped_Numbers_Stops) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      print("before");
      let colors [2]int := [1, 2];
      ints::limit(colors, 255, 0);
      print("after");
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "before");
  EXPECT_EQ(readFile("err.txt"),
            "ints::limit: the low number must come first\n");
}

TEST_F(CliTest, Floats_Sum_Too_Big_Stops) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      print("before");
      let big float := 300000000000000000000000000000000000000.0;
      print(floats::sum([big, big]));
      print("after");
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "before");
  EXPECT_EQ(readFile("err.txt"),
            "floats::sum: the total is too big or not a number\n");
}

TEST_F(CliTest, Floats_Sum_Of_Not_A_Number_Stops) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      print("before");
      let nothing float := 0.0;
      print(floats::sum([nothing / nothing, 1.0]));
      print("after");
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "before");
  EXPECT_EQ(readFile("err.txt"),
            "floats::sum: the total is too big or not a number\n");
}

TEST_F(CliTest, Floats_Smallest_Of_Empty_List_Stops) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      print("before");
      let nothing [0]float;
      print(floats::smallest(nothing));
      print("after");
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "before");
  EXPECT_EQ(readFile("err.txt"), "floats::smallest: the list is empty\n");
}

TEST_F(CliTest, Floats_Biggest_Of_Empty_List_Stops) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      print("before");
      let nothing [0]float;
      print(floats::biggest(nothing));
      print("after");
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "before");
  EXPECT_EQ(readFile("err.txt"), "floats::biggest: the list is empty\n");
}

TEST_F(CliTest, Floats_Limit_With_Swapped_Numbers_Stops) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      print("before");
      let marks [2]float := [1.0, 2.0];
      floats::limit(marks, 20.0, 0.0);
      print("after");
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "before");
  EXPECT_EQ(readFile("err.txt"),
            "floats::limit: the low number must come first\n");
}

TEST_F(CliTest, Floats_Smallest_With_Not_A_Number_First_Stops) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      print("before");
      let nothing float := 0.0;
      print(floats::smallest([nothing / nothing, 5.0]));
      print("after");
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "before");
  EXPECT_EQ(
      readFile("err.txt"),
      "floats::smallest: the list contains something that is not a number\n");
}

TEST_F(CliTest, Floats_Smallest_With_Not_A_Number_Last_Stops) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      print("before");
      let nothing float := 0.0;
      print(floats::smallest([5.0, nothing / nothing]));
      print("after");
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "before");
  EXPECT_EQ(
      readFile("err.txt"),
      "floats::smallest: the list contains something that is not a number\n");
}

TEST_F(CliTest, Floats_Biggest_With_Not_A_Number_First_Stops) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      print("before");
      let nothing float := 0.0;
      print(floats::biggest([nothing / nothing, 5.0]));
      print("after");
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "before");
  EXPECT_EQ(
      readFile("err.txt"),
      "floats::biggest: the list contains something that is not a number\n");
}

TEST_F(CliTest, Floats_Biggest_With_Not_A_Number_Last_Stops) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      print("before");
      let nothing float := 0.0;
      print(floats::biggest([5.0, nothing / nothing]));
      print("after");
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "before");
  EXPECT_EQ(
      readFile("err.txt"),
      "floats::biggest: the list contains something that is not a number\n");
}

TEST_F(CliTest, Characters_In_A_Release_Build) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let text string, err error := characters::upper_text("élan ọṣ");
      print(text, err);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--release"}, out, err), 0)
      << out;
  EXPECT_EQ(WEXITSTATUS(std::system("LC_ALL=C ./program > out.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "ÉLAN ỌṢ no error");
}

TEST_F(CliTest, Bytes_Resize_Without_Memory_Keeps_The_List) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let line []byte;
      if bytes::add(&line, 'a') != zero {
        return 1;
      }
      let err error := bytes::resize(&line, 2147483647);
      print(err, "", size(line), line[0]);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ulimit -v 200000; ./program > out.txt")),
            0);
  EXPECT_EQ(readFile("out.txt"), "there is no memory left  1 97");
}

TEST_F(CliTest, Bytes_Add_Text_Without_Memory_Keeps_The_List) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let line []byte;
      if bytes::add(&line, 'a') != zero {
        return 1;
      }
      while bytes::resize(&line, size(line) + 1000000) = zero {}
      while bytes::resize(&line, size(line) + 1000) = zero {}
      let count int := size(line);
      let err error := bytes::add_text(&line, "0123456789");
      while err = zero {
        count := count + 10;
        err := bytes::add_text(&line, "0123456789");
      }
      print(err, "", size(line) = count, line[0]);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ulimit -v 200000; ./program > out.txt")),
            0);
  EXPECT_EQ(readFile("out.txt"), "there is no memory left  true 97");
}

TEST_F(CliTest, Bytes_To_String_Without_Memory_Returns_An_Error) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let line []byte;
      if bytes::resize(&line, 120000000) != zero {
        return 1;
      }
      let i int := 0;
      while i < size(line) {
        line[i] := 'a';
        i := i + 1;
      }
      let text string, err error := bytes::to_string(line);
      print(err, "", text, size(line));
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ulimit -v 200000; ./program > out.txt")),
            0);
  EXPECT_EQ(readFile("out.txt"), "there is no memory left   120000000");
}

TEST_F(CliTest, Ints_Resize_Without_Memory_Keeps_The_List) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let list []int;
      if ints::add(&list, 7) != zero {
        return 1;
      }
      let err error := ints::resize(&list, 2147483647);
      print(err, "", size(list), list[0]);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ulimit -v 200000; ./program > out.txt")),
            0);
  EXPECT_EQ(readFile("out.txt"), "there is no memory left  1 7");
}

TEST_F(CliTest, Floats_Resize_Without_Memory_Keeps_The_List) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let list []float;
      if floats::add(&list, 7.5) != zero {
        return 1;
      }
      let err error := floats::resize(&list, 2147483647);
      print(err, "", size(list), list[0]);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ulimit -v 200000; ./program > out.txt")),
            0);
  EXPECT_EQ(readFile("out.txt"), "there is no memory left  1 7.5");
}

TEST_F(CliTest, String_Lists_Resize_Without_Memory_Keeps_The_List) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let list []string;
      if string_lists::add(&list, "Awa") != zero {
        return 1;
      }
      let err error := string_lists::resize(&list, 2147483647);
      print(err, "", size(list), list[0]);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ulimit -v 200000; ./program > out.txt")),
            0);
  EXPECT_EQ(readFile("out.txt"), "there is no memory left  1 Awa");
}

TEST_F(CliTest, Ints_Add_Without_Memory_Keeps_The_List) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let list []int;
      if ints::add(&list, 7) != zero {
        return 1;
      }
      while ints::resize(&list, size(list) + 1000000) = zero {}
      while ints::resize(&list, size(list) + 1000) = zero {}
      let count int := size(list);
      let err error := ints::add(&list, 1);
      while err = zero {
        count := count + 1;
        err := ints::add(&list, 1);
      }
      print(err, "", size(list) = count, list[0]);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ulimit -v 200000; ./program > out.txt")),
            0);
  EXPECT_EQ(readFile("out.txt"), "there is no memory left  true 7");
}

TEST_F(CliTest, Ints_Copy_Without_Memory_Returns_An_Error) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let list []int;
      if ints::resize(&list, 30000000) != zero {
        return 1;
      }
      let other []int, err error := ints::copy(list);
      print(err, "", size(list), size(other));
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ulimit -v 200000; ./program > out.txt")),
            0);
  EXPECT_EQ(readFile("out.txt"), "there is no memory left  30000000 0");
}

TEST_F(CliTest, Strings_Letter_After_The_End_Stops) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      print("before");
      print(strings::code(strings::letter("Awa", 3)));
      print("after");
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "before");
  EXPECT_EQ(readFile("err.txt"),
            "strings::letter: the index is outside the string\n");
}

TEST_F(CliTest, Strings_Code_Too_Big_Stops) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      print("before");
      print(strings::code(strings::from_code(256)));
      print("after");
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "before");
  EXPECT_EQ(readFile("err.txt"),
            "strings::from_code: a byte goes from 0 to 255\n");
}

TEST_F(CliTest, Floats_Limit_With_Not_A_Number_Stops) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      print("before");
      let nothing float := 0.0;
      let marks [2]float := [5.0, nothing / nothing];
      floats::limit(marks, 0.0, 20.0);
      print("after");
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "before");
  EXPECT_EQ(
      readFile("err.txt"),
      "floats::limit: the list contains something that is not a number\n");
}

TEST_F(CliTest, French_Program_With_Start_In_An_English_Module) {
  writeSource("extra.swa", R"(dialect:english; start() int { return 0; })");
  writeSource("main.swa", R"swa(
    dialecte:french;
    demarrer() entier {
      retourner extra::f();
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  EXPECT_EQ(run({"run", "examples/main.swa"}, out, err), 1);
  EXPECT_EQ(out,
            "\x1B[1;31merreur\x1B[0m: un module ne peut pas définir demarrer\n"
            "  --> examples/extra.swa:1:18\n"
            "   |\n"
            " 1 | dialect:english; start() int { return 0; }\n"
            "   |                  "
            "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
            "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
            "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m"
            "\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m seul le fichier du programme "
            "contient demarrer\n"
            "\n");
}

TEST_F(CliTest, Global_Array_Of_Strings_In_A_Module) {
  writeSource("days.swa", R"swa(
    dialect:english;
    let names [2]string := ["Monday", "Tuesday"];
    func name(i int) string {
      return names[i];
    }
  )swa");
  writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      print(days::name(1));
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", "examples/program.swa", "-o", "program", "--release"},
                out, err),
            0)
      << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "Tuesday");
}

TEST_F(CliTest, Io_Die) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      print("before");
      io::die("no more fruit");
      print("after");
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "before");
  EXPECT_EQ(readFile("err.txt"), "no more fruit\n");
}

TEST_F(CliTest, Assert_Error_Shows_The_Message) {
  auto path = writeSource("checks.swa", R"swa(
    dialect:english;
    test "no error" {
      assert_equal error("no file"), zero;
    }
  )swa");

  std::string out, err;
  EXPECT_NE(run({"test", path}, out, err), 0);
  EXPECT_NE(out.find("Expected no error, but got no file"), std::string::npos)
      << out;
}

TEST_F(CliTest, Multiple_Returns_From_Module) {
  writeSource("sharing.swa", R"swa(
    dialect:english;
    func half(n int) (int, error) {
      if n = 0 {
        return 0, error("nothing to share");
      }
      return n / 2, zero;
    }
  )swa");
  auto path = writeSource("main.swa", R"swa(
    dialect:english;
    start() int {
      let part int, err error := sharing::half(8);
      print(part, err);
      part, err := sharing::half(0);
      print(part, err);
      return 0;
    }
  )swa");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 0) << out << err;
  EXPECT_EQ(out, "4 no error0 nothing to share");
}

TEST_F(CliTest, Huge_Array_Result_In_A_Test) {
  auto path = writeSource("huge.swa", R"swa(
    dialect:english;
    func made(value int) [3000000]int {
      let numbers [3000000]int;
      numbers[5] := value;
      return numbers;
    }
    test "huge" {
      assert_equal made(4)[5], 4;
    }
  )swa");

  std::string out, err;
  EXPECT_EQ(run({"test", path}, out, err), 0) << out << err;
  EXPECT_NE(out.find("[PASS]"), std::string::npos) << out;
}

TEST_F(CliTest, Program_Arguments_Are_A_Slice) {
  auto path = writeSource("arguments.swa", R"swa(
    dialect:english;
    start(argc int, argv []string) int {
      print(size(argv), argv[1]);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "arguments"}, out, err), 0) << out;
  ASSERT_EQ(std::system("./arguments hello > output.txt"), 0);
  std::ifstream file("output.txt");
  std::string line;
  std::getline(file, line);
  EXPECT_EQ(line, "2 hello");
}

TEST_F(CliTest, Release_Build_Has_No_Debug_Info) {
  auto path = writeSource("released.swa", R"swa(
    dialect:english;
    start() int {
      print(1);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "--release", "--emit-llvm"}, out, err), 0)
      << out;
  std::ifstream file("released.ll");
  std::string ir((std::istreambuf_iterator<char>(file)),
                 std::istreambuf_iterator<char>());
  EXPECT_NE(ir.find("define i32 @main"), std::string::npos) << ir;
  EXPECT_EQ(ir.find("DICompileUnit"), std::string::npos) << ir;
  EXPECT_EQ(WEXITSTATUS(std::system("./released > /dev/null")), 0);
}

TEST_F(CliTest, Release_Build_Vectorizes_Loops) {
#if !defined(__x86_64__)
  GTEST_SKIP() << "checks for an x86-64 instruction";
#endif
  if (std::system("command -v objdump > /dev/null 2>&1") != 0) {
    GTEST_SKIP() << "objdump is not installed";
  }

  std::string values = "1";
  for (int i = 1; i < 64; ++i) {
    values += ", 1";
  }
  auto path = writeSource("loop.swa", R"swa(
    dialect:english;
    func total(values [64]int) int {
      let sum int := 0;
      let i int := 0;
      while i < 64 {
        sum := sum + values[i];
        i := i + 1;
      }
      return sum;
    }
    start() int {
      let values [64]int := [)swa" + values +
                                          R"swa(];
      return total(values);
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "debug"}, out, err), 0) << out;
  ASSERT_EQ(run({"build", path, "-o", "release", "--release"}, out, err), 0)
      << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./debug")), 64);
  EXPECT_EQ(WEXITSTATUS(std::system("./release")), 64);
  EXPECT_NE(std::system("objdump -d debug | grep -q paddd"), 0);
  EXPECT_EQ(std::system("objdump -d release | grep -q paddd"), 0);
}

TEST_F(CliTest, Release_Build_Multiplies_Arrays_In_One_Instruction) {
#if !defined(__x86_64__)
  GTEST_SKIP() << "checks for an x86-64 instruction";
#endif
  if (std::system("command -v objdump > /dev/null 2>&1") != 0) {
    GTEST_SKIP() << "objdump is not installed";
  }

  auto path = writeSource("wide.swa", R"swa(
    dialect:english;
    let a [8]int := [1, 2, 3, 4, 5, 6, 7, 8];
    let b [8]int := [8, 7, 6, 5, 4, 3, 2, 1];
    start() int {
      a := a * b;
      return a[7];
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "wide", "--release"}, out, err), 0)
      << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./wide")), 8);
  EXPECT_EQ(std::system("objdump -d wide | grep -q pmulld"), 0);
}

TEST_F(CliTest, Debug_Build_Works_In_Gdb) {
  if (std::system("command -v gdb > /dev/null 2>&1") != 0) {
    GTEST_SKIP() << "gdb is not installed";
  }

  auto path = writeSource("stepped.swa", R"swa(
    dialect:english;
    struct Point {
      x int,
      y float,
    }
    let limit int := 42;
    func helper(count int, scale float) int {
      let total int := 0;
      let i int := 0;
      while i < count {
        total := total + i;
        i := i + 1;
      }
      return total;
    }
    start() int {
      let numbers [3]int := [7, 8, 9];
      let p Point;
      let name string := "swa";
      print(helper(3, 2.5));
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path}, out, err), 0) << out;
  std::system("gdb -q -batch -nx -ex 'break stepped.swa:15' -ex run "
              "-ex bt -ex 'print total' -ex 'print limit' -ex finish "
              "-ex 'print numbers' -ex 'print p' -ex 'print name' "
              "./stepped > gdb.txt 2>&1");
  std::ifstream file("gdb.txt");
  std::string session((std::istreambuf_iterator<char>(file)),
                      std::istreambuf_iterator<char>());

  for (const std::string expected : {
           "helper (count=3, scale=2.5) at stepped.swa:15",
           "in main () at stepped.swa:21",
           "$1 = 3",
           "$2 = 42",
           "{7, 8, 9}",
           "{x = 0, y = 0}",
           "\"swa\"",
       }) {
    EXPECT_NE(session.find(expected), std::string::npos) << expected << "\n"
                                                         << session;
  }
}

TEST_F(CliTest, Error_In_Module_Shows_Module_Path) {
  writeSource("broken.swa", R"(
    dialect:english;
    func f() int {
      let x int := "no";
      return 0;
    }
  )");
  auto path = writeSource("main.swa", R"(
    dialect:english;
    start() int {
      return broken::f();
    }
  )");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 1);
  auto modulePath = (dir / "examples" / "broken.swa").string();
  EXPECT_NE(out.find("  --> " + modulePath + ":4:20\n"), std::string::npos)
      << out;
  EXPECT_NE(out.find(" 4 |       let x int := \"no\";\n"), std::string::npos)
      << out;
}

TEST_F(CliTest, Modules_In_Different_Dialects) {
  writeSource("geometry.swa", R"(
    dialect:english;
    func area(w int, h int) int {
      return w * h;
    }
  )");
  auto path = writeSource("main.swa", R"(
    làkk:wolof;
    tàmbali() lëmm {
      wone(geometry::area(3, 4), math::sqrt(4.0));
      delloo 0;
    }
  )");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 0) << out;
  EXPECT_EQ(out, "12 2.0");
}

TEST_F(CliTest, Unknown_Dialect_In_Module_Shows_Module_Path) {
  writeSource("broken.swa", "dialect:klingon;");
  auto path = writeSource("main.swa", R"(
    dialect:english;
    start() int {
      return broken::f();
    }
  )");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 1);
  auto modulePath = (dir / "examples" / "broken.swa").string();
  EXPECT_NE(
      out.find("unknown dialect 'klingon'\n  --> " + modulePath + ":1:9\n"),
      std::string::npos)
      << out;
}

TEST_F(CliTest, Module_Cannot_Define_Start) {
  writeSource("other.swa", R"(
    dialect:english;
    start() int {
      return 0;
    }
  )");
  auto path = writeSource("main.swa", R"(
    dialect:english;
    start() int {
      return other::f();
    }
  )");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 1);
  EXPECT_NE(out.find("a module cannot define start"), std::string::npos) << out;
}

TEST_F(CliTest, Build_Links_Dep_Library) {
  auto path = writeSource("root.swa", R"(
    dialect:english;
    dep "m" {
      func sqrtf(x float) float;
    }
    start() int {
      print_f("%f", sqrtf(9.0));
      return 0;
    }
  )");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path}, out, err), 0);
  EXPECT_EQ(WEXITSTATUS(std::system("test \"$(./root)\" = 3.000000")), 0);
}

TEST_F(CliTest, Build_With_Missing_Dep_Library) {
  auto path = writeSource("nolib.swa", R"(
    dialect:english;
    dep "no_such_library" {
      func abs(x int) int;
    }
    start() int {
      return abs(0);
    }
  )");
  std::filesystem::current_path(dir);

  std::string out, err;
  EXPECT_EQ(run({"build", path}, out, err), 1);
  EXPECT_FALSE(std::filesystem::exists(dir / "nolib"));
}

TEST_F(CliTest, Run_And_Test_With_Local_Dep_Library) {
  buildTripleLibrary();
  auto path = writeSource("local.swa", R"(
    dialect:english;
    dep "./vendor/triple" {
      func triple(x int) int;
    }
    start() int {
      print(triple(14));
      return 0;
    }
    test "triple" {
      assert_equal triple(2), 6;
    }
  )");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 0);
  EXPECT_EQ(out, "42");
  EXPECT_EQ(err, "");
  EXPECT_EQ(run({"test", path}, out, err), 0);
}

TEST_F(CliTest, Build_With_Local_Dep_Library_Can_Be_Moved) {
  buildTripleLibrary();
  auto path = writeSource("local.swa", R"(
    dialect:english;
    dep "./vendor/triple" {
      func triple(x int) int;
    }
    start() int {
      return triple(14);
    }
  )");
  std::filesystem::current_path(dir);
  std::filesystem::create_directories(dir / "examples" / "bin");

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "examples/bin/local"}, out, err), 0);
  EXPECT_EQ(WEXITSTATUS(std::system("examples/bin/local")), 42);

  std::filesystem::rename(dir / "examples", dir / "moved");
  EXPECT_EQ(WEXITSTATUS(std::system("moved/bin/local")), 42);
}

TEST_F(CliTest, Local_Dep_Library_Is_Relative_To_Its_Module) {
  buildTripleLibrary();
  std::filesystem::create_directories(dir / "other");
  std::filesystem::current_path(dir / "other");
  writeSource("maths.swa", R"(
    dialect:english;
    dep "vendor/triple" {
      func triple(x int) int;
    }
    func nine(x int) int {
      return triple(triple(x));
    }
  )");
  writeSource("main.swa", R"(
    dialect:english;
    start() int {
      print(maths::nine(2));
      return 0;
    }
  )");

  std::string out, err;
  EXPECT_EQ(run({"run", "../examples/main.swa"}, out, err), 0);
  EXPECT_EQ(out, "18");
}

TEST_F(CliTest, Missing_Local_Dep_Library) {
  writeSource("missing.swa", R"(dialect:english;
dep "./vendor/nothing" {
  func triple(x int) int;
}
start() int {
  return 0;
}
)");
  std::filesystem::current_path(dir / "examples");

  std::string out, err;
  EXPECT_EQ(run({"run", "missing.swa"}, out, err), 1);
  EXPECT_EQ(
      out,
      "\x1B[1;31merror\x1B[0m: cannot find the library './vendor/nothing'\n"
      "  --> missing.swa:2:5\n"
      "   |\n"
      " 2 | dep \"./vendor/nothing\" {\n"
      "   |     " +
          underline(18) +
          " there is no vendor/libnothing.so\n"
          "   | \x1B[1;36mhelp\x1B[0m: a shared library is needed, a .a file does not work\n"
          "\n");
}

TEST_F(CliTest, Missing_Local_Dep_Library_In_French) {
  writeSource("missing.swa", R"(dialecte:french;
dep "./vendor/nothing" {
}
)");
  std::filesystem::current_path(dir / "examples");

  std::string out, err;
  EXPECT_EQ(run({"run", "missing.swa"}, out, err), 1);
  EXPECT_EQ(
      out,
      "\x1B[1;31merreur\x1B[0m: bibliothèque introuvable './vendor/nothing'\n"
      "  --> missing.swa:2:5\n"
      "   |\n"
      " 2 | dep \"./vendor/nothing\" {\n"
      "   |     " +
          underline(18) +
          " vendor/libnothing.so n'existe pas\n"
          "   | \x1B[1;36maide\x1B[0m: il faut une bibliothèque partagée, un fichier .a ne convient pas\n"
          "\n");
}

TEST_F(CliTest, Local_Dep_Library_That_Cannot_Be_Loaded) {
  std::filesystem::create_directories(dir / "examples" / "vendor");
  std::ofstream(dir / "examples" / "vendor" / "libbroken.so") << "not a library";
  auto path = writeSource("broken.swa", R"(
    dialect:english;
    dep "./vendor/broken" {
      func triple(x int) int;
    }
    start() int {
      return 0;
    }
  )");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 1);
  EXPECT_EQ(err.find("error: cannot load the library "), 0u) << err;
}

TEST_F(CliTest, Run_With_Missing_C_Function) {
  auto path = writeSource("missing.swa", R"(
    dialect:english;
    dep "c" {
      func no_such_function(x int) int;
    }
    start() int {
      return no_such_function(1);
    }
  )");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 1);
  EXPECT_EQ(err, "error: cannot find C function 'no_such_function' from dep "
                 "\"c\"\n");
}

TEST_F(CliTest, Diagnostic_Shows_File_Path) {
  auto path = writeSource("bad.swa", R"(
    dialect:english;
    start() int {
      let x int := "no";
      return 0;
    }
  )");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 1);
  EXPECT_NE(out.find("  --> " + path + ":4:20\n"), std::string::npos) << out;
}

TEST_F(CliTest, Missing_File) {
  std::string out, err;
  EXPECT_EQ(run({"run", "missing.swa"}, out, err), 1);
  EXPECT_EQ(err, "error: cannot read missing.swa\n");
}

TEST_F(CliTest, Directory_Instead_Of_File) {
  std::string out, err;
  EXPECT_EQ(run({"run", dir.string()}, out, err), 1);
  EXPECT_EQ(err, "error: cannot read " + dir.string() + "\n");
}

TEST_F(CliTest, Missing_File_Argument) {
  std::string out, err;
  EXPECT_EQ(run({"run"}, out, err), 1);
  EXPECT_EQ(err, USAGE);
}

TEST_F(CliTest, Unknown_Command) {
  std::string out, err;
  EXPECT_EQ(run({"frob", "x.swa"}, out, err), 1);
  EXPECT_EQ(err, "Unknown subcommand: frob\n" + USAGE);
}

TEST_F(CliTest, Run_And_Test_Write_No_Files) {
  auto path = writeSource("hello.swa", R"(
    dialect:english;
    start() int {
      return 0;
    }
    test "t" {
      assert_equal 1, 1;
    }
  )");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"run", path}, out, err), 0);
  ASSERT_EQ(run({"test", path}, out, err), 0);

  std::vector<std::string> files;
  for (const auto &entry : std::filesystem::directory_iterator(dir)) {
    files.push_back(entry.path().filename().string());
  }
  EXPECT_EQ(files, std::vector<std::string>{"examples"});
}

TEST_F(CliTest, Emit_LLVM) {
  auto path = writeSource("hello.swa", R"(
    dialect:english;
    start() int {
      return 0;
    }
  )");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"run", path, "--emit-llvm"}, out, err), 0);

  std::ifstream file(dir / "hello.ll");
  std::string ir((std::istreambuf_iterator<char>(file)),
                 std::istreambuf_iterator<char>());
  EXPECT_NE(ir.find("define i32 @main"), std::string::npos) << ir;
}

TEST_F(CliTest, Emit_LLVM_Does_Not_Overwrite_Source) {
  writeSource("hello.ll", "dialect:english;");
  std::filesystem::current_path(dir / "examples");

  std::string out, err;
  EXPECT_EQ(run({"run", "hello.ll", "--emit-llvm"}, out, err), 1);
  EXPECT_EQ(err, "error: --emit-llvm would overwrite hello.ll\n");
}

TEST_F(CliTest, Debug_Writes_Logs) {
  auto path = writeSource("hello.swa", R"(
    dialect:english;
    start() int {
      return 0;
    }
  )");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"run", path, "--debug"}, out, err), 0);

  EXPECT_GT(std::filesystem::file_size(dir / "typecheck_debug.log"), 0u);
  EXPECT_GT(std::filesystem::file_size(dir / "codegen_debug.log"), 0u);
}

TEST_F(CliTest, Version) {
  std::string out, err;
  EXPECT_EQ(run({"--version"}, out, err), 0);
  EXPECT_EQ(out, "swa " SWA_VERSION "\n");
  EXPECT_EQ(err, "");
}

TEST_F(CliTest, Build_Links_With_Cc_Without_Clang) {
  auto path = writeSource("hello.swa", R"(
    dialect:english;
    start() int {
      return 0;
    }
  )");
  std::ofstream(dir / "cc") << "#!/bin/sh\nexit 0\n";
  std::filesystem::permissions(dir / "cc", std::filesystem::perms::owner_all);
  std::filesystem::current_path(dir);

  const std::string previousPath = getenv("PATH");
  setenv("PATH", dir.c_str(), 1);
  std::string out, err;
  int status = run({"build", path}, out, err);
  setenv("PATH", previousPath.c_str(), 1);

  EXPECT_EQ(status, 0);
  EXPECT_EQ(out, "Building in debug mode...\n"
                 "Linking executable: hello...\n"
                 "Successfully generated hello\n");
  EXPECT_EQ(err, "");
}

TEST_F(CliTest, Build_Without_Linker) {
  auto path = writeSource("hello.swa", R"(
    dialect:english;
    start() int {
      return 0;
    }
  )");
  std::filesystem::current_path(dir);

  const std::string previousPath = getenv("PATH");
  setenv("PATH", dir.c_str(), 1);
  std::string out, err;
  int status = run({"build", path}, out, err);
  setenv("PATH", previousPath.c_str(), 1);

  EXPECT_EQ(status, 1);
  EXPECT_EQ(out, "Building in debug mode...\n");
  EXPECT_EQ(err, "error: cannot find clang, cc or gcc to link with\n");
}
