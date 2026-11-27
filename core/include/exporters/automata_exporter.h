#pragma once

#include "automatas/automata_base.h"
#include "exporters/exporter.h"

class AutomataExporter : public virtual Exporter {
public:
  virtual Result<void> export_automata(const AutomataBase &automata,
                                       const std::string &path) const = 0;
};
