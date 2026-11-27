#include "storage/storage.h"
#include "exporters/json_exporter.h"
#include "loaders/json_loader.h"

#include <QDir>
#include <QFile>
#include <QSettings>
#include <QStandardPaths>

namespace {

const QString LayoutsKey = QStringLiteral("layouts");
const QString BatteriesKey = QStringLiteral("batteries");

QVariantMap read_map(const QString &path, const QString &key) {
  return QSettings(path, QSettings::IniFormat).value(key).toMap();
}

void write_map(const QString &path, const QString &key,
               const QVariantMap &map) {
  QSettings settings(path, QSettings::IniFormat);
  settings.setValue(key, map);
}

void remove_entry(const QString &path, const QString &key,
                  const std::string &name) {
  QVariantMap all = read_map(path, key);
  if (all.remove(QString::fromStdString(name)) > 0) {
    write_map(path, key, all);
  }
}

void rename_entry(const QString &path, const QString &key,
                  const std::string &from, const std::string &to) {
  QVariantMap all = read_map(path, key);
  const QString source = QString::fromStdString(from);
  if (!all.contains(source)) {
    return;
  }

  all.insert(QString::fromStdString(to), all.take(source));
  write_map(path, key, all);
}

std::unique_ptr<SystemManager> seeded_system() {
  auto system = std::make_unique<SystemManager>();
  system->add_alphabet(Alphabet::Create("Binary", {"0", "1"}).value());
  system->add_alphabet(Alphabet::Create("Boolean", {"true", "false"}).value());
  return system;
}

} // namespace

Storage::Storage(const QString &directory)
    : m_data_path(QDir(directory).filePath(QStringLiteral("automatapp.json"))),
      m_layout_path(QDir(directory).filePath(QStringLiteral("layout.ini"))),
      m_tests_path(QDir(directory).filePath(QStringLiteral("tests.ini"))) {
  QDir().mkpath(directory);
}

QString Storage::default_directory() {
  return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
}

Storage::LoadResult Storage::load() const {
  if (!QFile::exists(m_data_path)) {
    return {seeded_system(), std::nullopt};
  }

  auto loaded = JsonLoader().load(m_data_path.toStdString());
  if (loaded) {
    return {std::move(*loaded), std::nullopt};
  }

  const QString backup = m_data_path + QStringLiteral(".bak");
  QFile::remove(backup);
  const bool copied = QFile::copy(m_data_path, backup);

  const QString warning =
      QObject::tr("Não foi possível carregar os dados salvos:\n%1\n\n%2")
          .arg(QString::fromStdString(loaded.error()),
               copied ? QObject::tr("Uma cópia do arquivo foi salva em:\n%1")
                            .arg(QDir::toNativeSeparators(backup))
                      : QObject::tr("Não foi possível criar uma cópia de "
                                    "segurança do arquivo."));

  return {seeded_system(), warning};
}

Result<void> Storage::save(const SystemManager &system) const {
  return JsonExporter().export_system(system, m_data_path.toStdString());
}

DiagramScene::Positions Storage::layout(const std::string &automata) const {
  DiagramScene::Positions positions;

  const QVariantMap states =
      read_map(m_layout_path, LayoutsKey)
          .value(QString::fromStdString(automata))
          .toMap();
  for (auto it = states.begin(); it != states.end(); ++it) {
    positions.insert(it.key(), it.value().toPointF());
  }

  return positions;
}

void Storage::set_layout(const std::string &automata,
                         const DiagramScene::Positions &positions) const {
  QVariantMap states;
  for (auto it = positions.begin(); it != positions.end(); ++it) {
    states.insert(it.key(), it.value());
  }

  QVariantMap all = read_map(m_layout_path, LayoutsKey);
  all.insert(QString::fromStdString(automata), states);
  write_map(m_layout_path, LayoutsKey, all);
}

void Storage::remove_layout(const std::string &automata) const {
  remove_entry(m_layout_path, LayoutsKey, automata);
}

void Storage::rename_layout(const std::string &from,
                            const std::string &to) const {
  rename_entry(m_layout_path, LayoutsKey, from, to);
}

QList<BatterySpec> Storage::batteries(const std::string &automata) const {
  QList<BatterySpec> result;

  const QVariantList stored = read_map(m_tests_path, BatteriesKey)
                                  .value(QString::fromStdString(automata))
                                  .toList();
  for (const QVariant &entry : stored) {
    const QVariantMap battery = entry.toMap();

    BatterySpec spec{battery.value(QStringLiteral("name")).toString(), {}};
    for (const QVariant &item : battery.value(QStringLiteral("cases")).toList()) {
      const QVariantMap test_case = item.toMap();
      spec.cases.append({test_case.value(QStringLiteral("word")).toString(),
                         test_case.value(QStringLiteral("expected")).toBool()});
    }

    result.append(spec);
  }

  return result;
}

void Storage::set_batteries(const std::string &automata,
                            const QList<BatterySpec> &batteries) const {
  QVariantList stored;
  for (const auto &battery : batteries) {
    QVariantList cases;
    for (const auto &test_case : battery.cases) {
      cases.append(QVariantMap{{QStringLiteral("word"), test_case.word},
                               {QStringLiteral("expected"), test_case.expected}});
    }

    stored.append(QVariantMap{{QStringLiteral("name"), battery.name},
                              {QStringLiteral("cases"), cases}});
  }

  QVariantMap all = read_map(m_tests_path, BatteriesKey);
  if (stored.isEmpty()) {
    all.remove(QString::fromStdString(automata));
  } else {
    all.insert(QString::fromStdString(automata), stored);
  }
  write_map(m_tests_path, BatteriesKey, all);
}

void Storage::remove_batteries(const std::string &automata) const {
  remove_entry(m_tests_path, BatteriesKey, automata);
}

void Storage::rename_batteries(const std::string &from,
                               const std::string &to) const {
  rename_entry(m_tests_path, BatteriesKey, from, to);
}
