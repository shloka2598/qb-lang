#pragma once

#include "expr.h"
#include <memory>

struct Stmt {
  virtual ~Stmt() = default;
};

struct ExpressionStmt : Stmt {
  std::unique_ptr<Expr> expression;

  explicit ExpressionStmt(std::unique_ptr<Expr> expression)
      : expression(std::move(expression)) {
  }
};

struct PrintStmt : Stmt {
  std::unique_ptr<Expr> expression;

  explicit PrintStmt(std::unique_ptr<Expr> expression)
      : expression(std::move(expression)) {
  }
};

struct LetStmt : Stmt {
  Token name;
  std::unique_ptr<Expr> initializer;

  LetStmt(const Token &name,
          std::unique_ptr<Expr> initializer)
      : name(name), initializer(std::move(initializer)) {
  }
};

struct BlockStmt : Stmt {
  std::vector<std::unique_ptr<Stmt>> statements;

  explicit BlockStmt(std::vector<std::unique_ptr<Stmt>> statements)
      : statements(std::move(statements)) {
  }
};

struct IfStmt : Stmt {
  std::unique_ptr<Expr> condition;
  std::unique_ptr<Stmt> thenBranch;
  std::unique_ptr<Stmt> elseBranch;

  IfStmt(std::unique_ptr<Expr> condition,
         std::unique_ptr<Stmt> thenBranch,
         std::unique_ptr<Stmt> elseBranch)
      : condition(std::move(condition)),
        thenBranch(std::move(thenBranch)),
        elseBranch(std::move(elseBranch)) {
  }
};

struct WhileStmt : Stmt {
  std::unique_ptr<Expr> condition;
  std::unique_ptr<Stmt> body;

  WhileStmt(std::unique_ptr<Expr> condition,
            std::unique_ptr<Stmt> body)
      : condition(std::move(condition)),
        body(std::move(body)) {
  }
};

struct FunctionStmt : Stmt {
  Token name;
  std::vector<Token> params;
  std::vector<std::unique_ptr<Stmt>> body;

  FunctionStmt(Token name,
               std::vector<Token> params,
               std::vector<std::unique_ptr<Stmt>> body)
      : name(name),
        params(std::move(params)),
        body(std::move(body)) {
  }
};

struct ReturnStmt : Stmt {
  Token keyword;
  std::unique_ptr<Expr> value;

  ReturnStmt(Token keyword,
             std::unique_ptr<Expr> value)
      : keyword(keyword),
        value(std::move(value)) {
  }
};