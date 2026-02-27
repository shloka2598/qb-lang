#include "lexer.h"
#include <cctype>
#include <stdexcept>

const std::unordered_map<std::string, TokenType> Lexer::keywords = {
    {"let", TokenType::Let},
    {"if", TokenType::If},
    {"while", TokenType::While},
    {"print", TokenType::Print},
    {"fun", TokenType::Fun},
    {"return", TokenType::Return}};

Lexer::Lexer(std::string_view source)
    : source(source) {
}

/* Helper Functions */

static bool isIdentifierStart(char c) {
  return std::isalpha(static_cast<unsigned char>(c)) || c == '_' || c == '$';
}

static bool isIdentifierPart(char c) {
  return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '$';
}

char Lexer::advance() {
  char c = source[current++];

  if (c == '\n') {
    line++;
    column = 1;
  } else {
    column++;
  }

  return c;
}

char Lexer::peek() const {
  if (current >= source.length())
    return '\0';
  return source[current];
}

char Lexer::peekNext() const {
  if (current + 1 >= source.length())
    return '\0';
  return source[current + 1];
}

bool Lexer::match(char expected) {
  if (peek() != expected)
    return false;
  advance();
  return true;
}

void Lexer::addToken(TokenType type, std::optional<std::string> literal) {
  std::string_view text(source.data() + start, current - start);
  tokens.push_back({type, text, std::move(literal), tokenLine, tokenColumn});
}

void Lexer::identifier() {
  while (isIdentifierPart(peek())) {
    advance();
  }

  std::string_view text(source.data() + start, current - start);

  auto it = keywords.find(std::string(text));
  if (it != keywords.end()) {
    addToken(it->second);
  } else {
    addToken(TokenType::Identifier);
  }
}

/* Numbers currently supported - integer, float and hex */

void Lexer::number() {
  if (source[start] == '0' && peek() == 'x') {
    advance(); // 'x'

    char next = peek();
    if (!(std::isdigit(static_cast<unsigned char>(next)) ||
          (next >= 'A' && next <= 'F'))) {
      throw std::runtime_error("Invalid hex literal");
    }

    while (true) {
      char c = peek();
      if (std::isdigit(static_cast<unsigned char>(c)) ||
          (c >= 'A' && c <= 'F')) {
        advance();
      } else {
        break;
      }
    }

    addToken(TokenType::Number);
    return;
  }

  while (std::isdigit(static_cast<unsigned char>(peek()))) {
    advance();
  }

  if (peek() == '.' && std::isdigit(static_cast<unsigned char>(peekNext()))) {
    advance(); // '.'

    while (std::isdigit(static_cast<unsigned char>(peek()))) {
      advance();
    }
  } else if (peek() == '.' && !std::isdigit(static_cast<unsigned char>(peekNext()))) {
    throw std::runtime_error("Invalid float literal");
  }

  addToken(TokenType::Number);
}

void Lexer::string() {
  std::string value;

  while (peek() != '"' && peek() != '\0') {
    if (peek() == '\\') {
      advance(); // '/'

      char escape = peek();
      switch (escape) {
      case 'n':
        value.push_back('\n');
        break;
      case 't':
        value.push_back('\t');
        break;
      case '\\':
        value.push_back('\\');
        break;
      case '"':
        value.push_back('"');
        break;
      default:
        throw std::runtime_error("Invalid escape sequence");
      }
      advance();
    } else {
      value.push_back(advance());
    }
  }

  if (peek() == '\0') {
    throw std::runtime_error("Unterminated string literal");
  }

  advance(); // closing quote

  std::string_view raw(source.data() + start, current - start);
  tokens.push_back({TokenType::String, raw, value, tokenLine, tokenColumn});
}

void Lexer::multiLineComment() {
  int depth = 1; // For nested multi line comments

  while (depth > 0) {
    if (peek() == '\0') {
      throw std::runtime_error("Unterminated multi-line comment");
    }

    if (peek() == '/' && peekNext() == '*') {
      advance(); // '/'
      advance(); // '*'
      depth++;
      continue;
    }

    if (peek() == '*' && peekNext() == '/') {
      advance(); // '*'
      advance(); // '/'
      depth--;
      continue;
    }

    advance();
  }
}

void Lexer::scanToken() {
  char c = advance();

  switch (c) {
  case '(':
    addToken(TokenType::Left_Paren);
    break;

  case ')':
    addToken(TokenType::Right_Paren);
    break;

  case ';':
    addToken(TokenType::Semicolon);
    break;

  case '+':
    if (match('+'))
      addToken(TokenType::Double_Plus);
    else if (match('='))
      addToken(TokenType::Plus_Equal);
    else
      addToken(TokenType::Plus);
    break;

  case '-':
    if (match('-'))
      addToken(TokenType::Double_Dash);
    else
      addToken(TokenType::Minus);
    break;

  case '*':
    addToken(TokenType::Star);
    break;

  case '/':
    if (match('/')) {
      while (peek() != '\n' && peek() != '\0')
        advance();
    } else if (match('*')) {
      multiLineComment();
    } else {
      addToken(TokenType::Slash);
    }
    break;

  case '=':
    if (match('='))
      addToken(TokenType::Double_Equal);
    else
      addToken(TokenType::Equal);
    break;

  case '[':
    addToken(TokenType::Left_Bracket);
    break;

  case ']':
    addToken(TokenType::Right_Bracket);
    break;
  case '.':
    addToken(TokenType::Dot);
    break;
  case '&':
    if (match('&'))
      addToken(TokenType::And);
    else
      addToken(TokenType::Bitwise_And);
    break;
  case '|':
    if (match('|'))
      addToken(TokenType::Or);
    else
      addToken(TokenType::Bitwise_Or);
    break;
  case '!':
    if (match('='))
      addToken(TokenType::Bang_Equals);
    else
      addToken(TokenType::Bang);
    break;
  case '{':
    addToken(TokenType::Left_Brace);
    break;
  case '}':
    addToken(TokenType::Right_Brace);
    break;

  case ' ':
  case '\r':
  case '\t':
    break;

  case '\n':
    break;

  case '"':
    string();
    break;
  case '<':
    if (match('='))
      addToken(TokenType::Less_Equal);
    else
      addToken(TokenType::Less);
    break;
  case '>':
    if (match('='))
      addToken(TokenType::Greater_Equal);
    else
      addToken(TokenType::Greater);
    break;
  case ',':
    addToken(TokenType::Comma);
    break;

  default:
    if (isIdentifierStart(c)) {
      identifier();
    } else if (std::isdigit(static_cast<unsigned char>(c))) {
      number();
    } else {
      throw std::runtime_error("Unexpected character");
    }
    break;
  }
}

std::vector<Token> Lexer::tokenize() {
  while (current < source.length()) {
    start = current;
    tokenLine = line;
    tokenColumn = column;
    scanToken();
  }

  tokens.push_back({TokenType::EndOfFile, "", std::nullopt, line, column});
  return tokens;
}