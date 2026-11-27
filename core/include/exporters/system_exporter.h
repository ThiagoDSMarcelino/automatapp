#pragma once

#include "core/system_manager.h"
#include "exporters/exporter.h"

class SystemExporter : public virtual Exporter {
public:
  virtual Result<void> export_system(const SystemManager &system,
                                     const std::string &path) const = 0;
};
