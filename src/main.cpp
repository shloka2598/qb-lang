#include "interpreter.h"
#include "lexer.h"
#include "parser.h"
#include "resolver.h"

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

static bool hasQbExtension(const std::string &filename) {
  if (filename.size() < 3)
    return false;
  return filename.substr(filename.size() - 3) == ".qb";
}

int main(int argc, char *argv[]) {

  if (argc != 2) {
    std::cerr << "Usage: qb <file.qb>\n";
    return 1;
  }

  std::string filename = argv[1];

  if (!hasQbExtension(filename)) {
    std::cerr << "Error: Expected a .qb file\n";
    return 1;
  }

  std::ifstream file(filename);
  if (!file.is_open()) {
    std::cerr << "Error: Could not open file '" << filename << "'\n";
    return 1;
  }

  std::stringstream buffer;
  buffer << file.rdbuf();
  std::string source = buffer.str();

  try {
    Lexer lexer(source);
    auto tokens = lexer.tokenize();

    Parser parser(tokens);
    auto statements = parser.parse();

    Resolver resolver;
    resolver.resolve(statements);

    Interpreter interpreter;
    interpreter.interpret(statements);

  } catch (const std::exception &e) {
    std::cerr << "Error: " << e.what() << "\n";
    return 1;
  }

  return 0;
}