#include "equivalence/equivalence.h"
#include "transformations/converter.h"

#include <algorithm>
#include <deque>
#include <map>
#include <set>
#include <utility>
#include <vector>

namespace {

using StatePtr = std::shared_ptr<State>;
using Pair = std::pair<StatePtr, StatePtr>;

StatePtr next_state(const DFA &dfa, const StatePtr &state,
                    const Symbol &symbol) {
  if (state == nullptr) {
    return nullptr;
  }

  for (const auto &transition : dfa.transitions_from(state)) {
    if (transition->symbol() == symbol) {
      return transition->to().front();
    }
  }

  return nullptr;
}

bool is_final(const DFA &dfa, const StatePtr &state) {
  return state != nullptr && dfa.final_states().contains(state);
}

} // namespace

Result<std::optional<Word>>
Equivalence::find_distinguishing_word(const AutomataBase &a,
                                      const AutomataBase &b) {
  const auto &symbols = a.alphabet()->symbols();
  const std::set<Symbol> symbols_a(symbols.begin(), symbols.end());
  const std::set<Symbol> symbols_b(b.alphabet()->symbols().begin(),
                                   b.alphabet()->symbols().end());
  if (symbols_a != symbols_b) {
    return std::unexpected("Os autômatos '" + a.name() + "' e '" + b.name() +
                           "' têm alfabetos diferentes");
  }

  auto dfa_a = Converter::to_dfa(a, a.name());
  if (!dfa_a) {
    return std::unexpected(dfa_a.error());
  }
  auto dfa_b = Converter::to_dfa(b, b.name());
  if (!dfa_b) {
    return std::unexpected(dfa_b.error());
  }

  const Pair start{(*dfa_a)->initial_state(), (*dfa_b)->initial_state()};
  std::map<Pair, std::pair<Pair, Symbol>> parent;
  std::set<Pair> seen{start};
  std::deque<Pair> pending{start};

  while (!pending.empty()) {
    const Pair current = pending.front();
    pending.pop_front();

    if (is_final(**dfa_a, current.first) != is_final(**dfa_b, current.second)) {
      Word word;
      for (Pair at = current; at != start;) {
        const auto &[previous, symbol] = parent.at(at);
        word.push_back(symbol);
        at = previous;
      }
      std::ranges::reverse(word);
      return word;
    }

    if (current.first == nullptr && current.second == nullptr) {
      continue;
    }

    for (const auto &symbol : symbols) {
      const Pair next{next_state(**dfa_a, current.first, symbol),
                      next_state(**dfa_b, current.second, symbol)};
      if (seen.insert(next).second) {
        parent.emplace(next, std::pair{current, symbol});
        pending.push_back(next);
      }
    }
  }

  return std::nullopt;
}
