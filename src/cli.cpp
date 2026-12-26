#include <cli.h>
#include <compiler/compiler.h>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

namespace {

const char *USAGE = "Usage: swa run <file>\n"
                    "       swa test <file>\n"
                    "       swa build <file> [-o <output>] [--release]\n";

bool readFile(const std::string &path, std::string &contents) {
  if (!std::filesystem::is_regular_file(path)) {
    return false;
  }

  std::ifstream file(path, std::ios::binary);
  std::ostringstream buffer;
  buffer << file.rdbuf();
  if (!file) {
    return false;
  }

  contents = buffer.str();
  return true;
}

} // namespace

int runCli(const std::vector<std::string> &args) {
  if (args.size() < 2) {
    std::cerr << USAGE;
    return 1;
  }

  const std::string &command = args[0];
  const std::string &path = args[1];
  if (command != "run" && command != "build" && command != "test") {
    std::cerr << "Unknown subcommand: " << command << "\n" << USAGE;
    return 1;
  }

  std::string source;
  if (!readFile(path, source)) {
    std::cerr << "error: cannot read " << path << "\n";
    return 1;
  }

  bool release = false;
  std::string output = std::filesystem::path(path).stem().string();
  for (size_t i = 2; i < args.size(); ++i) {
    if (command == "build" && args[i] == "--release") {
      release = true;
    } else if (command == "build" && args[i] == "-o") {
      if (i + 1 == args.size()) {
        std::cerr << "error: -o needs an output path\n";
        return 1;
      }
      output = args[++i];
    } else {
      std::cerr << "Unknown option: " << args[i] << "\n" << USAGE;
      return 1;
    }
  }

  SwaCompiler swa;
  try {
    if (command == "run") {
      return swa.Run(source, path);
    }
    if (command == "test") {
      return swa.Test(source, path);
    }

    if (std::filesystem::weakly_canonical(output) ==
        std::filesystem::weakly_canonical(path)) {
      std::cerr << "error: the executable would overwrite " << path
                << "; choose another name with -o\n";
      return 1;
    }

    std::cout << "Building in " << (release ? "release" : "debug")
              << " mode...\n";
    return swa.Build(source, path, output);
  } catch (const std::exception &err) {
    std::cerr << "error: " << err.what() << "\n";
    return 1;
  }
}
