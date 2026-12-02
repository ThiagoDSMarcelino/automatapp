#include "common/transition_table.h"

#include <QStringList>
#include <QTableWidget>
#include <algorithm>
#include <utility>

QString join_targets(const std::vector<std::string> &targets) {
  QStringList list;
  for (const auto &target : targets) {
    list << QString::fromStdString(target);
  }

  return list.join(QStringLiteral(", "));
}

QString state_label(const AutomataSpec &spec, const std::string &state) {
  QString label = QString::fromStdString(state);
  if (state == spec.initial) {
    label.prepend(QStringLiteral("→ "));
  }
  if (std::ranges::find(spec.finals, state) != spec.finals.end()) {
    label.prepend(QStringLiteral("* "));
  }

  return label;
}

TransitionSpec *find_transition(AutomataSpec &spec, const std::string &from,
                                const Symbol &symbol) {
  return const_cast<TransitionSpec *>(
      find_transition(std::as_const(spec), from, symbol));
}

const TransitionSpec *find_transition(const AutomataSpec &spec,
                                      const std::string &from,
                                      const Symbol &symbol) {
  auto it =
      std::ranges::find_if(spec.transitions, [&](const TransitionSpec &t) {
        return t.from == from && t.symbol == symbol;
      });

  return it == spec.transitions.end() ? nullptr : &*it;
}

void fill_transition_table(QTableWidget *table, const AutomataBase &automata) {
  const AutomataSpec spec = to_spec(automata);

  std::vector<Symbol> symbols = automata.alphabet()->symbols();
  if (spec.type == AutomataType::eNFA) {
    symbols.push_back(Epsilon);
  }

  table->clear();
  table->setEditTriggers(QAbstractItemView::NoEditTriggers);
  table->setRowCount(static_cast<int>(spec.states.size()));
  table->setColumnCount(static_cast<int>(symbols.size()));

  for (int column = 0; column < static_cast<int>(symbols.size()); ++column) {
    table->setHorizontalHeaderItem(
        column, new QTableWidgetItem(QString::fromStdString(symbols[column])));
  }

  for (int row = 0; row < static_cast<int>(spec.states.size()); ++row) {
    const std::string &state = spec.states[row];
    table->setVerticalHeaderItem(row,
                                 new QTableWidgetItem(state_label(spec, state)));

    for (int column = 0; column < static_cast<int>(symbols.size());
         ++column) {
      auto *cell = new QTableWidgetItem;
      cell->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
      if (const auto *t = find_transition(spec, state, symbols[column])) {
        cell->setText(join_targets(t->to));
      }
      table->setItem(row, column, cell);
    }
  }
}
