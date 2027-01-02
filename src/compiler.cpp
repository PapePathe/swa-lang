#include <compiler/codegen.h>
#include <compiler/declaration.h>
#include <compiler/modules.h>
#include <compiler/typechecker.h>
#include <errors/codegen_errors.h>
#include <lexer/lexer.h>

#include <llvm/Bitcode/BitcodeWriter.h>
#include <llvm/Config/llvm-config.h>
#include <llvm/ExecutionEngine/ExecutionEngine.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/LegacyPassManager.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/PassManager.h>
#include <llvm/IR/Verifier.h>
#include <llvm/MC/TargetRegistry.h>
#include <llvm/Passes/PassBuilder.h>
#include <llvm/Passes/StandardInstrumentations.h>
#include <llvm/Support/CodeGen.h>
#include <llvm/Support/DynamicLibrary.h>
#include <llvm/Support/FileSystem.h>
#include <llvm/Support/Program.h>
#include <llvm/Support/TargetSelect.h>
#include <llvm/Support/raw_ostream.h>
#include <llvm/Target/TargetMachine.h>
#include <llvm/Target/TargetOptions.h>
#include <llvm/TargetParser/Host.h>
#include <llvm/TargetParser/Triple.h>
#include <llvm/Transforms/IPO/GlobalDCE.h>
#include <llvm/Transforms/IPO/Internalize.h>
#include <llvm/Transforms/Instrumentation/AddressSanitizer.h>

#include <compiler/codegen.h>
#include <compiler/compiler.h>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <functional>
#include <iostream>

#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

void initTargetTripleAndDataLayout(llvm::Module *TheModule);
std::unique_ptr<llvm::TargetMachine> createHostTargetMachine(
    llvm::CodeGenOptLevel level = llvm::CodeGenOptLevel::Default);

static void loadDepLibraries(const SwaCompilerDriver &driver) {
  llvm::sys::DynamicLibrary::LoadLibraryPermanently(nullptr);
  for (const auto &library : driver.DepLibraries) {
    if (isLibraryPath(library)) {
      std::string reason;
      if (llvm::sys::DynamicLibrary::LoadLibraryPermanently(library.c_str(),
                                                            &reason)) {
        throw std::runtime_error("cannot load the library " + reason);
      }
    } else if (library != "c") {
      llvm::sys::DynamicLibrary::LoadLibraryPermanently(
          ("lib" + library + ".so").c_str());
    }
  }

  for (const auto &[name, function] : driver.DepFunctions) {
    if (!llvm::sys::DynamicLibrary::SearchForAddressOfSymbol(function.CName)) {
      throw std::runtime_error("cannot find C function '" + function.CName +
                               "' from dep \"" + function.Library + "\"");
    }
  }
}

static void
runPasses(llvm::Module &module, llvm::TargetMachine *targetMachine,
          const std::function<llvm::ModulePassManager(llvm::PassBuilder &)>
              &passesFrom) {
  llvm::LoopAnalysisManager LAM;
  llvm::FunctionAnalysisManager FAM;
  llvm::CGSCCAnalysisManager CGAM;
  llvm::ModuleAnalysisManager MAM;

  llvm::PassBuilder PB(targetMachine);

  PB.registerModuleAnalyses(MAM);
  PB.registerCGSCCAnalyses(CGAM);
  PB.registerFunctionAnalyses(FAM);
  PB.registerLoopAnalyses(LAM);
  PB.crossRegisterProxies(LAM, FAM, CGAM, MAM);

  passesFrom(PB).run(module, MAM);
}

static void removeUnusedFunctions(llvm::Module &module) {
  runPasses(module, nullptr, [](llvm::PassBuilder &) {
    llvm::ModulePassManager passes;
    passes.addPass(llvm::InternalizePass([](const llvm::GlobalValue &value) {
      const auto name = value.getName();
      return name == "main" || name.starts_with("main.");
    }));
    passes.addPass(llvm::GlobalDCEPass());
    return passes;
  });
}

static std::unique_ptr<SwaCompilerDriver>
analyzeProgram(BlockExpr *program,
               const std::vector<std::unique_ptr<Test_Expr>> &tests,
               std::unique_ptr<SwaCompilerDriver> driver) {
  DeclarationVisitor decl = DeclarationVisitor(std::move(driver));
  program->Accept(decl);
  driver = decl.finalize();

  TypeCheckVisitor check = TypeCheckVisitor(std::move(driver));
  check.visitProgram(program, tests);
  check.checkErrors();

  return check.finalize();
}

static void addDebugInfo(SwaCompilerDriver &driver, const BlockExpr &program,
                         const SourceManager &sm) {
  driver.DebugInfo = std::make_unique<DebugInfoEmitter>(*driver.Module, sm);
  for (const auto &stmt : program.Exprs) {
    if (auto *definition = dynamic_cast<StructDefExpr *>(stmt.get())) {
      driver.DebugInfo->addStruct(definition);
    }
  }
}

std::unique_ptr<SwaCompilerDriver>
SwaCompiler::compile(const std::string &source, const std::string &sourceName,
                     SourceManager &sm, bool testMode) {
  auto loaded = loadProgram(source, sourceName, sm);
  auto &program = loaded.Program;
  if (!testMode) {
    loaded.Tests.clear();
  }

  auto driver = std::make_unique<SwaCompilerDriver>(
      testMode ? "swa_test_module" : "swa_module", testMode);
  driver->Debug = Debug;
  driver->Sources = &sm;
  initTargetTripleAndDataLayout(driver->Module.get());
  driver = analyzeProgram(program.get(), loaded.Tests, std::move(driver));
  if (EmitDebugInfo) {
    addDebugInfo(*driver, *program, sm);
  }

  CodeGenVisitor gen = CodeGenVisitor(std::move(driver));
  auto testNames = gen.visitProgram(program.get(), loaded.Tests);
  if (testMode) {
    gen.generateTestEntrypoint(testNames);
  }
  driver = gen.finalize();

  if (driver->DebugInfo) {
    driver->DebugInfo->finalize();
  }
  if (!LLVMOutputPath.empty()) {
    dumpModuleToFile(driver->Module.get(), LLVMOutputPath);
  }
  verifyModule(driver->Module.get());
  removeUnusedFunctions(*driver->Module);
  return driver;
}

static int runMain(SwaCompilerDriver &driver) {
  loadDepLibraries(driver);
  llvm::ExecutionEngine *engine =
      llvm::EngineBuilder(std::move(driver.Module)).create();
  auto Fn = engine->FindFunctionNamed("main");
  if (!Fn) {
    throw std::runtime_error("Function main not defined");
  }
  return engine->runFunctionAsMain(Fn, std::vector<std::string>(), nullptr);
}

static int reportErrors(const SourceManager &sm,
                        const std::function<int()> &action) {
  try {
    return action();
  } catch (const CodegenError &err) {
    err.emitDiagnostic(sm, messagesFor(sm.getDialect()).codegenErrorWord);
  } catch (const SwaError &err) {
    err.emitDiagnostic(sm, messagesFor(sm.getDialect()).errorWord);
  } catch (const TypeCheckVisitorException &err) {
    err.emitDiagnostic(sm);
  }
  return 1;
}

int SwaCompiler::Run(const std::string &_source,
                     const std::string &sourceName) {
  SourceManager sm(_source, sourceName);
  return reportErrors(sm, [&] {
    auto driver = compile(_source, sourceName, sm, false);
    return runMain(*driver);
  });
}

namespace {

class TemporaryFile {
  llvm::SmallString<128> path;

public:
  explicit TemporaryFile(const std::string &extension) {
    if (auto ec = llvm::sys::fs::createTemporaryFile("swa", extension, path)) {
      throw std::runtime_error("cannot create a temporary file: " +
                               ec.message());
    }
  }
  TemporaryFile(const TemporaryFile &) = delete;
  TemporaryFile &operator=(const TemporaryFile &) = delete;
  ~TemporaryFile() { llvm::sys::fs::remove(path); }

  std::string Path() const { return path.str().str(); }
};

} // namespace

void SwaCompiler::generateExecutable(SwaCompilerDriver &driver,
                                     const std::string &linker,
                                     const std::string &outputPath) {
  auto targetMachine =
      createHostTargetMachine(EmitDebugInfo ? llvm::CodeGenOptLevel::None
                                            : llvm::CodeGenOptLevel::Default);
  if (Sanitize) {
    addSanitizer(driver.Module.get(), targetMachine.get());
  }
  const TemporaryFile object("o");
  emitObjectFile(driver.Module.get(), targetMachine.get(), object.Path());
  link(linker, object.Path(), outputPath, driver.DepLibraries, Sanitize);
}

static int runProgram(const std::string &program) {
  std::string problem;
  const int status = llvm::sys::ExecuteAndWait(program, {program}, std::nullopt,
                                               {}, 0, 0, &problem);
  if (status < 0) {
    throw std::runtime_error("the tests stopped: " + problem);
  }
  return status;
}

int SwaCompiler::Test(const std::string &_source,
                      const std::string &sourceName) {
  SourceManager sm(_source, sourceName);
  return reportErrors(sm, [&] {
    auto driver = compile(_source, sourceName, sm, true);
    if (!Sanitize) {
      return runMain(*driver);
    }
    const TemporaryFile program("test");
    generateExecutable(*driver, findLinker(), program.Path());
    return runProgram(program.Path());
  });
}

int SwaCompiler::Build(const std::string &_source,
                       const std::string &sourceName,
                       const std::string &outputPath) {
  SourceManager sm(_source, sourceName);
  return reportErrors(sm, [&] {
    auto driver = compile(_source, sourceName, sm, false);
    const std::string linker = findLinker();
    std::cout << "Linking executable: " << outputPath << "..." << std::endl;
    generateExecutable(*driver, linker, outputPath);
    std::cout << "Successfully generated " << outputPath << std::endl;
    return 0;
  });
}

void dumpModuleToFile(llvm::Module *module, const std::string &filename) {
  std::error_code errorCode;

  llvm::raw_fd_ostream fileStream(filename, errorCode, llvm::sys::fs::OF_None);

  if (errorCode) {
    throw std::runtime_error("cannot write " + filename + ": " +
                             errorCode.message());
  }

  module->print(fileStream, nullptr);

  fileStream.flush();
}

static void turnOffLeakReports(llvm::Module &module) {
  llvm::IRBuilder<> builder(module.getContext());
  auto *options = llvm::Function::Create(
      llvm::FunctionType::get(builder.getPtrTy(), false),
      llvm::Function::ExternalLinkage, "__asan_default_options", module);
  builder.SetInsertPoint(
      llvm::BasicBlock::Create(module.getContext(), "entry", options));
  builder.CreateRet(
      builder.CreateGlobalString("detect_leaks=0:allocator_may_return_null=1"));
}

void addSanitizer(llvm::Module *module, llvm::TargetMachine *targetMachine) {
  for (auto &function : *module) {
    if (!function.isDeclaration()) {
      function.addFnAttr(llvm::Attribute::SanitizeAddress);
    }
  }
  turnOffLeakReports(*module);

  runPasses(*module, targetMachine, [](llvm::PassBuilder &) {
    llvm::ModulePassManager passes;
    passes.addPass(llvm::AddressSanitizerPass(llvm::AddressSanitizerOptions()));
    return passes;
  });
}

void emitObjectFile(llvm::Module *TheModule, llvm::TargetMachine *TargetMachine,
                    const std::string &objectFile) {
  auto TargetTriple = llvm::sys::getDefaultTargetTriple();
  TheModule->setTargetTriple(llvm::Triple(TargetTriple));
  TheModule->setDataLayout(TargetMachine->createDataLayout());

  std::error_code EC;
  llvm::raw_fd_ostream dest(objectFile, EC, llvm::sys::fs::OF_None);

  if (EC) {
    throw std::runtime_error("cannot open " + objectFile + ": " + EC.message());
  }

  const auto level = TargetMachine->getOptLevel() == llvm::CodeGenOptLevel::None
                         ? llvm::OptimizationLevel::O0
                         : llvm::OptimizationLevel::O2;
  runPasses(*TheModule, TargetMachine, [level](llvm::PassBuilder &builder) {
    return builder.buildPerModuleDefaultPipeline(level);
  });

  llvm::legacy::PassManager CodeGenPass;
  if (TargetMachine->addPassesToEmitFile(CodeGenPass, dest, nullptr,
                                         llvm::CodeGenFileType::ObjectFile)) {
    throw std::runtime_error("the target cannot emit an object file");
  }

  CodeGenPass.run(*TheModule);
  dest.flush();
}

std::string findLinker() {
  const std::string versioned = "clang-" + std::to_string(LLVM_VERSION_MAJOR);
  for (const std::string &name :
       {std::string("clang"), versioned, std::string("cc"),
        std::string("gcc")}) {
    if (auto program = llvm::sys::findProgramByName(name)) {
      return *program;
    }
  }
  throw std::runtime_error("cannot find clang, cc or gcc to link with");
}

static void linkLibraryFile(std::vector<std::string> &args,
                            const std::filesystem::path &library,
                            const std::string &executableName) {
#ifdef __APPLE__
  const std::string executableFolder = "@executable_path";
#else
  const std::string executableFolder = "$ORIGIN";
#endif

  const auto folder = library.parent_path();
  const auto executable = std::filesystem::weakly_canonical(
      std::filesystem::absolute(executableName));
  const auto relativeFolder =
      folder.lexically_relative(executable.parent_path()).string();
  const std::string name = library.stem().string().substr(strlen("lib"));

  args.insert(args.end(),
              {"-L" + folder.string(), "-l" + name, "-Xlinker", "-rpath",
               "-Xlinker", executableFolder + "/" + relativeFolder});
}

void link(const std::string &linker, const std::string &objectFile,
          const std::string &executableName,
          const std::set<std::string> &libraries, bool sanitize) {
  std::vector<std::string> args = {linker, objectFile, "-o", executableName};
  for (const auto &library : libraries) {
    if (isLibraryPath(library)) {
      linkLibraryFile(args, library, executableName);
    } else if (library != "c") {
      args.push_back("-l" + library);
    }
  }

  if (sanitize) {
    args.push_back("-fsanitize=address");
  }

  std::vector<llvm::StringRef> argRefs(args.begin(), args.end());
  int result = llvm::sys::ExecuteAndWait(linker, argRefs);

  if (result != 0) {
    const std::string help =
        sanitize ? "\n--sanitize needs the AddressSanitizer library: install "
                   "compiler-rt for clang, or libasan for gcc"
                 : "";
    throw std::runtime_error("Linking failed with exit code " +
                             std::to_string(result) + help);
  }
}

void verifyModule(llvm::Module *module) {
  if (llvm::verifyModule(*module, &llvm::errs())) {
    llvm::errs()
        << "> Fatal Error: Generated LLVM IR is structurally malformed!\n";
    std::exit(1);
  }
}

std::unique_ptr<llvm::TargetMachine>
createHostTargetMachine(llvm::CodeGenOptLevel level) {
  llvm::InitializeAllTargetInfos();
  llvm::InitializeAllTargetMCs();
  llvm::InitializeNativeTarget();
  llvm::InitializeNativeTargetAsmPrinter();
  llvm::InitializeNativeTargetAsmParser();
  auto TargetTriple = llvm::sys::getDefaultTargetTriple();

  std::string Error;
  auto Target = llvm::TargetRegistry::lookupTarget(TargetTriple, Error);
  if (!Target) {
    throw std::runtime_error("Cannot find target " + TargetTriple + ": " +
                             Error);
  }

  const bool isX86 =
      llvm::Triple(TargetTriple).getArch() == llvm::Triple::x86_64;
  auto CPU = isX86 ? "x86-64-v2" : "generic";
  auto Features = "";
  llvm::TargetOptions opt;
  auto RM = llvm::Reloc::Model::PIC_;
  return std::unique_ptr<llvm::TargetMachine>(Target->createTargetMachine(
      TargetTriple, CPU, Features, opt, RM, std::nullopt, level));
}

void initTargetTripleAndDataLayout(llvm::Module *TheModule) {
  auto targetMachine = createHostTargetMachine();
  TheModule->setTargetTriple(targetMachine->getTargetTriple());
  TheModule->setDataLayout(targetMachine->createDataLayout());
}
