#ifndef WORD_H
#define WORD_H

#include "core/language_types.h"
#include <QString>

Word parse_word(const QString &text);
QString format_word(const Word &word);

#endif // WORD_H
