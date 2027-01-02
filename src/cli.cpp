#include <cli.h>
#include <compiler/compiler.h>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

namespace {

const char *USAGE =
    "Usage: swa run <file> [--emit-llvm] [--debug]\n"
    "       swa test <file> [--sanitize] [--emit-llvm] [--debug]\n"
    "       swa build <file> [-o <output>] [--release | --sanitize] "
    "[--emit-llvm] [--debug]\n"
    "       swa --version\n";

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

bool isSameFile(const std::string &a, const std::string &b) {
  return std::filesystem::weakly_canonical(a) ==
         std::filesystem::weakly_canonical(b);
}

} // namespace

int runCli(const std::vector<std::string> &args) {
  if (args.size() == 1 && args[0] == "--version") {
    std::cout << "swa " << SWA_VERSION << "\n";
    return 0;
  }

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

  SwaCompiler swa;
  bool release = false;
  const std::string stem = std::filesystem::path(path).stem().string();
  std::string output = stem;
  for (size_t i = 2; i < args.size(); ++i) {
    if (args[i] == "--emit-llvm") {
      swa.LLVMOutputPath = stem + ".ll";
    } else if (args[i] == "--debug") {
      swa.Debug = true;
    } else if (command == "build" && args[i] == "--release") {
      release = true;
    } else if (command != "run" && args[i] == "--sanitize") {
      swa.Sanitize = true;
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

  if (release && swa.Sanitize) {
    std::cerr << "error: --sanitize is only for testing; build without "
                 "--release\n";
    return 1;
  }

  if (!swa.LLVMOutputPath.empty() && isSameFile(swa.LLVMOutputPath, path)) {
    std::cerr << "error: --emit-llvm would overwrite " << path << "\n";
    return 1;
  }

  try {
    if (command == "run") {
      return swa.Run(source, path);
    }
    if (command == "test") {
      swa.EmitDebugInfo = swa.Sanitize;
      return swa.Test(source, path);
    }

    if (isSameFile(output, path)) {
      std::cerr << "error: the executable would overwrite " << path
                << "; choose another name with -o\n";
      return 1;
    }

    swa.EmitDebugInfo = !release;
    std::cout << "Building in " << (release ? "release" : "debug")
              << " mode...\n";
    return swa.Build(source, path, output);
  } catch (const std::exception &err) {
    std::cerr << "error: " << err.what() << "\n";
    return 1;
  }
}
