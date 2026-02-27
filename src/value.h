#pragma once

#include <memory>
#include <string>
#include <variant>
#include <vector>

struct Callable;
struct Array;

using Value = std::variant<
    double,
    bool,
    std::string,
    std::shared_ptr<Callable>,
    std::shared_ptr<Array>>;

struct Array {
  std::vector<Value> elements;
};