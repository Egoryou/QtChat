#pragma once

#include <QString>

namespace ChatRules {
QString normalizeUsername(const QString& username);
bool isValidUsername(const QString& username);
QString requireValidUsername(const QString& username);
bool isValidPassword(const QString& password);
void requireValidPassword(const QString& password);
QString normalizeMessageText(const QString& text);
QString requireValidMessageText(const QString& text);
} // namespace ChatRules
