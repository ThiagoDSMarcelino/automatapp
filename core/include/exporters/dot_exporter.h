#pragma once

#include "exporters/automata_exporter.h"

class DotExporter : public AutomataExporter {
public:
  Result<void> export_automata(const AutomataBase &automata,
                               const std::string &path) const override;
};
