#include "compiler.hpp"

#include <climits>
#include <stdexcept>

using namespace llvm;

[[noreturn]] static void fail(int line, const std::string &message) {
  throw std::runtime_error(std::to_string(line) + ": " + message);
}

Compiler::Compiler(Module &module) : module(module), ir(module.getContext()) {
  Type *word = ir.getInt32Ty();
  pixel = module.getOrInsertFunction("simPutPixel", ir.getVoidTy(), word, word, word);
  flush = module.getOrInsertFunction("simFlush", ir.getVoidTy());
  random = module.getOrInsertFunction("simRand", word);
}

void Compiler::checkGlobal(const std::string &name, int line) {
  if (constants.count(name) || module.getNamedValue("heat." + name))
    fail(line, "name already declared: " + name);
}

void Compiler::constant(const std::string &name, uint32_t value, int line) {
  checkGlobal(name, line);
  constants[name] = ir.getInt32(value);
}

void Compiler::grid(const std::string &name, uint32_t size, int line) {
  checkGlobal(name, line);
  if (size == 0 || size > INT32_MAX)
    fail(line, "grid size must be in 1..2147483647");
  auto *type = ArrayType::get(ir.getInt32Ty(), size);
  new GlobalVariable(module, type, false, GlobalValue::InternalLinkage,
                     ConstantAggregateZero::get(type), "heat." + name);
}

void Compiler::beginFunction(const std::string &name, const Names &params, int line) {
  checkGlobal(name, line);
  std::vector<Type *> types(params.size(), ir.getInt32Ty());
  auto *signature = FunctionType::get(ir.getInt32Ty(), types, false);
  function = Function::Create(signature, GlobalValue::ExternalLinkage, "heat." + name, module);
  enter(block("entry"));
  openScope();
  for (auto &arg : function->args())
    local(params[arg.getArgNo()], &arg, line);
}

void Compiler::endFunction(Value *result) {
  ir.CreateRet(result);
  closeScope();
  function = nullptr;
  ir.ClearInsertionPoint();
}

Value *Compiler::findLocal(const std::string &name) {
  for (auto scope = scopes.rbegin(); scope != scopes.rend(); ++scope) {
    auto found = scope->find(name);
    if (found != scope->end())
      return found->second;
  }
  return nullptr;
}

void Compiler::local(const std::string &name, Value *initial, int line) {
  checkGlobal(name, line);
  if (scopes.back().count(name))
    fail(line, "name already declared: " + name);
  // The initializer runs here, but a loop needs just one stack slot.
  auto &entry = function->getEntryBlock();
  IRBuilder<> allocas(&entry, entry.begin());
  Value *slot = allocas.CreateAlloca(ir.getInt32Ty(), nullptr, name);
  scopes.back()[name] = slot;
  ir.CreateStore(initial, slot);
}

Value *Compiler::variable(const std::string &name, int line) {
  if (Value *slot = findLocal(name))
    return slot;
  fail(line, "expected a local variable: " + name);
}

Value *Compiler::read(const std::string &name, int line) {
  auto found = constants.find(name);
  if (found != constants.end())
    return found->second;
  return ir.CreateLoad(ir.getInt32Ty(), variable(name, line), name + ".value");
}

Value *Compiler::element(const std::string &name, Value *index, int line) {
  auto *array = module.getGlobalVariable("heat." + name, true);
  if (!array)
    fail(line, "unknown grid: " + name);
  return ir.CreateGEP(array->getValueType(), array, {ir.getInt32(0), index}, name + ".cell");
}

Value *Compiler::call(const std::string &name, const Values &args, int line) {
  auto *callee = module.getFunction("heat." + name);
  if (!callee)
    fail(line, "unknown function: " + name);
  if (args.size() != callee->arg_size())
    fail(line, "wrong argument count for " + name);
  return ir.CreateCall(callee, args);
}

Value *Compiler::compare(CmpInst::Predicate op, Value *a, Value *b) {
  return ir.CreateZExt(ir.CreateICmp(op, a, b), ir.getInt32Ty());
}

BasicBlock *Compiler::block(const char *name) {
  return BasicBlock::Create(module.getContext(), name, function);
}

IfBlocks Compiler::beginIf(Value *condition) {
  auto *yes = block("if.then");
  IfBlocks parts{block("if.else"), block("if.end")};
  ir.CreateCondBr(ir.CreateIsNotNull(condition), yes, parts.otherwise);
  enter(yes);
  return parts;
}

LoopBlocks Compiler::beginLoop() {
  LoopBlocks parts{block("while.test"), block("while.end")};
  jump(parts.test);
  enter(parts.test);
  return parts;
}

void Compiler::loopCondition(const LoopBlocks &loop, Value *condition) {
  auto *body = block("while.body");
  ir.CreateCondBr(ir.CreateIsNotNull(condition), body, loop.end);
  enter(body);
}
