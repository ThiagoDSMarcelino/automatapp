#ifndef SIMULATION_TAB_H
#define SIMULATION_TAB_H

#include "automatas/automata_base.h"
#include "diagram/diagram_scene.h"
#include <QWidget>
#include <memory>
#include <optional>

namespace Ui {
class SimulationTab;
}

class SimulationTab : public QWidget {
  Q_OBJECT

public:
  explicit SimulationTab(QWidget *parent = nullptr);
  ~SimulationTab();

  void set_automata(std::shared_ptr<const AutomataBase> automata,
                    const DiagramScene::Positions &positions);
  void set_unavailable(const QString &reason);

protected:
  void showEvent(QShowEvent *event) override;

private:
  Ui::SimulationTab *ui;
  DiagramScene *diagram_scene;
  std::shared_ptr<const AutomataBase> automata;
  std::optional<SimulationTrace> trace;

  void on_simulate();
  void clear_trace();
  void on_step_selected();
  void select_step(int row);
  void show_verdict(const QString &text, const QColor &color);
  void update_navigation();
};

#endif // SIMULATION_TAB_H
