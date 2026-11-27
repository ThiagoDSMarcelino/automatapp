#pragma once

#include "core/language_types.h"
#include <functional>
#include <ostream>
#include <string>

class Exporter {
public:
  virtual ~Exporter() = default;

protected:
  static Result<void>
  write_atomically(const std::string &path,
                   const std::function<void(std::ostream &)> &write);
};
