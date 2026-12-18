#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>

#include "diagnostics.hh"
#include "ir/builder.hh"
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

  const Type* i32 = CompilerContext::instance().get_int32_type();
  const Type* boo = CompilerContext::instance().get_bool_type();
  const Type* vty = CompilerContext::instance().get_void_type();

  ir::Builder builder(f);
  builder.setBlock(builder.createBlock("root"));
  ir::Instruction* a = builder.getArgument(0, boo);
  ir::Instruction* b = builder.getArgument(1, i32);
  ir::BasicBlock* thenBB = builder.createBlock("then");
  ir::BasicBlock* elseBB = builder.createBlock("else");
  ir::BasicBlock* retBB = builder.createBlock("return");
  builder.branch(a, thenBB, elseBB);

  builder.setBlock(thenBB);
  ir::Instruction* one = builder.constInt(1, i32);
  one->name = "one";
  ir::Instruction* add = builder.add(b, one);

  builder.setBlock(retBB);
  ir::Phi* phi = builder.phi(i32);

  builder.setBlock(thenBB);
  builder.upsilon(add, phi);
  builder.jump(retBB);

  builder.setBlock(elseBB);
  ir::Instruction* two = builder.constInt(2, i32);
  two->name = "two";
  ir::Instruction* mul = builder.mul(b, two);
  builder.upsilon(mul, phi);
  builder.jump(retBB);

  builder.setBlock(retBB);
  ir::Instruction* fortytwo = builder.constInt(42, i32);
  fortytwo->name = "fortytwo";
  ir::Instruction* rs = builder.add(phi, fortytwo);
  builder.ret(rs);

  ir::Printer::print(mod);

  if (Diagnostics::instance().has_errors()) {
    Diagnostics::instance().print_errors();
  }

  return 0;
}
