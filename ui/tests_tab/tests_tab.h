#ifndef TESTS_TAB_H
#define TESTS_TAB_H

#include "automatas/automata_base.h"
#include "storage/storage.h"
#include "tests_tab/battery_spec.h"
#include <QList>
#include <QWidget>
#include <memory>
#include <string>

class QTableWidgetItem;

namespace Ui {
class TestsTab;
}

class TestsTab : public QWidget {
  Q_OBJECT

public:
  explicit TestsTab(QWidget *parent = nullptr);
  ~TestsTab();

  void set_storage(const Storage *data_storage);
  void set_automata(std::shared_ptr<AutomataBase> current);
  void set_unavailable(const QString &reason);

private:
  Ui::TestsTab *ui;
  const Storage *storage = nullptr;
  std::shared_ptr<AutomataBase> automata;
  std::string automata_name;
  QList<BatterySpec> batteries;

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
};

#endif // TESTS_TAB_H
