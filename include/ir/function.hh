#ifndef FUNCTION_H_
#define FUNCTION_H_

#include <memory>
#include <vector>

#include "ir/basic_block.hh"
#include "type.hh"

namespace ir {

class Function {
 public:
  std::string name;
  const Type* retType = nullptr;

  std::vector<std::unique_ptr<BasicBlock>> blocks;

  Function(std::string name, const Type* ret)
      : name(std::move(name)), retType(ret) {}

  BasicBlock* createBlock(std::string label) {
    auto up = std::make_unique<BasicBlock>(std::move(label));
    up->parent = this;
    up->index = static_cast<unsigned>(blocks.size());
    BasicBlock* raw = up.get();
    blocks.push_back(std::move(up));
    return raw;
  }

  BasicBlock* entry() const {
    return blocks.empty() ? nullptr : blocks[0].get();
  }
};

}  // namespace ir

#endif  // FUNCTION_H_
