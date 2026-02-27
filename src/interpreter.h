#pragma once

#include "environment.h"
#include "stmt.h"
#include "value.h"
#include <memory>
#include <vector>

class Interpreter {
private:
  std::shared_ptr<Environment> environment;

  Value evaluate(const Expr *expr);
  void execute(const Stmt *stmt);

  void executeBlock(const std::vector<std::unique_ptr<Stmt>> &statements, std::shared_ptr<Environment> newEnv);

  friend struct Function;

public:
  Interpreter();

  void executeBlock(const std::vector<std::unique_ptr<Stmt>> &statements);

  void interpret(const std::vector<std::unique_ptr<Stmt>> &statements);
};