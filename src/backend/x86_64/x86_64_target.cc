#include "backend/x86_64/x86_64_target.hh"

void X86_64Target::emit(const ir::Module& mod, std::ostream& os) {
  out = &os;

  *out << ".intel_syntax noprefix\n";
  *out << ".text\n\n";

  for (auto& fn : mod.functions) {
    emitFunction(*fn);
  }
}

void X86_64Target::emitFunction(const ir::Function& fn) {
  currentFn = &fn;
  location.clear();
  stackOffset = 0;
  nextTemp = 0;

  // we need to calculate stack offset in a single pass
  std::ostringstream body;
  std::ostream* realOut = out;
  out = &body;

  for (auto& bb : fn.blocks) emitBlock(*bb);

  out = realOut;

  *out << ".globl " << fn.name << "\n";
  *out << fn.name << ":\n";

  emitPrologue();

  // emit the body we stored
  *out << body.str();

  // emitEpilogue(); // this is handled by the return statement
  currentFn = nullptr;
}

void X86_64Target::emitBlock(const ir::BasicBlock& bb) {
  *out << bb.label << ":\n";

  for (auto& inst : bb.insts) emitInstruction(*inst);
}

void X86_64Target::emitInstruction(const ir::Instruction& inst) {
  switch (inst.opcode) {
    case ir::Opcode::ConstInt:
      emitConstInt(*inst.as<ir::ConstInt>());
      break;
    case ir::Opcode::ConstBool:
      emitConstBool(*inst.as<ir::ConstBool>());
      break;
    case ir::Opcode::GetArgument:
      emitGetArgument(*inst.as<ir::GetArgument>());
      break;
    case ir::Opcode::Add:
      emitAdd(inst);
      break;
    case ir::Opcode::Sub:
      emitSub(inst);
      break;
    case ir::Opcode::Mul:
      emitMul(inst);
      break;
    case ir::Opcode::Div:
      emitDiv(inst);
      break;
    case ir::Opcode::ICmp:
      emitICmp(*inst.as<ir::ICmp>());
      break;
    case ir::Opcode::Phi:
      emitPhi(*inst.as<ir::Phi>());
      break;
    case ir::Opcode::Upsilon:
      emitUpsilon(*inst.as<ir::Upsilon>());
      break;
    case ir::Opcode::Jump:
      emitJump(inst);
      break;
    case ir::Opcode::Branch:
      emitBranch(inst);
      break;
    case ir::Opcode::Return:
      emitReturn(inst);
      break;
    case ir::Opcode::Oops:
      *out << "  # Oops\n";
      break;
    default:
      *out << "  # Unimplemented opcode: " << ir::opcode_to_string(inst.opcode)
           << "\n";
      break;
  }
}

void X86_64Target::emitConstInt(const ir::ConstInt& inst) {
  location[&inst] = std::to_string(inst.value);
}

void X86_64Target::emitAdd(const ir::Instruction& inst) {
  auto* lhs = inst.args[0];
  auto* rhs = inst.args[1];

  ensureLocation(&inst);
  std::string dest = getLoc(&inst);
  std::string a = getLoc(lhs);
  std::string b = getLoc(rhs);

  *out << "  mov rax, " << a << "\n";
  *out << "  add rax, " << b << "\n";
  *out << "  mov " << dest << ", rax\n";
}

void X86_64Target::emitSub(const ir::Instruction& inst) {
  auto* lhs = inst.args[0];
  auto* rhs = inst.args[1];

  ensureLocation(&inst);
  std::string dest = getLoc(&inst);
  std::string a = getLoc(lhs);
  std::string b = getLoc(rhs);

  *out << "  mov rax, " << a << "\n";
  *out << "  sub rax, " << b << "\n";
  *out << "  mov " << dest << ", rax\n";
}

void X86_64Target::emitMul(const ir::Instruction& inst) {
  auto* lhs = inst.args[0];
  auto* rhs = inst.args[1];

  ensureLocation(&inst);
  std::string dest = getLoc(&inst);
  std::string a = getLoc(lhs);
  std::string b = getLoc(rhs);

  *out << "  mov rax, " << a << "\n";
  *out << "  imul rax, " << b << "\n";
  *out << "  mov " << dest << ", rax\n";
}

void X86_64Target::emitDiv(const ir::Instruction& inst) {
  auto* lhs = inst.args[0];
  auto* rhs = inst.args[1];

  ensureLocation(&inst);
  std::string dest = getLoc(&inst);
  std::string a = getLoc(lhs);
  std::string b = getLoc(rhs);

  // this is extremely naive, will replace in the reg alloc
  *out << "  mov rax, " << a << "\n";
  *out << "  cqo\n";
  *out << "  idiv qword ptr " << b << "\n";
  *out << "  mov " << dest << ", rax\n";
}

void X86_64Target::emitReturn(const ir::Instruction& inst) {
  if (!inst.args.empty()) *out << "  mov rax, " << getLoc(inst.args[0]) << "\n";

  emitEpilogue();
}

void X86_64Target::emitConstBool(const ir::ConstBool& inst) {
  location[&inst] = std::to_string(inst.value);
}

void X86_64Target::emitGetArgument(const ir::GetArgument& inst) {}

void X86_64Target::emitICmp(const ir::ICmp& inst) {
  auto* left = inst.args[0];
  auto* right = inst.args[1];

  ensureLocation(left);
  ensureLocation(right);
  ensureLocation(&inst);

  *out << "  mov rax, " << getLoc(left) << "\n";
  *out << "  cmp rax, " << getLoc(right) << "\n";

  switch (inst.predicate) {
    case ir::IntPredicate::Equal:
      *out << "  sete al\n";
      break;
    case ir::IntPredicate::NotEqual:
      *out << "  setne al\n";
      break;
    case ir::IntPredicate::SignedLessThan:
      *out << "  setl al\n";
      break;
    case ir::IntPredicate::SignedLessEqual:
      *out << "  setle al\n";
      break;
    case ir::IntPredicate::SignedGreaterThan:
      *out << "  setg al\n";
      break;
    case ir::IntPredicate::SignedGreaterEqual:
      *out << "  setge al\n";
      break;
  }

  *out << "  movzx rax, al\n";
  *out << "  mov " << getLoc(&inst) << ", rax\n";
}

void X86_64Target::emitJump(const ir::Instruction& inst) {
  *out << "  jmp " << inst.parent->successors[0]->label << "\n";
}

void X86_64Target::emitBranch(const ir::Instruction& inst) {
  auto* cond = inst.args[0];
  auto* thenBB = inst.parent->successors[0];
  auto* elseBB = inst.parent->successors[1];
  ensureLocation(cond);

  if (auto* cb = cond->as<ir::ConstBool>()) {
    if (cb->value)
      *out << "  jmp " << thenBB->label << "\n";
    else
      *out << "  jmp " << elseBB->label << "\n";
    return;
  }

  *out << "  cmp " << getLoc(cond) << ", 0\n";
  *out << "  jne " << thenBB->label << "\n";
  *out << "  jmp " << elseBB->label << "\n";
}

void X86_64Target::emitPhi(const ir::Phi& inst) { ensureLocation(&inst); }

void X86_64Target::emitUpsilon(const ir::Upsilon& inst) {
  ensureLocation(inst.target);
  ensureLocation(inst.value());

  std::string dest = getLoc(inst.target);
  std::string src = getLoc(inst.value());

  if (dest != src) {
    *out << "  mov rax, " << src << "\n";
    *out << "  mov " << dest << ", rax\n";
  }
}
