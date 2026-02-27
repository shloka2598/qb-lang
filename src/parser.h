#pragma once

#include "expr.h"
#include "lexer.h"
#include "stmt.h"
#include <memory>
#include <vector>

class Parser {
private:
  const std::vector<Token> &tokens;
  size_t current = 0;

  bool match(std::initializer_list<TokenType> types);
  bool check(TokenType type) const;
  const Token &advance();
  const Token &peek() const;
  const Token &previous() const;
  bool isAtEnd() const;

  std::unique_ptr<Expr> expression();
  std::unique_ptr<Expr> equality();
  std::unique_ptr<Expr> comparison();
  std::unique_ptr<Expr> term();
  std::unique_ptr<Expr> factor();
  std::unique_ptr<Expr> unary();
  std::unique_ptr<Expr> primary();
  std::unique_ptr<Expr> postfix();
  std::unique_ptr<Expr> assignment();
  std::unique_ptr<Expr> logicalAnd();
  std::unique_ptr<Expr> logicalOr();

  std::unique_ptr<Stmt> statement();
  std::unique_ptr<Stmt> expressionStatement();
  std::unique_ptr<Stmt> printStatement();
  std::unique_ptr<Stmt> letStatement();
  std::unique_ptr<Stmt> blockStatement();
  std::unique_ptr<Stmt> ifStatement();
  std::unique_ptr<Stmt> whileStatement();

  std::unique_ptr<Stmt> returnStatement();
  std::unique_ptr<Stmt> functionDeclaration();
  std::unique_ptr<Stmt> declaration();

  Token consume(TokenType type, const std::string &message);

public:
  explicit Parser(const std::vector<Token> &tokens);

  std::vector<std::unique_ptr<Stmt>> parse();
};