#ifndef TARGET_H_
#define TARGET_H_

#include <string>

#include "ir/module.hh"

class Target {
 public:
  virtual ~Target() = default;
  virtual std::string name() const = 0;
  virtual void emit(const ir::Module& mod, std::ostream& out) = 0;
};

#endif  // TARGET_H_
