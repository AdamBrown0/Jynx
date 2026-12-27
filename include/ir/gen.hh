#ifndef GEN_H_
#define GEN_H_

#include "ast.hh"
#include "context.hh"
#include "ir/builder.hh"
#include "ir/module.hh"

namespace ir {

class Generator {
 public:
  constexpr static const char* LOG_KIND = "IR::Generator";

  explicit Generator(CompilerContext& ctx) : ctx(ctx) {}

  std::unique_ptr<Module> generate(ProgramNode& program) {
    generateProgram(program);
    return std::move(module);
  }

 private:
  CompilerContext& ctx;

  std::unique_ptr<Module> module = nullptr;
  Function* currentFn = nullptr;
  Builder* builder = nullptr;

  std::unordered_map<const Symbol*, Instruction*> currentDef;

  void generateProgram(ProgramNode& node);

  void generateStatement(StmtNode& node);
  void generateBlock(BlockNode& node);
  void generateIfStmt(IfStmtNode& node);
  void generateWhileStmt(WhileStmtNode& node);
  void generateReturn(ReturnStmtNode& node);
  void generateExprStmt(ExprStmtNode& node);
  void generateMethodDecl(MethodDeclNode& node);

  Instruction* generateExpression(ExprNode& node);
  Instruction* generateBinaryExpr(BinaryExprNode& node);
  Instruction* generateUnaryExpr(UnaryExprNode& node);
  Instruction* generateLiteralExpr(LiteralExprNode& node);
  Instruction* generateAssignmentExpr(AssignmentExprNode& node);
  Instruction* generateIdentifierExpr(IdentifierExprNode& node);
  Instruction* generateMethodCall(MethodCallNode& node);
  Instruction* generateArgument(ArgumentNode& node);
  Instruction* generateVarDecl(VarDeclNode& node);

  Instruction* getCurrentDef(const Symbol* sym);
  void setCurrentDef(const Symbol* sym, Instruction* value);

  Phi* createPhiForMerge(
      const Type* type,
      const std::vector<std::pair<BasicBlock*, Instruction*>>& incomings);
};

}  // namespace ir
#endif  // GEN_H_
