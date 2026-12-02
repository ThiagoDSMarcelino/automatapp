#pragma once

#include "core/language_types.h"
#include <vector>

struct AppliedTransition {
  State from;
  Symbol symbol;
  std::vector<State> to;
};

struct SimulationStep {
  Symbol symbol;
  std::vector<State> current;
  std::vector<AppliedTransition> transitions;
  std::vector<State> next;
};

struct SimulationTrace {
  std::vector<SimulationStep> steps;
  bool accepted = false;
};
