#pragma once

#include "callable.h"
#include "environment.h"
#include "stmt.h"
#include <memory>

struct Function : Callable {

  const FunctionStmt *declaration;
  std::shared_ptr<Environment> closure;

  Function(const FunctionStmt *declaration, std::shared_ptr<Environment> closure)
      : declaration(declaration), closure(std::move(closure)) {
  }

  int arity() const override {
    return declaration->params.size();
  }

  Value call(Interpreter &interpreter, const std::vector<Value> &args) override;
};