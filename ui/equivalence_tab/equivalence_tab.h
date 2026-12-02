#ifndef EQUIVALENCE_TAB_H
#define EQUIVALENCE_TAB_H

#include "automatas/automata_base.h"
#include "core/system_manager.h"
#include "storage/storage.h"
#include <QColor>
#include <QWidget>
#include <memory>
#include <string>

class DiagramScene;
class DiagramView;
class QComboBox;

namespace Ui {
class EquivalenceTab;
}

class EquivalenceTab : public QWidget {
  Q_OBJECT

public:
  explicit EquivalenceTab(QWidget *parent = nullptr);
  ~EquivalenceTab();

  void set_system(const SystemManager *manager);
  void set_storage(const Storage *data_storage);
  void set_current(const std::string &name, const QString &notice);

protected:
  void showEvent(QShowEvent *event) override;

private:
  Ui::EquivalenceTab *ui;
  DiagramScene *left_scene;
  DiagramScene *right_scene;
  const SystemManager *system = nullptr;
  const Storage *storage = nullptr;
  std::string current_name;
  std::shared_ptr<const AutomataBase> left;
  std::shared_ptr<const AutomataBase> right;

  void refresh_combos(const QString &prefer_left = {});
  void sync_selection();
  void show_automata(const std::shared_ptr<const AutomataBase> &automata,
                     DiagramScene *scene, DiagramView *view);
  void on_swap();
  void on_verify();
  void clear_result();
  void show_result(const QString &text, const QColor &color);
};

#endif // EQUIVALENCE_TAB_H
