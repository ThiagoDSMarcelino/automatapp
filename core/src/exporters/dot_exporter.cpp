#include "exporters/dot_exporter.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

namespace {

std::string quote(const std::string &text) {
  std::string quoted = "\"";
  for (const char c : text) {
    if (c == '"' || c == '\\') {
      quoted += '\\';
    }
    quoted += c;
  }

  return quoted + "\"";
}

} // namespace

Result<void> DotExporter::export_automata(const AutomataBase &automata,
                                          const std::string &path) const {
  return write_atomically(path, [&automata](std::ostream &out) {
    out << "digraph " << quote(automata.name()) << " {\n";
    out << "  rankdir=LR;\n";
    out << "  __start [shape=point];\n";

    for (const auto &state : automata.states()) {
      const bool is_final = automata.final_states().contains(state);
      out << "  " << quote(*state)
          << " [shape=" << (is_final ? "doublecircle" : "circle") << "];\n";
    }

    out << "  __start -> " << quote(*automata.initial_state()) << ";\n";

    std::map<std::pair<State, State>, std::vector<Symbol>> edges;
    std::vector<std::pair<State, State>> order;
    for (const auto &t : automata.transitions()) {
      for (const auto &to : t->to()) {
        const auto key = std::make_pair(*t->from(), *to);
        auto &symbols = edges[key];
        if (symbols.empty()) {
          order.push_back(key);
        }
        symbols.push_back(t->symbol());
      }
    }

    for (const auto &key : order) {
      std::string label;
      for (const auto &symbol : edges[key]) {
        label += (label.empty() ? "" : ", ") + symbol;
      }

      out << "  " << quote(key.first) << " -> " << quote(key.second)
          << " [label=" << quote(label) << "];\n";
    }

    out << "}\n";
  });
}
