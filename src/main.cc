#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>

#include "diagnostics.hh"
#include "lexer.hh"
#include "log.hh"
#include "parser.hh"
#include "sema.hh"

//
#include "ir/module.hh"
#include "ir/printer.hh"

void print_usage(char** argv) {
  LOG_FATAL("USAGE: {} <path-to-file>\n", argv[0]);
  exit(1);
}

int main(const int argc, char** argv) {
  Diagnostics::instance().clear();
  if (argc != 2) print_usage(argv);

  std::string filepath = argv[1];

  std::ifstream file(filepath, std::ios::binary);
  if (!file) {
    LOG_FATAL("Could not open file: {}", filepath);
    exit(1);
  }

  Lexer lexer(file, CompilerContext::instance());

  Parser parser(lexer, CompilerContext::instance());

  std::unique_ptr<ProgramNode> ast(parser.parseProgram());
  if (ast != nullptr) {
    Log::print_ast_reflection(ast.get());
  } else {
    LOG_ERROR("Parser returned null - no AST generated");
    return 1;
  }

  if (Diagnostics::instance().has_errors()) {
    Diagnostics::instance().print_errors();
    return 1;
  }

  Sema sema(CompilerContext::instance());
  ProgramNode* sema_tree = sema.analyze(*ast);

  if (!sema_tree) {
    if (Diagnostics::instance().has_errors()) {
      Diagnostics::instance().print_errors();
      LOG_ERROR("Semantic analysis failed; skipping code generation");
      // return 1;
    }
  }

  ir::Module mod;
  ir::Function* f =
      mod.createFunction("main", CompilerContext::instance().get_int32_type());
  ir::BasicBlock* root = f->createBlock("root");
  ir::BasicBlock* thenBB = f->createBlock("then");
  ir::BasicBlock* elseBB = f->createBlock("else");
  ir::BasicBlock* retBB = f->createBlock("return");

  const Type* i32 = CompilerContext::instance().get_int32_type();
  const Type* vty = CompilerContext::instance().get_void_type();

  // root
  auto* a = root->create<ir::GetArgument>(i32, 0);
  a->name = "a";
  auto* b = root->create<ir::GetArgument>(i32, 1);
  b->name = "b";
  root->create<ir::Instruction>(ir::Opcode::Branch, vty)->args = {
      a};  // or a real BranchInst
  root->successors = {thenBB, elseBB};

  // then
  auto* one = thenBB->create<ir::ConstInt>(i32, 1);
  one->name = "one";
  auto* x1 = thenBB->create<ir::Instruction>(ir::Opcode::Add, i32);
  x1->name = "x1";
  x1->args = {b, one};

  auto* phi =
      retBB->create<ir::Phi>(i32);  // create Phi early so we can reference it
  phi->name = "x";

  thenBB->create<ir::Upsilon>(x1, phi);
  thenBB->create<ir::Instruction>(ir::Opcode::Jump, vty);
  thenBB->successors = {retBB};

  // else
  auto* two = elseBB->create<ir::ConstInt>(i32, 2);
  two->name = "two";
  auto* x2 = elseBB->create<ir::Instruction>(ir::Opcode::Mul, i32);
  x2->name = "x2";
  x2->args = {b, two};
  elseBB->create<ir::Upsilon>(x2, phi);
  elseBB->create<ir::Instruction>(ir::Opcode::Jump, vty);
  elseBB->successors = {retBB};

  // return
  auto* fortytwo = retBB->create<ir::ConstInt>(i32, 42);
  fortytwo->name = "fortytwo";
  auto* rs = retBB->create<ir::Instruction>(ir::Opcode::Add, i32);
  rs->name = "rs";
  rs->args = {phi, fortytwo};
  auto* ret = retBB->create<ir::Instruction>(ir::Opcode::Return, vty);
  ret->args = {rs};

  ir::Printer::print(mod);

  if (Diagnostics::instance().has_errors()) {
    Diagnostics::instance().print_errors();
  }

  return 0;
}
