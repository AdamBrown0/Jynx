#ifndef BUILDER_H_
#define BUILDER_H_

#include "diagnostics.hh"
#include "ir/function.hh"

namespace ir {
class Builder {
 public:
  constexpr static const char* LOG_KIND = "IR::Builder";

  explicit Builder(Function* f) : fn(f) {
    if (!fn->blocks.empty()) current = fn->entry();
  }

  void setBlock(BasicBlock* bb) { current = bb; }
  BasicBlock* getBlock() const { return current; }

  BasicBlock* createBlock(std::string label) {
    return fn->createBlock(std::move(label));
  }

  Instruction* constInt(int64_t v, const Type* type);
  Instruction* constBool(bool v, const Type* type);
  Instruction* getArgument(unsigned idx, const Type* type);

  Instruction* add(Instruction* l, Instruction* r);
  Instruction* sub(Instruction* l, Instruction* r);
  Instruction* mul(Instruction* l, Instruction* r);
  Instruction* div(Instruction* l, Instruction* r);

  ICmp* icmp(IntPredicate predicate, Instruction* left, Instruction* right);

  Phi* phi(const Type* type);
  Upsilon* upsilon(Instruction* value, Phi* target);

  void jump(BasicBlock* dest);
  void branch(Instruction* cond, BasicBlock* thenBlock, BasicBlock* elseBlock);
  void ret(Instruction* v);
  void retVoid();

  // lol
  Instruction* oops() {
    return emit<Instruction>(Opcode::Oops,
                             CompilerContext::instance().get_void_type());
  }

 private:
  Function* fn = nullptr;
  BasicBlock* current = nullptr;

  template <typename T, typename... Args>
  T* emit(Args&&... args) {
    if (!current)
      Diagnostics::instance().report_error(LOG_KIND, "No current basic block",
                                           {});
    if (!current->insts.empty() && current->insts.back()->isTerminator())
      Diagnostics::instance().report_error(
          LOG_KIND, "Cannot emit after a terminator", {});
    return current->create<T>(std::forward<Args>(args)...);
  }
};
}  // namespace ir

#endif  // BUILDER_H_
