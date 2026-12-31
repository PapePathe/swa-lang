#include "support/cli_test.h"
#include "support/jit_output_test.h"

#include <unistd.h>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

class FilesTest : public JITOutputTest {
protected:
  std::filesystem::path dir;
  std::filesystem::path previousDir;

  void SetUp() override {
    dir = std::filesystem::temp_directory_path() / "swa_files_test";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    previousDir = std::filesystem::current_path();
    std::filesystem::current_path(dir);
  }

  void TearDown() override {
    std::filesystem::current_path(previousDir);
    std::filesystem::remove_all(dir);
  }

  void writeFile(const std::string &name, const std::string &contents) {
    std::ofstream(dir / name, std::ios::binary) << contents;
  }

  std::string readFile(const std::string &name) {
    std::ifstream file(dir / name, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(file),
                       std::istreambuf_iterator<char>());
  }
};

TEST_F(CliTest, Files_Test_Blocks) {
  std::filesystem::current_path(dir);
  std::string out, err;
  EXPECT_EQ(
      run({"test", std::string(SWA_SOURCE_DIR) + "/std/files.swa"}, out, err),
      0)
      << out << err;
}

TEST_F(CliTest, Files_Example) {
  std::filesystem::current_path(dir);
  std::string out, err;
  EXPECT_EQ(
      run({"run", std::string(SWA_SOURCE_DIR) + "/examples/files/diary.swa"},
          out, err),
      0)
      << err;
  EXPECT_EQ(out, "Monday: planted the tomatoes\n"
                 "Tuesday: watered them\n"
                 "The diary is now in swa_old_diary.txt\n"
                 "Reading it again: the file does not exist\n");
}

TEST_F(FilesTest, Read_Text) {
  writeFile("notes.txt", "Bonjour Awa é\n");
  std::string program = R"(
    dialect:english;
    start() int {
      let text string, err error := files::read_text("notes.txt");
      print(text, err = zero);
      return 0;
    }
  )";

  assertSwaOutput(program, "Bonjour Awa é\n true");
}

TEST_F(FilesTest, Read_Exactly_One_Buffer) {
  writeFile("notes.txt", std::string(4096, 'a'));
  std::string program = R"(
    dialect:english;
    start() int {
      let data []byte, err error := files::read("notes.txt");
      print(size(data), err = zero);
      return 0;
    }
  )";

  assertSwaOutput(program, "4096 true");
}

TEST_F(FilesTest, Copy_Of_A_Big_Binary_File) {
  std::string contents;
  for (int i = 0; i < 100000; ++i) {
    contents += static_cast<char>(i * 7 % 256);
  }
  writeFile("photo.bin", contents);
  std::string program = R"(
    dialect:english;
    start() int {
      let data []byte, err error := files::read("photo.bin");
      print(size(data), err = zero, files::write("copy.bin", data) = zero);
      return 0;
    }
  )";

  assertSwaOutput(program, "100000 true true");
  EXPECT_TRUE(readFile("copy.bin") == contents);
}

TEST_F(FilesTest, Read_A_Missing_File) {
  std::string program = R"(
    dialect:english;
    start() int {
      let text string, err error := files::read_text("notes.txt");
      print(err);
      return 0;
    }
  )";

  assertSwaOutput(program, "the file does not exist");
}

TEST_F(FilesTest, Read_A_File_Without_Permission) {
  if (geteuid() == 0) {
    GTEST_SKIP() << "root can read every file";
  }
  writeFile("secret.txt", "Awa");
  std::filesystem::permissions(dir / "secret.txt",
                               std::filesystem::perms::none);
  std::string program = R"(
    dialect:english;
    start() int {
      let text string, err error := files::read_text("secret.txt");
      print(err);
      return 0;
    }
  )";

  assertSwaOutput(program, "the file cannot be opened");
}

TEST_F(FilesTest, Write_Text_Replaces_The_Content) {
  writeFile("notes.txt", "a long text");
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::write_text("notes.txt", "short") = zero);
      return 0;
    }
  )";

  assertSwaOutput(program, "true");
  EXPECT_EQ(readFile("notes.txt"), "short");
}

TEST_F(FilesTest, Append_Text) {
  writeFile("notes.txt", "Awa\n");
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::append_text("notes.txt", "Moussa\n") = zero);
      return 0;
    }
  )";

  assertSwaOutput(program, "true");
  EXPECT_EQ(readFile("notes.txt"), "Awa\nMoussa\n");
}

#ifdef __linux__
TEST_F(FilesTest, Write_Text_On_A_Full_Disk) {
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::write_text("/dev/full", "Awa"));
      return 0;
    }
  )";

  assertSwaOutput(program, "the file cannot be written");
}

TEST_F(FilesTest, Write_On_A_Full_Disk) {
  std::string program = R"(
    dialect:english;
    start() int {
      let data [3]byte := ['A', 'w', 'a'];
      print(files::write("/dev/full", data));
      return 0;
    }
  )";

  assertSwaOutput(program, "the file cannot be written");
}
#endif

TEST_F(FilesTest, Move_Replaces_The_Target) {
  writeFile("new.txt", "new");
  writeFile("old.txt", "old");
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::move("new.txt", "old.txt") = zero);
      return 0;
    }
  )";

  assertSwaOutput(program, "true");
  EXPECT_EQ(readFile("old.txt"), "new");
  EXPECT_FALSE(std::filesystem::exists(dir / "new.txt"));
}

TEST_F(FilesTest, Delete_Keeps_A_Folder) {
  std::filesystem::create_directory(dir / "photos");
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::delete("photos"));
      return 0;
    }
  )";

  assertSwaOutput(program, "the file cannot be deleted");
  EXPECT_TRUE(std::filesystem::exists(dir / "photos"));
}

TEST_F(FilesTest, Create_Folder) {
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::create_folder("photos") = zero);
      return 0;
    }
  )";

  assertSwaOutput(program, "true");
  EXPECT_TRUE(std::filesystem::is_directory(dir / "photos"));
}

TEST_F(FilesTest, Create_Folder_Twice) {
  std::filesystem::create_directory(dir / "photos");
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::create_folder("photos"));
      return 0;
    }
  )";

  assertSwaOutput(program, "the folder already exists");
}

TEST_F(FilesTest, Delete_Folder) {
  std::filesystem::create_directory(dir / "photos");
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::delete_folder("photos") = zero);
      return 0;
    }
  )";

  assertSwaOutput(program, "true");
  EXPECT_FALSE(std::filesystem::exists(dir / "photos"));
}

TEST_F(FilesTest, Delete_Folder_Keeps_A_Full_Folder) {
  std::filesystem::create_directory(dir / "photos");
  writeFile("photos/awa.txt", "Awa");
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::delete_folder("photos"));
      return 0;
    }
  )";

  assertSwaOutput(program,
                  "the folder cannot be deleted, check that it is empty");
  EXPECT_EQ(readFile("photos/awa.txt"), "Awa");
}

TEST_F(FilesTest, Is_Folder) {
  std::filesystem::create_directory(dir / "photos");
  writeFile("notes.txt", "Awa");
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::is_folder("photos"), files::is_folder("notes.txt"));
      return 0;
    }
  )";

  assertSwaOutput(program, "true false");
}

TEST_F(FilesTest, Is_Folder_With_A_Link) {
  std::filesystem::create_directory(dir / "photos");
  std::filesystem::create_directory_symlink(dir / "photos", dir / "link");
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::is_folder("link"));
      return 0;
    }
  )";

  assertSwaOutput(program, "true");
}

TEST_F(FilesTest, Is_Folder_Without_Permission) {
  std::filesystem::create_directory(dir / "secret");
  std::filesystem::permissions(dir / "secret", std::filesystem::perms::none);
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::is_folder("secret"));
      return 0;
    }
  )";

  assertSwaOutput(program, "true");
  std::filesystem::permissions(dir / "secret",
                               std::filesystem::perms::owner_all);
}

TEST_F(FilesTest, Read_Line_Until_The_End) {
  writeFile("notes.txt", "Awa\n\nMoussa\r\nBonjour é");
  std::string program = R"(
    dialect:english;
    start() int {
      let file *byte, err error := files::open("notes.txt");
      if err != zero {
        return 1;
      }
      while true {
        let line string, found bool, err error := files::read_line(file);
        if err != zero || !found {
          break;
        }
        print_f("[%s]", line);
        strings::release(&line);
      }
      print(files::close(file) = zero);
      return 0;
    }
  )";

  assertSwaOutput(program, "[Awa][][Moussa][Bonjour é]true");
}

TEST_F(FilesTest, Read_Line_Longer_Than_A_Buffer) {
  writeFile("notes.txt", std::string(100000, 'a') + "\nAwa\n");
  std::string program = R"(
    dialect:english;
    start() int {
      let file *byte, err error := files::open("notes.txt");
      if err != zero {
        return 1;
      }
      let long string, found bool, err error := files::read_line(file);
      if err != zero {
        return 1;
      }
      let short string, found bool, err error := files::read_line(file);
      if err != zero {
        return 1;
      }
      print(strings::length(long), short);
      return 0;
    }
  )";

  assertSwaOutput(program, "100000 Awa");
}

TEST_F(FilesTest, Open_A_Missing_File) {
  std::string program = R"(
    dialect:english;
    start() int {
      let file *byte, err error := files::open("notes.txt");
      print(err);
      return 0;
    }
  )";

  assertSwaOutput(program, "the file does not exist");
}

TEST_F(FilesTest, Open_A_Folder) {
  std::filesystem::create_directory(dir / "photos");
  std::string program = R"(
    dialect:english;
    start() int {
      let file *byte, err error := files::open("photos");
      print(err);
      return 0;
    }
  )";

  assertSwaOutput(program, "this is a folder, not a file");
}
