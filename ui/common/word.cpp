#include "common/word.h"

#include <QRegularExpression>
#include <QStringList>

Word parse_word(const QString &text) {
  static const QRegularExpression whitespace(QStringLiteral("\\s+"));

  const QString trimmed = text.trimmed();
  Word word;

  if (trimmed.contains(whitespace)) {
    for (const QString &symbol : trimmed.split(whitespace)) {
      word.push_back(symbol.toStdString());
    }
    return word;
  }

  for (const char32_t code_point : trimmed.toUcs4()) {
    word.push_back(QString::fromUcs4(&code_point, 1).toStdString());
  }

  return word;
}

QString format_word(const Word &word) {
  if (word.empty()) {
    return QString::fromStdString(Epsilon);
  }

  QStringList symbols;
  for (const auto &symbol : word) {
    symbols << QString::fromStdString(symbol);
  }

  return symbols.join(QLatin1Char(' '));
}
