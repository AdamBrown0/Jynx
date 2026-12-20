#include "ir/builder.hh"

#include "context.hh"

// note: i think you just make a unique ptr of an instruction, get the raw, add
// unique to current block, then return raw?

ir::Instruction* ir::Builder::constInt(int64_t v, const Type* type) {
  return emit<ConstInt>(type, v);
}

ir::Instruction* ir::Builder::constBool(bool v, const Type* type) {
  return emit<ConstBool>(type, v);
}

ir::Instruction* ir::Builder::getArgument(unsigned idx, const Type* type) {
  return emit<GetArgument>(type, idx);
}

ir::Instruction* ir::Builder::add(ir::Instruction* l, ir::Instruction* r) {
  if (!l || !r || !l->type->is_compatible_with(*r->type))
    Diagnostics::instance().report_error(
        LOG_KIND,
        std::format(
            "Addition operands must be compatible with each other - left "
            "type: {}, right type: {}",
            l->type->to_string(), r->type->to_string()));

  auto* inst = emit<Instruction>(Opcode::Add, l->type);
  inst->args = {l, r};
  return inst;
}

ir::Instruction* ir::Builder::sub(ir::Instruction* l, ir::Instruction* r) {
  if (!l || !r || !l->type->is_compatible_with(*r->type))
    Diagnostics::instance().report_error(
        LOG_KIND,
        std::format(
            "Subtraction operands must be compatible with each other - left "
            "type: {}, right type: {}",
            l->type->to_string(), r->type->to_string()));

  auto* inst = emit<Instruction>(Opcode::Sub, l->type);
  inst->args = {l, r};
  return inst;
}

ir::Instruction* ir::Builder::mul(ir::Instruction* l, ir::Instruction* r) {
  if (!l || !r || !l->type->is_compatible_with(*r->type))
    Diagnostics::instance().report_error(
        LOG_KIND,
        std::format(
            "Multiplication operands must be compatible with each other - left "
            "type: {}, right type: {}",
            l->type->to_string(), r->type->to_string()));

  auto* inst = emit<Instruction>(Opcode::Mul, l->type);
  inst->args = {l, r};
  return inst;
}

ir::Instruction* ir::Builder::div(ir::Instruction* l, ir::Instruction* r) {
  if (!l || !r || !l->type->is_compatible_with(*r->type))
    Diagnostics::instance().report_error(
        LOG_KIND,
        std::format(
            "Division operands must be compatible with each other - left "
            "type: {}, right type: {}",
            l->type->to_string(), r->type->to_string()));

  auto* inst = emit<Instruction>(Opcode::Div, l->type);
  inst->args = {l, r};
  return inst;
}

ir::ICmp* ir::Builder::icmp(ir::IntPredicate predicate, ir::Instruction* left,
                            ir::Instruction* right) {
  if (!left || !right || !left->type->is_compatible_with(*right->type))
    Diagnostics::instance().report_error(
        LOG_KIND,
        std::format("Division operands must be compatible with each other - "
                    "left type: {}, right type: {}",
                    left->type->to_string(), right->type->to_string()));

  return emit<ICmp>(predicate, left, right);
}

ir::Phi* ir::Builder::phi(const Type* type) { return emit<Phi>(type); }

ir::Upsilon* ir::Builder::upsilon(ir::Instruction* value, ir::Phi* target) {
  if (!value || !target || value->type != target->type)
    Diagnostics::instance().report_error(
        LOG_KIND,
        std::format(
            "Upsilon operands must be compatible with each other - value "
            "type: {}, target type: {}",
            value->type->to_string(), target->type->to_string()));

  return emit<Upsilon>(value, target);
}

void ir::Builder::jump(ir::BasicBlock* dest) {
  emit<Instruction>(Opcode::Jump,
                    CompilerContext::instance()
                        .get_void_type());  // decide whether to use nullptr or
                                            // void type for this
  current->successors = {dest};
}

void ir::Builder::branch(ir::Instruction* cond, ir::BasicBlock* thenBlock,
                         ir::BasicBlock* elseBlock) {
  if (!cond || !cond->type->is_compatible_with(
                   *CompilerContext::instance().get_bool_type()))
    Diagnostics::instance().report_error(LOG_KIND,
                                         "Branch condition must be boolean");

  auto* inst = emit<Instruction>(Opcode::Branch,
                                 CompilerContext::instance().get_void_type());
  inst->args = {cond};
  current->successors = {thenBlock, elseBlock};
}

void ir::Builder::ret(ir::Instruction* value) {
  if (fn->retType->is_void()) {
    if (value) {
      Diagnostics::instance().report_error(
          LOG_KIND, "Void function cannot return a value");
      return;
    }
  } else if (!value || !value->type || !value->type->equals(*fn->retType)) {
    Diagnostics::instance().report_error(
        LOG_KIND, "Return value must match the function return type");
    return;
  }

  auto* inst = emit<Instruction>(Opcode::Return,
                                 CompilerContext::instance().get_void_type());
  if (value) inst->args = {value};
}

void ir::Builder::retVoid() { ret(nullptr); }
