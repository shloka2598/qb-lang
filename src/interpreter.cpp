#include "interpreter.h"
#include "expr.h"
#include "function.h"
#include "lexer.h"
#include "return_exception.h"
#include <iostream>
#include <stdexcept>

Interpreter::Interpreter() {
  environment = std::make_shared<Environment>();
}

bool isTruthy(const Value &value) {
  if (std::holds_alternative<bool>(value))
    return std::get<bool>(value);

  if (std::holds_alternative<double>(value))
    return std::get<double>(value) != 0.0;

  if (std::holds_alternative<std::string>(value))
    return !std::get<std::string>(value).empty();

  return false;
}

void Interpreter::interpret(
    const std::vector<std::unique_ptr<Stmt>> &statements) {
  for (const auto &stmt : statements) {
    execute(stmt.get());
  }
}

void Interpreter::execute(const Stmt *stmt) {

  if (auto func = dynamic_cast<const FunctionStmt *>(stmt)) {

    auto function =
        std::make_shared<Function>(func, environment);

    environment->define(
        std::string(func->name.lexeme),
        function);

    return;
  }

  if (auto ret = dynamic_cast<const ReturnStmt *>(stmt)) {

    Value value;

    if (ret->value)
      value = evaluate(ret->value.get());

    throw ReturnException{value};
  }

  if (auto exprStmt = dynamic_cast<const ExpressionStmt *>(stmt)) {
    evaluate(exprStmt->expression.get());

    return;
  }

  if (auto printStmt = dynamic_cast<const PrintStmt *>(stmt)) {
    Value value = evaluate(printStmt->expression.get());

    if (std::holds_alternative<double>(value))
      std::cout << std::get<double>(value);

    else if (std::holds_alternative<bool>(value))
      std::cout << (std::get<bool>(value) ? "true" : "false");

    else if (std::holds_alternative<std::string>(value))
      std::cout << std::get<std::string>(value);

    else if (std::holds_alternative<std::shared_ptr<Array>>(value)) {
      auto arr = std::get<std::shared_ptr<Array>>(value);
      std::cout << "[";
      for (size_t i = 0; i < arr->elements.size(); ++i) {

        if (std::holds_alternative<double>(arr->elements[i]))
          std::cout << std::get<double>(arr->elements[i]);
        else
          std::cout << "?";

        if (i + 1 < arr->elements.size())
          std::cout << ", ";
      }
      std::cout << "]";
    }

    std::cout << "\n";

    return;
  }

  if (auto letStmt = dynamic_cast<const LetStmt *>(stmt)) {
    Value value = evaluate(letStmt->initializer.get());
    environment->define(
        std::string(letStmt->name.lexeme),
        value);

    return;
  }

  if (auto ifStmt = dynamic_cast<const IfStmt *>(stmt)) {
    Value condition = evaluate(ifStmt->condition.get());

    if (isTruthy(condition)) {
      execute(ifStmt->thenBranch.get());
    } else if (ifStmt->elseBranch) {
      execute(ifStmt->elseBranch.get());
    }

    return;
  }

  if (auto whileStmt = dynamic_cast<const WhileStmt *>(stmt)) {
    while (isTruthy(evaluate(whileStmt->condition.get()))) {
      execute(whileStmt->body.get());
    }

    return;
  }

  if (auto blockStmt = dynamic_cast<const BlockStmt *>(stmt)) {
    executeBlock(blockStmt->statements);
    return;
  }

  throw std::runtime_error("Unknown statement.");
}

void Interpreter::executeBlock(const std::vector<std::unique_ptr<Stmt>> &statements) {

  auto newEnv = std::make_shared<Environment>(environment);
  executeBlock(statements, newEnv);
}

void Interpreter::executeBlock(const std::vector<std::unique_ptr<Stmt>> &statements, std::shared_ptr<Environment> newEnv) {

  auto previous = environment;
  environment = newEnv;

  for (const auto &stmt : statements) {
    execute(stmt.get());
  }

  environment = previous;
}

Value Interpreter::evaluate(const Expr *expr) {

  if (auto literal = dynamic_cast<const Literal *>(expr)) {
    if (literal->token.type == TokenType::Number) {
      return std::stod(std::string(literal->token.lexeme));
    }

    if (literal->token.type == TokenType::String) {
      return std::string(literal->token.lexeme);
    }

    if (literal->token.type == TokenType::Identifier) {
      return environment->get(std::string(literal->token.lexeme));
    }
  }

  if (auto arr = dynamic_cast<const ArrayLiteral *>(expr)) {

    auto vec = std::make_shared<Array>();

    for (const auto &el : arr->elements) {
      vec->elements.push_back(evaluate(el.get()));
    }

    return vec;
  }

  if (auto idx = dynamic_cast<const IndexExpr *>(expr)) {

    Value obj = evaluate(idx->object.get());
    Value indexVal = evaluate(idx->index.get());

    if (!std::holds_alternative<std::shared_ptr<Array>>(obj))
      throw std::runtime_error("Indexing non-array.");

    if (!std::holds_alternative<double>(indexVal))
      throw std::runtime_error("Array index must be number.");

    auto array = std::get<std::shared_ptr<Array>>(obj);

    int index = static_cast<int>(std::get<double>(indexVal));

    if (index < 0 || index >= static_cast<int>(array->elements.size()))
      throw std::runtime_error("Index out of bounds.");

    return array->elements[index];
  }

  if (auto idxAssign = dynamic_cast<const IndexAssign *>(expr)) {

    Value obj = evaluate(idxAssign->object.get());
    Value indexVal = evaluate(idxAssign->index.get());
    Value newValue = evaluate(idxAssign->value.get());

    if (!std::holds_alternative<std::shared_ptr<Array>>(obj))
      throw std::runtime_error("Indexing non-array.");

    if (!std::holds_alternative<double>(indexVal))
      throw std::runtime_error("Array index must be number.");

    auto array = std::get<std::shared_ptr<Array>>(obj);
    int index = static_cast<int>(std::get<double>(indexVal));

    if (index < 0 || index >= static_cast<int>(array->elements.size()))
      throw std::runtime_error("Index out of bounds.");

    array->elements[index] = newValue;

    return newValue;
  }

  if (auto unary = dynamic_cast<const Unary *>(expr)) {
    Value right = evaluate(unary->right.get());

    switch (unary->op.type) {
    case TokenType::Minus: {
      if (std::holds_alternative<double>(right)) {
        return -std::get<double>(right);
      }

      throw std::runtime_error("Unary '-' requires number.");
    }
    case TokenType::Bang: {
      return !isTruthy(right);
    }
    default:
      break;
    }
  }

  if (auto call = dynamic_cast<const Call *>(expr)) {

    Value calleeVal = evaluate(call->callee.get());

    if (!std::holds_alternative<std::shared_ptr<Callable>>(calleeVal))
      throw std::runtime_error("Can only call functions.");

    auto callable =
        std::get<std::shared_ptr<Callable>>(calleeVal);

    std::vector<Value> args;
    for (const auto &arg : call->arguments)
      args.push_back(evaluate(arg.get()));

    if (args.size() != static_cast<size_t>(callable->arity()))
      throw std::runtime_error("Wrong number of arguments.");

    return callable->call(*this, args);
  }

  if (auto binary = dynamic_cast<const Binary *>(expr)) {

    Value leftVal = evaluate(binary->left.get());
    Value rightVal = evaluate(binary->right.get());

    switch (binary->op.type) {
    case TokenType::And: {

      Value leftVal = evaluate(binary->left.get());

      if (!isTruthy(leftVal))
        return false;

      return isTruthy(evaluate(binary->right.get()));
    }

    case TokenType::Or: {

      Value leftVal = evaluate(binary->left.get());

      if (isTruthy(leftVal))
        return true;

      return isTruthy(evaluate(binary->right.get()));
    }

    case TokenType::Plus: {

      // number + number
      if (std::holds_alternative<double>(leftVal) &&
          std::holds_alternative<double>(rightVal)) {

        return std::get<double>(leftVal) +
               std::get<double>(rightVal);
      }

      // string + string
      if (std::holds_alternative<std::string>(leftVal) &&
          std::holds_alternative<std::string>(rightVal)) {

        return std::get<std::string>(leftVal) +
               std::get<std::string>(rightVal);
      }

      throw std::runtime_error("Invalid operands for +");
    }

    case TokenType::Minus: {

      if (std::holds_alternative<double>(leftVal) &&
          std::holds_alternative<double>(rightVal)) {

        return std::get<double>(leftVal) -
               std::get<double>(rightVal);
      }

      throw std::runtime_error("Invalid operands for -");
    }

    case TokenType::Star: {

      if (std::holds_alternative<double>(leftVal) &&
          std::holds_alternative<double>(rightVal)) {

        return std::get<double>(leftVal) *
               std::get<double>(rightVal);
      }

      throw std::runtime_error("Invalid operands for *");
    }

    case TokenType::Slash: {

      if (std::holds_alternative<double>(leftVal) &&
          std::holds_alternative<double>(rightVal)) {

        return std::get<double>(leftVal) /
               std::get<double>(rightVal);
      }

      throw std::runtime_error("Invalid operands for /");
    }

    case TokenType::Double_Equal: {

      // Same_type == Same_type
      if (leftVal.index() == rightVal.index())
        return leftVal == rightVal;

      // Bool == Double
      if (std::holds_alternative<bool>(leftVal) && std::holds_alternative<double>(rightVal)) {
        return (std::get<bool>(leftVal) ? 1.0 : 0.0) == std::get<double>(rightVal);
      }

      // Double == Bool
      if (std::holds_alternative<double>(leftVal) && std::holds_alternative<bool>(rightVal)) {
        return std::get<double>(leftVal) == (std::get<bool>(rightVal) ? 1.0 : 0.0);
      }

      throw std::runtime_error("Invalid operands for ==");
    }

    default:
      break;
    }
  }

  if (auto assign = dynamic_cast<const Assign *>(expr)) {

    Value value = evaluate(assign->value.get());

    environment->assign(
        std::string(assign->name.lexeme),
        value);

    return value;
  }

  throw std::runtime_error("Unknown expression.");
}