#include "core/alphabet.h"

#include <algorithm>
#include <unordered_set>
#include <utility>

Alphabet::Alphabet(std::string name, std::vector<Symbol> symbols)
    : m_name(std::move(name)), m_symbols(std::move(symbols)) {}

Result<std::shared_ptr<Alphabet>> Alphabet::Create(std::string name,
                                                   std::vector<Symbol> symbols) {
  if (name.empty()) {
    return std::unexpected("O nome do alfabeto não pode ser vazio");
  }

  if (symbols.empty()) {
    return std::unexpected("O alfabeto precisa ter pelo menos um símbolo");
  }

  std::unordered_set<Symbol> seen;
  for (const auto &symbol : symbols) {
    if (symbol.empty()) {
      return std::unexpected("Os símbolos do alfabeto não podem ser vazios");
    }

    if (symbol == Epsilon) {
      return std::unexpected("O alfabeto não pode conter " + Epsilon);
    }

    if (!seen.insert(symbol).second) {
      return std::unexpected("Símbolo duplicado no alfabeto: " + symbol);
    }
  }

  return std::shared_ptr<Alphabet>(
      new Alphabet(std::move(name), std::move(symbols)));
}

bool Alphabet::contains(const Symbol &symbol) const {
  return std::ranges::find(m_symbols, symbol) != m_symbols.end();
}
