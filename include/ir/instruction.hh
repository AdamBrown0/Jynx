#ifndef INSTRUCTION_H_
#define INSTRUCTION_H_

#include <cstdint>
#include <vector>

#include "context.hh"
#include "type.hh"

namespace ir {

class BasicBlock;

enum class Opcode : uint16_t {
  ConstInt,
  ConstBool,

  GetArgument,

  Add,
  Sub,
  Mul,
  Div,

  ICmp,

  Phi,
  Upsilon,

  Jump,
  Branch,
  Return,

  Oops,  // error

};

enum class IntPredicate {
  Equal,
  NotEqual,
  SignedLessThan,
  SignedLessEqual,
  SignedGreaterThan,
  SignedGreaterEqual
};

// c++26 removes these
inline std::string opcode_to_string(Opcode op) {
  switch (op) {
    case Opcode::ConstInt:
      return "ConstInt";
    case Opcode::ConstBool:
      return "ConstBool";
    case Opcode::GetArgument:
      return "GetArgument";
    case Opcode::Add:
      return "Add";
    case Opcode::Sub:
      return "Sub";
    case Opcode::Mul:
      return "Mul";
    case Opcode::Div:
      return "Div";
    case Opcode::ICmp:
      return "ICmp";
    case Opcode::Phi:
      return "Phi";
    case Opcode::Upsilon:
      return "Upsilon";
    case Opcode::Jump:
      return "Jump";
    case Opcode::Branch:
      return "Branch";
    case Opcode::Return:
      return "Return";
    case Opcode::Oops:
      return "Oops";
    default:
      return "unknown";
  }
}

inline std::string predicate_to_string(IntPredicate predicate) {
  switch (predicate) {
    case IntPredicate::Equal:
      return "eq";
    case IntPredicate::NotEqual:
      return "ne";
    case IntPredicate::SignedLessThan:
      return "slt";
    case IntPredicate::SignedLessEqual:
      return "sle";
    case IntPredicate::SignedGreaterThan:
      return "sgt";
    case IntPredicate::SignedGreaterEqual:
      return "sge";
    default:
      return "unknown";
  }
}

class Instruction {
 public:
  Opcode opcode;
  const Type* type = nullptr;
  std::string name;  // debug name
  std::vector<Instruction*> args;
  BasicBlock* parent = nullptr;
  unsigned index = 0;  // position inside parent->insts

  Instruction(Opcode op, const Type* type) : opcode(op), type(type) {}
  virtual ~Instruction() = default;

  bool isTerminator() const {
    return opcode == Opcode::Jump || opcode == Opcode::Branch ||
           opcode == Opcode::Return;
  }

  template <typename T>
  T* as() {
    return static_cast<T*>(this);
  }

  template <typename T>
  const T* as() const {
    return static_cast<const T*>(this);
  }
};

class ConstInt : public Instruction {
 public:
  int64_t value;
  ConstInt(const Type* type, int64_t v)
      : Instruction(Opcode::ConstInt, type), value(v) {}
};

class ConstBool : public Instruction {
 public:
  bool value;
  ConstBool(const Type* type, bool v)
      : Instruction(Opcode::ConstBool, type), value(v) {}
};

class GetArgument : public Instruction {
 public:
  unsigned argIndex;
  GetArgument(const Type* type, unsigned idx)
      : Instruction(Opcode::GetArgument, type), argIndex(idx) {}
};

class Phi : public Instruction {
 public:
  // shadow var is implicit
  explicit Phi(const Type* type) : Instruction(Opcode::Phi, type) {}
};

class Upsilon : public Instruction {
 public:
  Phi* target = nullptr;
  // args[0] = value written into phi's shadow

  Upsilon(Instruction* value, Phi* phi)
      : Instruction(Opcode::Upsilon,
                    CompilerContext::instance().get_void_type()),
        target(phi) {
    args.push_back(value);
  }

  Instruction* value() const { return args[0]; }
};

class ICmp : public Instruction {
 public:
  IntPredicate predicate;

  ICmp(IntPredicate predicate, Instruction* left, Instruction* right)
      : Instruction(Opcode::ICmp, CompilerContext::instance().get_bool_type()),
        predicate(predicate) {
    args.push_back(left);
    args.push_back(right);
  }
};

}  // namespace ir

#endif  // INSTRUCTION_H_
