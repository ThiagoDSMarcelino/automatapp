#include "simulation_tab/simulation_tab.h"
#include "automatas/automata_spec.h"
#include "common/colors.h"
#include "common/labels.h"
#include "common/word.h"
#include "ui_simulation_tab.h"

#include <QShowEvent>
#include <QStringList>
#include <algorithm>

namespace {

QString to_qt(const std::string &text) { return QString::fromStdString(text); }

QString format_states(const std::vector<State> &states) {
  if (states.empty()) {
    return QStringLiteral("∅");
  }

  QStringList names;
  for (const auto &state : states) {
    names << to_qt(state);
  }

  return QStringLiteral("{") + names.join(QStringLiteral(", ")) +
         QStringLiteral("}");
}

QString format_transition(const AppliedTransition &transition) {
  return QStringLiteral("δ(%1, %2) = %3")
      .arg(to_qt(transition.from), to_qt(transition.symbol),
           format_states(transition.to));
}

QTableWidgetItem *transitions_item(const SimulationStep &step, bool first) {
  QStringList lines;
  for (const auto &transition : step.transitions) {
    lines << format_transition(transition);
  }

  auto *item = new QTableWidgetItem(lines.join(QStringLiteral("; ")));
  item->setToolTip(lines.join('\n'));

  const bool consumed = std::ranges::any_of(
      step.transitions, [&](const auto &t) { return t.symbol == step.symbol; });
  if (!first && !consumed) {
    item->setText(QObject::tr("nenhuma"));
    item->setForeground(ErrorText);
    item->setToolTip(QObject::tr("Nenhum estado atual tem transição com \"%1\"")
                         .arg(to_qt(step.symbol)));
  }

  return item;
}

QStringList to_qt_list(const std::vector<State> &states) {
  QStringList names;
  for (const auto &state : states) {
    names << to_qt(state);
  }

  return names;
}

} // namespace

SimulationTab::SimulationTab(QWidget *parent)
    : QWidget(parent), ui(new Ui::SimulationTab),
      diagram_scene(new DiagramScene(this)) {
  ui->setupUi(this);

  diagram_scene->set_read_only(true);
  ui->diagramView->setScene(diagram_scene);

  ui->splitter->setStretchFactor(0, 2);
  ui->splitter->setStretchFactor(1, 3);

  connect(ui->simulateButton, &QPushButton::clicked, this,
          &SimulationTab::on_simulate);
  connect(ui->wordEdit, &QLineEdit::returnPressed, this,
          &SimulationTab::on_simulate);
  connect(ui->clearButton, &QPushButton::clicked, this, [this] {
    ui->wordEdit->clear();
    clear_trace();
  });
  connect(ui->stepsTable, &QTableWidget::itemSelectionChanged, this,
          &SimulationTab::on_step_selected);
  connect(ui->previousButton, &QPushButton::clicked, this,
          [this] { select_step(ui->stepsTable->currentRow() - 1); });
  connect(ui->nextButton, &QPushButton::clicked, this,
          [this] { select_step(ui->stepsTable->currentRow() + 1); });

  set_unavailable(tr("Nenhum autômato selecionado."));
}

SimulationTab::~SimulationTab() { delete ui; }

void SimulationTab::set_automata(std::shared_ptr<const AutomataBase> current,
                                 const DiagramScene::Positions &positions) {
  ui->contentWidget->setEnabled(true);

  if (current == automata) {
    diagram_scene->set_positions(positions);
    return;
  }

  automata = std::move(current);
  ui->automataLabel->setText(tr("Autômato: <b>%1</b> (%2)")
                                 .arg(to_qt(automata->name()).toHtmlEscaped(),
                                      type_label(automata->type())));

  diagram_scene->set_spec(to_spec(*automata), true);
  diagram_scene->set_positions(positions);
  ui->diagramView->fit_content();

  clear_trace();
}

void SimulationTab::set_unavailable(const QString &reason) {
  automata.reset();
  diagram_scene->set_spec({}, true);
  ui->automataLabel->setText(reason);
  ui->contentWidget->setEnabled(false);
  clear_trace();
}

void SimulationTab::showEvent(QShowEvent *event) {
  QWidget::showEvent(event);
  ui->diagramView->fit_content();
}

void SimulationTab::on_simulate() {
  if (automata == nullptr) {
    return;
  }

  clear_trace();

  const Word word = parse_word(ui->wordEdit->text());
  auto result = automata->simulate(word);
  if (!result) {
    show_verdict(QStringLiteral("✗ ") + to_qt(result.error()).toHtmlEscaped(),
                 ErrorText);
    return;
  }

  trace = std::move(*result);

  const int count = static_cast<int>(trace->steps.size());
  ui->stepsTable->setRowCount(count);
  for (int row = 0; row < count; ++row) {
    const auto &step = trace->steps[row];

    auto *symbol = new QTableWidgetItem(row == 0 ? tr("início")
                                                 : to_qt(step.symbol));
    auto *next = new QTableWidgetItem(format_states(step.next));
    if (step.next.empty()) {
      next->setForeground(ErrorText);
      next->setToolTip(tr("Nenhum estado ativo: a palavra é rejeitada"));
    }

    ui->stepsTable->setItem(row, 0, new QTableWidgetItem(QString::number(row)));
    ui->stepsTable->setItem(row, 1, symbol);
    ui->stepsTable->setItem(row, 2,
                            new QTableWidgetItem(format_states(step.current)));
    ui->stepsTable->setItem(row, 3, transitions_item(step, row == 0));
    ui->stepsTable->setItem(row, 4, next);
  }
  ui->stepsTable->resizeColumnsToContents();

  const QString formatted = format_word(word).toHtmlEscaped();
  if (trace->accepted) {
    show_verdict(tr("✓ Aceita: %1").arg(formatted), OkText);
  } else {
    show_verdict(tr("✗ Rejeitada: %1").arg(formatted), ErrorText);
  }

  select_step(0);
}

void SimulationTab::clear_trace() {
  trace.reset();
  ui->stepsTable->setRowCount(0);
  diagram_scene->set_highlighted({});
  ui->verdictLabel->clear();
  update_navigation();
}

void SimulationTab::on_step_selected() {
  const int row = ui->stepsTable->currentRow();
  if (trace && row >= 0 && row < static_cast<int>(trace->steps.size())) {
    diagram_scene->set_highlighted(to_qt_list(trace->steps[row].next));
  } else {
    diagram_scene->set_highlighted({});
  }

  update_navigation();
}

void SimulationTab::select_step(int row) {
  if (row < 0 || row >= ui->stepsTable->rowCount()) {
    return;
  }

  ui->stepsTable->selectRow(row);
}

void SimulationTab::show_verdict(const QString &text, const QColor &color) {
  ui->verdictLabel->setText(QStringLiteral("<b>%1</b>").arg(text));
  QPalette palette = ui->verdictLabel->palette();
  palette.setColor(QPalette::WindowText, color);
  ui->verdictLabel->setPalette(palette);
}

void SimulationTab::update_navigation() {
  const int count = ui->stepsTable->rowCount();
  const int row = ui->stepsTable->currentRow();

  ui->previousButton->setEnabled(count > 0 && row > 0);
  ui->nextButton->setEnabled(count > 0 && row < count - 1);
  ui->stepLabel->setText(count > 0 && row >= 0
                             ? tr("Passo %1 de %2").arg(row).arg(count - 1)
                             : QString());
}
