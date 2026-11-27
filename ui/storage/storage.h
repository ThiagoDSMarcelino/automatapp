#ifndef STORAGE_H
#define STORAGE_H

#include "core/language_types.h"
#include "core/system_manager.h"
#include "diagram/diagram_scene.h"
#include "tests_tab/battery_spec.h"
#include <QString>
#include <memory>
#include <optional>
#include <string>

class Storage {
public:
  struct LoadResult {
    std::unique_ptr<SystemManager> system;
    std::optional<QString> warning;
  };

  explicit Storage(const QString &directory);

  static QString default_directory();

  const QString &data_path() const { return m_data_path; }

  LoadResult load() const;
  Result<void> save(const SystemManager &system) const;

  DiagramScene::Positions layout(const std::string &automata) const;
  void set_layout(const std::string &automata,
                  const DiagramScene::Positions &positions) const;
  void remove_layout(const std::string &automata) const;
  void rename_layout(const std::string &from, const std::string &to) const;

  QList<BatterySpec> batteries(const std::string &automata) const;
  void set_batteries(const std::string &automata,
                     const QList<BatterySpec> &batteries) const;
  void remove_batteries(const std::string &automata) const;
  void rename_batteries(const std::string &from, const std::string &to) const;

private:
  QString m_data_path;
  QString m_layout_path;
  QString m_tests_path;
};

#endif // STORAGE_H
