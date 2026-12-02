#ifndef TRANSFORMATIONS_TAB_H
#define TRANSFORMATIONS_TAB_H

#include "automatas/automata_base.h"
#include "core/system_manager.h"
#include <QColor>
#include <QWidget>
#include <functional>
#include <memory>
#include <string>

class DiagramScene;

namespace Ui {
class TransformationsTab;
}

class TransformationsTab : public QWidget {
  Q_OBJECT

public:
  using SaveHandler =
      std::function<Result<void>(std::shared_ptr<AutomataBase>)>;

  explicit TransformationsTab(QWidget *parent = nullptr);
  ~TransformationsTab();

  void set_system(const SystemManager *manager);
  void set_save_handler(SaveHandler handler);
  void set_automata(std::shared_ptr<const AutomataBase> automata);
  void set_unavailable(const QString &reason);

protected:
  void showEvent(QShowEvent *event) override;

private:
  Ui::TransformationsTab *ui;
  DiagramScene *diagram_scene;
  const SystemManager *system = nullptr;
  SaveHandler save_handler;
  std::shared_ptr<const AutomataBase> source;
  QString unavailable_reason;
  std::shared_ptr<AutomataBase> result;

  void refresh_alphabets();
  void update_controls();
  std::string unique_name(const std::string &base) const;

  void on_run();
  void on_save();
  void show_result(std::shared_ptr<AutomataBase> automata);
  void clear_result();
  void show_message(const QString &text, const QColor &color);
};

#endif // TRANSFORMATIONS_TAB_H
