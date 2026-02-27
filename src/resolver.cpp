#include "resolver.h"
#include <string>
// #include <string_view>

void Resolver::beginScope() {
  scopes.emplace_back();
}

void Resolver::endScope() {
  scopes.pop_back();
}

void Resolver::declare(const std::string &name) {
  if (scopes.empty())
    return;

  auto &scope = scopes.back();

  if (scope.find(name) != scope.end()) {
    throw std::runtime_error("Variable already declared in this scope.");
  }

  scope[name] = false;
}

void Resolver::define(const std::string &name) {
  if (scopes.empty())
    return;

  scopes.back()[name] = true;
}

void Resolver::resolve(const std::vector<std::unique_ptr<Stmt>> &statements) {
  beginScope();
  for (const auto &stmt : statements) {
    resolveStmt(stmt.get());
  }
  endScope();
}

void Resolver::resolveStmt(const Stmt *stmt) {

  if (auto block = dynamic_cast<const BlockStmt *>(stmt)) {

    beginScope();

    for (const auto &s : block->statements) {
      resolveStmt(s.get());
    }

    endScope();
    return;
  }

  if (auto letStmt = dynamic_cast<const LetStmt *>(stmt)) {
    declare(std::string(letStmt->name.lexeme));

    if (letStmt->initializer)
      resolveExpr(letStmt->initializer.get());

    define(std::string(letStmt->name.lexeme));
    return;
  }

  if (auto exprStmt = dynamic_cast<const ExpressionStmt *>(stmt)) {
    resolveExpr(exprStmt->expression.get());
    return;
  }

  if (auto printStmt = dynamic_cast<const PrintStmt *>(stmt)) {
    resolveExpr(printStmt->expression.get());
    return;
  }

  if (auto ifStmt = dynamic_cast<const IfStmt *>(stmt)) {
    resolveExpr(ifStmt->condition.get());
    resolveStmt(ifStmt->thenBranch.get());

    if (ifStmt->elseBranch)
      resolveStmt(ifStmt->elseBranch.get());

    return;
  }

  if (auto whileStmt = dynamic_cast<const WhileStmt *>(stmt)) {
    resolveExpr(whileStmt->condition.get());
    resolveStmt(whileStmt->body.get());
    return;
  }
}
void Resolver::resolveExpr(const Expr *expr) {

  if (auto binary = dynamic_cast<const Binary *>(expr)) {
    resolveExpr(binary->left.get());
    resolveExpr(binary->right.get());
    return;
  }
  if (auto arr = dynamic_cast<const ArrayLiteral *>(expr)) {
    for (const auto &el : arr->elements) {
      resolveExpr(el.get());
    }
    return;
  }

  if (auto idx = dynamic_cast<const IndexExpr *>(expr)) {
    resolveExpr(idx->object.get());
    resolveExpr(idx->index.get());
    return;
  }

  if (auto idxAssign = dynamic_cast<const IndexAssign *>(expr)) {
    resolveExpr(idxAssign->object.get());
    resolveExpr(idxAssign->index.get());
    resolveExpr(idxAssign->value.get());
    return;
  }

  if (auto unary = dynamic_cast<const Unary *>(expr)) {
    resolveExpr(unary->right.get());
    return;
  }

  if (auto assign = dynamic_cast<const Assign *>(expr)) {

    resolveExpr(assign->value.get());

    std::string name(assign->name.lexeme);

    for (int i = scopes.size() - 1; i >= 0; --i) {

      if (scopes[i].find(name) != scopes[i].end())
        return;
    }

    throw std::runtime_error(
        "Assigning to undeclared variable '" + name + "'.");
  }

  if (auto literal = dynamic_cast<const Literal *>(expr)) {

    if (literal->token.type == TokenType::Identifier) {

      std::string name(literal->token.lexeme);

      // from innermost scope to outwards
      for (int i = scopes.size() - 1; i >= 0; --i) {
        auto &scope = scopes[i];

        auto it = scope.find(name);

        if (it != scope.end()) {

          if (it->second == false) {
            throw std::runtime_error(
                "Cannot read variable in its own initializer.");
          }

          return;
        }
      }

      throw std::runtime_error(
          "Variable '" + name + "' not declared.");
    }
  }
}