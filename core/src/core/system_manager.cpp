#include "core/system_manager.h"
#include "automatas/automata_spec.h"

#include <algorithm>
#include <iterator>
#include <set>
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
    return std::unexpected("O alfabeto '" + alphabet->name() + "' já existe");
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
    return std::unexpected("O alfabeto '" + alphabet->name() + "' já existe");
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
    return std::unexpected("O autômato '" + automata->name() + "' já existe");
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
    return std::unexpected("O autômato '" + automata->name() + "' já existe");
  }

  if (find_alphabet(automata->alphabet()->name()) != automata->alphabet()) {
    return std::unexpected("O alfabeto '" + automata->alphabet()->name() +
                           "' não está cadastrado");
  }

  if (automata->name() != name) {
    if (auto node = m_batteries.extract(name)) {
      node.key() = automata->name();
      m_batteries.insert(std::move(node));
    }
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
  m_batteries.erase(name);
  return {};
}

const std::vector<BatterySpec> &
SystemManager::batteries(const std::string &automata) const {
  static const std::vector<BatterySpec> empty;
  auto it = m_batteries.find(automata);
  return it == m_batteries.end() ? empty : it->second;
}

Result<void> SystemManager::set_batteries(const std::string &automata,
                                          std::vector<BatterySpec> batteries) {
  if (find_automata(automata) == nullptr) {
    return std::unexpected("O autômato '" + automata + "' não existe");
  }

  if (batteries.empty()) {
    m_batteries.erase(automata);
  } else {
    m_batteries.insert_or_assign(automata, std::move(batteries));
  }

  return {};
}

Result<std::vector<std::string>>
SystemManager::import_from(const SystemManager &other) {
  std::vector<std::shared_ptr<Alphabet>> new_alphabets;
  const auto resolve_alphabet =
      [&](const std::string &name) -> std::shared_ptr<Alphabet> {
    if (auto existing = find_alphabet(name)) {
      return existing;
    }
    auto it = std::ranges::find_if(new_alphabets, by_name(name));
    return it == new_alphabets.end() ? nullptr : *it;
  };

  for (const auto &alphabet : other.alphabets()) {
    const auto existing = find_alphabet(alphabet->name());
    if (existing == nullptr) {
      new_alphabets.push_back(alphabet);
      continue;
    }

    const std::set<Symbol> ours(existing->symbols().begin(),
                                existing->symbols().end());
    const std::set<Symbol> theirs(alphabet->symbols().begin(),
                                  alphabet->symbols().end());
    if (ours != theirs) {
      return std::unexpected("O alfabeto '" + alphabet->name() +
                             "' já existe com símbolos diferentes");
    }
  }

  std::vector<std::shared_ptr<AutomataBase>> new_automatas;
  std::map<std::string, std::vector<BatterySpec>> new_batteries;
  std::vector<std::string> names;
  for (const auto &automata : other.automatas()) {
    AutomataSpec spec = AutomataSpec::from(*automata);

    const std::string base = spec.name;
    for (int n = 2; find_automata(spec.name) != nullptr ||
                    std::ranges::find(names, spec.name) != names.end();
         ++n) {
      spec.name = base + " " + std::to_string(n);
    }

    auto built = AutomataSpec::build(spec, resolve_alphabet(spec.alphabet));
    if (!built) {
      return std::unexpected("Autômato '" + base + "': " + built.error());
    }

    if (const auto &tests = other.batteries(base); !tests.empty()) {
      new_batteries.emplace(spec.name, tests);
    }

    names.push_back(spec.name);
    new_automatas.push_back(std::move(*built));
  }

  std::ranges::move(new_alphabets, std::back_inserter(m_alphabets));
  std::ranges::move(new_automatas, std::back_inserter(m_automatas));
  m_batteries.merge(new_batteries);
  return names;
}
