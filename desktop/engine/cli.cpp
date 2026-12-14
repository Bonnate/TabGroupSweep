#include "engine.h"
#include <iostream>
#include <string>
int main() {
  std::string input((std::istreambuf_iterator<char>(std::cin)), {});
  const char *response = sweep_request(input.c_str());
  std::cout << response << std::endl;
  sweep_free(response);
  return 0;
}
