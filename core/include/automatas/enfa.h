#pragma once

#include "automatas/automata_base.h"

class eNFA : public AutomataBase {
public:
  static Result<std::shared_ptr<eNFA>>
  Create(std::string name, std::unique_ptr<StateSet> states,
         std::shared_ptr<Alphabet> alphabet,
         std::vector<std::shared_ptr<Transition>> transitions,
         std::shared_ptr<State> initial_state,
         std::unique_ptr<StateSet> final_states);

  AutomataType type() const override { return AutomataType::eNFA; }
  std::set<std::shared_ptr<State>>
  epsilon_closure(std::set<std::shared_ptr<State>> states) const override;

private:
  eNFA(std::string name, std::unique_ptr<StateSet> states,
       std::shared_ptr<Alphabet> alphabet,
       std::vector<std::shared_ptr<Transition>> transitions,
       std::shared_ptr<State> initial_state,
       std::unique_ptr<StateSet> final_states);
};
