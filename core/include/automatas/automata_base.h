#pragma once

#include "automatas/automata_type.h"
#include "core/alphabet.h"
#include "core/language_types.h"
#include "core/state_set.h"
#include "simulation/simulation.h"
#include "transitions/transition.h"
#include <memory>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

class AutomataBase {
public:
  const std::string &name() const { return m_name; };
  const std::shared_ptr<Alphabet> &alphabet() const { return m_alphabet; }
  const StateSet &states() const { return *m_states; }
  const std::vector<std::shared_ptr<Transition>> &transitions() const {
    return m_transitions;
  }
  const std::vector<std::shared_ptr<Transition>> &
  transitions_from(const std::shared_ptr<State> &state) const;
  const std::shared_ptr<State> &initial_state() const {
    return m_initial_state;
  }
  const StateSet &final_states() const { return *m_final_states; }
  virtual AutomataType type() const = 0;

  bool accept(const Word &word) const;
  Result<SimulationTrace> simulate(const Word &word) const;
  virtual std::set<std::shared_ptr<State>>
  epsilon_closure(std::set<std::shared_ptr<State>> states) const;
  virtual ~AutomataBase() = default;

protected:
  AutomataBase(std::string name, std::unique_ptr<StateSet> states,
               std::shared_ptr<Alphabet> alphabet,
               std::vector<std::shared_ptr<Transition>> transitions,
               std::shared_ptr<State> initial_state,
               std::unique_ptr<StateSet> final_states);

  static Result<void>
  Validate(const std::string &name, const std::unique_ptr<StateSet> &states,
           const std::shared_ptr<Alphabet> &alphabet,
           const std::vector<std::shared_ptr<Transition>> &transitions,
           const std::shared_ptr<State> &initial_state,
           const std::unique_ptr<StateSet> &final_states);

  std::string m_name;
  std::unique_ptr<StateSet> m_states;
  std::shared_ptr<Alphabet> m_alphabet;
  std::vector<std::shared_ptr<Transition>> m_transitions;
  std::shared_ptr<State> m_initial_state;
  std::unique_ptr<StateSet> m_final_states;

private:
  std::unordered_map<std::shared_ptr<State>,
                     std::vector<std::shared_ptr<Transition>>>
      m_transitions_by_state;

  std::set<std::shared_ptr<State>>
  step(const std::set<std::shared_ptr<State>> &active,
       const Symbol &symbol) const;
};
