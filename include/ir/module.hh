#ifndef MODULE_H_
#define MODULE_H_

#include <memory>
#include <vector>

#include "ir/function.hh"

namespace ir {
class Module {
 public:
  std::vector<std::unique_ptr<Function>> functions;

  Function* createFunction(std::string name, const Type* ret) {
    auto up = std::make_unique<Function>(std::move(name), ret);
    Function* raw = up.get();
    functions.push_back(std::move(up));
    return raw;
  }
};
}  // namespace ir

#endif  // MODULE_H_
