#include "support/jit_output_test.h"

#include <string>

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
