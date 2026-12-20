#include "ir/printer.hh"

std::string ir::Printer::valueName(const Instruction* v) {
  if (!v) return "<null>";
  if (!v->name.empty()) return "%" + v->name + ".v" + std::to_string(v->index);

  return "%b" + std::to_string(v->parent->index) + ".v" +
         std::to_string(v->index);
}

void ir::Printer::printModule(const Module& mod, std::ostream& os) {
  for (auto& func : mod.functions) {
    ir::Printer::printFunction(*func, os);
  }
}

void ir::Printer::printFunction(const Function& func, std::ostream& os) {
  os << "define " << func.retType->to_string() << " @" << func.name << "() {\n";

  for (auto& block : func.blocks) {
    ir::Printer::printBasicBlock(*block, os);
  }

  os << "}\n";
}

void ir::Printer::printBasicBlock(const BasicBlock& bb, std::ostream& os) {
  os << bb.label << ":\n";

  for (const auto& inst : bb.insts) {
    os << "  ";
    ir::Printer::printInstruction(*inst, os);
    os << "\n";
  }
}

void ir::Printer::printInstruction(const Instruction& inst, std::ostream& os) {
  const bool producesValue = inst.type != nullptr && !inst.type->is_void();

  if (producesValue && inst.opcode != Opcode::Upsilon)
    os << valueName(&inst) << " = ";

  os << opcode_to_string(inst.opcode);

  switch (inst.opcode) {
    case Opcode::ConstInt: {
      auto* c = inst.as<const ConstInt>();
      os << "(" << c->value << ")";
      return;
    }

    case Opcode::ConstBool: {
      auto* c = inst.as<const ConstBool>();
      os << "(" << (c->value ? "true" : "false") << ")";
      return;
    }

    case Opcode::GetArgument: {
      auto* g = inst.as<const GetArgument>();
      os << "(" << g->argIndex << ")";
      return;
    }

    case Opcode::Phi: {
      if (inst.type) os << "<" << inst.type->to_string() << ">";
      return;
    }

    case Opcode::Upsilon: {
      auto* u = inst.as<const Upsilon>();
      os << "(" << valueName(u->value()) << ", ^" << valueName(u->target)
         << ")";
      return;
    }

    case Opcode::ICmp: {
      auto* i = inst.as<const ICmp>();
      os << "." << predicate_to_string(i->predicate);
    }

    default:
      break;
  }

  if (!inst.args.empty()) {
    os << "(";
    for (size_t i = 0; i < inst.args.size(); ++i) {
      if (i) os << ", ";
      os << valueName(inst.args[i]);
    }
    os << ")";
  }

  if (inst.isTerminator() && inst.parent) {
    const auto& succs = inst.parent->successors;
    if (!succs.empty()) {
      os << " ; -> ";
      for (size_t i = 0; i < succs.size(); ++i) {
        if (i) os << ", ";
        os << succs[i]->label;
      }
    }
  }
}
