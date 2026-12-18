#ifndef BASIC_BLOCK_H_
#define BASIC_BLOCK_H_

#include <memory>
#include <string>
#include <vector>

#include "ir/instruction.hh"

namespace ir {

class Function;

class BasicBlock {
 public:
  std::string label;
  Function* parent = nullptr;
  unsigned index = 0;  // position in Function::blocks

  std::vector<std::unique_ptr<Instruction>> insts;

  std::vector<BasicBlock*> successors;

  explicit BasicBlock(std::string label) : label(std::move(label)) {}

  Instruction* append(std::unique_ptr<Instruction> inst) {
    inst->parent = this;
    inst->index = static_cast<unsigned>(insts.size());
    Instruction* raw = inst.get();
    insts.push_back(std::move(inst));
    return raw;
  }

  template <typename T, typename... Args>
  T* create(Args&&... args) {
    auto up = std::make_unique<T>(std::forward<Args>(args)...);
    return static_cast<T*>(append(std::move(up)));
  }
};

}  // namespace ir

#endif  // BASIC_BLOCK_H_
