#include "exporters/xml_exporter.h"
#include "automatas/automata_spec.h"

#include <memory>
#include <pugixml.hpp>
#include <string>
#include <utility>
#include <vector>

namespace {

using Document = std::shared_ptr<pugi::xml_document>;

void append_alphabet(pugi::xml_node parent, const Alphabet &alphabet) {
  auto node = parent.append_child("alphabet");
  node.append_attribute("name") = alphabet.name().c_str();
  for (const auto &symbol : alphabet.symbols()) {
    node.append_child("symbol").text() = symbol.c_str();
  }
}

void append_states(pugi::xml_node parent, const char *name,
                   const std::vector<std::string> &states) {
  auto node = parent.append_child(name);
  for (const auto &state : states) {
    node.append_child("state").text() = state.c_str();
  }
}

void append_automata(pugi::xml_node parent, const AutomataBase &automata) {
  const AutomataSpec spec = AutomataSpec::from(automata);

  auto node = parent.append_child("automata");
  node.append_attribute("name") = spec.name.c_str();
  node.append_attribute("type") =
      std::string(automata_type_name(spec.type)).c_str();
  node.append_attribute("alphabet") = spec.alphabet.c_str();
  node.append_attribute("initial") = spec.initial.c_str();

  append_states(node, "states", spec.states);
  append_states(node, "finals", spec.finals);

  auto transitions = node.append_child("transitions");
  for (const auto &t : spec.transitions) {
    auto transition = transitions.append_child("transition");
    transition.append_attribute("from") = t.from.c_str();
    transition.append_attribute("symbol") = t.symbol.c_str();
    for (const auto &to : t.to) {
      transition.append_child("to").text() = to.c_str();
    }
  }
}

void append_batteries(pugi::xml_node parent, const std::string &automata,
                      const std::vector<BatterySpec> &batteries) {
  auto node = parent.append_child("automata");
  node.append_attribute("name") = automata.c_str();
  for (const auto &battery : batteries) {
    auto battery_node = node.append_child("battery");
    battery_node.append_attribute("name") = battery.name.c_str();
    for (const auto &test_case : battery.cases) {
      auto case_node = battery_node.append_child("case");
      case_node.append_attribute("word") = test_case.word.c_str();
      case_node.append_attribute("expected") = test_case.expected;
    }
  }
}

Document document() {
  auto doc = std::make_shared<pugi::xml_document>();
  auto declaration = doc->append_child(pugi::node_declaration);
  declaration.append_attribute("version") = "1.0";
  declaration.append_attribute("encoding") = "utf-8";

  auto root = doc->append_child("automatapp");
  root.append_attribute("version") = XML_FORMAT_VERSION;
  root.append_child("alphabets");
  root.append_child("automatas");
  return doc;
}

pugi::xml_node root(const Document &doc) { return doc->child("automatapp"); }

std::function<void(std::ostream &)> dump(Document doc) {
  return [doc = std::move(doc)](std::ostream &out) {
    doc->save(out, "  ", pugi::format_default, pugi::encoding_utf8);
  };
}

} // namespace

Result<void> XmlExporter::export_automata(const AutomataBase &automata,
                                          const std::string &path) const {
  Document doc = document();
  append_alphabet(root(doc).child("alphabets"), *automata.alphabet());
  append_automata(root(doc).child("automatas"), automata);
  return write_atomically(path, dump(std::move(doc)));
}

Result<void> XmlExporter::export_system(const SystemManager &system,
                                        const std::string &path) const {
  Document doc = document();
  for (const auto &alphabet : system.alphabets()) {
    append_alphabet(root(doc).child("alphabets"), *alphabet);
  }

  for (const auto &automata : system.automatas()) {
    append_automata(root(doc).child("automatas"), *automata);
  }

  auto tests = root(doc).append_child("tests");
  for (const auto &[automata, batteries] : system.all_batteries()) {
    append_batteries(tests, automata, batteries);
  }

  return write_atomically(path, dump(std::move(doc)));
}
