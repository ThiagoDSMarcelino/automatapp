#include "equivalence_tab/equivalence_tab.h"
#include "automatas/automata_spec.h"
#include "common/colors.h"
#include "common/labels.h"
#include "common/word.h"
#include "diagram/diagram_scene.h"
#include "diagram/diagram_view.h"
#include "equivalence/equivalence.h"
#include "ui_equivalence_tab.h"

#include <QShowEvent>
#include <algorithm>

namespace {

QString to_qt(const std::string &text) { return QString::fromStdString(text); }

QString verdict(bool accepted) {
  return accepted ? QObject::tr("aceita") : QObject::tr("rejeita");
}

} // namespace

EquivalenceTab::EquivalenceTab(QWidget *parent)
    : QWidget(parent), ui(new Ui::EquivalenceTab),
      left_scene(new DiagramScene(this)), right_scene(new DiagramScene(this)) {
  ui->setupUi(this);

  left_scene->set_read_only(true);
  right_scene->set_read_only(true);
  ui->leftView->setScene(left_scene);
  ui->rightView->setScene(right_scene);

  connect(ui->leftCombo, &QComboBox::currentIndexChanged, this,
          &EquivalenceTab::sync_selection);
  connect(ui->rightCombo, &QComboBox::currentIndexChanged, this,
          &EquivalenceTab::sync_selection);
  connect(ui->swapButton, &QPushButton::clicked, this,
          &EquivalenceTab::on_swap);
  connect(ui->verifyButton, &QPushButton::clicked, this,
          &EquivalenceTab::on_verify);

  clear_result();
}

EquivalenceTab::~EquivalenceTab() { delete ui; }

void EquivalenceTab::set_system(const SystemManager *manager) {
  system = manager;
  refresh_combos();
}

void EquivalenceTab::set_storage(const Storage *data_storage) {
  storage = data_storage;
}

void EquivalenceTab::set_current(const std::string &name,
                                 const QString &notice) {
  ui->noticeLabel->setText(notice);
  ui->noticeLabel->setVisible(!notice.isEmpty());

  if (name != current_name) {
    current_name = name;
    refresh_combos(to_qt(name));
  } else {
    refresh_combos();
  }
}

void EquivalenceTab::showEvent(QShowEvent *event) {
  QWidget::showEvent(event);
  ui->leftView->fit_content();
  ui->rightView->fit_content();
}

void EquivalenceTab::refresh_combos(const QString &prefer_left) {
  if (system == nullptr) {
    return;
  }

  QStringList names;
  for (const auto &automata : system->automatas()) {
    names << to_qt(automata->name());
  }

  const bool right_was_empty = ui->rightCombo->currentText().isEmpty();

  for (QComboBox *combo : {ui->leftCombo, ui->rightCombo}) {
    const QString selected =
        combo == ui->leftCombo && names.contains(prefer_left)
            ? prefer_left
            : combo->currentText();
    QSignalBlocker blocker(combo);
    combo->clear();
    combo->addItems(names);
    combo->setCurrentIndex(
        std::max(0, static_cast<int>(names.indexOf(selected))));
  }

  const bool pick_right = !prefer_left.isEmpty() || right_was_empty;
  if (pick_right && names.size() > 1 &&
      ui->rightCombo->currentIndex() == ui->leftCombo->currentIndex()) {
    QSignalBlocker blocker(ui->rightCombo);
    ui->rightCombo->setCurrentIndex(ui->leftCombo->currentIndex() == 0 ? 1
                                                                       : 0);
  }

  sync_selection();
}

void EquivalenceTab::sync_selection() {
  if (system == nullptr) {
    return;
  }

  const auto find = [this](const QComboBox *combo) {
    return std::shared_ptr<const AutomataBase>(
        system->find_automata(combo->currentText().toStdString()));
  };

  auto new_left = find(ui->leftCombo);
  auto new_right = find(ui->rightCombo);

  if (new_left != left) {
    left = std::move(new_left);
    show_automata(left, left_scene, ui->leftView);
    clear_result();
  }
  if (new_right != right) {
    right = std::move(new_right);
    show_automata(right, right_scene, ui->rightView);
    clear_result();
  }

  ui->leftGroup->setTitle(
      left ? tr("A: %1 (%2)").arg(to_qt(left->name()), type_label(left->type()))
           : tr("A"));
  ui->rightGroup->setTitle(right ? tr("B: %1 (%2)")
                                       .arg(to_qt(right->name()),
                                            type_label(right->type()))
                                 : tr("B"));

  ui->verifyButton->setEnabled(left != nullptr && right != nullptr);
  ui->swapButton->setEnabled(left != nullptr && right != nullptr);
}

void EquivalenceTab::show_automata(
    const std::shared_ptr<const AutomataBase> &automata, DiagramScene *scene,
    DiagramView *view) {
  if (automata == nullptr) {
    scene->set_spec({}, true);
    return;
  }

  scene->set_spec(to_spec(*automata), true);
  if (storage != nullptr) {
    scene->set_positions(storage->layout(automata->name()));
  }
  view->fit_content();
}

void EquivalenceTab::on_swap() {
  const int left_index = ui->leftCombo->currentIndex();
  {
    QSignalBlocker left_blocker(ui->leftCombo);
    QSignalBlocker right_blocker(ui->rightCombo);
    ui->leftCombo->setCurrentIndex(ui->rightCombo->currentIndex());
    ui->rightCombo->setCurrentIndex(left_index);
  }

  sync_selection();
}

void EquivalenceTab::on_verify() {
  if (left == nullptr || right == nullptr) {
    return;
  }

  const auto result = find_distinguishing_word(*left, *right);
  if (!result) {
    show_result(QStringLiteral("✗ ") + to_qt(result.error()).toHtmlEscaped(),
                ErrorText);
    return;
  }

  if (!result->has_value()) {
    show_result(tr("✓ Equivalentes: <b>%1</b> e <b>%2</b> reconhecem a mesma "
                   "linguagem.")
                    .arg(to_qt(left->name()).toHtmlEscaped(),
                         to_qt(right->name()).toHtmlEscaped()),
                OkText);
    return;
  }

  const Word &word = **result;
  show_result(tr("✗ Não equivalentes. Palavra distintiva: <b>%1</b> — A %2, "
                 "B %3.")
                  .arg(format_word(word).toHtmlEscaped(),
                       verdict(left->accept(word)),
                       verdict(right->accept(word))),
              ErrorText);
}

void EquivalenceTab::clear_result() { ui->resultLabel->clear(); }

void EquivalenceTab::show_result(const QString &text, const QColor &color) {
  ui->resultLabel->setText(text);
  QPalette palette = ui->resultLabel->palette();
  palette.setColor(QPalette::WindowText, color);
  ui->resultLabel->setPalette(palette);
}
