#pragma once

#include "value.h"
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>

class Environment {
private:
  std::unordered_map<std::string, Value> values;
  std::shared_ptr<Environment> enclosing;

public:
  // Global environment
  Environment()
      : enclosing(nullptr) {
  }

  // Nested environment
  Environment(std::shared_ptr<Environment> enclosing)
      : enclosing(std::move(enclosing)) {
  }

  void define(const std::string &name, Value value) {
    if (values.contains(name))
      throw std::runtime_error("Variable already defined: " + name);

    values[name] = std::move(value);
  }

  void assign(const std::string &name, Value value) {
    if (values.contains(name)) {
      values[name] = std::move(value);
      return;
    }

    if (enclosing) {
      enclosing->assign(name, std::move(value));
      return;
    }

    throw std::runtime_error("Undefined variable: " + name);
  }

  Value get(const std::string &name) {
    if (values.contains(name))
      return values[name];

    if (enclosing)
      return enclosing->get(name);

    throw std::runtime_error("Undefined variable: " + name);
  }
};