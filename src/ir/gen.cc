#include "ir/gen.hh"

void ir::Generator::generateStatement(StmtNode& stmt) {
  if (auto* node = dynamic_cast<BlockNode*>(&stmt))
    generateBlock(*node);
  else if (auto* node = dynamic_cast<VarDeclNode*>(&stmt))
    generateVarDecl(*node);
  else if (auto* node = dynamic_cast<IfStmtNode*>(&stmt))
    generateIfStmt(*node);
  else if (auto* node = dynamic_cast<WhileStmtNode*>(&stmt))
    generateWhileStmt(*node);
  else if (auto* node = dynamic_cast<ReturnStmtNode*>(&stmt))
    generateReturn(*node);
  else if (auto* node = dynamic_cast<ExprStmtNode*>(&stmt))
    generateExprStmt(*node);
  else if (auto* node = dynamic_cast<MethodDeclNode*>(&stmt))
    generateMethodDecl(*node);
  else
    Diagnostics::instance().report_error(LOG_KIND, "Unknown statment type",
                                         stmt.location);
}

ir::Instruction* ir::Generator::generateExpression(ExprNode& expr) {
  if (auto* node = dynamic_cast<BinaryExprNode*>(&expr))
    return generateBinaryExpr(*node);
  if (auto* node = dynamic_cast<UnaryExprNode*>(&expr))
    return generateUnaryExpr(*node);
  if (auto* node = dynamic_cast<LiteralExprNode*>(&expr))
    return generateLiteralExpr(*node);
  if (auto* node = dynamic_cast<IdentifierExprNode*>(&expr))
    return generateIdentifierExpr(*node);
  if (auto* node = dynamic_cast<AssignmentExprNode*>(&expr))
    return generateAssignmentExpr(*node);
  if (auto* node = dynamic_cast<MethodCallNode*>(&expr))
    return generateMethodCall(*node);
  if (auto* node = dynamic_cast<ArgumentNode*>(&expr))
    return generateArgument(*node);
  if (auto* node = dynamic_cast<VarDeclNode*>(&expr)) {
    Instruction* ret = generateVarDecl(*node);
    ret->name = node->identifier.getValue();
    return ret;
  }

  Diagnostics::instance().report_error(LOG_KIND, "Unknown expression type",
                                       expr.location);
  return builder->oops();
}

void ir::Generator::generateProgram(ProgramNode& node) {
  ctx.set_current_scope(node.semantic.scope);
  module = std::make_unique<Module>();  // probably do something more
                                        // sophisticated when multiple files
  for (auto& child : node.children) generateStatement(*child);
  ctx.set_current_scope(node.semantic.scope->get_parent());
}

void ir::Generator::generateBlock(BlockNode& node) {
  ctx.set_current_scope(node.semantic.scope);
  for (auto& stmt : node.statements) generateStatement(*stmt);
  ctx.set_current_scope(node.semantic.scope->get_parent());
}

void ir::Generator::generateIfStmt(IfStmtNode& node) {
  Instruction* cond = generateExpression(*node.condition);

  const auto before = currentDef;
  const auto id = currentFn->blocks.size();

  BasicBlock* thenBB = builder->createBlock("if.then." + std::to_string(id));
  BasicBlock* elseBB = builder->createBlock("if.else." + std::to_string(id));
  BasicBlock* mergeBB = builder->createBlock("if.merge." + std::to_string(id));

  builder->branch(cond, thenBB, elseBB);

  builder->setBlock(thenBB);
  currentDef = before;
  generateStatement(*node.statement);
  const auto thenDef = currentDef;

  builder->setBlock(elseBB);
  currentDef = before;
  if (node.else_stmt) generateStatement(*node.else_stmt);
  const auto elseDef = currentDef;

  builder->setBlock(mergeBB);
  auto mergedDef = before;
  std::unordered_map<const Symbol*, Phi*> phis;

  for (const auto& [symbol, _] : before) {
    Instruction* thenValue = thenDef.at(symbol);
    Instruction* elseValue = elseDef.at(symbol);

    if (thenValue == elseValue) {
      mergedDef[symbol] = thenValue;
    } else {
      Phi* phi = builder->phi(symbol->type);
      phis[symbol] = phi;
      mergedDef[symbol] = phi;
    }
  }

  builder->setBlock(thenBB);
  if (!builder->getBlock()->insts.empty() &&
      !builder->getBlock()->insts.back()->isTerminator()) {
    for (const auto& [symbol, phi] : phis)
      builder->upsilon(thenDef.at(symbol), phi);
    builder->jump(mergeBB);
  }

  builder->setBlock(elseBB);
  if (!builder->getBlock()->insts.empty() &&
      !builder->getBlock()->insts.back()->isTerminator()) {
    for (const auto& [symbol, phi] : phis)
      builder->upsilon(elseDef.at(symbol), phi);
    builder->jump(mergeBB);
  }

  builder->setBlock(mergeBB);
  currentDef = std::move(mergedDef);
}

void ir::Generator::generateWhileStmt(WhileStmtNode& node) {}

void ir::Generator::generateReturn(ReturnStmtNode& node) {
  if (!builder) {
    Diagnostics::instance().report_error(
        LOG_KIND, "Cannot generate return outside a function", node.location);
    builder->oops();
  }

  if (node.ret)
    builder->ret(generateExpression(*node.ret));
  else
    builder->retVoid();
}

void ir::Generator::generateExprStmt(ExprStmtNode& node) {
  if (node.expr) generateExpression(*node.expr);
}

void ir::Generator::generateMethodDecl(MethodDeclNode& node) {
  currentFn =
      module->createFunction(node.identifier.getValue(), node.declared_type);

  Builder b(currentFn);
  builder = &b;

  BasicBlock* entry = builder->createBlock("entry");
  builder->setBlock(entry);

  currentDef.clear();

  for (auto& param : node.param_list) {
    // generateParam(*param);
  }

  if (node.body) generateBlock(*node.body);

  // maybe emit default return??

  builder = nullptr;
  currentFn = nullptr;
}

ir::Instruction* ir::Generator::generateBinaryExpr(BinaryExprNode& node) {
  if (!builder) {
    Diagnostics::instance().report_error(
        LOG_KIND, "Cannot generate binary expression outside a function",
        node.location);
    return nullptr;
  }

  if (!node.left || !node.right) {
    Diagnostics::instance().report_error(
        LOG_KIND, "Binary expression requires both operands", node.location);
    return builder ? builder->oops() : nullptr;
  }

  Instruction* left = generateExpression(*node.left);
  Instruction* right = generateExpression(*node.right);

  if (!left || !right) return left ? left : right;

  switch (node.op.getType()) {
    case TokenType::TOKEN_PLUS:
      return builder->add(left, right);

    case TokenType::TOKEN_MINUS:
      return builder->sub(left, right);

    case TokenType::TOKEN_MULTIPLY:
      return builder->mul(left, right);

    case TokenType::TOKEN_DIVIDE:
      return builder->div(left, right);

    case TokenType::TOKEN_DEQ:
      return builder->icmp(IntPredicate::Equal, left, right);

    case TokenType::TOKEN_NEQ:
      return builder->icmp(IntPredicate::NotEqual, left, right);

    case TokenType::TOKEN_LT:
      return builder->icmp(IntPredicate::SignedLessThan, left, right);

    case TokenType::TOKEN_LEQ:
      return builder->icmp(IntPredicate::SignedLessEqual, left, right);

    case TokenType::TOKEN_GT:
      return builder->icmp(IntPredicate::SignedGreaterThan, left, right);

    case TokenType::TOKEN_GEQ:
      return builder->icmp(IntPredicate::SignedGreaterEqual, left, right);

    default:
      Diagnostics::instance().report_error(
          LOG_KIND, "Unsupported binary IR operator: " + node.op.getValue(),
          node.location);
      return builder->oops();
  }
}

ir::Instruction* ir::Generator::generateUnaryExpr(UnaryExprNode& node) {
  if (!builder) {
    Diagnostics::instance().report_error(
        LOG_KIND, "Cannot generate unary expression outside a function",
        node.location);
    return nullptr;
  }

  switch (node.op.getType()) {
    case TokenType::TOKEN_MINUS:
      return builder->sub(builder->constInt(0, ctx.get_int32_type()),
                          generateExpression(*node.operand));

    case TokenType::TOKEN_PLUS:
      return builder->add(builder->constInt(0, ctx.get_int32_type()),
                          generateExpression(*node.operand));

    default:
      Diagnostics::instance().report_error(
          LOG_KIND, "Unsupported unary IR operator: " + node.op.getValue(),
          node.location);
      return builder->oops();
  }
}

ir::Instruction* ir::Generator::generateLiteralExpr(LiteralExprNode& node) {
  if (!builder) {
    Diagnostics::instance().report_error(
        LOG_KIND, "Cannot generate literal outside a function", node.location);
    return nullptr;
  }

  const std::string& value = node.literal_token.getValue();

  switch (node.literal_token.getType()) {
    case TokenType::TOKEN_INT:
      return builder->constInt(std::stoll(value), ctx.get_int32_type());

    case TokenType::TOKEN_CHAR:
      return builder->constInt(std::stoll(value), ctx.get_char_type());

    case TokenType::TOKEN_BOOL:
      return builder->constBool(value == "true", ctx.get_bool_type());

    case TokenType::TOKEN_STRING: {
      Diagnostics::instance().report_error(
          LOG_KIND, "String constants not supported yet", node.location);
      return builder->oops();
    }

    default:
      Diagnostics::instance().report_error(LOG_KIND, "Unknown literal type",
                                           node.location);
      return builder->oops();
  }
}

ir::Instruction* ir::Generator::generateAssignmentExpr(
    AssignmentExprNode& node) {
  if (!node.right) {
    Diagnostics::instance().report_error(
        LOG_KIND, "Assignment has no right-hand side", node.location);
    return builder->oops();
  }

  Instruction* value = generateExpression(*node.right);
  if (!value) return builder->oops();

  auto* identifier = dynamic_cast<IdentifierExprNode*>(node.left.get());
  if (!identifier) {
    Diagnostics::instance().report_error(
        LOG_KIND, "Assignment target must be an identifier", node.location);
    return builder->oops();
  }

  Symbol* symbol = identifier->semantic.data.variable.symbol;
  if (!symbol) {
    Diagnostics::instance().report_error(
        LOG_KIND, "Assignment target has no resolved symbol", node.location);
    return builder->oops();
  }

  setCurrentDef(symbol, value);
  return value;
}

ir::Instruction* ir::Generator::generateIdentifierExpr(
    IdentifierExprNode& node) {
  if (!builder) {
    Diagnostics::instance().report_error(
        LOG_KIND, "Cannot generate identifier outside a function",
        node.location);
    return builder->oops();
  }

  Instruction* def = getCurrentDef(node.semantic.data.variable.symbol);
  if (!def) {
    Diagnostics::instance().report_error(
        LOG_KIND, "Couldn't find previous definition for identifier",
        node.location);
    return builder->oops();
  }

  return def;
}

ir::Instruction* ir::Generator::generateMethodCall(MethodCallNode& node) {}

ir::Instruction* ir::Generator::generateArgument(ArgumentNode& node) {}

ir::Instruction* ir::Generator::generateVarDecl(VarDeclNode& node) {
  Instruction* init = nullptr;
  if (node.initializer)
    init = generateExpression(*node.initializer);
  else
    init = builder->constInt(
        0, node.declared_type);  // probably want to have an undef, or maybe
                                 // each declared type can have a default value?

  setCurrentDef(node.semantic.data.variable.symbol, init);
  return init;
}

ir::Instruction* ir::Generator::getCurrentDef(const Symbol* sym) {
  if (!sym) return nullptr;
  auto it = currentDef.find(sym);
  return it == currentDef.end() ? nullptr : it->second;
}

void ir::Generator::setCurrentDef(const Symbol* sym, ir::Instruction* value) {
  if (sym) currentDef[sym] = value;
}
