#include "transformations_tab/transformations_tab.h"
#include "automatas/automata_spec.h"
#include "common/colors.h"
#include "common/labels.h"
#include "common/transition_table.h"
#include "diagram/diagram_scene.h"
#include "transformations/converter.h"
#include "transformations/minimizer.h"
#include "ui_transformations_tab.h"

#include <QShowEvent>

namespace {

enum Operation { ToDfa, Minimize, Regex };

QString to_qt(const std::string &text) { return QString::fromStdString(text); }

} // namespace

TransformationsTab::TransformationsTab(QWidget *parent)
    : QWidget(parent), ui(new Ui::TransformationsTab),
      diagram_scene(new DiagramScene(this)) {
  ui->setupUi(this);

  diagram_scene->set_read_only(true);
  ui->diagramView->setScene(diagram_scene);

  ui->splitter->setStretchFactor(0, 2);
  ui->splitter->setStretchFactor(1, 3);

  connect(ui->operationCombo, &QComboBox::currentIndexChanged, this,
          &TransformationsTab::update_controls);
  connect(ui->alphabetCombo, &QComboBox::currentIndexChanged, this,
          &TransformationsTab::update_controls);
  connect(ui->runButton, &QPushButton::clicked, this,
          &TransformationsTab::on_run);
  connect(ui->regexEdit, &QLineEdit::returnPressed, this,
          &TransformationsTab::on_run);
  connect(ui->saveButton, &QPushButton::clicked, this,
          &TransformationsTab::on_save);
  connect(ui->nameEdit, &QLineEdit::returnPressed, this,
          &TransformationsTab::on_save);

  set_unavailable(tr("Nenhum autômato selecionado."));
  clear_result();
}

TransformationsTab::~TransformationsTab() { delete ui; }

void TransformationsTab::set_system(const SystemManager *manager) {
  system = manager;
  refresh_alphabets();
}

void TransformationsTab::set_save_handler(SaveHandler handler) {
  save_handler = std::move(handler);
}

void TransformationsTab::set_automata(
    std::shared_ptr<const AutomataBase> automata) {
  source = std::move(automata);
  unavailable_reason.clear();
  update_controls();
}

void TransformationsTab::set_unavailable(const QString &reason) {
  source.reset();
  unavailable_reason = reason;
  update_controls();
}

void TransformationsTab::showEvent(QShowEvent *event) {
  QWidget::showEvent(event);
  refresh_alphabets();
  ui->diagramView->fit_content();
}

void TransformationsTab::refresh_alphabets() {
  if (system == nullptr) {
    return;
  }

  QString selected = ui->alphabetCombo->currentText();
  if (selected.isEmpty() && source != nullptr) {
    selected = to_qt(source->alphabet()->name());
  }

  {
    QSignalBlocker blocker(ui->alphabetCombo);
    ui->alphabetCombo->clear();
    for (const auto &alphabet : system->alphabets()) {
      ui->alphabetCombo->addItem(to_qt(alphabet->name()));
    }

    const int index = ui->alphabetCombo->findText(selected);
    ui->alphabetCombo->setCurrentIndex(index >= 0 ? index : 0);
  }

  update_controls();
}

void TransformationsTab::update_controls() {
  const int operation = ui->operationCombo->currentIndex();
  ui->inputStack->setCurrentIndex(operation == Regex ? 1 : 0);

  bool can_run = false;
  if (operation == Regex) {
    can_run = ui->alphabetCombo->count() > 0;
  } else if (source == nullptr) {
    ui->sourceLabel->setText(unavailable_reason);
  } else {
    QString text = tr("Origem: <b>%1</b> (%2)")
                       .arg(to_qt(source->name()).toHtmlEscaped(),
                            type_label(source->type()));
    can_run = operation != Minimize || source->type() == AutomataType::DFA;
    if (!can_run) {
      text += tr(" — a minimização exige um AFD. Converta antes com "
                 "\"AFN/AFN-ε → AFD\".");
    }
    ui->sourceLabel->setText(text);
  }

  ui->runButton->setEnabled(can_run);
}

std::string TransformationsTab::unique_name(const std::string &base) const {
  if (system == nullptr) {
    return base;
  }

  std::string name = base;
  for (int n = 2; system->find_automata(name) != nullptr; ++n) {
    name = base + " " + std::to_string(n);
  }

  return name;
}

void TransformationsTab::on_run() {
  if (!ui->runButton->isEnabled()) {
    return;
  }

  Result<std::shared_ptr<AutomataBase>> built = std::unexpected(std::string());

  switch (ui->operationCombo->currentIndex()) {
  case ToDfa:
    if (auto dfa = Converter::to_dfa(*source,
                                     unique_name(source->name() + " (AFD)"))) {
      built = *dfa;
    } else {
      built = std::unexpected(dfa.error());
    }
    break;
  case Minimize: {
    const auto *dfa = dynamic_cast<const DFA *>(source.get());
    if (auto minimal = Minimizer::minimize(
            *dfa, unique_name(source->name() + " (mín.)"))) {
      built = *minimal;
    } else {
      built = std::unexpected(minimal.error());
    }
    break;
  }
  case Regex: {
    const auto alphabet =
        system->find_alphabet(ui->alphabetCombo->currentText().toStdString());
    if (auto enfa = Converter::from_regex(ui->regexEdit->text().toStdString(),
                                          alphabet, unique_name("ER"))) {
      built = *enfa;
    } else {
      built = std::unexpected(enfa.error());
    }
    break;
  }
  }

  if (!built) {
    clear_result();
    show_message(QStringLiteral("✗ ") + to_qt(built.error()).toHtmlEscaped(),
                 ErrorText);
    return;
  }

  show_result(std::move(*built));
}

void TransformationsTab::show_result(std::shared_ptr<AutomataBase> automata) {
  result = std::move(automata);
  const AutomataSpec spec = AutomataSpec::from(*result);

  fill_transition_table(ui->resultTable, *result);
  ui->resultTable->resizeColumnsToContents();
  diagram_scene->set_spec(spec, true);
  ui->diagramView->fit_content();

  ui->nameEdit->setText(to_qt(result->name()));
  ui->nameEdit->setEnabled(true);
  ui->saveButton->setEnabled(true);
  show_message(tr("✓ %1 com %2 estado(s) e %3 transição(ões).")
                   .arg(type_label(result->type()))
                   .arg(spec.states.size())
                   .arg(spec.transitions.size()),
               OkText);
}

void TransformationsTab::clear_result() {
  result.reset();
  ui->resultTable->clear();
  ui->resultTable->setRowCount(0);
  ui->resultTable->setColumnCount(0);
  diagram_scene->set_spec({}, true);
  ui->nameEdit->clear();
  ui->nameEdit->setEnabled(false);
  ui->saveButton->setEnabled(false);
  ui->messageLabel->clear();
}

void TransformationsTab::on_save() {
  if (result == nullptr || !save_handler || !ui->saveButton->isEnabled()) {
    return;
  }

  const QString name = ui->nameEdit->text().trimmed();
  if (name.isEmpty()) {
    show_message(tr("✗ Informe um nome para o autômato."), ErrorText);
    return;
  }

  AutomataSpec spec = AutomataSpec::from(*result);
  spec.name = name.toStdString();

  auto renamed = AutomataSpec::build(spec, result->alphabet());
  if (renamed) {
    if (auto saved = save_handler(*renamed); !saved) {
      renamed = std::unexpected(saved.error());
    }
  }

  if (!renamed) {
    show_message(QStringLiteral("✗ ") + to_qt(renamed.error()).toHtmlEscaped(),
                 ErrorText);
    return;
  }

  ui->saveButton->setEnabled(false);
  ui->nameEdit->setEnabled(false);
  show_message(
      tr("✓ Salvo na biblioteca como <b>%1</b>.").arg(name.toHtmlEscaped()),
      OkText);
}

void TransformationsTab::show_message(const QString &text,
                                      const QColor &color) {
  ui->messageLabel->setText(text);
  QPalette palette = ui->messageLabel->palette();
  palette.setColor(QPalette::WindowText, color);
  ui->messageLabel->setPalette(palette);
}
