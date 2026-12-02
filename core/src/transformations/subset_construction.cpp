#include "automatas/automata_spec.h"
#include "transformations/converter.h"

#include <algorithm>
#include <deque>
#include <set>
#include <unordered_set>
#include <utility>
#include <vector>

namespace {

using StateGroup = std::set<std::shared_ptr<State>>;

std::string group_name(const StateGroup &group) {
  if (group.empty()) {
    return "∅";
  }

  std::vector<State> names;
  names.reserve(group.size());
  for (const auto &state : group) {
    names.push_back(*state);
  }
  std::ranges::sort(names);

  std::string name = "{";
  for (std::size_t i = 0; i < names.size(); ++i) {
    if (i > 0) {
      name += ",";
    }
    name += names[i];
  }

  return name + "}";
}

StateGroup move_on(const AutomataBase &automata, const StateGroup &group,
                   const Symbol &symbol) {
  StateGroup reached;
  for (const auto &state : group) {
    for (const auto &transition : automata.transitions_from(state)) {
      if (transition->symbol() == symbol) {
        reached.insert(transition->to().begin(), transition->to().end());
      }
    }
  }

  return automata.epsilon_closure(std::move(reached));
}

} // namespace

Result<std::shared_ptr<DFA>> Converter::to_dfa(const AutomataBase &automata,
                                               std::string name) {
  AutomataSpec spec;
  spec.name = std::move(name);
  spec.type = AutomataType::DFA;
  spec.alphabet = automata.alphabet()->name();

  const StateGroup start = automata.epsilon_closure({automata.initial_state()});
  spec.initial = group_name(start);

  std::deque<StateGroup> pending{start};
  std::unordered_set<std::string> seen{spec.initial};

  while (!pending.empty()) {
    const StateGroup group = std::move(pending.front());
    pending.pop_front();

    const std::string from = group_name(group);
    spec.states.push_back(from);

    if (std::ranges::any_of(group, [&](const auto &state) {
          return automata.final_states().contains(state);
        })) {
      spec.finals.push_back(from);
    }

    for (const auto &symbol : automata.alphabet()->symbols()) {
      StateGroup next = move_on(automata, group, symbol);
      std::string to = group_name(next);
      if (seen.insert(to).second) {
        pending.push_back(std::move(next));
      }

      spec.transitions.push_back({from, symbol, {std::move(to)}});
    }
  }

  auto built = AutomataSpec::build(spec, automata.alphabet());
  if (!built) {
    return std::unexpected(built.error());
  }

  return std::static_pointer_cast<DFA>(*built);
}
