#include "automatas/automata_base.h"
#include "core/language_types.h"
#include "core/state_set.h"

#include <algorithm>
#include <iterator>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace {

std::vector<State>
sorted_states (const std::set<std::shared_ptr<State>> &states) {
  std::vector<State> names;
  names.reserve(states.size());
  for (const auto &state : states) {
    names.push_back(*state);
  }

  std::ranges::sort(names);
  return names;
}

std::vector<AppliedTransition>
transitions_with(const AutomataBase &automata,
                 const std::set<std::shared_ptr<State>> &states,
                 const Symbol &symbol) {
  std::vector<AppliedTransition> applied;
  for (const auto &state : states) {
    for (const auto &transition : automata.transitions_from(state)) {
      if (transition->symbol() != symbol) {
        continue;
      }

      std::vector<State> targets;
      for (const auto &target : transition->to()) {
        targets.push_back(*target);
      }
      std::ranges::sort(targets);

      applied.push_back({*state, symbol, std::move(targets)});
    }
  }

  std::ranges::sort(applied, {}, &AppliedTransition::from);
  return applied;
}

std::vector<AppliedTransition>
applied_transitions(const AutomataBase &automata,
                    const std::set<std::shared_ptr<State>> &active,
                    const Symbol &symbol,
                    const std::set<std::shared_ptr<State>> &next) {
  std::vector<AppliedTransition> applied;
  if (!symbol.empty()) {
    applied = transitions_with(automata, active, symbol);
  }

  std::ranges::move(transitions_with(automata, next, Epsilon),
                    std::back_inserter(applied));
  return applied;
}

} // namespace

AutomataBase::AutomataBase(std::string name, std::unique_ptr<StateSet> states,
                           std::shared_ptr<Alphabet> alphabet,
                           std::vector<std::shared_ptr<Transition>> transitions,
                           std::shared_ptr<State> initial_state,
                           std::unique_ptr<StateSet> final_states)
    : m_name(std::move(name)), m_states(std::move(states)),
      m_alphabet(std::move(alphabet)), m_transitions(std::move(transitions)),
      m_initial_state(std::move(initial_state)),
      m_final_states(std::move(final_states)) {
  for (const auto &state : *this->m_states) {
    m_transitions_by_state[state];
  }

  for (const auto &transition : this->m_transitions) {
    m_transitions_by_state[transition->from()].push_back(transition);
  }
}

Result<void> AutomataBase::Validate(
    const std::string &name, const std::unique_ptr<StateSet> &states,
    const std::shared_ptr<Alphabet> &alphabet,
    const std::vector<std::shared_ptr<Transition>> &transitions,
    const std::shared_ptr<State> &initial_state,
    const std::unique_ptr<StateSet> &final_states) {
  if (name.empty()) {
    return std::unexpected("O nome do autômato não pode ser vazio");
  }

  if (states == nullptr) {
    return std::unexpected("Os estados do autômato não podem ser nulos");
  }

  if (alphabet == nullptr) {
    return std::unexpected("O alfabeto do autômato não pode ser nulo");
  }

  if (initial_state == nullptr) {
    return std::unexpected("O estado inicial do autômato não pode ser nulo");
  }

  if (!states->contains(initial_state)) {
    return std::unexpected(
        "O estado inicial não pertence ao autômato");
  }

  if (final_states == nullptr) {
    return std::unexpected("Os estados finais do autômato não podem ser nulos");
  }

  for (const auto &state : *final_states) {
    if (!states->contains(state)) {
      return std::unexpected(
          "Um dos estados finais não pertence ao autômato");
    }
  }

  std::set<std::pair<std::shared_ptr<State>, std::string>> seen;
  for (const auto &transition : transitions) {
    if (transition == nullptr) {
      return std::unexpected("A transição do autômato não pode ser nula");
    }

    const Symbol &symbol = transition->symbol();
    if (symbol != Epsilon && !alphabet->contains(symbol)) {
      return std::unexpected("Símbolo '" + symbol + "' não pertence ao alfabeto '" +
                             alphabet->name() + "'");
    }

    auto pair = std::make_pair(transition->from(), transition->symbol());
    if (!seen.insert(pair).second) {
      return std::unexpected("Transição duplicada a partir do estado " +
                             *transition->from() + " com o símbolo " +
                             transition->symbol());
    }

    if (!states->contains(transition->from())) {
      return std::unexpected(
          "O estado de origem da transição não pertence ao autômato");
    }

    for (const auto &destination : transition->to()) {
      if (!states->contains(destination)) {
        return std::unexpected(
            "O estado de destino da transição não pertence ao autômato");
      }
    }
  }

  return {};
}

const std::vector<std::shared_ptr<Transition>> &
AutomataBase::transitions_from(const std::shared_ptr<State> &state) const {
  static const std::vector<std::shared_ptr<Transition>> none;

  const auto it = m_transitions_by_state.find(state);
  return it == m_transitions_by_state.end() ? none : it->second;
}

std::set<std::shared_ptr<State>>
AutomataBase::epsilon_closure(std::set<std::shared_ptr<State>> states) const {
  return states;
}

Result<SimulationTrace> AutomataBase::simulate(const Word &word) const {
  for (const auto &symbol : word) {
    if (!m_alphabet->contains(symbol)) {
      return std::unexpected("O alfabeto não contém o símbolo '" + symbol + "'");
    }
  }

  SimulationTrace trace;
  auto active = epsilon_closure({m_initial_state});
  trace.steps.push_back({{},
                         {},
                         applied_transitions(*this, {}, {}, active),
                         sorted_states(active)});

  for (const auto &symbol : word) {
    auto next = step(active, symbol);
    trace.steps.push_back({symbol, sorted_states(active),
                           applied_transitions(*this, active, symbol, next),
                           sorted_states(next)});
    active = std::move(next);
  }

  trace.accepted = std::ranges::any_of(active, [this](const auto &state) {
    return m_final_states->contains(state);
  });

  return trace;
}

bool AutomataBase::accept(const Word &word) const {
  auto active = epsilon_closure({m_initial_state});

  for (const auto &symbol : word) {
    if (!m_alphabet->contains(symbol)) {
      return false;
    }

    active = step(active, symbol);
    if (active.empty()) {
      return false;
    }
  }

  return std::ranges::any_of(active, [this](const auto &state) {
    return m_final_states->contains(state);
  });
}

std::set<std::shared_ptr<State>>
AutomataBase::step(const std::set<std::shared_ptr<State>> &active,
                   const Symbol &symbol) const {
  std::set<std::shared_ptr<State>> reached;
  for (const auto &state : active) {
    for (const auto &transition : transitions_from(state)) {
      if (transition->symbol() == symbol) {
        reached.insert(transition->to().begin(), transition->to().end());
      }
    }
  }

  return epsilon_closure(std::move(reached));
}
