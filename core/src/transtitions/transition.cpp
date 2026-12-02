#include "transitions/transition.h"

#include <utility>

Transition::Transition(Symbol symbol, std::shared_ptr<State> from,
                       std::vector<std::shared_ptr<State>> to)
    : m_symbol(std::move(symbol)), m_from(std::move(from)),
      m_to(std::move(to)) {}

Result<void>
Transition::Validate(const Symbol &symbol, const std::shared_ptr<State> &from,
                     const std::vector<std::shared_ptr<State>> &to) {
  if (symbol.empty()) {
    return std::unexpected("O símbolo da transição não pode ser vazio");
  }

  if (from == nullptr) {
    return std::unexpected("O estado de origem da transição não pode ser nulo");
  }

  if (to.empty()) {
    return std::unexpected("A transição precisa ter pelo menos um estado de destino");
  }

  for (const auto &state : to) {
    if (state == nullptr) {
      return std::unexpected("O estado de destino da transição não pode ser nulo");
    }
  }

  return {};
}

Result<std::shared_ptr<Transition>>
Transition::Create(Symbol symbol, std::shared_ptr<State> from,
                   std::vector<std::shared_ptr<State>> to) {
  if (auto valid = Validate(symbol, from, to); !valid) {
    return std::unexpected(valid.error());
  }

  return std::shared_ptr<Transition>(
      new Transition(std::move(symbol), std::move(from), std::move(to)));
}
