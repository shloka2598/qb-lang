#include "parser.h"
#include "lexer.h"

Parser::Parser(const std::vector<Token> &tokens)
    : tokens(tokens) {
}

bool Parser::match(std::initializer_list<TokenType> types) {
  for (TokenType type : types) {
    if (check(type)) {
      advance();
      return true;
    }
  }
  return false;
}

bool Parser::check(TokenType type) const {
  if (isAtEnd())
    return false;
  return peek().type == type;
}

const Token &Parser::advance() {
  if (!isAtEnd())
    current++;
  return previous();
}

const Token &Parser::peek() const {
  return tokens[current];
}

const Token &Parser::previous() const {
  return tokens[current - 1];
}

bool Parser::isAtEnd() const {
  return peek().type == TokenType::EndOfFile;
}

std::unique_ptr<Expr> Parser::expression() {
  return assignment();
}

std::unique_ptr<Expr> Parser::assignment() {
  auto expr = logicalOr();

  if (match({TokenType::Equal})) {

    auto value = assignment();

    if (auto *literal = dynamic_cast<Literal *>(expr.get())) {
      if (literal->token.type == TokenType::Identifier) {
        return std::make_unique<Assign>(
            literal->token,
            std::move(value));
      }
    }

    if (auto *indexExpr = dynamic_cast<IndexExpr *>(expr.get())) {
      return std::make_unique<IndexAssign>(
          std::move(indexExpr->object),
          std::move(indexExpr->index),
          std::move(value));
    }

    throw std::runtime_error("Invalid assignment target.");
  }

  return expr;
}

std::unique_ptr<Expr> Parser::equality() {
  auto expr = comparison();

  while (match({TokenType::Double_Equal, TokenType::Bang_Equals})) {
    Token op = previous();
    auto right = comparison();
    expr = std::make_unique<Binary>(std::move(expr), op, std::move(right));
  }

  return expr;
}

std::unique_ptr<Expr> Parser::logicalOr() {
  auto expr = logicalAnd();

  while (match({TokenType::Or})) {
    Token op = previous();
    auto right = logicalAnd();
    expr = std::make_unique<Binary>(
        std::move(expr),
        op,
        std::move(right));
  }

  return expr;
}

std::unique_ptr<Expr> Parser::logicalAnd() {
  auto expr = equality();

  while (match({TokenType::And})) {
    Token op = previous();
    auto right = equality();
    expr = std::make_unique<Binary>(
        std::move(expr),
        op,
        std::move(right));
  }

  return expr;
}

std::unique_ptr<Expr> Parser::comparison() {
  auto expr = term();

  while (match({TokenType::Greater, TokenType::Greater_Equal,
                TokenType::Less, TokenType::Less_Equal})) {

    Token op = previous();
    auto right = term();
    expr = std::make_unique<Binary>(std::move(expr), op, std::move(right));
  }

  return expr;
}

std::unique_ptr<Expr> Parser::term() {
  auto expr = factor();

  while (match({TokenType::Plus, TokenType::Minus})) {
    Token op = previous();
    auto right = factor();
    expr = std::make_unique<Binary>(std::move(expr), op, std::move(right));
  }

  return expr;
}

std::unique_ptr<Expr> Parser::factor() {
  auto expr = unary();

  while (match({TokenType::Star, TokenType::Slash})) {
    Token op = previous();
    auto right = unary();
    expr = std::make_unique<Binary>(std::move(expr), op, std::move(right));
  }

  return expr;
}

std::unique_ptr<Expr> Parser::unary() {
  if (match({TokenType::Bang, TokenType::Minus, TokenType::Double_Plus, TokenType::Double_Dash})) {
    Token op = previous();
    auto right = unary();
    return std::make_unique<Unary>(op, std::move(right));
  }

  return postfix();
}

std::unique_ptr<Expr> Parser::postfix() {
  auto expr = primary();

  while (true) {

    if (match({TokenType::Left_Paren})) {

      std::vector<std::unique_ptr<Expr>> arguments;

      if (!check(TokenType::Right_Paren)) {
        do {
          arguments.push_back(expression());
        } while (match({TokenType::Comma}));
      }

      Token paren = consume(TokenType::Right_Paren, "Expect ')' after arguments.");

      expr = std::make_unique<Call>(std::move(expr), paren, std::move(arguments));

    } else if (match({TokenType::Double_Plus, TokenType::Double_Dash})) {

      Token op = previous();
      expr = std::make_unique<Postfix>(std::move(expr), op);

    } else if (match({TokenType::Left_Bracket})) {

      auto indexExpr = expression();

      consume(TokenType::Right_Bracket,
              "Expect ']' after index.");

      expr = std::make_unique<IndexExpr>(
          std::move(expr),
          std::move(indexExpr));
    } else {
      break;
    }
  }

  return expr;
}

std::unique_ptr<Expr> Parser::primary() {
  if (match({TokenType::Number, TokenType::String})) {
    return std::make_unique<Literal>(previous());
  }

  if (match({TokenType::Identifier})) {
    return std::make_unique<Literal>(previous());
  }

  if (match({TokenType::Left_Paren})) {
    auto expr = expression();
    if (!match({TokenType::Right_Paren})) {
      throw std::runtime_error("Expected ')'");
    }
    return expr;
  }

  if (match({TokenType::Left_Bracket})) {

    std::vector<std::unique_ptr<Expr>> elements;

    if (!check(TokenType::Right_Bracket)) {
      do {
        elements.push_back(expression());
      } while (match({TokenType::Comma}));
    }

    consume(TokenType::Right_Bracket,
            "Expect ']' after array elements.");

    return std::make_unique<ArrayLiteral>(
        std::move(elements));
  }

  throw std::runtime_error("Expected expression");
}

Token Parser::consume(TokenType type, const std::string &message) {
  if (check(type))
    return advance();
  throw std::runtime_error(message);
}

std::unique_ptr<Stmt> Parser::statement() {
  if (match({TokenType::Return}))
    return returnStatement();
  if (match({TokenType::Left_Brace}))
    return blockStatement();
  if (match({TokenType::Print}))
    return printStatement();
  if (match({TokenType::Let}))
    return letStatement();
  if (match({TokenType::If}))
    return ifStatement();
  if (match({TokenType::While}))
    return whileStatement();
  return expressionStatement();
}

std::unique_ptr<Stmt> Parser::expressionStatement() {
  auto expr = expression();
  consume(TokenType::Semicolon, "Expect ';' after expression.");
  return std::make_unique<ExpressionStmt>(std::move(expr));
}

std::unique_ptr<Stmt> Parser::printStatement() {
  auto value = expression();

  consume(TokenType::Semicolon, "Expect ';' after value.");
  return std::make_unique<PrintStmt>(std::move(value));
}

std::unique_ptr<Stmt> Parser::letStatement() {
  Token name = consume(TokenType::Identifier, "Expect variable name.");

  consume(TokenType::Equal, "Expect '=' after variable name.");
  auto initializer = expression();
  consume(TokenType::Semicolon, "Expect ';' after variable declaration.");

  return std::make_unique<LetStmt>(name, std::move(initializer));
}

std::unique_ptr<Stmt> Parser::blockStatement() {
  std::vector<std::unique_ptr<Stmt>> statements;

  while (!check(TokenType::Right_Brace) && !isAtEnd()) {
    statements.push_back(statement());
  }

  consume(TokenType::Right_Brace, "Expect '}' after block.");

  return std::make_unique<BlockStmt>(std::move(statements));
}

std::unique_ptr<Stmt> Parser::ifStatement() {
  consume(TokenType::Left_Paren, "Expect '(' after 'if'.");
  auto condition = expression();
  consume(TokenType::Right_Paren, "Expect ')' after condition.");
  auto thenBranch = statement();
  std::unique_ptr<Stmt> elseBranch = nullptr;

  if (match({TokenType::Else})) {
    elseBranch = statement();
  }

  return std::make_unique<IfStmt>(
      std::move(condition),
      std::move(thenBranch),
      std::move(elseBranch));
}

std::unique_ptr<Stmt> Parser::whileStatement() {
  consume(TokenType::Left_Paren, "Expect '(' after 'while'.");
  auto condition = expression();
  consume(TokenType::Right_Paren, "Expect ')' after condition.");
  auto body = statement();

  return std::make_unique<WhileStmt>(
      std::move(condition),
      std::move(body));
}

std::unique_ptr<Stmt> Parser::declaration() {
  if (match({TokenType::Fun}))
    return functionDeclaration();

  return statement();
}

std::unique_ptr<Stmt> Parser::returnStatement() {
  Token keyword = previous();

  std::unique_ptr<Expr> value = nullptr;

  if (!check(TokenType::Semicolon)) {
    value = expression();
  }

  consume(TokenType::Semicolon, "Expect ';' after return value.");

  return std::make_unique<ReturnStmt>(keyword, std::move(value));
}

std::unique_ptr<Stmt> Parser::functionDeclaration() {
  Token name = consume(TokenType::Identifier, "Expect function name.");
  consume(TokenType::Left_Paren, "Expect '(' after function name.");

  std::vector<Token> parameters;

  if (!check(TokenType::Right_Paren)) {
    do {
      parameters.push_back(consume(TokenType::Identifier, "Expect parameter name."));
    } while (match({TokenType::Comma}));
  }

  consume(TokenType::Right_Paren, "Expect ')' after parameters.");

  consume(TokenType::Left_Brace, "Expect '{' before function body.");

  auto body = blockStatement();

  auto *block = dynamic_cast<BlockStmt *>(body.get());

  return std::make_unique<FunctionStmt>(
      name,
      std::move(parameters),
      std::move(block->statements));
}

std::vector<std::unique_ptr<Stmt>> Parser::parse() {
  std::vector<std::unique_ptr<Stmt>> statements;

  while (!isAtEnd()) {
    statements.push_back(declaration());
  }

  return statements;
}