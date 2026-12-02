#pragma once

#include "automatas/automata_base.h"
#include "automatas/dfa.h"
#include "automatas/enfa.h"
#include "core/alphabet.h"
#include "core/language_types.h"
#include <memory>
#include <string>

class Converter {
public:
  static Result<std::shared_ptr<DFA>> to_dfa(const AutomataBase &automata,
                                             std::string name);
  static Result<std::shared_ptr<eNFA>>
  from_regex(const std::string &regex, std::shared_ptr<Alphabet> alphabet,
             std::string name);
};
