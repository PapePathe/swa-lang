#include "support/cli_test.h"
#include "support/jit_output_test.h"

#include <fcntl.h>
#include <string>
#include <unistd.h>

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

TEST_F(JITOutputTest, Ints_To_String) {
  std::string program = R"(
    dialect:english;
    start() int {
      let score int := -305;
      let text string, err error := ints::to_string(score);
      print(text, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "-305 no error");
}

TEST_F(JITOutputTest, French_Ints_To_String) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable texte chaine, err erreur := ints::to_string(2026);
      afficher(texte, strings::length(texte), err);
      retourner 0;
    }
  )";

  assertSwaOutput(program, "2026 4 no error");
}

TEST_F(JITOutputTest, Strings_Release_In_A_Loop) {
  std::string program = R"(
    dialect:english;
    start() int {
      let i int := 0;
      while i < 3 {
        let text string, err error := ints::to_string(i * 100);
        if err != zero {
          return 1;
        }
        print_f("%s ", text);
        strings::release(&text);
        i := i + 1;
      }
      return 0;
    }
  )";

  assertSwaOutput(program, "0 100 200 ");
}

TEST_F(JITOutputTest, Strings_Release_A_Text_Made_From_Bytes) {
  std::string program = R"(
    dialect:english;
    start() int {
      let line []byte;
      if bytes::add_text(&line, "Awa") != zero {
        return 1;
      }
      let name string, err error := bytes::to_string(line);
      print(name, err);
      strings::release(&name);
      print("", strings::length(name));
      return 0;
    }
  )";

  assertSwaOutput(program, "Awa no error 0");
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

TEST_F(CliTest, Ints_Test_Blocks) {
  std::string out, err;
  EXPECT_EQ(
      run({"test", std::string(SWA_SOURCE_DIR) + "/std/ints.swa"}, out, err), 0)
      << out << err;
}

TEST_F(JITOutputTest, Ints_Divide) {
  std::string program = R"(
    dialect:english;
    start() int {
      let share int, err error := ints::divide(7, 2);
      if err != zero {
        return 1;
      }
      print(share);
      return 0;
    }
  )";

  assertSwaOutput(program, "3");
}

TEST_F(JITOutputTest, Ints_Divide_By_Zero) {
  std::string program = R"(
    dialect:english;
    start() int {
      let share int, err error := ints::divide(7, 0);
      print(share, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "0 cannot divide by zero");
}

TEST_F(JITOutputTest, French_Ints_Divide) {
  std::string program = R"(
    dialecte:french;
    demarrer() entier {
      variable part entier, err erreur := ints::divide(9, 3);
      si err != zero {
        retourner 1;
      }
      afficher(part);
      retourner 0;
    }
  )";

  assertSwaOutput(program, "3");
}

TEST_F(JITOutputTest, Ints_Divide_Each_Changes_The_Array) {
  std::string program = R"(
    dialect:english;
    start() int {
      let people [3]int := [100, 90, 7];
      let land [3]int := [10, 30, 2];
      if ints::divide_each(people, land) != zero {
        return 1;
      }
      print(people);
      return 0;
    }
  )";

  assertSwaOutput(program, "[10, 3, 3]");
}

TEST_F(CliTest, Floats_Test_Blocks) {
  std::string out, err;
  EXPECT_EQ(
      run({"test", std::string(SWA_SOURCE_DIR) + "/std/floats.swa"}, out, err),
      0)
      << out << err;
}

TEST_F(JITOutputTest, Floats_Divide) {
  std::string program = R"(
    dialect:english;
    start() int {
      let share float, err error := floats::divide(7.0, 2.0);
      if err != zero {
        return 1;
      }
      print(share);
      return 0;
    }
  )";

  assertSwaOutput(program, "3.5");
}

TEST_F(JITOutputTest, Floats_Divide_By_Zero) {
  std::string program = R"(
    dialect:english;
    start() int {
      let share float, err error := floats::divide(7.0, 0.0);
      print(share, err);
      return 0;
    }
  )";

  assertSwaOutput(program, "0.0 cannot divide by zero");
}

TEST_F(JITOutputTest, Floats_Divide_Each_Changes_The_Array) {
  std::string program = R"(
    dialect:english;
    start() int {
      let distances [3]float := [10.0, 9.0, 7.0];
      let speeds [3]float := [4.0, 3.0, 2.0];
      if floats::divide_each(distances, speeds) != zero {
        return 1;
      }
      print(distances);
      return 0;
    }
  )";

  assertSwaOutput(program, "[2.5, 3.0, 3.5]");
}

TEST_F(CliTest, Bytes_Test_Blocks) {
  std::string out, err;
  EXPECT_EQ(
      run({"test", std::string(SWA_SOURCE_DIR) + "/std/bytes.swa"}, out, err),
      0)
      << out << err;
}

TEST_F(JITOutputTest, Bytes_Divide) {
  std::string program = R"(
    dialect:english;
    start() int {
      let two byte := strings::from_code(2);
      let share byte, err error := bytes::divide(strings::from_code(200), two);
      if err != zero {
        return 1;
      }
      print(strings::code(share));
      return 0;
    }
  )";

  assertSwaOutput(program, "100");
}

TEST_F(JITOutputTest, Bytes_Divide_By_Zero) {
  std::string program = R"swa(
    dialect:english;
    start() int {
      let share byte, err error := bytes::divide('a', '\0');
      print(strings::code(share), err);
      return 0;
    }
  )swa";

  assertSwaOutput(program, "0 cannot divide by zero");
}
