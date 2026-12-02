#pragma once

#include "automatas/enfa.h"
#include "core/alphabet.h"
#include "core/language_types.h"
#include <memory>
#include <string>

Result<std::shared_ptr<eNFA>> thompson(const std::string &regex,
                                       std::shared_ptr<Alphabet> alphabet,
                                       std::string name);
