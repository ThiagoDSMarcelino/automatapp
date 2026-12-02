#include "automatas/automata_spec.h"
#include "transformations/converter.h"

#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace {

bool is_operator(char c) {
  return c == '(' || c == ')' || c == '|' || c == '*' || c == '+' || c == '?';
}

std::vector<std::string> tokenize(const std::string &regex) {
  std::vector<std::string> tokens;
  std::string symbol;

  const auto flush = [&] {
    if (!symbol.empty()) {
      tokens.push_back(std::move(symbol));
      symbol.clear();
    }
  };

  for (const char c : regex) {
    if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
      flush();
    } else if (is_operator(c)) {
      flush();
      tokens.emplace_back(1, c);
    } else {
      symbol += c;
    }
  }
  flush();

  return tokens;
}

struct Fragment {
  std::size_t start;
  std::size_t end;
};

struct Edge {
  std::size_t from;
  Symbol symbol;
  std::size_t to;
};

class ThompsonBuilder {
public:
  ThompsonBuilder(std::vector<std::string> tokens, const Alphabet &alphabet)
      : m_tokens(std::move(tokens)), m_alphabet(alphabet) {}

  Result<Fragment> parse() {
    if (m_tokens.empty()) {
      return std::unexpected("A expressão regular está vazia");
    }

    auto fragment = parse_union();
    if (fragment && m_position < m_tokens.size()) {
      return std::unexpected("Token inesperado: '" + m_tokens[m_position] +
                             "'");
    }

    return fragment;
  }

  std::size_t state_count() const { return m_state_count; }
  const std::vector<Edge> &edges() const { return m_edges; }

private:
  std::vector<std::string> m_tokens;
  const Alphabet &m_alphabet;
  std::size_t m_position = 0;
  std::size_t m_state_count = 0;
  std::vector<Edge> m_edges;

  bool peek(const std::string &token) const {
    return m_position < m_tokens.size() && m_tokens[m_position] == token;
  }

  std::size_t new_state() { return m_state_count++; }

  Fragment single(const Symbol &symbol) {
    const Fragment fragment{new_state(), new_state()};
    m_edges.push_back({fragment.start, symbol, fragment.end});
    return fragment;
  }

  Result<Fragment> parse_union() {
    auto left = parse_concat();
    if (!left) {
      return left;
    }

    while (peek("|")) {
      ++m_position;
      auto right = parse_concat();
      if (!right) {
        return right;
      }

      const Fragment fragment{new_state(), new_state()};
      m_edges.push_back({fragment.start, Epsilon, left->start});
      m_edges.push_back({fragment.start, Epsilon, right->start});
      m_edges.push_back({left->end, Epsilon, fragment.end});
      m_edges.push_back({right->end, Epsilon, fragment.end});
      left = fragment;
    }

    return left;
  }

  Result<Fragment> parse_concat() {
    std::optional<Fragment> result;

    while (m_position < m_tokens.size() && !peek("|") && !peek(")")) {
      auto next = parse_repeat();
      if (!next) {
        return next;
      }

      if (result) {
        m_edges.push_back({result->end, Epsilon, next->start});
        result->end = next->end;
      } else {
        result = *next;
      }
    }

    if (!result) {
      if (m_position < m_tokens.size()) {
        return std::unexpected("Falta um operando antes de '" +
                               m_tokens[m_position] + "'");
      }
      return std::unexpected("Falta um operando no final");
    }

    return *result;
  }

  Result<Fragment> parse_repeat() {
    auto inner = parse_atom();
    if (!inner) {
      return inner;
    }

    while (peek("*") || peek("+") || peek("?")) {
      const std::string op = m_tokens[m_position++];
      const Fragment fragment{new_state(), new_state()};

      m_edges.push_back({fragment.start, Epsilon, inner->start});
      m_edges.push_back({inner->end, Epsilon, fragment.end});
      if (op != "+") {
        m_edges.push_back({fragment.start, Epsilon, fragment.end});
      }
      if (op != "?") {
        m_edges.push_back({inner->end, Epsilon, inner->start});
      }

      inner = fragment;
    }

    return inner;
  }

  Result<Fragment> parse_atom() {
    const std::string &token = m_tokens[m_position];

    if (token == "(") {
      ++m_position;
      auto inner = parse_union();
      if (!inner) {
        return inner;
      }
      if (!peek(")")) {
        return std::unexpected("Falta ')'");
      }
      ++m_position;
      return inner;
    }

    if (is_operator(token.front()) && token.size() == 1) {
      return std::unexpected("Falta um operando antes de '" + token + "'");
    }

    ++m_position;
    if (token == Epsilon) {
      return single(Epsilon);
    }

    if (!m_alphabet.contains(token)) {
      return std::unexpected("Símbolo '" + token +
                             "' não pertence ao alfabeto '" +
                             m_alphabet.name() + "'");
    }

    return single(token);
  }
};

} // namespace

Result<std::shared_ptr<eNFA>>
Converter::from_regex(const std::string &regex,
                      std::shared_ptr<Alphabet> alphabet, std::string name) {
  if (alphabet == nullptr) {
    return std::unexpected("Selecione um alfabeto");
  }

  ThompsonBuilder builder(tokenize(regex), *alphabet);
  auto fragment = builder.parse();
  if (!fragment) {
    return std::unexpected(fragment.error());
  }

  std::vector<std::vector<const Edge *>> outgoing(builder.state_count());
  for (const auto &edge : builder.edges()) {
    outgoing[edge.from].push_back(&edge);
  }

  std::vector<std::size_t> order{fragment->start};
  std::vector<std::optional<std::size_t>> number(builder.state_count());
  number[fragment->start] = 0;
  for (std::size_t i = 0; i < order.size(); ++i) {
    for (const Edge *edge : outgoing[order[i]]) {
      if (!number[edge->to]) {
        number[edge->to] = order.size();
        order.push_back(edge->to);
      }
    }
  }

  const auto state_name = [&](std::size_t state) {
    return "q" + std::to_string(*number[state]);
  };

  AutomataSpec spec;
  spec.name = std::move(name);
  spec.type = AutomataType::eNFA;
  spec.alphabet = alphabet->name();
  spec.initial = state_name(fragment->start);
  spec.finals = {state_name(fragment->end)};

  for (const std::size_t state : order) {
    spec.states.push_back(state_name(state));

    std::map<Symbol, std::vector<std::string>> targets;
    std::vector<Symbol> symbols;
    for (const Edge *edge : outgoing[state]) {
      auto [it, inserted] = targets.try_emplace(edge->symbol);
      if (inserted) {
        symbols.push_back(edge->symbol);
      }
      it->second.push_back(state_name(edge->to));
    }

    for (const auto &symbol : symbols) {
      spec.transitions.push_back(
          {state_name(state), symbol, std::move(targets[symbol])});
    }
  }

  auto built = AutomataSpec::build(spec, std::move(alphabet));
  if (!built) {
    return std::unexpected(built.error());
  }

  return std::static_pointer_cast<eNFA>(*built);
}
