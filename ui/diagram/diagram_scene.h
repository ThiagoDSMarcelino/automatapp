#ifndef DIAGRAM_SCENE_H
#define DIAGRAM_SCENE_H

#include "automatas/automata_spec.h"
#include <QGraphicsScene>
#include <QHash>
#include <QPointF>
#include <QStringList>

class DiagramScene : public QGraphicsScene {
  Q_OBJECT

public:
  using Positions = QHash<QString, QPointF>;

  explicit DiagramScene(QObject *parent = nullptr);

  void set_spec(const AutomataSpec &spec, bool reset_layout);
  Positions positions() const;
  void set_positions(const Positions &positions);
  void rename_state(const QString &from, const QString &to);
  bool has_manual_layout() const { return !m_auto_layout; }
  void set_highlighted(const QStringList &states);
  void set_read_only(bool read_only) { m_read_only = read_only; }

protected:
  void mouseMoveEvent(QGraphicsSceneMouseEvent *event) override;

private:
  Positions m_positions;
  AutomataSpec m_spec;
  bool m_auto_layout = true;
  QStringList m_highlighted;
  bool m_read_only = false;

  void store_positions();
  void rebuild();
};

#endif // DIAGRAM_SCENE_H
