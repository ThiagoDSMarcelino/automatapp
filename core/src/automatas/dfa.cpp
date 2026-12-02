#include "automatas/dfa.h"

#include <set>
#include <string>
#include <utility>

DFA::DFA(std::string name, std::unique_ptr<StateSet> states,
         std::shared_ptr<Alphabet> alphabet,
         std::vector<std::shared_ptr<Transition>> transitions,
         std::shared_ptr<State> initial_state,
         std::unique_ptr<StateSet> final_states)
    : AutomataBase(std::move(name), std::move(states), std::move(alphabet),
                   std::move(transitions), std::move(initial_state),
                   std::move(final_states)) {}

Result<std::shared_ptr<DFA>>
DFA::Create(std::string name, std::unique_ptr<StateSet> states,
            std::shared_ptr<Alphabet> alphabet,
            std::vector<std::shared_ptr<TransitionD>> transitions,
            std::shared_ptr<State> initial_state,
            std::unique_ptr<StateSet> final_states) {

  std::vector<std::shared_ptr<Transition>> base_transitions(
      std::make_move_iterator(transitions.begin()),
      std::make_move_iterator(transitions.end()));

  auto valid = Validate(name, states, alphabet, base_transitions, initial_state,
                        final_states);
  if (!valid) {
    return std::unexpected(valid.error());
  }

  std::set<std::pair<std::shared_ptr<State>, Symbol>> defined;
  for (const auto &transition : base_transitions) {
    defined.emplace(transition->from(), transition->symbol());
  }

  std::size_t missing = 0;
  std::string first_missing;
  for (const auto &state : *states) {
    for (const auto &symbol : alphabet->symbols()) {
      if (defined.contains({state, symbol})) {
        continue;
      }

      if (missing++ == 0) {
        first_missing = "δ(" + *state + ", " + symbol + ")";
      }
    }
  }

  if (missing == 1) {
    return std::unexpected("AFD incompleto: " + first_missing +
                           " não definida");
  }

  if (missing > 1) {
    return std::unexpected("AFD incompleto: " + std::to_string(missing) +
                           " transição(ões) não definida(s), ex.: " +
                           first_missing);
  }

  return std::shared_ptr<DFA>(
      new DFA(std::move(name), std::move(states), std::move(alphabet),
              std::move(base_transitions), std::move(initial_state),
              std::move(final_states)));
}
