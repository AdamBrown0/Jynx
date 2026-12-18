#include "ir/builder.hh"

ir::Instruction* ir::Builder::constInt(int64_t v, const Type* type) {}

ir::Instruction* ir::Builder::constBool(bool v, const Type* type) {}

ir::Instruction* ir::Builder::getArgument(unsigned idx, const Type* type) {}

ir::Instruction* ir::Builder::add(ir::Instruction* l, ir::Instruction* r) {}

ir::Instruction* ir::Builder::sub(ir::Instruction* l, ir::Instruction* r) {}

ir::Instruction* ir::Builder::mul(ir::Instruction* l, ir::Instruction* r) {}

ir::Instruction* ir::Builder::div(ir::Instruction* l, ir::Instruction* r) {}

ir::Phi* ir::Builder::phi(const Type* type) {}

ir::Upsilon* ir::Builder::upsilon(ir::Instruction* value, ir::Phi* target) {}

void ir::Builder::jump(ir::BasicBlock* dest) {}

void ir::Builder::branch(ir::Instruction* cond, ir::BasicBlock* t,
                         ir::BasicBlock* f) {}

void ir::Builder::ret(ir::Instruction* v) {}

void ir::Builder::retVoid() {}
