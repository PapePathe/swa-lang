#include "support/jit_output_test.h"
#include <errors/messages.h>
#include <errors/error.h>
#include <lexer/keywords.h>

#include <regex>
#include <set>
#include <string>

static std::set<std::string> placeholdersIn(const Message &message) {
  const std::string text = message.title + message.label + message.help;
  const std::regex pattern("\\{[^}]*\\}");
  return {std::sregex_token_iterator(text.begin(), text.end(), pattern),
          std::sregex_token_iterator()};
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
