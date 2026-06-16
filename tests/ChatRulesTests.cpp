#include "ChatRules.h"

#include <QtTest>

class ChatRulesTests : public QObject {
    Q_OBJECT

  private slots:
    void usernameValidation1();
    void usernameValidation2();
    void passwordValidation();
    void messageValidationNormalizesText();
};

void ChatRulesTests::usernameValidation1() {
    QCOMPARE(ChatRules::normalizeUsername("  alice_01  "), QString("alice_01"));
    QVERIFY(ChatRules::isValidUsername("bob-2026"));
    QCOMPARE(ChatRules::requireValidUsername("  user.name  "), QString("user.name"));
}

void ChatRulesTests::usernameValidation2() {
    QVERIFY(!ChatRules::isValidUsername("ab"));
    QVERIFY(!ChatRules::isValidUsername("name with spaces"));
    QVERIFY_EXCEPTION_THROWN(ChatRules::requireValidUsername("bad/name"), std::invalid_argument);
}

void ChatRulesTests::passwordValidation() {
    QVERIFY(ChatRules::isValidPassword("12345"));
    QVERIFY(!ChatRules::isValidPassword("1234"));
    QVERIFY(!ChatRules::isValidPassword(" secret1"));
    QVERIFY_EXCEPTION_THROWN(ChatRules::requireValidPassword("tiny"), std::invalid_argument);
}

void ChatRulesTests::messageValidationNormalizesText() {
    QCOMPARE(ChatRules::normalizeMessageText("  hello\nQt\rchat  "), QString("hello Qt chat"));
    QCOMPARE(ChatRules::requireValidMessageText("  text  "), QString("text"));
    QVERIFY_EXCEPTION_THROWN(ChatRules::requireValidMessageText("   "), std::invalid_argument);
}

QTEST_MAIN(ChatRulesTests)
#include "ChatRulesTests.moc"
