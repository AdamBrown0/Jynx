#ifndef X86_64_TARGET_H_
#define X86_64_TARGET_H_

#include "backend/target.hh"

class X86_64Target : public Target {
 public:
  std::string name() const override { return "x86_64"; }
  void emit(const ir::Module& mod, std::ostream& out) override;

 private:
  const ir::Function* currentFn = nullptr;
  std::ostream* out = nullptr;

  // just spill everything to stack for now, do reg alloc later
  std::unordered_map<const ir::Instruction*, std::string> location;

  int stackOffset = 0;
  int nextTemp = 0;

  void emitFunction(const ir::Function& fn);
  void emitBlock(const ir::BasicBlock& bb);
  void emitInstruction(const ir::Instruction& inst);

  void emitConstInt(const ir::ConstInt& inst);
  void emitConstBool(const ir::ConstBool& inst);
  void emitGetArgument(const ir::GetArgument& inst);
  void emitAdd(const ir::Instruction& inst);
  void emitSub(const ir::Instruction& inst);
  void emitMul(const ir::Instruction& inst);
  void emitDiv(const ir::Instruction& inst);
  void emitICmp(const ir::ICmp& inst);
  void emitJump(const ir::Instruction& inst);
  void emitBranch(const ir::Instruction& inst);
  void emitReturn(const ir::Instruction& inst);
  void emitPhi(const ir::Phi& inst);
  void emitUpsilon(const ir::Upsilon& inst);

  std::string getLoc(const ir::Instruction* v) {
    auto it = location.find(v);
    if (it != location.end()) {
      if (it->second.starts_with('[')) return "qword ptr " + it->second;
      return it->second;
    }

    return "/* missing location */";
  }

  // std::string newTemp();

  void ensureLocation(const ir::Instruction* v) {
    if (location.contains(v)) return;

    stackOffset += 8;
    location[v] = "[rbp - " + std::to_string(stackOffset) + "]";
  }

  void emitPrologue() {
    *out << "  enter " << (stackOffset > 0 ? (stackOffset + 15) & ~15 : 0)
         << ", 0\n";
  }

  void emitEpilogue() { *out << "  leave\n  ret\n"; }
};

#endif  // X86_64_TARGET_H_
