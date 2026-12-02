#pragma once

#include <string>
#include <vector>

struct TestCaseSpec {
  std::string word;
  bool expected = true;
};

struct BatterySpec {
  std::string name;
  std::vector<TestCaseSpec> cases;
};
