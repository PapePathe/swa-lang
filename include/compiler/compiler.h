#include <lexer/keywords.h>
#include <llvm/ExecutionEngine/ExecutionEngine.h>
#include <llvm/IR/DIBuilder.h>
#include <llvm/IR/DebugInfoMetadata.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <memory>
#include <parser/parser.h>
#include <set>
#include <string>

class SwaCompilerDriver;

class SwaCompiler {
private:
  std::unique_ptr<SwaCompilerDriver> compile(const std::string &source,
                                             const std::string &sourceName,
                                             SourceManager &sm, bool testMode);

public:
  bool Debug = false;
  bool EmitDebugInfo = false;
  bool Sanitize = false;
  std::string LLVMOutputPath;

  SwaCompiler() {}
  int Build(const std::string &_source,
            const std::string &sourceName = "swa_source",
            const std::string &outputPath = "output");
  int Run(const std::string &_source,
          const std::string &sourceName = "swa_source");
  int Test(const std::string &_source,
           const std::string &sourceName = "swa_source");
};

void link(const std::string &objectFile, const std::string &executableName,
          const std::set<std::string> &libraries = {}, bool sanitize = false);
void addSanitizer(llvm::Module *module, llvm::TargetMachine *targetMachine);
void verifyModule(llvm::Module *module);
void dumpModuleToFile(llvm::Module *module, const std::string &filename);
void emitObjectFile(llvm::Module *TheModule, llvm::TargetMachine *TargetMachine,
                    const std::string &objectFile);
