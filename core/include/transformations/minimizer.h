#pragma once

#include "automatas/dfa.h"
#include "core/language_types.h"
#include <memory>
#include <string>

class Minimizer {
public:
  static Result<std::shared_ptr<DFA>> minimize(const DFA &dfa,
                                               std::string name);
};
