#include "transformations/minimization.h"
#include "automatas/automata_spec.h"

#include <algorithm>
#include <deque>
#include <map>
#include <unordered_map>
#include <utility>
#include <vector>

namespace {

using StatePtr = std::shared_ptr<State>;

StatePtr next_state(const DFA &dfa, const StatePtr &state,
                    const Symbol &symbol) {
  for (const auto &transition : dfa.transitions_from(state)) {
    if (transition->symbol() == symbol) {
      return transition->to().front();
    }
  }

  return nullptr;
}

std::string block_name(std::vector<State> members) {
  if (members.size() == 1) {
    return members.front();
  }

  std::ranges::sort(members);
  std::string name = "{";
  for (std::size_t i = 0; i < members.size(); ++i) {
    if (i > 0) {
      name += ",";
    }
    name += members[i];
  }

  return name + "}";
}

} // namespace

Result<std::shared_ptr<DFA>> minimize(const DFA &dfa, std::string name) {
  const auto &symbols = dfa.alphabet()->symbols();

  std::vector<StatePtr> states{dfa.initial_state()};
  std::unordered_map<StatePtr, std::size_t> index{{dfa.initial_state(), 0}};
  for (std::size_t i = 0; i < states.size(); ++i) {
    for (const auto &symbol : symbols) {
      if (auto target = next_state(dfa, states[i], symbol);
          target != nullptr && index.emplace(target, states.size()).second) {
        states.push_back(target);
      }
    }
  }

  const std::size_t sink = states.size();
  std::vector<std::vector<std::size_t>> delta(
      sink + 1, std::vector<std::size_t>(symbols.size(), sink));
  for (std::size_t i = 0; i < sink; ++i) {
    for (std::size_t k = 0; k < symbols.size(); ++k) {
      if (auto target = next_state(dfa, states[i], symbols[k])) {
        delta[i][k] = index.at(target);
      }
    }
  }

  std::vector<std::size_t> block(sink + 1, 0);
  for (std::size_t i = 0; i < sink; ++i) {
    block[i] = dfa.final_states().contains(states[i]) ? 1 : 0;
  }

  std::size_t block_count = 0;
  while (true) {
    std::map<std::vector<std::size_t>, std::size_t> signatures;
    std::vector<std::size_t> refined(sink + 1);
    for (std::size_t i = 0; i <= sink; ++i) {
      std::vector<std::size_t> signature{block[i]};
      for (const std::size_t target : delta[i]) {
        signature.push_back(block[target]);
      }
      refined[i] =
          signatures.emplace(std::move(signature), signatures.size())
              .first->second;
    }

    block = std::move(refined);
    if (signatures.size() == block_count) {
      break;
    }
    block_count = signatures.size();
  }

  const std::size_t dead = block[sink];
  std::vector<std::vector<State>> members(block_count);
  for (std::size_t i = 0; i < sink; ++i) {
    members[block[i]].push_back(*states[i]);
  }

  std::vector<std::size_t> representative(block_count, sink);
  for (std::size_t i = sink; i-- > 0;) {
    representative[block[i]] = i;
  }

  AutomataSpec spec;
  spec.name = std::move(name);
  spec.type = AutomataType::DFA;
  spec.alphabet = dfa.alphabet()->name();

  const std::size_t start = block[0];
  spec.initial = block_name(members[start]);

  std::deque<std::size_t> pending{start};
  std::vector<bool> seen(block_count, false);
  seen[start] = true;

  while (!pending.empty()) {
    const std::size_t current = pending.front();
    pending.pop_front();

    const std::string from = block_name(members[current]);
    spec.states.push_back(from);
    if (dfa.final_states().contains(states[representative[current]])) {
      spec.finals.push_back(from);
    }

    if (current == dead) {
      continue;
    }

    for (std::size_t k = 0; k < symbols.size(); ++k) {
      const std::size_t target = block[delta[representative[current]][k]];
      if (target == dead) {
        continue;
      }

      if (!seen[target]) {
        seen[target] = true;
        pending.push_back(target);
      }
      spec.transitions.push_back(
          {from, symbols[k], {block_name(members[target])}});
    }
  }

  auto built = build_automata(spec, dfa.alphabet());
  if (!built) {
    return std::unexpected(built.error());
  }

  return std::static_pointer_cast<DFA>(*built);
}
