#include "exporters/exporter.h"
#include "core/utf8_path.h"

#include <filesystem>
#include <fstream>

Result<void>
Exporter::write_atomically(const std::string &path,
                           const std::function<void(std::ostream &)> &write) {
  const std::filesystem::path target = utf8_path(path);
  std::filesystem::path temporary = target;
  temporary += ".tmp";

  {
    std::ofstream out(temporary, std::ios::binary | std::ios::trunc);
    if (!out) {
      return std::unexpected("Cannot open '" + path + ".tmp' for writing");
    }

    write(out);
    if (!out.flush()) {
      return std::unexpected("Cannot write '" + path + ".tmp'");
    }
  }

  std::error_code error;
  std::filesystem::rename(temporary, target, error);
  if (error) {
    const std::string reason = error.message();
    std::filesystem::remove(temporary, error);
    return std::unexpected("Cannot replace '" + path + "': " + reason);
  }

  return {};
}
