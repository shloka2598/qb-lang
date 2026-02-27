#pragma once
#include "value.h"
#include <vector>

class Interpreter;

struct Callable {
  virtual int arity() const = 0;
  virtual Value call(Interpreter &, const std::vector<Value> &args) = 0;
  virtual ~Callable() = default;
};