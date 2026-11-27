#ifndef BATTERY_SPEC_H
#define BATTERY_SPEC_H

#include <QList>
#include <QString>

struct TestCaseSpec {
  QString word;
  bool expected = true;
};

struct BatterySpec {
  QString name;
  QList<TestCaseSpec> cases;
};

#endif // BATTERY_SPEC_H
