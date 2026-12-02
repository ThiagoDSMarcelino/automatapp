#include "tests_tab/tests_tab.h"
#include "common/colors.h"
#include "common/word.h"
#include "testing/test_battery.h"
#include "ui_tests_tab.h"

#include <QInputDialog>
#include <QMessageBox>
#include <QStringList>
#include <QtConcurrent/QtConcurrentRun>
#include <algorithm>
#include <utility>

namespace {

enum Column { WordColumn, ExpectedColumn, ObtainedColumn, StatusColumn };

QString verdict_text(bool accepted) {
  return accepted ? QObject::tr("Aceita") : QObject::tr("Rejeita");
}

QStringList foreign_symbols(const Word &word, const Alphabet &alphabet) {
  QStringList foreign;
  for (const auto &symbol : word) {
    if (!alphabet.contains(symbol)) {
      foreign << QString::fromStdString(symbol);
    }
  }

  return foreign;
}

} // namespace

TestsTab::TestsTab(QWidget *parent)
    : QWidget(parent), ui(new Ui::TestsTab),
      run_watcher(new QFutureWatcher<std::shared_ptr<TestResult>>(this)) {
  ui->setupUi(this);

  connect(run_watcher, &QFutureWatcherBase::finished, this,
          &TestsTab::on_run_finished);

  ui->splitter->setStretchFactor(0, 1);
  ui->splitter->setStretchFactor(1, 3);

  connect(ui->batteryList, &QListWidget::currentRowChanged, this,
          &TestsTab::render_cases);
  connect(ui->addBatteryButton, &QPushButton::clicked, this,
          &TestsTab::on_add_battery);
  connect(ui->renameBatteryButton, &QPushButton::clicked, this,
          &TestsTab::on_rename_battery);
  connect(ui->removeBatteryButton, &QPushButton::clicked, this,
          &TestsTab::on_remove_battery);
  connect(ui->addCaseButton, &QPushButton::clicked, this,
          &TestsTab::on_add_case);
  connect(ui->removeCaseButton, &QPushButton::clicked, this,
          &TestsTab::on_remove_case);
  connect(ui->runButton, &QPushButton::clicked, this, &TestsTab::on_run);
  connect(ui->caseTable, &QTableWidget::itemChanged, this,
          &TestsTab::on_case_changed);
  connect(ui->caseTable, &QTableWidget::itemSelectionChanged, this,
          &TestsTab::update_buttons);

  set_unavailable(tr("Nenhum autômato selecionado."));
}

TestsTab::~TestsTab() { delete ui; }

void TestsTab::set_system(SystemManager *manager) { system = manager; }

void TestsTab::set_automata(std::shared_ptr<AutomataBase> current) {
  ui->splitter->setEnabled(true);

  if (current == automata) {
    return;
  }

  automata = std::move(current);
  ui->automataLabel->setText(
      tr("Autômato: <b>%1</b>")
          .arg(QString::fromStdString(automata->name()).toHtmlEscaped()));

  if (automata_name != automata->name()) {
    automata_name = automata->name();
    batteries = system != nullptr ? system->batteries(automata_name)
                                  : std::vector<BatterySpec>{};
    render_batteries(0);
  } else {
    clear_results();
  }
}

void TestsTab::set_unavailable(const QString &reason) {
  automata.reset();
  automata_name.clear();
  batteries.clear();
  render_batteries(-1);

  ui->automataLabel->setText(reason);
  ui->splitter->setEnabled(false);
}

BatterySpec *TestsTab::current_battery() {
  const int row = ui->batteryList->currentRow();
  if (row < 0 || std::cmp_greater_equal(row, batteries.size())) {
    return nullptr;
  }

  return &batteries[row];
}

void TestsTab::render_batteries(int select) {
  {
    QSignalBlocker blocker(ui->batteryList);
    ui->batteryList->clear();
    for (const auto &battery : batteries) {
      ui->batteryList->addItem(QString::fromStdString(battery.name));
    }

    if (!batteries.empty()) {
      ui->batteryList->setCurrentRow(
          std::clamp(select, 0, static_cast<int>(batteries.size()) - 1));
    }
  }

  render_cases();
}

void TestsTab::render_cases() {
  {
    QSignalBlocker blocker(ui->caseTable);

    const BatterySpec *battery = current_battery();
    const int count =
        battery == nullptr ? 0 : static_cast<int>(battery->cases.size());
    ui->caseTable->setRowCount(count);

    for (int row = 0; row < count; ++row) {
      const auto &test_case = battery->cases[row];

      auto *expected = new QTableWidgetItem(verdict_text(test_case.expected));
      expected->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable |
                         Qt::ItemIsSelectable);
      expected->setCheckState(test_case.expected ? Qt::Checked : Qt::Unchecked);

      ui->caseTable->setItem(
          row, WordColumn,
          new QTableWidgetItem(QString::fromStdString(test_case.word)));
      ui->caseTable->setItem(row, ExpectedColumn, expected);
    }
  }

  clear_results();
}

void TestsTab::clear_results() {
  ++generation;
  {
    QSignalBlocker blocker(ui->caseTable);
    for (int row = 0; row < ui->caseTable->rowCount(); ++row) {
      for (const int column : {ObtainedColumn, StatusColumn}) {
        auto *item = new QTableWidgetItem;
        item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        ui->caseTable->setItem(row, column, item);
      }
      for (const int column : {WordColumn, ExpectedColumn}) {
        if (auto *item = ui->caseTable->item(row, column)) {
          item->setBackground(QBrush());
        }
      }
    }
  }

  ui->summaryLabel->clear();
  update_buttons();
}

void TestsTab::update_buttons() {
  const bool has_battery = current_battery() != nullptr;
  const bool has_case = ui->caseTable->currentRow() >= 0;

  ui->renameBatteryButton->setEnabled(has_battery);
  ui->removeBatteryButton->setEnabled(has_battery);
  ui->addCaseButton->setEnabled(has_battery);
  ui->removeCaseButton->setEnabled(has_battery && has_case);
  ui->runButton->setEnabled(has_battery && ui->caseTable->rowCount() > 0 &&
                            !run_watcher->isRunning());
}

void TestsTab::save() {
  if (system != nullptr && !automata_name.empty() &&
      system->set_batteries(automata_name, batteries)) {
    emit batteries_changed();
  }
}

void TestsTab::on_add_battery() {
  QString name;
  for (int n = 1; name.isEmpty() ||
                  std::ranges::any_of(batteries,
                                      [&](const BatterySpec &b) {
                                        return b.name == name.toStdString();
                                      });
       ++n) {
    name = tr("Bateria %1").arg(n);
  }

  batteries.push_back({name.toStdString(), {}});
  save();
  render_batteries(static_cast<int>(batteries.size()) - 1);
}

void TestsTab::on_rename_battery() {
  BatterySpec *battery = current_battery();
  if (battery == nullptr) {
    return;
  }

  bool ok = false;
  const QString name =
      QInputDialog::getText(this, tr("Renomear bateria"), tr("Novo nome:"),
                            QLineEdit::Normal,
                            QString::fromStdString(battery->name), &ok)
          .trimmed();
  if (!ok || name.toStdString() == battery->name) {
    return;
  }

  if (name.isEmpty()) {
    QMessageBox::warning(this, tr("Renomear bateria"),
                         tr("O nome da bateria não pode ser vazio."));
    return;
  }

  if (std::ranges::any_of(batteries, [&](const BatterySpec &b) {
        return b.name == name.toStdString();
      })) {
    QMessageBox::warning(this, tr("Renomear bateria"),
                         tr("Já existe uma bateria chamada \"%1\".").arg(name));
    return;
  }

  battery->name = name.toStdString();
  save();
  ui->batteryList->currentItem()->setText(name);
}

void TestsTab::on_remove_battery() {
  const int row = ui->batteryList->currentRow();
  if (row < 0 || std::cmp_greater_equal(row, batteries.size())) {
    return;
  }

  const auto answer = QMessageBox::question(
      this, tr("Remover bateria"),
      tr("Remover a bateria \"%1\"?")
          .arg(QString::fromStdString(batteries[row].name)));
  if (answer != QMessageBox::Yes) {
    return;
  }

  batteries.erase(batteries.begin() + row);
  save();
  render_batteries(row);
}

void TestsTab::on_add_case() {
  BatterySpec *battery = current_battery();
  if (battery == nullptr) {
    return;
  }

  battery->cases.push_back(TestCaseSpec{});
  save();
  render_cases();

  const int row = ui->caseTable->rowCount() - 1;
  ui->caseTable->setCurrentCell(row, WordColumn);
  ui->caseTable->editItem(ui->caseTable->item(row, WordColumn));
}

void TestsTab::on_remove_case() {
  BatterySpec *battery = current_battery();
  const int row = ui->caseTable->currentRow();
  if (battery == nullptr || row < 0 ||
      std::cmp_greater_equal(row, battery->cases.size())) {
    return;
  }

  battery->cases.erase(battery->cases.begin() + row);
  save();
  render_cases();

  if (ui->caseTable->rowCount() > 0) {
    ui->caseTable->setCurrentCell(std::min(row, ui->caseTable->rowCount() - 1),
                                  WordColumn);
  }
}

void TestsTab::on_case_changed(QTableWidgetItem *item) {
  BatterySpec *battery = current_battery();
  const int row = item->row();
  if (battery == nullptr || row < 0 ||
      std::cmp_greater_equal(row, battery->cases.size())) {
    return;
  }

  auto &test_case = battery->cases[row];
  switch (item->column()) {
  case WordColumn:
    test_case.word = item->text().trimmed().toStdString();
    break;
  case ExpectedColumn: {
    test_case.expected = item->checkState() == Qt::Checked;
    QSignalBlocker blocker(ui->caseTable);
    item->setText(verdict_text(test_case.expected));
    break;
  }
  default:
    return;
  }

  save();
  clear_results();
}

void TestsTab::on_run() {
  BatterySpec *battery = current_battery();
  if (battery == nullptr || automata == nullptr || battery->cases.empty() ||
      run_watcher->isRunning()) {
    return;
  }

  std::vector<Word> words;
  for (const auto &test_case : battery->cases) {
    words.push_back(parse_word(QString::fromStdString(test_case.word)));
  }

  clear_results();
  running_generation = generation;
  ui->runButton->setEnabled(false);
  ui->summaryLabel->setText(tr("Executando…"));
  set_summary_color(palette().color(QPalette::WindowText));

  run_watcher->setFuture(QtConcurrent::run(
      [name = battery->name, words, current = automata]() mutable {
        return TestBattery(name, words, current).run();
      }));
}

void TestsTab::on_run_finished() {
  const auto result = run_watcher->result();
  const bool stale = running_generation != generation;
  update_buttons();

  BatterySpec *battery = current_battery();
  if (stale || battery == nullptr || automata == nullptr ||
      std::cmp_not_equal(result->itens().size(), battery->cases.size())) {
    ui->summaryLabel->clear();
    return;
  }

  show_results(*battery, *result);
}

void TestsTab::show_results(const BatterySpec &battery,
                            const TestResult &result) {
  const auto &items = result.itens();

  int hits = 0;
  QSignalBlocker blocker(ui->caseTable);
  for (int row = 0; std::cmp_less(row, battery.cases.size()); ++row) {
    const bool accepted = items[row].is_valid();
    const bool hit = accepted == battery.cases[row].expected;
    hits += hit ? 1 : 0;

    auto *obtained = ui->caseTable->item(row, ObtainedColumn);
    obtained->setText(verdict_text(accepted));

    const QStringList foreign =
        foreign_symbols(items[row].word(), *automata->alphabet());
    if (!foreign.isEmpty()) {
      obtained->setText(obtained->text() + QStringLiteral(" ⚠"));
      obtained->setToolTip(tr("Símbolo(s) fora do alfabeto: %1")
                               .arg(foreign.join(QStringLiteral(", "))));
    }

    auto *status = ui->caseTable->item(row, StatusColumn);
    status->setText(hit ? QStringLiteral("✓") : QStringLiteral("✗"));
    status->setForeground(hit ? OkText : ErrorText);

    if (!hit) {
      for (int column = 0; column < ui->caseTable->columnCount(); ++column) {
        ui->caseTable->item(row, column)->setBackground(ErrorBackground);
      }
    }
  }

  const int total = static_cast<int>(battery.cases.size());
  const int misses = total - hits;
  ui->summaryLabel->setText(tr("<b>%1/%2 acertos</b> · %3 divergência(s)")
                                .arg(hits)
                                .arg(total)
                                .arg(misses));
  set_summary_color(misses == 0 ? OkText : ErrorText);
}

void TestsTab::set_summary_color(const QColor &color) {
  QPalette summary_palette = ui->summaryLabel->palette();
  summary_palette.setColor(QPalette::WindowText, color);
  ui->summaryLabel->setPalette(summary_palette);
}
