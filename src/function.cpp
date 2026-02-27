#include "function.h"
#include "interpreter.h"
#include "return_exception.h"
#include "value.h"

Value Function::call(Interpreter &interpreter, const std::vector<Value> &args) {

  auto env = std::make_shared<Environment>(closure);

  for (size_t i = 0; i < declaration->params.size(); ++i) {
    env->define(std::string(declaration->params[i].lexeme), args[i]);
  }

  try {
    interpreter.executeBlock(declaration->body, env);
  } catch (ReturnException &r) {
    return r.value;
  }

  return {};
}