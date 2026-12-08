#pragma once

#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/Module.h"

#include <map>
#include <string>
#include <vector>

using Names = std::vector<std::string>;
using Values = std::vector<llvm::Value *>;

struct IfBlocks {
  llvm::BasicBlock *otherwise;
  llvm::BasicBlock *end;
};

struct LoopBlocks {
  llvm::BasicBlock *test;
  llvm::BasicBlock *end;
};

class Compiler {
  using Locals = std::map<std::string, llvm::Value *>;
  std::vector<Locals> scopes;
  std::map<std::string, llvm::ConstantInt *> constants;
  llvm::Function *function = nullptr;

  llvm::Value *findLocal(const std::string &name);
  void checkGlobal(const std::string &name, int line);
  llvm::BasicBlock *block(const char *name);

public:
  llvm::Module &module;
  llvm::IRBuilder<> ir;
  llvm::FunctionCallee pixel, flush, random;

  explicit Compiler(llvm::Module &module);
  void constant(const std::string &name, uint32_t value, int line);
  void grid(const std::string &name, uint32_t size, int line);
  void beginFunction(const std::string &name, const Names &params, int line);
  void endFunction(llvm::Value *result);
  void openScope() { scopes.emplace_back(); }
  void closeScope() { scopes.pop_back(); }
  void local(const std::string &name, llvm::Value *initial, int line);
  llvm::Value *variable(const std::string &name, int line);
  llvm::Value *read(const std::string &name, int line);
  llvm::Value *element(const std::string &name, llvm::Value *index, int line);
  llvm::Value *call(const std::string &name, const Values &args, int line);
  llvm::Value *compare(llvm::CmpInst::Predicate op, llvm::Value *a, llvm::Value *b);

  IfBlocks beginIf(llvm::Value *condition);
  LoopBlocks beginLoop();
  void loopCondition(const LoopBlocks &loop, llvm::Value *condition);
  void jump(llvm::BasicBlock *target) { ir.CreateBr(target); }
  void enter(llvm::BasicBlock *target) { ir.SetInsertPoint(target); }
};
