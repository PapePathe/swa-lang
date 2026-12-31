#include "support/cli_test.h"
#include "support/jit_output_test.h"

#include <sys/resource.h>
#include <sys/stat.h>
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

  void setPermissions(const std::string &name, mode_t mode) {
    ASSERT_EQ(chmod((dir / name).c_str(), mode), 0);
  }

  unsigned permissionsOf(const std::string &name) {
    return static_cast<unsigned>(
        std::filesystem::status(dir / name).permissions());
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

  assertSwaOutput(program, "you do not have permission to read this file");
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

  assertSwaOutput(program, "the disk is full");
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

  assertSwaOutput(program, "the disk is full");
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

TEST_F(FilesTest, Length) {
  writeFile("notes.txt", std::string(100000, 'a'));
  std::string program = R"(
    dialect:english;
    start() int {
      let length int64, err error := files::length("notes.txt");
      print(length, err = zero);
      return 0;
    }
  )";

  assertSwaOutput(program, "100000 true");
}

TEST_F(FilesTest, Length_Above_2_GB) {
  writeFile("huge.bin", "");
  std::filesystem::resize_file(dir / "huge.bin", 3000000000);
  std::string program = R"(
    dialect:english;
    start() int {
      let length int64, err error := files::length("huge.bin");
      print(length, err = zero);
      return 0;
    }
  )";

  assertSwaOutput(program, "3000000000 true");
}

TEST_F(FilesTest, Copy) {
  std::string contents;
  for (int i = 0; i < 200000; ++i) {
    contents += static_cast<char>(i * 7 % 251);
  }
  writeFile("photo.bin", contents);
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::copy("photo.bin", "copy.bin") = zero);
      return 0;
    }
  )";

  assertSwaOutput(program, "true");
  EXPECT_TRUE(readFile("copy.bin") == contents);
  EXPECT_TRUE(readFile("photo.bin") == contents);
}

TEST_F(FilesTest, Copy_Over_A_Longer_File) {
  writeFile("short.txt", "short");
  writeFile("long.txt", "a long text");
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::copy("short.txt", "long.txt") = zero);
      return 0;
    }
  )";

  assertSwaOutput(program, "true");
  EXPECT_EQ(readFile("long.txt"), "short");
}

TEST_F(FilesTest, Copy_Onto_Itself_Through_A_Symbolic_Link) {
  writeFile("notes.txt", "Awa");
  std::filesystem::create_symlink(dir / "notes.txt", dir / "link.txt");
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::copy("notes.txt", "link.txt") = zero);
      return 0;
    }
  )";

  assertSwaOutput(program, "true");
  EXPECT_EQ(readFile("notes.txt"), "Awa");
}

TEST_F(FilesTest, Copy_Onto_Itself_Through_A_Hard_Link) {
  writeFile("notes.txt", "Awa");
  std::filesystem::create_hard_link(dir / "notes.txt", dir / "link.txt");
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::copy("notes.txt", "link.txt") = zero);
      return 0;
    }
  )";

  assertSwaOutput(program, "true");
  EXPECT_EQ(readFile("notes.txt"), "Awa");
}

TEST_F(FilesTest, Copy_Keeps_A_File_Private) {
  writeFile("secret.txt", "Awa");
  setPermissions("secret.txt", 0600);
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::copy("secret.txt", "copy.txt") = zero);
      return 0;
    }
  )";

  assertSwaOutput(program, "true");
  EXPECT_EQ(permissionsOf("copy.txt"), 0600);
}

TEST_F(FilesTest, Copy_Keeps_A_Program_Runnable) {
  writeFile("run.sh", "echo Awa");
  setPermissions("run.sh", 0755);
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::copy("run.sh", "copy.sh") = zero);
      return 0;
    }
  )";

  assertSwaOutput(program, "true");
  EXPECT_EQ(permissionsOf("copy.sh"), 0755);
}

TEST_F(FilesTest, Copy_Of_A_Read_Only_File) {
  writeFile("notes.txt", "Awa");
  setPermissions("notes.txt", 0444);
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::copy("notes.txt", "copy.txt") = zero);
      return 0;
    }
  )";

  assertSwaOutput(program, "true");
  EXPECT_EQ(readFile("copy.txt"), "Awa");
  EXPECT_EQ(permissionsOf("copy.txt"), 0444);
}

TEST_F(FilesTest, Copy_Keeps_The_Permissions_Of_The_Target) {
  writeFile("notes.txt", "Awa");
  writeFile("old.txt", "old");
  setPermissions("notes.txt", 0644);
  setPermissions("old.txt", 0600);
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::copy("notes.txt", "old.txt") = zero);
      return 0;
    }
  )";

  assertSwaOutput(program, "true");
  EXPECT_EQ(permissionsOf("old.txt"), 0600);
}

#ifdef __linux__
TEST_F(FilesTest, Copy_On_A_Full_Disk) {
  writeFile("notes.txt", "Awa");
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::copy("notes.txt", "/dev/full"));
      return 0;
    }
  )";

  assertSwaOutput(program, "the disk is full");
}
#endif

class LockedFilesTest : public FilesTest {
protected:
  void SetUp() override {
    if (geteuid() == 0) {
      GTEST_SKIP() << "root has every permission";
    }
    FilesTest::SetUp();
  }

  void TearDown() override {
    if (geteuid() == 0) {
      return;
    }
    if (std::filesystem::exists(dir / "photos")) {
      setPermissions("photos", 0700);
    }
    FilesTest::TearDown();
  }
};

TEST_F(LockedFilesTest, Write_To_A_Read_Only_File) {
  writeFile("notes.txt", "Awa");
  setPermissions("notes.txt", 0444);
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::write_text("notes.txt", "new"));
      return 0;
    }
  )";

  assertSwaOutput(program, "you do not have permission to write to this file");
  EXPECT_EQ(readFile("notes.txt"), "Awa");
}

TEST_F(LockedFilesTest, Append_To_A_Read_Only_File) {
  writeFile("notes.txt", "Awa");
  setPermissions("notes.txt", 0444);
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::append_text("notes.txt", "new"));
      return 0;
    }
  )";

  assertSwaOutput(program, "you do not have permission to write to this file");
}

TEST_F(LockedFilesTest, Write_In_A_Read_Only_Folder) {
  std::filesystem::create_directory(dir / "photos");
  setPermissions("photos", 0555);
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::write_text("photos/awa.txt", "Awa"));
      return 0;
    }
  )";

  assertSwaOutput(program,
                  "you do not have permission to write in the parent folder");
}

TEST_F(LockedFilesTest, Delete_In_A_Read_Only_Folder) {
  std::filesystem::create_directory(dir / "photos");
  writeFile("photos/awa.txt", "Awa");
  setPermissions("photos", 0555);
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::delete("photos/awa.txt"));
      return 0;
    }
  )";

  assertSwaOutput(program,
                  "you do not have permission to write in the parent folder");
  EXPECT_EQ(readFile("photos/awa.txt"), "Awa");
}

TEST_F(LockedFilesTest, Move_Out_Of_A_Read_Only_Folder) {
  std::filesystem::create_directory(dir / "photos");
  writeFile("photos/awa.txt", "Awa");
  setPermissions("photos", 0555);
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::move("photos/awa.txt", "awa.txt"));
      return 0;
    }
  )";

  assertSwaOutput(program,
                  "you do not have permission to write in the parent folder");
}

TEST_F(LockedFilesTest, Move_Into_A_Read_Only_Folder) {
  std::filesystem::create_directory(dir / "photos");
  writeFile("awa.txt", "Awa");
  setPermissions("photos", 0555);
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::move("awa.txt", "photos/awa.txt"));
      return 0;
    }
  )";

  assertSwaOutput(program,
                  "you do not have permission to write in the target folder");
}

TEST_F(LockedFilesTest, Create_Folder_In_A_Read_Only_Folder) {
  std::filesystem::create_directory(dir / "photos");
  setPermissions("photos", 0555);
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::create_folder("photos/2026"));
      return 0;
    }
  )";

  assertSwaOutput(program,
                  "you do not have permission to write in the parent folder");
}

TEST_F(LockedFilesTest, Delete_Folder_In_A_Read_Only_Folder) {
  std::filesystem::create_directory(dir / "photos");
  std::filesystem::create_directory(dir / "photos" / "2026");
  setPermissions("photos", 0555);
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::delete_folder("photos/2026"));
      return 0;
    }
  )";

  assertSwaOutput(program,
                  "you do not have permission to write in the parent folder");
}

TEST_F(LockedFilesTest, Copy_A_File_Without_Permission) {
  writeFile("secret.txt", "Awa");
  setPermissions("secret.txt", 0000);
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::copy("secret.txt", "copy.txt"));
      return 0;
    }
  )";

  assertSwaOutput(program, "you do not have permission to read this file");
  EXPECT_FALSE(std::filesystem::exists(dir / "copy.txt"));
}

TEST_F(LockedFilesTest, Copy_Over_A_Read_Only_File) {
  writeFile("new.txt", "new");
  writeFile("old.txt", "old");
  setPermissions("old.txt", 0444);
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::copy("new.txt", "old.txt"));
      return 0;
    }
  )";

  assertSwaOutput(program, "you do not have permission to write to this file");
  EXPECT_EQ(readFile("old.txt"), "old");
}

TEST_F(LockedFilesTest, Delete_In_A_Locked_Folder) {
  std::filesystem::create_directory(dir / "photos");
  writeFile("photos/awa.txt", "Awa");
  setPermissions("photos", 0000);
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::delete("photos/awa.txt"));
      return 0;
    }
  )";

  assertSwaOutput(program,
                  "you do not have permission to open the parent folder");
}

TEST_F(LockedFilesTest, Read_In_A_Locked_Folder) {
  std::filesystem::create_directory(dir / "photos");
  writeFile("photos/awa.txt", "Awa");
  setPermissions("photos", 0000);
  std::string program = R"(
    dialect:english;
    start() int {
      let text string, err error := files::read_text("photos/awa.txt");
      print(err);
      return 0;
    }
  )";

  assertSwaOutput(program,
                  "you do not have permission to open the parent folder");
}

TEST_F(LockedFilesTest, Read_Deep_In_A_Locked_Folder) {
  std::filesystem::create_directory(dir / "photos");
  std::filesystem::create_directory(dir / "photos" / "2026");
  writeFile("photos/2026/awa.txt", "Awa");
  setPermissions("photos", 0000);
  std::string program = R"(
    dialect:english;
    start() int {
      let text string, err error := files::read_text("photos/2026/awa.txt");
      print(err);
      return 0;
    }
  )";

  assertSwaOutput(program,
                  "you do not have permission to open the parent folder");
}

TEST_F(LockedFilesTest, Read_Through_A_File) {
  writeFile("notes.txt", "Awa");
  std::string program = R"(
    dialect:english;
    start() int {
      let text string, err error := files::read_text("notes.txt/awa.txt");
      print(err);
      return 0;
    }
  )";

  assertSwaOutput(program, "the file does not exist");
}

TEST_F(FilesTest, Too_Many_Open_Files) {
  writeFile("notes.txt", "Awa");
  rlimit previous{};
  ASSERT_EQ(getrlimit(RLIMIT_NOFILE, &previous), 0);
  rlimit small = previous;
  small.rlim_cur = 64;
  ASSERT_EQ(setrlimit(RLIMIT_NOFILE, &small), 0);
  std::string program = R"(
    dialect:english;
    start() int {
      let opened [100]*byte;
      let count int := 0;
      let reason string := "";
      while count < 100 {
        let file *byte, err error := files::open("notes.txt");
        if err != zero {
          reason := string(err);
          break;
        }
        opened[count] := file;
        count := count + 1;
      }
      let written error := files::write_text("new.txt", "Awa");
      while count > 0 {
        count := count - 1;
        let err error := files::close(opened[count]);
        if err != zero {
          return 1;
        }
      }
      print_f("%s, %s", reason, string(written));
      return 0;
    }
  )";

  assertSwaOutput(program, "too many files are open, close some first, "
                           "too many files are open, close some first");
  EXPECT_EQ(setrlimit(RLIMIT_NOFILE, &previous), 0);
}

#ifdef __linux__
TEST_F(FilesTest, Move_To_Another_Disk) {
  struct stat here{};
  struct stat memory{};
  ASSERT_EQ(stat(dir.c_str(), &here), 0);
  if (stat("/dev/shm", &memory) != 0 || here.st_dev == memory.st_dev) {
    GTEST_SKIP() << "there is no other disk";
  }
  writeFile("notes.txt", "Awa");
  std::string program = R"(
    dialect:english;
    start() int {
      print(files::move("notes.txt", "/dev/shm/swa_files_test.txt"));
      return 0;
    }
  )";

  assertSwaOutput(program, "the target is on another disk, use files::copy "
                           "then files::delete");
  EXPECT_EQ(readFile("notes.txt"), "Awa");
}
#endif
