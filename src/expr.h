#pragma once
#include "lexer.h"
#include <memory>

struct Expr {
  virtual ~Expr() = default;
};

struct Literal : Expr {
  Token token;

  explicit Literal(const Token &token)
      : token(token) {
  }
};

struct Unary : Expr {
  Token op;
  std::unique_ptr<Expr> right;

  Unary(const Token &op,
        std::unique_ptr<Expr> right)
      : op(op), right(std::move(right)) {
  }
};

struct Binary : Expr {
  std::unique_ptr<Expr> left;
  Token op;
  std::unique_ptr<Expr> right;

  Binary(std::unique_ptr<Expr> left,
         const Token &op,
         std::unique_ptr<Expr> right)
      : left(std::move(left)), op(op), right(std::move(right)) {
  }
};

struct Postfix : Expr {
  std::unique_ptr<Expr> left;
  Token op;

  Postfix(std::unique_ptr<Expr> left, const Token &op)
      : left(std::move(left)), op(op) {
  }
};

struct Assign : Expr {
  Token name;
  std::unique_ptr<Expr> value;

  Assign(const Token &name,
         std::unique_ptr<Expr> value)
      : name(name), value(std::move(value)) {
  }
};

struct Call : Expr {
  std::unique_ptr<Expr> callee;
  Token paren;
  std::vector<std::unique_ptr<Expr>> arguments;

  Call(std::unique_ptr<Expr> callee,
       Token paren,
       std::vector<std::unique_ptr<Expr>> arguments)
      : callee(std::move(callee)),
        paren(paren),
        arguments(std::move(arguments)) {
  }
};

struct ArrayLiteral : Expr {
  std::vector<std::unique_ptr<Expr>> elements;

  ArrayLiteral(std::vector<std::unique_ptr<Expr>> elements)
      : elements(std::move(elements)) {
  }
};

struct IndexExpr : Expr {
  std::unique_ptr<Expr> object;
  std::unique_ptr<Expr> index;

  IndexExpr(std::unique_ptr<Expr> object,
            std::unique_ptr<Expr> index)
      : object(std::move(object)),
        index(std::move(index)) {
  }
};

struct IndexAssign : Expr {
  std::unique_ptr<Expr> object;
  std::unique_ptr<Expr> index;
  std::unique_ptr<Expr> value;

  IndexAssign(std::unique_ptr<Expr> object,
              std::unique_ptr<Expr> index,
              std::unique_ptr<Expr> value)
      : object(std::move(object)),
        index(std::move(index)),
        value(std::move(value)) {
  }
};