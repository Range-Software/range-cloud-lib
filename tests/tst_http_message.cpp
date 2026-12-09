#include <QTest>
#include <QUrl>
#include <QUrlQuery>

#include "rcl_http_message.h"

class TestHttpMessage : public QObject
{
    Q_OBJECT

private slots:

    void hideAuthTokenInQuery();
    void hideAuthTokenInUrl();
    void hideAuthTokenWithoutToken();
};

void TestHttpMessage::hideAuthTokenInQuery()
{
    QUrlQuery query("resource-id=abc&auth-user=alice&auth-token=s3cr%2Bet");
    QUrlQuery hidden = RHttpMessage::hideAuthToken(query);

    QVERIFY(!hidden.toString().contains("s3cr"));
    QCOMPARE(hidden.queryItemValue("auth-token"), QString("<hidden>"));
    QCOMPARE(hidden.queryItemValue("auth-user"), QString("alice"));
    QCOMPARE(hidden.queryItemValue("resource-id"), QString("abc"));
    // The original query is left untouched.
    QCOMPARE(query.queryItemValue("auth-token", QUrl::FullyDecoded), QString("s3cr+et"));
}

void TestHttpMessage::hideAuthTokenInUrl()
{
    QUrl url("https://example.test:4011/list-files/?auth-user=alice&auth-token=s3cret");
    QUrl hidden = RHttpMessage::hideAuthToken(url);

    QVERIFY(!hidden.toString().contains("s3cret"));
    QVERIFY(!hidden.toDisplayString().contains("s3cret"));
    QCOMPARE(hidden.path(), QString("/list-files/"));
    QCOMPARE(QUrlQuery(hidden).queryItemValue("auth-user"), QString("alice"));
}

void TestHttpMessage::hideAuthTokenWithoutToken()
{
    QUrl url("https://example.test:4011/list-files/?resource-id=abc");
    QCOMPARE(RHttpMessage::hideAuthToken(url), url);
    QUrl noQuery("https://example.test:4011/list-files/");
    QCOMPARE(RHttpMessage::hideAuthToken(noQuery), noQuery);
}

QTEST_APPLESS_MAIN(TestHttpMessage)

#include "tst_http_message.moc"
