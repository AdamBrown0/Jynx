#ifndef BUILDER_H_
#define BUILDER_H_

#include "ir/function.hh"

namespace ir {
class Builder {
 public:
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

  Phi* phi(const Type* type);
  Upsilon* upsilon(Instruction* value, Phi* target);

  void jump(BasicBlock* dest);
  void branch(Instruction* cond, BasicBlock* t, BasicBlock* f);
  void ret(Instruction* v);
  void retVoid();

 private:
  Function* fn = nullptr;
  BasicBlock* current = nullptr;
};
}  // namespace ir

#endif  // BUILDER_H_
