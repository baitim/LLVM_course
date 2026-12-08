#include "parser.hpp"

#include "llvm/ExecutionEngine/ExecutionEngine.h"
#include "llvm/ExecutionEngine/GenericValue.h"
#include "llvm/ExecutionEngine/MCJIT.h"
#include "llvm/IR/Verifier.h"
#include "llvm/Support/TargetSelect.h"

#include <cstdio>
#include <memory>

extern "C" {
#include "../../HW1/sim.h"
void displayInit();
void displayFlush();
void displayExit();
}
extern FILE *yyin;

using namespace llvm;

static int run(std::unique_ptr<Module> module, Function *mainFn) {
  InitializeNativeTarget();
  InitializeNativeTargetAsmPrinter();

  auto *pixel = module->getFunction("simPutPixel");
  auto *flush = module->getFunction("simFlush");
  auto *random = module->getFunction("simRand");
  bool graphics = !pixel->use_empty() || !flush->use_empty();
  std::string error;
  std::unique_ptr<ExecutionEngine> engine(
      EngineBuilder(std::move(module)).setEngineKind(EngineKind::JIT).setErrorStr(&error).create());
  if (!engine)
    throw std::runtime_error(error);
  engine->addGlobalMapping(pixel, reinterpret_cast<void *>(simPutPixel));
  engine->addGlobalMapping(flush, reinterpret_cast<void *>(displayFlush));
  engine->addGlobalMapping(random, reinterpret_cast<void *>(simRand));
  engine->finalizeObject();

  if (graphics)
    displayInit();
  GenericValue result = engine->runFunction(mainFn, {});
  if (graphics)
    displayExit();
  outs() << result.IntVal.getSExtValue() << '\n';
  return 0;
}

int main(int argc, char **argv) {
  if (argc != 3 || (std::string(argv[1]) != "--emit-ir" && std::string(argv[1]) != "--run")) {
    errs() << "usage: heatc <--emit-ir|--run> file.heat\n";
    return 1;
  }
  std::unique_ptr<FILE, decltype(&std::fclose)> input(std::fopen(argv[2], "rb"), std::fclose);
  if (!input) {
    std::perror(argv[2]);
    return 1;
  }
  yyin = input.get();
  try {
    LLVMContext context;
    auto module = std::make_unique<Module>(argv[2], context);
    Compiler compiler(*module);
    yy::parser parser(compiler);
    if (parser.parse())
      return 1;
    auto *mainFn = module->getFunction("heat.main");
    if (!mainFn || !mainFn->arg_empty())
      throw std::runtime_error("expected entry point fn main()");
    if (verifyModule(*module, &errs()))
      return 1;
    if (std::string(argv[1]) == "--emit-ir") {
      module->print(outs(), nullptr);
      return 0;
    }
    return run(std::move(module), mainFn);
  } catch (const std::exception &error) {
    errs() << argv[2] << ":" << error.what() << '\n';
    return 1;
  }
}
