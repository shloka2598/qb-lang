#pragma once

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "expr.h"
#include "stmt.h"

class Resolver {
private:
  std::vector<std::unordered_map<std::string, bool>> scopes;

  void beginScope();
  void endScope();

  void declare(const std::string &name);
  void define(const std::string &name);

  void resolveStmt(const Stmt *stmt);
  void resolveExpr(const Expr *expr);

public:
  void resolve(const std::vector<std::unique_ptr<Stmt>> &statements);
};