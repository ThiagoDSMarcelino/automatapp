#pragma once

#include "automatas/automata_base.h"
#include "automatas/dfa.h"
#include "core/language_types.h"
#include <memory>
#include <string>

Result<std::shared_ptr<DFA>> to_dfa(const AutomataBase &automata,
                                    std::string name);
