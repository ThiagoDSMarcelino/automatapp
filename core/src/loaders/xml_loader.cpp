#include "loaders/xml_loader.h"
#include "automatas/automata_spec.h"
#include "core/utf8_path.h"
#include "exporters/xml_exporter.h"

#include <fstream>
#include <pugixml.hpp>
#include <string>
#include <utility>
#include <vector>

namespace {

struct XmlError {
  std::string message;
};

std::string required(const pugi::xml_node &node, const char *name) {
  const auto attribute = node.attribute(name);
  if (!attribute) {
    throw XmlError{"atributo '" + std::string(name) + "' ausente em <" +
                   node.name() + ">"};
  }

  return attribute.as_string();
}

pugi::xml_node child(const pugi::xml_node &node, const char *name) {
  const auto found = node.child(name);
  if (!found) {
    throw XmlError{"elemento <" + std::string(name) + "> ausente"};
  }

  return found;
}

std::vector<std::string> texts(const pugi::xml_node &node, const char *name) {
  std::vector<std::string> values;
  for (const auto &item : node.children(name)) {
    values.push_back(item.text().as_string());
  }

  return values;
}

Result<AutomataSpec> spec_from_xml(const pugi::xml_node &node) {
  const std::string type_name = required(node, "type");
  const auto type = parse_automata_type(type_name);
  if (!type) {
    return std::unexpected("tipo desconhecido '" + type_name + "'");
  }

  AutomataSpec spec;
  spec.name = required(node, "name");
  spec.type = *type;
  spec.alphabet = required(node, "alphabet");
  spec.initial = required(node, "initial");
  spec.states = texts(child(node, "states"), "state");
  spec.finals = texts(child(node, "finals"), "state");

  for (const auto &t : child(node, "transitions").children("transition")) {
    spec.transitions.push_back(
        {required(t, "from"), required(t, "symbol"), texts(t, "to")});
  }

  return spec;
}

Result<void> load_alphabet(SystemManager &system, const pugi::xml_node &node) {
  auto alphabet =
      Alphabet::Create(required(node, "name"), texts(node, "symbol"));
  if (!alphabet) {
    return std::unexpected(alphabet.error());
  }

  return system.add_alphabet(std::move(*alphabet));
}

Result<void> load_automata(SystemManager &system, const pugi::xml_node &node) {
  auto spec = spec_from_xml(node);
  if (!spec) {
    return std::unexpected(spec.error());
  }

  auto alphabet = system.find_alphabet(spec->alphabet);
  if (alphabet == nullptr) {
    return std::unexpected("alfabeto '" + spec->alphabet + "' não encontrado");
  }

  auto automata = AutomataSpec::build(*spec, std::move(alphabet));
  if (!automata) {
    return std::unexpected(automata.error());
  }

  return system.add_automata(std::move(*automata));
}

bool parse_expected(const pugi::xml_node &node) {
  const std::string value = required(node, "expected");
  if (value != "true" && value != "false") {
    throw XmlError{"valor inválido para 'expected': '" + value + "'"};
  }

  return value == "true";
}

Result<void> load_tests(SystemManager &system, const pugi::xml_node &node) {
  std::vector<BatterySpec> batteries;
  for (const auto &battery : node.children("battery")) {
    BatterySpec spec{required(battery, "name"), {}};
    for (const auto &test_case : battery.children("case")) {
      spec.cases.push_back(
          {required(test_case, "word"), parse_expected(test_case)});
    }

    batteries.push_back(std::move(spec));
  }

  return system.set_batteries(required(node, "name"), std::move(batteries));
}

} // namespace

Result<std::unique_ptr<SystemManager>>
XmlLoader::load(const std::string &path) const {
  std::ifstream in(utf8_path(path), std::ios::binary);
  if (!in) {
    return std::unexpected("Não foi possível abrir '" + path + "'");
  }

  pugi::xml_document doc;
  if (const auto parsed = doc.load(in); !parsed) {
    return std::unexpected("XML inválido em '" + path +
                           "': " + parsed.description());
  }

  try {
    const auto root = child(doc, "automatapp");

    const std::string version = required(root, "version");
    if (version != std::to_string(XML_FORMAT_VERSION)) {
      return std::unexpected("Versão de arquivo não suportada: " + version);
    }

    auto system = std::make_unique<SystemManager>();

    int index = 0;
    for (const auto &node : child(root, "alphabets").children("alphabet")) {
      ++index;
      if (auto loaded = load_alphabet(*system, node); !loaded) {
        return std::unexpected("Alfabeto nº " + std::to_string(index) + ": " +
                               loaded.error());
      }
    }

    index = 0;
    for (const auto &node : child(root, "automatas").children("automata")) {
      ++index;
      if (auto loaded = load_automata(*system, node); !loaded) {
        const std::string name =
            node.attribute("name").as_string(std::to_string(index).c_str());
        return std::unexpected("Autômato '" + name + "': " + loaded.error());
      }
    }

    for (const auto &node : root.child("tests").children("automata")) {
      if (auto loaded = load_tests(*system, node); !loaded) {
        return std::unexpected("Testes: " + loaded.error());
      }
    }

    return system;
  } catch (const XmlError &error) {
    return std::unexpected("XML inválido em '" + path + "': " + error.message);
  }
}
