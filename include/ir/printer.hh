#ifndef PRINTER_H_
#define PRINTER_H_

#include <iostream>
#include <sstream>

#include "ir/module.hh"

namespace ir {

class Printer {
 public:
  static void print(const Module& root) {
    std::ostringstream os;
    printModule(root, os);  // this works for now since only one module
    std::cout << os.str();
  }

 private:
  static void printModule(const Module& mod, std::ostream& os);
  static void printFunction(const Function& func, std::ostream& os);
  static void printBasicBlock(const BasicBlock& bb, std::ostream& os);
  static void printInstruction(const Instruction& inst, std::ostream& os);

  static std::string valueName(const Instruction* v);
};

}  // namespace ir

#endif  // PRINTER_H_
