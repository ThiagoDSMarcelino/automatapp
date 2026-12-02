#include "testing/test_battery.h"
#include "testing/test_result.h"
#include "testing/test_result_item.h"
#include <algorithm>
#include <memory>
#include <thread>
#include <vector>

TestBattery::TestBattery(const std::string &name,
                         std::vector<std::vector<std::string>> &language,
                         std::shared_ptr<AutomataBase> automata)
    : m_name(name), m_language(language), m_automata(automata) {}

std::shared_ptr<TestResult> TestBattery::run() {
  const std::size_t total = m_language.size();
  const std::size_t cores = std::max(1u, std::thread::hardware_concurrency());
  const std::size_t workers =
      std::min<std::size_t>(cores, std::max<std::size_t>(total, 1));
  const std::size_t chunk = (total + workers - 1) / workers;

  std::vector<char> accepted(total, 0);
  {
    std::vector<std::jthread> pool;
    pool.reserve(workers);

    for (std::size_t begin = 0; begin < total; begin += chunk) {
      const std::size_t end = std::min(total, begin + chunk);
      pool.emplace_back([this, &accepted, begin, end] {
        for (std::size_t i = begin; i < end; ++i) {
          accepted[i] = m_automata->accept(m_language[i]) ? 1 : 0;
        }
      });
    }
  }

  std::vector<TestResultItem> items;
  items.reserve(total);
  for (std::size_t i = 0; i < total; ++i) {
    items.emplace_back(m_language[i], accepted[i] != 0);
  }

  return std::make_shared<TestResult>(std::move(items));
}
