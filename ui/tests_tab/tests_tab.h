#ifndef TESTS_TAB_H
#define TESTS_TAB_H

#include "automatas/automata_base.h"
#include "core/system_manager.h"
#include "testing/battery_spec.h"
#include "testing/test_result.h"
#include <QColor>
#include <QFutureWatcher>
#include <QWidget>
#include <memory>
#include <string>
#include <vector>

class QTableWidgetItem;

namespace Ui {
class TestsTab;
}

class TestsTab : public QWidget {
  Q_OBJECT

public:
  explicit TestsTab(QWidget *parent = nullptr);
  ~TestsTab();

  void set_system(SystemManager *manager);
  void set_automata(std::shared_ptr<AutomataBase> current);
  void set_unavailable(const QString &reason);

signals:
  void batteries_changed();

private:
  Ui::TestsTab *ui;
  SystemManager *system = nullptr;
  std::shared_ptr<AutomataBase> automata;
  std::string automata_name;
  std::vector<BatterySpec> batteries;
  QFutureWatcher<std::shared_ptr<TestResult>> *run_watcher;
  quint64 generation = 0;
  quint64 running_generation = 0;

  BatterySpec *current_battery();
  void render_batteries(int select);
  void render_cases();
  void clear_results();
  void update_buttons();
  void save();

  void on_add_battery();
  void on_rename_battery();
  void on_remove_battery();
  void on_add_case();
  void on_remove_case();
  void on_case_changed(QTableWidgetItem *item);
  void on_run();
  void on_run_finished();
  void show_results(const BatterySpec &battery, const TestResult &result);
  void set_summary_color(const QColor &color);
};

#endif // TESTS_TAB_H
