#include "ChatRules.h"

#include <QRegularExpression>

#include <stdexcept>

namespace {
constexpr int minUsernameLength = 3;
constexpr int maxUsernameLength = 32;
constexpr int minPasswordLength = 5;
constexpr int maxMessageLength = 2000;

/**
 * @brief Создаёт исключение валидации с текстом ошибки из QString.
 */
std::invalid_argument validationError(const QString& message) {
    return std::invalid_argument(message.toStdString());
}
}

namespace ChatRules {
QString normalizeUsername(const QString& username) {
    return username.trimmed();
}

bool isValidUsername(const QString& username) {
    static const QRegularExpression allowedPattern("^[A-Za-z0-9_.-]+$");
    const QString normalized = normalizeUsername(username);

    return normalized.size() >= minUsernameLength && normalized.size() <= maxUsernameLength && allowedPattern.match(normalized).hasMatch();
}

QString requireValidUsername(const QString& username) {
    const QString normalized = normalizeUsername(username);

    if (!isValidUsername(normalized)) {
        throw validationError("Логин должен быть от 3 до 32 символов _ . - и латиницы");
    }

    return normalized;
}

bool isValidPassword(const QString& password) {
    return password.size() >= minPasswordLength && password == password.trimmed();
}

void requireValidPassword(const QString& password) {
    if (!isValidPassword(password)) {
        throw validationError("Минимальная длина пароля 5 символов");
    }
}

QString normalizeMessageText(const QString& text) {
    QString normalized = text.trimmed();
    normalized.replace('\r', ' ');
    normalized.replace('\n', ' ');
    return normalized.simplified();
}

QString requireValidMessageText(const QString& text) {
    const QString normalized = normalizeMessageText(text);

    if (normalized.isEmpty()) {
        throw validationError("Сообщение не может быть пустым");
    }

    if (normalized.size() > maxMessageLength) {
        throw validationError("Сообщение слишком длинное");
    }

    return normalized;
}

}
