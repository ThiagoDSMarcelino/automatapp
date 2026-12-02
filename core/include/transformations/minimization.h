#pragma once

#include "automatas/dfa.h"
#include "core/language_types.h"
#include <memory>
#include <string>

Result<std::shared_ptr<DFA>> minimize(const DFA &dfa, std::string name);
