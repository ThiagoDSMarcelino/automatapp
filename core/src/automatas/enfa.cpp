#include "automatas/enfa.h"

#include <utility>
#include <vector>

eNFA::eNFA(std::string name, std::unique_ptr<StateSet> states,
           std::shared_ptr<Alphabet> alphabet,
           std::vector<std::shared_ptr<Transition>> transitions,
           std::shared_ptr<State> initial_state,
           std::unique_ptr<StateSet> final_states)
    : AutomataBase(std::move(name), std::move(states), std::move(alphabet),
                   std::move(transitions), std::move(initial_state),
                   std::move(final_states)) {}

Result<std::shared_ptr<eNFA>>
eNFA::Create(std::string name, std::unique_ptr<StateSet> states,
             std::shared_ptr<Alphabet> alphabet,
             std::vector<std::shared_ptr<Transition>> transitions,
             std::shared_ptr<State> initial_state,
             std::unique_ptr<StateSet> final_states) {
  auto valid = Validate(name, states, alphabet, transitions, initial_state,
                        final_states);
  if (!valid) {
    return std::unexpected(valid.error());
  }

  return std::shared_ptr<eNFA>(
      new eNFA(std::move(name), std::move(states), std::move(alphabet),
               std::move(transitions), std::move(initial_state),
               std::move(final_states)));
}

std::set<std::shared_ptr<State>>
eNFA::epsilon_closure(std::set<std::shared_ptr<State>> states) const {
  std::vector<std::shared_ptr<State>> pending(states.begin(), states.end());

  while (!pending.empty()) {
    const auto state = pending.back();
    pending.pop_back();

    for (const auto &transition : transitions_from(state)) {
      if (transition->symbol() != Epsilon) {
        continue;
      }

      for (const auto &target : transition->to()) {
        if (states.insert(target).second) {
          pending.push_back(target);
        }
      }
    }
  }

  return states;
}
