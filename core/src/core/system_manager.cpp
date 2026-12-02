#include "core/system_manager.h"

#include <algorithm>
#include <utility>

namespace {

auto by_name(const std::string &name) {
  return [&name](const auto &item) { return item->name() == name; };
}

} // namespace

std::shared_ptr<Alphabet>
SystemManager::find_alphabet(const std::string &name) const {
  auto it = std::ranges::find_if(m_alphabets, by_name(name));
  return it == m_alphabets.end() ? nullptr : *it;
}

bool SystemManager::is_alphabet_in_use(const std::string &name) const {
  return std::ranges::any_of(
      m_automatas, [&](const std::shared_ptr<AutomataBase> &automata) {
        return automata->alphabet()->name() == name;
      });
}

Result<void> SystemManager::add_alphabet(std::shared_ptr<Alphabet> alphabet) {
  if (alphabet == nullptr) {
    return std::unexpected("O alfabeto não pode ser nulo");
  }

  if (find_alphabet(alphabet->name()) != nullptr) {
    return std::unexpected("O alfabeto '" + alphabet->name() +
                           "' já existe");
  }

  m_alphabets.push_back(std::move(alphabet));
  return {};
}

Result<void>
SystemManager::replace_alphabet(const std::string &name,
                                std::shared_ptr<Alphabet> alphabet) {
  if (alphabet == nullptr) {
    return std::unexpected("O alfabeto não pode ser nulo");
  }

  auto it = std::ranges::find_if(m_alphabets, by_name(name));
  if (it == m_alphabets.end()) {
    return std::unexpected("O alfabeto '" + name + "' não existe");
  }

  if (alphabet->name() != name && find_alphabet(alphabet->name()) != nullptr) {
    return std::unexpected("O alfabeto '" + alphabet->name() +
                           "' já existe");
  }

  if (is_alphabet_in_use(name)) {
    return std::unexpected("O alfabeto '" + name +
                           "' é usado por um autômato e não pode ser alterado");
  }

  *it = std::move(alphabet);
  return {};
}

Result<void> SystemManager::remove_alphabet(const std::string &name) {
  auto it = std::ranges::find_if(m_alphabets, by_name(name));
  if (it == m_alphabets.end()) {
    return std::unexpected("O alfabeto '" + name + "' não existe");
  }

  if (is_alphabet_in_use(name)) {
    return std::unexpected("O alfabeto '" + name +
                           "' é usado por um autômato e não pode ser removido");
  }

  m_alphabets.erase(it);
  return {};
}

std::shared_ptr<AutomataBase>
SystemManager::find_automata(const std::string &name) const {
  auto it = std::ranges::find_if(m_automatas, by_name(name));
  return it == m_automatas.end() ? nullptr : *it;
}

Result<void>
SystemManager::add_automata(std::shared_ptr<AutomataBase> automata) {
  if (automata == nullptr) {
    return std::unexpected("O autômato não pode ser nulo");
  }

  if (find_automata(automata->name()) != nullptr) {
    return std::unexpected("O autômato '" + automata->name() +
                           "' já existe");
  }

  if (find_alphabet(automata->alphabet()->name()) != automata->alphabet()) {
    return std::unexpected("O alfabeto '" + automata->alphabet()->name() +
                           "' não está cadastrado");
  }

  m_automatas.push_back(std::move(automata));
  return {};
}

Result<void>
SystemManager::replace_automata(const std::string &name,
                                std::shared_ptr<AutomataBase> automata) {
  if (automata == nullptr) {
    return std::unexpected("O autômato não pode ser nulo");
  }

  auto it = std::ranges::find_if(m_automatas, by_name(name));
  if (it == m_automatas.end()) {
    return std::unexpected("O autômato '" + name + "' não existe");
  }

  if (automata->name() != name && find_automata(automata->name()) != nullptr) {
    return std::unexpected("O autômato '" + automata->name() +
                           "' já existe");
  }

  if (find_alphabet(automata->alphabet()->name()) != automata->alphabet()) {
    return std::unexpected("O alfabeto '" + automata->alphabet()->name() +
                           "' não está cadastrado");
  }

  *it = std::move(automata);
  return {};
}

Result<void> SystemManager::remove_automata(const std::string &name) {
  auto it = std::ranges::find_if(m_automatas, by_name(name));
  if (it == m_automatas.end()) {
    return std::unexpected("O autômato '" + name + "' não existe");
  }

  m_automatas.erase(it);
  return {};
}
