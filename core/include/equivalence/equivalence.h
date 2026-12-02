#pragma once

#include "automatas/automata_base.h"
#include "core/language_types.h"
#include <optional>

class Equivalence {
public:
  static Result<std::optional<Word>>
  find_distinguishing_word(const AutomataBase &a, const AutomataBase &b);
};
