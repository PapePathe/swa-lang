#include "support/cli_test.h"

#include <cstdlib>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <string>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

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

TEST_F(CliTest, Pong_Example_Compiles) {
  std::ofstream(dir / "cc") << "#!/bin/sh\nexit 0\n";
  std::filesystem::permissions(dir / "cc", std::filesystem::perms::owner_all);
  std::filesystem::current_path(dir);

  const std::string previousPath = getenv("PATH");
  setenv("PATH", dir.c_str(), 1);
  std::string out, err;
  int status =
      run({"build", std::string(SWA_SOURCE_DIR) + "/examples/pong/pong.swa",
           "-o", "pong"},
          out, err);
  setenv("PATH", previousPath.c_str(), 1);

  EXPECT_EQ(status, 0);
  EXPECT_EQ(out, "Building in debug mode...\n"
                 "Linking executable: pong...\n"
                 "Successfully generated pong\n");
  EXPECT_EQ(err, "");
}

TEST_F(CliTest, Word_Game_Example_Compiles) {
  std::ofstream(dir / "cc") << "#!/bin/sh\nexit 0\n";
  std::filesystem::permissions(dir / "cc", std::filesystem::perms::owner_all);
  std::filesystem::current_path(dir);

  const std::string previousPath = getenv("PATH");
  setenv("PATH", dir.c_str(), 1);
  std::string out, err;
  int status = run(
      {"build", std::string(SWA_SOURCE_DIR) + "/examples/word_game/words.swa",
       "-o", "words"},
      out, err);
  setenv("PATH", previousPath.c_str(), 1);

  EXPECT_EQ(status, 0);
  EXPECT_EQ(out, "Building in debug mode...\n"
                 "Linking executable: words...\n"
                 "Successfully generated words\n");
  EXPECT_EQ(err, "");
}

TEST_F(CliTest, Pong_Example_Rules) {
  std::string out, err;
  EXPECT_EQ(
      run({"test", std::string(SWA_SOURCE_DIR) + "/examples/pong/rules.swa"},
          out, err),
      0)
      << err;
  EXPECT_EQ(out, "[RUN] swa_test_limit_keeps_a_number_between_the_two_others\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_limit_raises_a_small_number\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_limit_lowers_a_big_number\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_serve_starts_in_the_middle\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_new_game_starts_without_points\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_new_game_sends_the_ball_to_the_player\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_move_paddle_moves_down\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_move_paddle_stops_at_the_top\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_move_paddle_stops_at_the_bottom\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_follow_ball_goes_down_to_a_low_ball\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_follow_ball_does_not_pass_the_ball\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_move_ball_uses_the_speed_and_the_time\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_bounce_on_walls_sends_the_ball_down_from_the_top\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_bounce_on_walls_sends_the_ball_up_from_the_bottom\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_bounce_on_walls_does_not_turn_a_ball_that_is_leaving_the_wall\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_touches_a_ball_on_the_paddle\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_touches_nothing_when_the_ball_is_in_front_of_the_paddle\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_touches_nothing_when_the_ball_is_below_the_paddle\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_slope_after_hit_near_the_top_sends_the_ball_up\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_slope_after_hit_near_the_bottom_sends_the_ball_down\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_slope_after_hit_in_the_middle_is_never_flat\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_hit_turns_the_ball_and_makes_it_faster\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_hit_keeps_the_speed_below_the_limit\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_bounce_on_paddles_sends_the_ball_back_from_the_player\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_bounce_on_paddles_sends_the_ball_back_from_the_computer\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_count_points_gives_a_point_to_the_computer\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_count_points_gives_a_point_to_the_player\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_count_points_serves_again_after_a_point\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_is_over_is_false_at_the_start\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_is_over_when_the_computer_has_enough_points\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_step_moves_the_player\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_step_does_nothing_when_the_game_is_over\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_update_moves_the_ball_for_the_whole_frame\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_update_does_not_let_a_fast_ball_cross_a_paddle\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_update_ends_the_game_when_the_player_does_not_move\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n");
}

TEST_F(CliTest, Word_Game_Example_Rules) {
  std::string out, err;
  EXPECT_EQ(run({"test", std::string(SWA_SOURCE_DIR) +
                             "/examples/word_game/word_rules.swa"},
                out, err),
            0)
      << err;
  EXPECT_EQ(
      out,
      "[RUN] swa_test_remainder_of_a_division\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_remainder_of_an_exact_division\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_roll_stays_below_the_limit\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_new_puzzle_never_shows_the_word_itself\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_new_puzzle_keeps_all_the_letters\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_new_puzzle_starts_with_empty_boxes\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_length_of_word_starts_with_the_shortest_words\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_length_of_word_ends_with_the_longest_words\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_choose_words_never_repeats_a_word_in_a_round\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_choose_words_gives_the_shortest_words_first\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_choose_words_can_give_every_word_of_a_theme\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_new_round_starts_with_a_short_word_and_no_stars\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_pick_tile_puts_the_right_letter_in_the_box\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_pick_tile_refuses_a_wrong_letter\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_pick_tile_forgets_the_refused_letter_after_a_right_one\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_pick_tile_does_not_use_a_tile_twice\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_help_tile_waits_for_three_mistakes\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_help_tile_shows_the_right_letter_after_three_mistakes\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_help_tile_stops_after_the_right_letter\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_help_tile_skips_a_letter_that_is_already_used\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_pick_letter_accepts_a_letter_with_an_accent\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_pick_letter_accepts_E_when_only_É_is_left\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_pick_letter_accepts_O_for_Œ\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_pick_letter_does_not_take_E_for_É_when_both_are_there\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_pick_letter_gives_a_star_for_the_right_word\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_pick_letter_accepts_small_letters\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_pick_letter_ignores_a_letter_that_is_not_there\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_pick_letter_uses_both_tiles_of_a_double_letter\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_next_word_waits_for_the_right_word\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_next_word_gives_longer_words_after_some_stars\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_next_word_finishes_after_eight_words\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_update_gives_the_next_word_after_a_right_word\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_update_shows_the_right_word_for_a_moment\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_update_shows_the_refused_letter_for_a_moment\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_update_keeps_the_right_letters_after_a_refused_one\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n");
}

TEST_F(CliTest, Word_Game_Example_Spelling) {
  std::string out, err;
  EXPECT_EQ(run({"test",
                 std::string(SWA_SOURCE_DIR) + "/examples/word_game/spelling.swa"},
                out, err),
            0)
      << err;
  EXPECT_EQ(out, "[RUN] swa_test_length_counts_a_letter_with_an_accent_once\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_length_counts_Œ_once\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_length_of_a_word_without_accents\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_letter_at_finds_a_letter_with_an_accent\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_letter_at_finds_the_letter_after_an_accent\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_letter_at_after_the_end_is_zero\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_capital_of_a_small_letter\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_capital_of_a_small_letter_with_an_accent\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_capital_of_œ\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_capital_leaves_a_capital\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_without_accent_removes_the_accent\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_without_accent_of_Œ_is_O\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_without_accent_leaves_the_other_letters\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n");
}

TEST_F(CliTest, Word_Game_Example_Lists) {
  std::string out, err;
  EXPECT_EQ(run({"test", std::string(SWA_SOURCE_DIR) +
                             "/examples/word_game/word_lists.swa"},
                out, err),
            0)
      << err;
  EXPECT_EQ(out,
            "[RUN] swa_test_theme_word_gives_words_that_fit_in_the_window\n"
            "  -> \x1B[32m[PASS]\x1B[0m\n"
            "[RUN] swa_test_word_at_gives_words_of_the_length_asked_for\n"
            "  -> \x1B[32m[PASS]\x1B[0m\n");
}

TEST_F(CliTest, Word_Game_Example_Menu) {
  std::string out, err;
  EXPECT_EQ(
      run({"test", std::string(SWA_SOURCE_DIR) + "/examples/word_game/menu.swa"},
          out, err),
      0)
      << err;
  EXPECT_EQ(out,
            "[RUN] swa_test_button_under_finds_every_level\n"
            "  -> \x1B[32m[PASS]\x1B[0m\n"
            "[RUN] swa_test_button_under_finds_nothing_between_two_buttons\n"
            "  -> \x1B[32m[PASS]\x1B[0m\n"
            "[RUN] swa_test_button_under_finds_nothing_in_the_title\n"
            "  -> \x1B[32m[PASS]\x1B[0m\n");
}

TEST_F(CliTest, Word_Game_Example_Progress) {
  std::string out, err;
  EXPECT_EQ(run({"test",
                 std::string(SWA_SOURCE_DIR) + "/examples/word_game/progress.swa"},
                out, err),
            0)
      << err;
  EXPECT_EQ(
      out,
      "[RUN] swa_test_load_without_a_file_gives_no_stars\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] "
      "swa_test_load_of_a_short_file_leaves_the_other_levels_without_a_star\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_save_keeps_the_finished_levels\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_save_replaces_the_older_stars\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n"
      "[RUN] swa_test_save_in_a_folder_that_does_not_exist_is_an_error\n"
      "  -> \x1B[32m[PASS]\x1B[0m\n");
}

TEST_F(CliTest, Word_Game_Example_Confetti) {
  std::string out, err;
  EXPECT_EQ(run({"test",
                 std::string(SWA_SOURCE_DIR) + "/examples/word_game/confetti.swa"},
                out, err),
            0)
      << err;
  EXPECT_EQ(out, "[RUN] swa_test_burst_shows_all_the_pieces\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_rain_starts_above_the_window\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_clear_hides_all_the_pieces\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_update_burst_pulls_the_pieces_down\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_update_burst_hides_a_piece_below_the_window\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_update_rain_sends_a_piece_back_to_the_top\n"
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

TEST_F(CliTest, Build_Leaves_Out_Unused_Functions_Of_Modules) {
  auto path = writeSource("program.swa", R"(
    dialect:english;
    start() int {
      let ages []int;
      if ints::add(&ages, 36) != zero { return 1; }
      print(ages[0]);
      return 0;
    }
  )");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "36");
  const std::string program = readFile("program");
  EXPECT_NE(program.find("ints::add"), std::string::npos);
  EXPECT_EQ(program.find("ints::sum"), std::string::npos);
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
  EXPECT_NE(ir.find("call i32 @main.helper"), std::string::npos);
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
      let row [3]any := [find(0), find(7), price];
      let name string, err1 error := row[0];
      let n int, err2 error := row[0];
      let f float, err3 error := row[2];
      print(row, name, err1, n, err2, f, err3);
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
            "int -2.5 no error");
}

TEST_F(CliTest, Any_From_Another_File) {
  writeSource("box.swa", R"swa(
    dialecte:french;
    variable contenu any := "vide";
    fonction lire() any {
      retourner contenu;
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
      print(ints::from_float(math::sqrt(-1.0)));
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
      let nothing float := math::sqrt(-1.0);
      print(floats::sum([nothing, 1.0]));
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
      let nothing float := math::sqrt(-1.0);
      print(floats::smallest([nothing, 5.0]));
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
      let nothing float := math::sqrt(-1.0);
      print(floats::smallest([5.0, nothing]));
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
      let nothing float := math::sqrt(-1.0);
      print(floats::biggest([nothing, 5.0]));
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
      let nothing float := math::sqrt(-1.0);
      print(floats::biggest([5.0, nothing]));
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

TEST_F(CliTest, Copy_Without_Memory_Stops_The_Program) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let row []int;
      if ints::resize(&row, 30000000) != zero { return 2; }
      let other []int := row;
      print(size(other));
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system(
                "ulimit -v 200000; ./program > out.txt 2> err.txt")),
            1);
  EXPECT_EQ(readFile("out.txt"), "");
  EXPECT_EQ(readFile("err.txt"), "there is no memory left\n");
}

TEST_F(CliTest, Memory_Copy_Without_Memory_Returns_An_Error) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let letter byte := 'A';
      let other *byte, err error := memory::copy(&letter, 1000000000000000000);
      print(other = zero, err);
      return 0;
    }
  )swa");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 0) << err;
  EXPECT_EQ(out, "true there is no memory left");
}

TEST_F(CliTest, Copy_With_A_Module_Named_Memory) {
  writeSource("memory.swa", R"swa(
    dialect:english;
    func copy(number int) int {
      return number + 1;
    }
  )swa");
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let ages []int;
      if ints::add(&ages, 36) != zero { return 1; }
      let same []int := ages;
      print(memory::copy(2), same[0]);
      return 0;
    }
  )swa");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 0) << err;
  EXPECT_EQ(out, "3 36");
}

TEST_F(CliTest, Ints_To_String_Without_Memory_Returns_An_Error) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let text string, err error := ints::to_string(42);
      while err = zero {
        text, err := ints::to_string(42);
      }
      print(err, "", strings::length(text));
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ulimit -v 50000; ./program > out.txt")),
            0);
  EXPECT_EQ(readFile("out.txt"), "there is no memory left  0");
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
      let nothing float := math::sqrt(-1.0);
      let marks [2]float := [5.0, nothing];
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

TEST_F(CliTest, Release_Build_With_Two_Declarations_Of_A_Dep_Function) {
  writeSource("counts.swa", R"(
    dialect:english;
    dep "c" {
      func labs(number int) int;
    }
    func distance(number int) int {
      return labs(number);
    }
  )");
  auto path = writeSource("program.swa", R"(
    dialect:english;
    dep "c" {
      func labs(number int64) int64;
    }
    start() int {
      print(labs(-5000000000), counts::distance(7));
      return 0;
    }
  )");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--release"}, out, err), 0)
      << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "5000000000 7");
}

TEST_F(CliTest, Dep_Block_After_The_Functions_That_Use_It) {
  writeSource("texts.swa", R"(
    dialect:english;
    func width(text string) int {
      return strlen(text);
    }
    dep "c" {
      func strlen(text string) int;
    }
  )");
  auto path = writeSource("program.swa", R"(
    dialect:english;
    dep "c" {
      func strlen(text string) int64;
    }
    start() int {
      print(strlen("Awa"), texts::width("Fatou"));
      return 0;
    }
  )");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 0) << out;
  EXPECT_EQ(out, "3 5");
}

TEST_F(CliTest, Release_Build_With_A_Function_Named_Like_A_C_Function) {
  auto path = writeSource("program.swa", R"(
    dialect:english;
    func strlen(text string) int {
      return 7;
    }
    start() int {
      print(strlen("Awa"), strings::length("Awa"));
      return 0;
    }
  )");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--release"}, out, err), 0)
      << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "7 3");
}

TEST_F(CliTest, Error_In_A_Module_Shows_The_Name_Of_The_Dep_Function) {
  writeSource("texts.swa", R"(dialect:english;
dep "c" {
  func strlen(text string) int;
}
func width(text string) int {
  return strlen(5);
}
)");
  auto path = writeSource("program.swa", R"(
    dialect:english;
    start() int {
      print(texts::width("Awa"));
      return 0;
    }
  )");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 1);
  EXPECT_NE(out.find("Argument 1 of 'strlen' expects String but got Int"),
            std::string::npos)
      << out;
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

TEST_F(CliTest, Array_Maths_On_A_Constant_Is_Generated_Once) {
  auto path = writeSource("matrix.swa", R"(
    dialect:english;
    const ROW [2]int := [1, 2];
    start() int {
      let grid [2][2]int := [ROW * 2, [3, 4]];
      return grid[0][0] - 2;
    }
  )");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"run", path, "--emit-llvm"}, out, err), 0) << out;

  std::ifstream file("matrix.ll");
  std::string ir((std::istreambuf_iterator<char>(file)), {});
  const std::string multiplication = "= mul <2 x i32>";
  const size_t first = ir.find(multiplication);
  ASSERT_NE(first, std::string::npos) << ir;
  EXPECT_EQ(ir.find(multiplication, first + 1), std::string::npos) << ir;
}

TEST_F(CliTest, Debugger_Does_Not_Stop_On_A_Comment) {
  auto path = writeSource("commented.swa", R"swa(dialect:english;
start() int {
  let i int := 0;
  while i < 3 {
    i := i + 1;
    # next
  }
  return 0;
}
)swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "--emit-llvm"}, out, err), 0) << out;
  const std::string ir = readFile("commented.ll");
  EXPECT_NE(ir.find("!DILocation(line: 5,"), std::string::npos) << ir;
  EXPECT_EQ(ir.find("!DILocation(line: 6,"), std::string::npos) << ir;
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

TEST_F(CliTest, Index_Past_The_End_Of_A_List_Stops) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func pick(row []int, i int) int {
      return row[i];
    }
    start() int {
      print("before");
      print(pick([1, 2], 2));
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "before");
  EXPECT_EQ(readFile("err.txt"),
            "\n\x1B[1;31merror\x1B[0m: Index outside the list\n"
            "  --> " + path + ":4:18\n"
            "   |\n"
            " 4 |       return row[i];\n"
            "   |                  \x1B[1;31m^\x1B[0m the index is 2, but the size is 2\n"
            "   | \x1B[1;36mhelp\x1B[0m: check it first, such as: if i >= 0 && i < size(row) { ... }\n"
            "\n");
}

TEST_F(CliTest, Index_Past_The_End_Of_A_List_Stops_In_A_Release_Build) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func pick(row []int, i int) int {
      return row[i];
    }
    start() int {
      print("before");
      print(pick([1, 2], 5));
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--release"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "before");
  EXPECT_EQ(readFile("err.txt"),
            "\n\x1B[1;31merror\x1B[0m: Index outside the list\n"
            "  --> " + path + ":4:18\n"
            "   |\n"
            " 4 |       return row[i];\n"
            "   |                  \x1B[1;31m^\x1B[0m the index is 5, but the size is 2\n"
            "   | \x1B[1;36mhelp\x1B[0m: check it first, such as: if i >= 0 && i < size(row) { ... }\n"
            "\n");
}

TEST_F(CliTest, Negative_Index_Stops) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func pick(row []int, i int) int {
      return row[i];
    }
    start() int {
      print(pick([1, 2], -1));
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "");
  EXPECT_EQ(readFile("err.txt"),
            "\n\x1B[1;31merror\x1B[0m: Index outside the list\n"
            "  --> " + path + ":4:18\n"
            "   |\n"
            " 4 |       return row[i];\n"
            "   |                  \x1B[1;31m^\x1B[0m the index is -1, but the size is 2\n"
            "   | \x1B[1;36mhelp\x1B[0m: check it first, such as: if i >= 0 && i < size(row) { ... }\n"
            "\n");
}

TEST_F(CliTest, Index_In_An_Empty_List_Stops) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func pick(row []int, i int) int {
      return row[i];
    }
    start() int {
      let row []int;
      print(pick(row, 0));
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "");
  EXPECT_EQ(readFile("err.txt"),
            "\n\x1B[1;31merror\x1B[0m: Index outside the list\n"
            "  --> " + path + ":4:18\n"
            "   |\n"
            " 4 |       return row[i];\n"
            "   |                  \x1B[1;31m^\x1B[0m the index is 0, but the size is 0\n"
            "   | \x1B[1;36mhelp\x1B[0m: check it first, such as: if i >= 0 && i < size(row) { ... }\n"
            "\n");
}

TEST_F(CliTest, Index_Past_The_End_Of_An_Array_Stops) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let row [2]int := [1, 2];
      let i int := 0;
      while i < 100 {
        row[i] := 7;
        i := i + 1;
      }
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "");
  EXPECT_EQ(readFile("err.txt"),
            "\n\x1B[1;31merror\x1B[0m: Index outside the list\n"
            "  --> " + path + ":7:13\n"
            "   |\n"
            " 7 |         row[i] := 7;\n"
            "   |             \x1B[1;31m^\x1B[0m the index is 2, but the size is 2\n"
            "   | \x1B[1;36mhelp\x1B[0m: check it first, such as: if i >= 0 && i < size(row) { ... }\n"
            "\n");
}

TEST_F(CliTest, Address_Past_The_End_Of_A_List_Stops) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func touch(row []int, i int) {
      let place *int := &row[i];
    }
    start() int {
      touch([1, 2], 2);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "");
  EXPECT_EQ(readFile("err.txt"),
            "\n\x1B[1;31merror\x1B[0m: Index outside the list\n"
            "  --> " + path + ":4:30\n"
            "   |\n"
            " 4 |       let place *int := &row[i];\n"
            "   |                              \x1B[1;31m^\x1B[0m the index is 2, but the size is 2\n"
            "   | \x1B[1;36mhelp\x1B[0m: check it first, such as: if i >= 0 && i < size(row) { ... }\n"
            "\n");
}

TEST_F(CliTest, Int64_Index_Past_The_End_Stops) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func pick(row []int, i int64) int {
      return row[i];
    }
    start() int {
      print(pick([1, 2], 4294967296));
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "");
  EXPECT_EQ(readFile("err.txt"),
            "\n\x1B[1;31merror\x1B[0m: Index outside the list\n"
            "  --> " + path + ":4:18\n"
            "   |\n"
            " 4 |       return row[i];\n"
            "   |                  \x1B[1;31m^\x1B[0m the index is 4294967296, but the size is 2\n"
            "   | \x1B[1;36mhelp\x1B[0m: check it first, such as: if i >= 0 && i < size(row) { ... }\n"
            "\n");
}

TEST_F(CliTest, Index_Outside_A_List_In_A_Struct_Stops) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    struct Marks {
      all []int,
    }
    start() int {
      let marks Marks;
      let err error := ints::add(&marks.all, 12);
      if err != zero { return 1; }
      let i int := 1;
      print(marks.all[i]);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "");
  EXPECT_EQ(readFile("err.txt"),
            "\n\x1B[1;31merror\x1B[0m: Index outside the list\n"
            "  --> " + path + ":11:23\n"
            "   |\n"
            " 11 |       print(marks.all[i]);\n"
            "   |                       \x1B[1;31m^\x1B[0m the index is 1, but the size is 1\n"
            "   | \x1B[1;36mhelp\x1B[0m: check it first, such as: if i >= 0 && i < size(row) { ... }\n"
            "\n");
}

TEST_F(CliTest, Field_Of_An_Empty_Pointer_Stops) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    struct Box { count int }
    func read(box *Box) int {
      return box.count;
    }
    start() int {
      let none *Box;
      print("before");
      print(read(none));
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "before");
  EXPECT_EQ(readFile("err.txt"),
            "\n\x1B[1;31merror\x1B[0m: Empty pointer\n"
            "  --> " + path + ":5:14\n"
            "   |\n"
            " 5 |       return box.count;\n"
            "   |              \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this pointer is zero\n"
            "   | \x1B[1;36mhelp\x1B[0m: check it first, such as: if box != zero { ... }\n"
            "\n");
}

TEST_F(CliTest, Field_Of_An_Empty_Pointer_Stops_In_A_Release_Build) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    struct Box { count int }
    func read(box *Box) int {
      return box.count;
    }
    start() int {
      let none *Box;
      print("before");
      print(read(none));
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--release"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "before");
  EXPECT_EQ(readFile("err.txt"),
            "\n\x1B[1;31merror\x1B[0m: Empty pointer\n"
            "  --> " + path + ":5:14\n"
            "   |\n"
            " 5 |       return box.count;\n"
            "   |              \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this pointer is zero\n"
            "   | \x1B[1;36mhelp\x1B[0m: check it first, such as: if box != zero { ... }\n"
            "\n");
}

TEST_F(CliTest, Change_Through_An_Empty_Pointer_Stops) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    struct Box { count int }
    func change(box *Box) {
      box.count := 3;
    }
    start() int {
      let none *Box;
      change(none);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "");
  EXPECT_EQ(readFile("err.txt"),
            "\n\x1B[1;31merror\x1B[0m: Empty pointer\n"
            "  --> " + path + ":5:7\n"
            "   |\n"
            " 5 |       box.count := 3;\n"
            "   |       \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this pointer is zero\n"
            "   | \x1B[1;36mhelp\x1B[0m: check it first, such as: if box != zero { ... }\n"
            "\n");
}

TEST_F(CliTest, Empty_Pointer_In_A_Struct_Stops) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    struct Box { count int, next *Box }
    start() int {
      let box Box;
      print(box.next.count);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "");
  EXPECT_EQ(readFile("err.txt"),
            "\n\x1B[1;31merror\x1B[0m: Empty pointer\n"
            "  --> " + path + ":6:13\n"
            "   |\n"
            " 6 |       print(box.next.count);\n"
            "   |             \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this pointer is zero\n"
            "   | \x1B[1;36mhelp\x1B[0m: check it first, such as: if box != zero { ... }\n"
            "\n");
}

TEST_F(CliTest, Address_Through_An_Empty_Pointer_Stops) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    struct Box { counts [4]int }
    func last(box *Box) *int {
      return &box.counts[3];
    }
    start() int {
      let none *Box;
      print(last(none) = zero);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "");
  EXPECT_EQ(readFile("err.txt"),
            "\n\x1B[1;31merror\x1B[0m: Empty pointer\n"
            "  --> " + path + ":5:15\n"
            "   |\n"
            " 5 |       return &box.counts[3];\n"
            "   |               \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this pointer is zero\n"
            "   | \x1B[1;36mhelp\x1B[0m: check it first, such as: if box != zero { ... }\n"
            "\n");
}

TEST_F(CliTest, Empty_Pointer_To_A_Map_Stops) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func add(ages *map[string]int) {
      ages["Awa"] := 36;
    }
    start() int {
      let none *map[string]int;
      add(none);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "");
  EXPECT_EQ(readFile("err.txt"),
            "\n\x1B[1;31merror\x1B[0m: Empty pointer\n"
            "  --> " + path + ":4:7\n"
            "   |\n"
            " 4 |       ages[\"Awa\"] := 36;\n"
            "   |       \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m this pointer is zero\n"
            "   | \x1B[1;36mhelp\x1B[0m: check it first, such as: if box != zero { ... }\n"
            "\n");
}

TEST_F(CliTest, Empty_Pointer_That_Is_Checked_First) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    struct Box { count int, next *Box }
    func total(box *Box) int {
      let sum int := 0;
      while box != zero {
        sum := sum + box.count;
        box := box.next;
      }
      return sum;
    }
    start() int {
      let last Box;
      last.count := 2;
      let first Box;
      first.count := 40;
      first.next := &last;
      print(total(&first), total(zero));
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "42 0");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, French_Empty_Pointer_Stops) {
  auto path = writeSource("program.swa", R"swa(
    dialecte:french;
    structure Boite { nombre entier }
    fonction lire(boite *Boite) entier {
      retourner boite.nombre;
    }
    demarrer() entier {
      variable vide *Boite;
      afficher(lire(vide));
      retourner 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "");
  EXPECT_EQ(readFile("err.txt"),
            "\n\x1B[1;31merreur\x1B[0m: pointeur vide\n"
            "  --> " + path + ":5:17\n"
            "   |\n"
            " 5 |       retourner boite.nombre;\n"
            "   |                 \x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m\x1B[1;31m^\x1B[0m ce pointeur vaut zero\n"
            "   | \x1B[1;36maide\x1B[0m: vérifiez-le avant, comme : si boite != zero { ... }\n"
            "\n");
}

TEST_F(CliTest, French_Index_Outside_A_List_Stops) {
  auto path = writeSource("program.swa", R"swa(
    dialecte:french;
    fonction choisir(notes []entier, i entier) entier {
      retourner notes[i];
    }
    demarrer() entier {
      afficher(choisir([1, 2], 3));
      retourner 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 1);
  EXPECT_EQ(readFile("out.txt"), "");
  EXPECT_EQ(readFile("err.txt"),
            "\n\x1B[1;31merreur\x1B[0m: indice en dehors du tableau\n"
            "  --> " + path + ":4:23\n"
            "   |\n"
            " 4 |       retourner notes[i];\n"
            "   |                       \x1B[1;31m^\x1B[0m l'indice est 3, mais la taille est 2\n"
            "   | \x1B[1;36maide\x1B[0m: vérifiez-le avant, comme : si i >= 0 && i < taille(notes) { ... }\n"
            "\n");
}

TEST_F(CliTest, First_And_Last_Index_Of_A_List) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func change(row []int, i int) int {
      let place *int := &row[i];
      return row[i];
    }
    start() int {
      let row [3]int := [7, 8, 9];
      let last int := size(row) - 1;
      row[last] := 10;
      print(change(row, 0), change(row, last));
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "7 10");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Sanitize_Reports_A_List_Used_After_Release) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    dep "c" { func free(data *int); }
    start() int {
      let row []int;
      if ints::add(&row, 1) != zero { return 1; }
      let first *int := &row[0];
      free(first);
      print(row[0]);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_NE(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 0);
  const std::string report = readFile("err.txt");
  EXPECT_NE(report.find("heap-use-after-free"), std::string::npos) << report;
  EXPECT_NE(report.find("program.swa:9"), std::string::npos) << report;
}

TEST_F(CliTest, Sanitize_Reports_A_List_Released_Twice) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    dep "c" { func free(data *int); }
    start() int {
      let row []int;
      if ints::add(&row, 1) != zero { return 1; }
      let first *int := &row[0];
      free(first);
      ints::release(&row);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_NE(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 0);
  const std::string report = readFile("err.txt");
  EXPECT_NE(report.find("attempting double-free"), std::string::npos) << report;
  EXPECT_NE(report.find("program.swa:9"), std::string::npos) << report;
}

TEST_F(CliTest, Sanitize_Is_Silent_For_A_Correct_Program) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let row []int;
      if ints::add(&row, 7) != zero { return 1; }
      print(row[0]);
      ints::release(&row);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "7");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, List_Is_Freed_At_The_End_Of_Its_Block) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func fill() int {
      let row []int;
      let err error := ints::add(&row, 1);
      if err != zero { return 0; }
      return size(row);
    }
    start() int {
      let i int := 0;
      while i < 100 {
        if fill() != 1 { return 1; }
        i := i + 1;
      }
      print(i);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "100");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, French_List_Is_Freed_At_The_End_Of_Its_Block) {
  auto path = writeSource("program.swa", R"swa(
    dialecte:french;
    demarrer() entier {
      variable i entier := 0;
      tantque i < 3 {
        variable rangee []entier;
        si ints::add(&rangee, i) != zero { retourner 1; }
        i := i + taille(rangee);
      }
      afficher(i);
      retourner 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "3");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Lists_Are_Freed_On_Break_And_Continue) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let i int := 0;
      while true {
        let row []int;
        if ints::add(&row, i) != zero { return 1; }
        i := i + 1;
        if i < 3 {
          let same []int := row;
          continue;
        }
        break;
      }
      print(i);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "3");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Lists_Are_Freed_On_Every_Return) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func pick(stop int) int {
      if stop = 0 { return 0; }
      let first []int;
      if ints::add(&first, 7) != zero { return 9; }
      if stop = 1 { return size(first); }
      let second []int := first;
      return size(first) + size(second);
    }
    start() int {
      print(pick(0), pick(1), pick(2));
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "0 1 2");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Returned_List_Is_Not_Freed) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func pick(second bool) []int {
      let a []int;
      let b []int;
      if ints::add(&a, 1) != zero { return a; }
      if ints::add(&b, 2) != zero { return a; }
      if second { return b; }
      return a;
    }
    start() int {
      let first []int := pick(false);
      let second []int := pick(true);
      print(first[0], second[0]);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "1 2");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, List_Returned_Twice_Is_Freed_Twice) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func twins() ([]int, []int) {
      let row []int;
      if ints::add(&row, 4) != zero { return row, row; }
      return row, row;
    }
    start() int {
      let first []int, second []int := twins();
      first[0] := 5;
      print(first[0], second[0]);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "5 4");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, List_Released_Early_Is_Not_Freed_Again) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let row []int;
      if ints::add(&row, 1) != zero { return 1; }
      ints::release(&row);
      print(size(row));
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "0");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Lists_Inside_Other_Values_Are_Freed) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    struct Box { items []int, extra any }
    start() int {
      let row []int;
      if ints::add(&row, 3) != zero { return 1; }
      let values []any;
      if lists::add(&values, 4) != zero { return 1; }
      let person map[string]any;
      person["values"] := values;
      let boxes [2]Box;
      boxes[1] := Box{items: row, extra: person};
      let by_id map[int][]int;
      by_id[1] := row;
      let all any := person;
      print(size(boxes[1].items), boxes[1].extra, size(by_id), all);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "1 {\"values\": [4]} 1 {\"values\": [4]}");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Struct_Parameter_Frees_Its_Own_Lists) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    struct Box { items []int }
    func change(box Box) int {
      box.items[0] := 9;
      return box.items[0];
    }
    start() int {
      let box Box;
      if ints::add(&box.items, 1) != zero { return 1; }
      print(change(box), box.items[0]);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "9 1");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, List_Parameter_Belongs_To_The_Caller) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func first(items []int) int {
      return items[0];
    }
    start() int {
      let row []int;
      if ints::add(&row, 6) != zero { return 1; }
      print(first(row), first(row), row[0]);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "6 6 6");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Lists_In_A_Big_Variable_Are_Freed) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    struct Big { numbers [40000]int, items []int }
    func make() Big {
      let big Big;
      if ints::add(&big.items, 2) != zero { return big; }
      return big;
    }
    start() int {
      let big Big := make();
      print(big.items[0]);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "2");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Unnamed_List_Is_Freed) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func make(number int) []int {
      let row []int;
      let err error := ints::add(&row, number);
      if err != zero { return row; }
      return row;
    }
    start() int {
      let i int := 0;
      while i < 100 {
        if size(make(i)) != 1 { return 1; }
        i := i + 1;
      }
      print(i);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "100");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, French_Unnamed_List_Is_Freed) {
  auto path = writeSource("program.swa", R"swa(
    dialecte:french;
    fonction creer() []entier {
      variable rangee []entier;
      variable err erreur := ints::add(&rangee, 7);
      si err != zero { retourner rangee; }
      retourner rangee;
    }
    demarrer() entier {
      afficher(taille(creer()), creer()[0]);
      retourner 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "1 7");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Ignored_List_Is_Freed) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func make(number int) []int {
      let row []int;
      let err error := ints::add(&row, number);
      if err != zero { return row; }
      return row;
    }
    start() int {
      make(1);
      print("done");
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "done");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Unnamed_List_In_A_Return_Is_Freed) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func make(number int) []int {
      let row []int;
      let err error := ints::add(&row, number);
      if err != zero { return row; }
      return row;
    }
    func count() int {
      return size(make(1)) + make(5)[0];
    }
    start() int {
      print(count());
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "6");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Unnamed_List_In_A_Loop_Condition_Is_Freed) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func make(number int) []int {
      let row []int;
      let err error := ints::add(&row, number);
      if err != zero { return row; }
      return row;
    }
    start() int {
      let i int := 0;
      while make(i)[0] < 3 {
        i := i + 1;
      }
      print(i);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "3");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Unnamed_List_After_And_Or_Is_Freed) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func make(number int) []int {
      let row []int;
      let err error := ints::add(&row, number);
      if err != zero { return row; }
      return row;
    }
    start() int {
      let i int := 0;
      let count int := 0;
      while i < 4 {
        if i > 1 && make(i)[0] = 2 { count := count + 1; }
        if i > 1 || make(i)[0] = 0 { count := count + 10; }
        i := i + 1;
      }
      print(count);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "31");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Unnamed_List_Passed_To_A_Function_Is_Freed) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func make(number int) []int {
      let row []int;
      let err error := ints::add(&row, number);
      if err != zero { return row; }
      return row;
    }
    func first(items []int) int {
      return items[0];
    }
    start() int {
      print(first(make(4)), first(make(first(make(5)))));
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "4 5");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Unnamed_List_Stored_In_A_List_Is_Freed) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func make() []any {
      let row []any;
      let err error := lists::add(&row, 3);
      if err != zero { return row; }
      return row;
    }
    start() int {
      let all []any;
      if lists::add(&all, make()) != zero { return 1; }
      let value any := make();
      let same []any := make();
      let shown any := all;
      print(shown, value, size(same));
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "[[3]] [3] 1");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Copied_Argument_Is_Freed) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func add_first(to *[]int, from []int) error {
      return ints::add(to, from[0]);
    }
    start() int {
      let row []int;
      let other []int;
      if ints::add(&other, 5) != zero { return 1; }
      if add_first(&row, other) != zero { return 1; }
      let all []any;
      if lists::add(&all, 1) != zero { return 1; }
      if lists::add(&all, all) != zero { return 1; }
      print(row[0], size(all));
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "5 2");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Unnamed_Struct_With_A_List_Is_Freed) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func make(number int) []int {
      let row []int;
      let err error := ints::add(&row, number);
      if err != zero { return row; }
      return row;
    }
    struct Box { items []int }
    func pack(number int) Box {
      return Box{items: make(number)};
    }
    func open(box Box) int {
      return box.items[0];
    }
    start() int {
      let row []int := make(6);
      let box Box;
      box := Box{items: row};
      print(pack(1).items[0], open(pack(2)), open(Box{items: row}), box.items[0]);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "1 2 6 6");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Any_Without_A_Name_Is_Freed) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func make() any {
      let row []any;
      let err error := lists::add(&row, 8);
      if err != zero { return zero; }
      return row;
    }
    start() int {
      let items []any, err error := make();
      let number int, wrong error := make();
      print(size(items), err, number, wrong = zero);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "1 no error 0 false");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Unnamed_Map_Is_Freed) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func make() map[string][]int {
      let rows map[string][]int;
      let row []int;
      if ints::add(&row, 2) != zero { return rows; }
      rows["a"] := row;
      return rows;
    }
    start() int {
      let row []int, err error := make()["a"];
      if err != zero { return 1; }
      print(size(make()), row[0]);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "1 2");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Function_Releases_The_Global_List_It_Received) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    struct Box { items []int }
    let box Box;
    func first(items []int) int {
      ints::release(&box.items);
      return items[0];
    }
    start() int {
      if ints::add(&box.items, 7) != zero { return 1; }
      print(first(box.items), size(box.items));
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "7 0");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, French_Function_Releases_The_Global_List_It_Received) {
  auto path = writeSource("program.swa", R"swa(
    dialecte:french;
    structure Boite { notes []entier }
    variable boite Boite;
    fonction premiere(notes []entier) entier {
      ints::release(&boite.notes);
      retourner notes[0];
    }
    demarrer() entier {
      si ints::add(&boite.notes, 7) != zero { retourner 1; }
      afficher(premiere(boite.notes), taille(boite.notes));
      retourner 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "7 0");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Function_Releases_The_Global_Any_It_Received) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    struct Box { values []any }
    let box Box;
    func first(value any) int {
      lists::release(&box.values);
      let values []any, err error := value;
      if err != zero { return 0; }
      return size(values);
    }
    start() int {
      if lists::add(&box.values, 7) != zero { return 1; }
      print(first(box.values), size(box.values));
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "1 0");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Function_Releases_A_List_Through_A_Struct) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    struct Link { items *[]int }
    func first(link Link, items []int) int {
      ints::release(link.items);
      return items[0];
    }
    start() int {
      let row []int;
      if ints::add(&row, 7) != zero { return 1; }
      print(first(Link{items: &row}, row), size(row));
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "7 0");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Argument_Releases_The_List_Of_Another_Argument) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func clear(items *[]int) int {
      ints::release(items);
      return 1;
    }
    func first(items []int, number int) int {
      return items[0] + number;
    }
    start() int {
      let row []int;
      if ints::add(&row, 7) != zero { return 1; }
      print(first(row, clear(&row) + 1), size(row));
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "9 0");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Replaced_List_Is_Freed) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func make(value int) []int {
      let row []int;
      let err error := ints::add(&row, value);
      if err != zero { return row; }
      return row;
    }
    start() int {
      let row []int := make(1);
      row := make(2);
      print(row[0]);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "2");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, French_Replaced_List_Is_Freed) {
  auto path = writeSource("program.swa", R"swa(
    dialecte:french;
    fonction creer(valeur entier) []entier {
      variable ligne []entier;
      variable err erreur := ints::add(&ligne, valeur);
      si err != zero { retourner ligne; }
      retourner ligne;
    }
    demarrer() entier {
      variable ligne []entier := creer(1);
      ligne := creer(2);
      afficher(ligne[0]);
      retourner 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "2");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, List_Assigned_To_Itself) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func make(value int) []int {
      let row []int;
      let err error := ints::add(&row, value);
      if err != zero { return row; }
      return row;
    }
    start() int {
      let row []int := make(3);
      row := row;
      print(row[0]);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "3");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, List_Replaced_By_A_Function_That_Received_It) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func make(value int) []int {
      let row []int;
      let err error := ints::add(&row, value);
      if err != zero { return row; }
      return row;
    }
    func same(items []int) []int {
      return items;
    }
    start() int {
      let row []int := make(4);
      row := same(row);
      print(row[0]);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "4");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Replaced_Field_Is_Freed) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func make(value int) []int {
      let row []int;
      let err error := ints::add(&row, value);
      if err != zero { return row; }
      return row;
    }
    struct Box { items []int }
    start() int {
      let box Box;
      box.items := make(1);
      box.items := make(5);
      print(box.items[0]);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "5");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Replaced_Struct_Is_Freed) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func make(value int) []int {
      let row []int;
      let err error := ints::add(&row, value);
      if err != zero { return row; }
      return row;
    }
    struct Box { items []int }
    start() int {
      let box Box := Box{items: make(1)};
      box := Box{items: box.items};
      print(box.items[0]);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "1");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Replaced_Element_Is_Freed) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func make(value int) []int {
      let row []int;
      let err error := ints::add(&row, value);
      if err != zero { return row; }
      return row;
    }
    start() int {
      let rows [2][]int := [make(1), make(2)];
      rows[0] := rows[1];
      print(rows[0][0], rows[1][0]);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "2 2");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Replaced_Map_Is_Freed) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let ages map[string]int;
      let others map[string]int;
      ages["Awa"] := 30;
      ages := others;
      print(size(ages));
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "0");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Replaced_Value_Of_A_Key_Is_Freed) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func make(value int) []int {
      let row []int;
      let err error := ints::add(&row, value);
      if err != zero { return row; }
      return row;
    }
    start() int {
      let rows map[string][]int;
      rows["a"] := make(1);
      rows["a"] := make(2);
      print(size(rows));
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "1");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Replaced_Any_Is_Freed) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let row []any;
      if lists::add(&row, 7) != zero { return 1; }
      let value any := row;
      value := row;
      value := 8;
      print(value);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "8");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, List_Stored_Inside_Itself) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let row []any;
      if lists::add(&row, 7) != zero { return 1; }
      row[0] := row;
      let inside []any, err error := row[0];
      if err != zero { return 1; }
      print(size(inside), inside[0]);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "1 7");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, List_Replaced_With_Its_Error_Is_Freed) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func make(value int) []int {
      let row []int;
      let err error := ints::add(&row, value);
      if err != zero { return row; }
      return row;
    }
    func read() ([]int, error) {
      return make(6), zero;
    }
    start() int {
      let row []int := make(1);
      let err error := zero;
      row, err := read();
      if err != zero { return 1; }
      print(row[0]);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "6");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Function_Replaces_The_List_It_Received) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func make(value int) []int {
      let row []int;
      let err error := ints::add(&row, value);
      if err != zero { return row; }
      return row;
    }
    func replace(items []int) int {
      let i int := 0;
      while i < 10 {
        if i = 5 { return items[0]; }
        items := make(i);
        i := i + 1;
      }
      return 0;
    }
    start() int {
      let row []int := make(42);
      let last int := replace(row);
      print(last, row[0]);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "4 42");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Function_Replaces_An_Item_Of_A_List_It_Received_Twice) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func make(value int) []int {
      let row []int;
      let err error := ints::add(&row, value);
      if err != zero { return row; }
      return row;
    }
    func replace(rows [][]int, first []int) int {
      rows[0] := make(8);
      return first[0];
    }
    start() int {
      let rows [2][]int := [make(1), make(2)];
      let kept int := replace(rows, rows[0]);
      print(kept, rows[0][0]);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "1 8");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Value_Grows_The_List_That_Receives_It) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    func make(value int) []int {
      let row []int;
      let err error := ints::add(&row, value);
      if err != zero { return row; }
      return row;
    }
    func grow(items *[]int) int {
      let i int := 0;
      while i < 1000 {
        if ints::add(items, 9) != zero { return 1; }
        i := i + 1;
      }
      return 5;
    }
    start() int {
      let row []int := make(1);
      row[0] := grow(&row);
      print(row[0], size(row));
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("ASAN_OPTIONS=detect_leaks=1 ./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "5 1001");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Sanitize_Does_Not_Report_A_Forgotten_Release) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      let text string, err error := ints::to_string(7);
      if err != zero { return 1; }
      print(text);
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  ASSERT_EQ(run({"build", path, "-o", "program", "--sanitize"}, out, err), 0) << out;
  EXPECT_EQ(WEXITSTATUS(std::system("./program > out.txt 2> err.txt")), 0);
  EXPECT_EQ(readFile("out.txt"), "7");
  EXPECT_EQ(readFile("err.txt"), "");
}

TEST_F(CliTest, Sanitize_Is_Refused_In_A_Release_Build) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      return 0;
    }
  )swa");
  std::filesystem::current_path(dir);

  std::string out, err;
  EXPECT_EQ(run({"build", path, "--release", "--sanitize"}, out, err), 1);
  EXPECT_EQ(out, "");
  EXPECT_EQ(err, "error: --sanitize is only for testing; build without --release\n");
  EXPECT_FALSE(std::filesystem::exists("program"));
}

TEST_F(CliTest, Test_With_Sanitize_Reports_A_Write_Outside_The_Memory) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    struct Numbers { at [1000000]int }
    dep "c" { func malloc(bytes int64) *Numbers; }
    test "good" {
      assert_equal 1, 1;
    }
    test "too far" {
      let data *Numbers := malloc(16);
      data.at[4] := 7;
    }
    test "last" {
      assert_equal 1, 1;
    }
  )swa");

  std::string out, err;
  EXPECT_NE(run({"test", path, "--sanitize"}, out, err), 0);
  EXPECT_EQ(out, "[RUN] swa_test_good\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n"
                 "[RUN] swa_test_too_far\n");
  EXPECT_NE(err.find("heap-buffer-overflow"), std::string::npos) << err;
  EXPECT_NE(err.find("program.swa:10"), std::string::npos) << err;
}

TEST_F(CliTest, Test_With_Sanitize_Is_Silent_For_A_Correct_File) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    test "a list" {
      let row []int;
      assert_equal ints::add(&row, 7), zero;
      assert_equal row[0], 7;
    }
  )swa");

  std::string out, err;
  EXPECT_EQ(run({"test", path, "--sanitize"}, out, err), 0);
  EXPECT_EQ(out, "[RUN] swa_test_a_list\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n");
  EXPECT_EQ(err, "");
}

TEST_F(CliTest, Test_With_Sanitize_Continues_After_A_Failed_Assertion) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    test "wrong" {
      assert_equal 1, 2;
    }
    test "right" {
      assert_equal 1, 1;
    }
  )swa");

  std::string out, err;
  EXPECT_EQ(run({"test", path, "--sanitize"}, out, err), 1);
  EXPECT_EQ(out, "[RUN] swa_test_wrong\n"
                 "  -> \x1B[31m[FAIL]\x1B[0m Expected 2, but got 1\n"
                 "[RUN] swa_test_right\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n");
  EXPECT_EQ(err, "");
}

TEST_F(CliTest, Test_With_Sanitize_When_There_Is_No_Memory_Left) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    dep "c" { func malloc(bytes int64) *byte; }
    test "no memory" {
      assert_equal malloc(1000000000000000000) = zero, true;
    }
  )swa");

  std::string out, err;
  EXPECT_EQ(run({"test", path, "--sanitize"}, out, err), 0) << err;
  EXPECT_EQ(out, "[RUN] swa_test_no_memory\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n");
}

TEST_F(CliTest, Test_With_Sanitize_And_A_Local_Library) {
  buildTripleLibrary();
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    dep "./vendor/triple" { func triple(x int) int; }
    test "triple" {
      assert_equal triple(14), 42;
    }
  )swa");

  std::string out, err;
  EXPECT_EQ(run({"test", path, "--sanitize"}, out, err), 0);
  EXPECT_EQ(out, "[RUN] swa_test_triple\n"
                 "  -> \x1B[32m[PASS]\x1B[0m\n");
  EXPECT_EQ(err, "");
}

TEST_F(CliTest, Sanitize_Finds_No_Mistake_In_Bytes) {
  assertNoMemoryMistake("std/bytes.swa");
}

TEST_F(CliTest, Sanitize_Finds_No_Mistake_In_Characters) {
  assertNoMemoryMistake("std/characters.swa");
}

TEST_F(CliTest, Sanitize_Finds_No_Mistake_In_Files) {
  assertNoMemoryMistake("std/files.swa");
}

TEST_F(CliTest, Sanitize_Finds_No_Mistake_In_Floats) {
  assertNoMemoryMistake("std/floats.swa");
}

TEST_F(CliTest, Sanitize_Finds_No_Mistake_In_Int64s) {
  assertNoMemoryMistake("std/int64s.swa");
}

TEST_F(CliTest, Sanitize_Finds_No_Mistake_In_Ints) {
  assertNoMemoryMistake("std/ints.swa");
}

TEST_F(CliTest, Sanitize_Finds_No_Mistake_In_Lists) {
  assertNoMemoryMistake("std/lists.swa");
}

TEST_F(CliTest, Sanitize_Finds_No_Mistake_In_Maps) {
  assertNoMemoryMistake("std/maps.swa");
}

TEST_F(CliTest, Sanitize_Finds_No_Mistake_In_Math) {
  assertNoMemoryMistake("std/math.swa");
}

TEST_F(CliTest, Sanitize_Finds_No_Mistake_In_Memory) {
  assertNoMemoryMistake("std/memory.swa");
}

TEST_F(CliTest, Sanitize_Finds_No_Mistake_In_Paths) {
  assertNoMemoryMistake("std/paths.swa");
}

TEST_F(CliTest, Sanitize_Finds_No_Mistake_In_Random) {
  assertNoMemoryMistake("std/random.swa");
}

TEST_F(CliTest, Sanitize_Finds_No_Mistake_In_String_Lists) {
  assertNoMemoryMistake("std/string_lists.swa");
}

TEST_F(CliTest, Sanitize_Finds_No_Mistake_In_Strings) {
  assertNoMemoryMistake("std/strings.swa");
}

TEST_F(CliTest, Sanitize_Finds_No_Mistake_In_Errno) {
#ifdef __APPLE__
  assertNoMemoryMistake("std/macos/errno.swa");
#else
  assertNoMemoryMistake("std/linux/errno.swa");
#endif
}

TEST_F(CliTest, Sanitize_Finds_No_Mistake_In_Json) {
  assertNoMemoryMistake("tests/std/json_tests.swa");
}

TEST_F(CliTest, Sanitize_Finds_No_Mistake_In_Raylib) {
  if (!isInstalled("raylib")) {
    GTEST_SKIP() << "raylib is not installed";
  }
  assertNoMemoryMistake("std/raylib.swa");
}

TEST_F(CliTest, Sanitize_Finds_No_Mistake_In_Sqlite) {
  if (!isInstalled("sqlite3")) {
    GTEST_SKIP() << "sqlite3 is not installed";
  }
  assertNoMemoryMistake("std/sqlite.swa");
}

TEST_F(CliTest, Sanitize_Is_Refused_With_Run) {
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      return 0;
    }
  )swa");

  std::string out, err;
  EXPECT_EQ(run({"run", path, "--sanitize"}, out, err), 1);
  EXPECT_EQ(err, "Unknown option: --sanitize\n" + USAGE);
}

TEST_F(CliTest, Module_Named_Ints_Cannot_Divide_By_A_Variable) {
  writeSource("ints.swa", R"swa(
    dialect:english;
    func divide(total int, count int) int {
      return total / count;
    }
  )swa");
  auto path = writeSource("program.swa", R"swa(
    dialect:english;
    start() int {
      print(ints::divide(4, 2));
      return 0;
    }
  )swa");

  std::string out, err;
  EXPECT_EQ(run({"run", path}, out, err), 1);
  EXPECT_NE(out.find("This division may be impossible"), std::string::npos)
      << out;
  EXPECT_NE(out.find("ints.swa:4:22"), std::string::npos) << out;
}
