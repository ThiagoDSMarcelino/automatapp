#ifndef TRANSITION_TABLE_H
#define TRANSITION_TABLE_H

#include "automatas/automata_base.h"
#include "automatas/automata_spec.h"
#include <QString>
#include <string>
#include <vector>

class QTableWidget;

QString join_targets(const std::vector<std::string> &targets);
QString state_label(const AutomataSpec &spec, const std::string &state);

TransitionSpec *find_transition(AutomataSpec &spec, const std::string &from,
                                const Symbol &symbol);
const TransitionSpec *find_transition(const AutomataSpec &spec,
                                      const std::string &from,
                                      const Symbol &symbol);

void fill_transition_table(QTableWidget *table, const AutomataBase &automata);

#endif // TRANSITION_TABLE_H
