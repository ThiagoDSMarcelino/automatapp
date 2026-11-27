#pragma once

#include "core/language_types.h"
#include <vector>

struct SimulationStep {
  Symbol symbol;
  std::vector<State> current;
  std::vector<State> next;
};

struct SimulationTrace {
  std::vector<SimulationStep> steps;
  bool accepted = false;
};
