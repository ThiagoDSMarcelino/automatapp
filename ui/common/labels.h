#ifndef LABELS_H
#define LABELS_H

#include "automatas/automata_type.h"
#include <QString>

inline QString type_label(AutomataType type) {
  switch (type) {
  case AutomataType::DFA:
    return QStringLiteral("AFD");
  case AutomataType::NFA:
    return QStringLiteral("AFN");
  case AutomataType::eNFA:
    return QStringLiteral("AFN-ε");
  }

  return {};
}

#endif // LABELS_H
