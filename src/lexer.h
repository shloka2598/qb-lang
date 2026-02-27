#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

enum class TokenType {
  // Single Line tokens

  Left_Brace,    // {
  Right_Brace,   // }
  Left_Paren,    // (
  Right_Paren,   // )
  Left_Bracket,  // [
  Right_Bracket, // ]
  Semicolon,     // ;
  Plus,          // +
  Minus,         // -
  Star,          // *
  Slash,         // /
  Equal,         // =
  Dot,           // .
  Comma,         // ,

  // Comparison
  Less,
  Less_Equal,
  Greater,
  Greater_Equal,

  // Logical Operators
  Bang,        // !
  Bang_Equals, // !=
  And,         // &&
  Or,          // ||
  Bitwise_And, // &
  Bitwise_Or,  // |

  // Multi line operators
  Double_Equal, // ==
  Plus_Equal,   // +=
  Double_Dash,  // --
  Double_Plus,  // ++

  // Literals
  Identifier,
  Number,
  String,

  // Keywords
  Let,
  If,
  Else,
  While,
  Print,

  Fun,
  Return,

  EndOfFile,
};

struct Token {
  TokenType type;
  std::string_view lexeme;
  std::optional<std::string> literal;
  int line;
  int column;
};

class Lexer {
private:
  char advance();
  char peek() const;
  char peekNext() const;
  bool match(char expected);

  void skipWhitespace();
  void scanToken();

  void identifier();
  void number();
  void string();
  void multiLineComment();
  void addToken(TokenType type, std::optional<std::string> literal = std::nullopt);

  std::string_view source;
  std::vector<Token> tokens;
  static const std::unordered_map<std::string, TokenType> keywords;

  size_t start = 0;
  size_t current = 0;

  int line = 1;
  int column = 1;
  int tokenLine = 1;
  int tokenColumn = 1;

public:
  explicit Lexer(std::string_view source);

  std::vector<Token> tokenize();
};