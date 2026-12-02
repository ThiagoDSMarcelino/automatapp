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
      return std::unexpected("Não foi possível abrir '" + path + ".tmp' para escrita");
    }

    write(out);
    if (!out.flush()) {
      return std::unexpected("Não foi possível escrever '" + path + ".tmp'");
    }
  }

  std::error_code error;
  std::filesystem::rename(temporary, target, error);
  if (error) {
    const std::string reason = error.message();
    std::filesystem::remove(temporary, error);
    return std::unexpected("Não foi possível substituir '" + path + "': " + reason);
  }

  return {};
}
