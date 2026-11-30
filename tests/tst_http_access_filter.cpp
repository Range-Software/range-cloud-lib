#include <QJsonArray>
#include <QJsonObject>
#include <QTest>

#include <rbl_error.h>

#include "rcl_http_access_filter.h"

class TestHttpAccessFilter : public QObject
{
    Q_OBJECT

private slots:

    void defaultAllowsAll();
    void blacklistMode();
    void whitelistMode();
    void whitelistOverridesBlacklist();
    void ipv4MappedAddresses();
    void ipv6Subnets();
    void nullAddressRefused();
    void listsRoundTrip();
    void invalidEntries();
    void modeStrings();
    void jsonUpdate();
    void jsonUpdateInvalid();
    void copyIsIndependent();
};

void TestHttpAccessFilter::defaultAllowsAll()
{
    RHttpAccessFilter filter;
    QCOMPARE(filter.getMode(), RHttpAccessFilter::BlockBlacklisted);
    QVERIFY(filter.isAllowed(QHostAddress("192.168.1.10")));
    QVERIFY(filter.isAllowed(QHostAddress("::1")));
}

void TestHttpAccessFilter::blacklistMode()
{
    RHttpAccessFilter filter;
    filter.setBlacklist({"203.0.113.5", "198.51.100.0/24"});

    QVERIFY(!filter.isAllowed(QHostAddress("203.0.113.5")));
    QVERIFY(filter.isAllowed(QHostAddress("203.0.113.6")));
    QVERIFY(!filter.isAllowed(QHostAddress("198.51.100.200")));
    QVERIFY(filter.isAllowed(QHostAddress("198.51.101.1")));
}

void TestHttpAccessFilter::whitelistMode()
{
    RHttpAccessFilter filter;
    filter.setMode(RHttpAccessFilter::AllowWhitelistedOnly);
    QVERIFY(!filter.isAllowed(QHostAddress("10.1.2.3")));

    filter.setWhitelist({"10.0.0.0/8", "127.0.0.1"});
    QVERIFY(filter.isAllowed(QHostAddress("10.1.2.3")));
    QVERIFY(filter.isAllowed(QHostAddress("127.0.0.1")));
    QVERIFY(!filter.isAllowed(QHostAddress("127.0.0.2")));
    QVERIFY(!filter.isAllowed(QHostAddress("192.168.1.10")));
}

void TestHttpAccessFilter::whitelistOverridesBlacklist()
{
    RHttpAccessFilter filter;
    filter.setBlacklist({"10.0.0.0/8"});
    filter.setWhitelist({"10.0.0.5"});

    QVERIFY(filter.isAllowed(QHostAddress("10.0.0.5")));
    QVERIFY(!filter.isAllowed(QHostAddress("10.0.0.6")));

    filter.setMode(RHttpAccessFilter::AllowWhitelistedOnly);
    QVERIFY(filter.isAllowed(QHostAddress("10.0.0.5")));
    QVERIFY(!filter.isAllowed(QHostAddress("10.0.0.6")));
}

void TestHttpAccessFilter::ipv4MappedAddresses()
{
    // A server listening on QHostAddress::Any sees IPv4 peers as IPv4-mapped IPv6 addresses.
    RHttpAccessFilter filter;
    filter.setBlacklist({"203.0.113.0/24"});
    QVERIFY(!filter.isAllowed(QHostAddress("::ffff:203.0.113.5")));
    QVERIFY(filter.isAllowed(QHostAddress("::ffff:203.0.114.5")));

    filter.setMode(RHttpAccessFilter::AllowWhitelistedOnly);
    filter.setWhitelist({"::ffff:192.168.1.10"});
    QCOMPARE(filter.getWhitelist(), QStringList({"192.168.1.10/32"}));
    QVERIFY(filter.isAllowed(QHostAddress("192.168.1.10")));
    QVERIFY(filter.isAllowed(QHostAddress("::ffff:192.168.1.10")));
}

void TestHttpAccessFilter::ipv6Subnets()
{
    RHttpAccessFilter filter;
    filter.setMode(RHttpAccessFilter::AllowWhitelistedOnly);
    filter.setWhitelist({"fd00::/8", "::1"});

    QVERIFY(filter.isAllowed(QHostAddress("fd12:3456::1")));
    QVERIFY(filter.isAllowed(QHostAddress("::1")));
    QVERIFY(!filter.isAllowed(QHostAddress("2001:db8::1")));
    QVERIFY(!filter.isAllowed(QHostAddress("127.0.0.1")));
}

void TestHttpAccessFilter::nullAddressRefused()
{
    RHttpAccessFilter filter;
    QVERIFY(!filter.isAllowed(QHostAddress()));
}

void TestHttpAccessFilter::listsRoundTrip()
{
    RHttpAccessFilter filter;
    filter.setWhitelist({" 192.168.1.10 ", "10.0.0.0/8", "::1"});
    QCOMPARE(filter.getWhitelist(), QStringList({"192.168.1.10/32", "10.0.0.0/8", "::1/128"}));

    RHttpAccessFilter copy;
    copy.setWhitelist(filter.getWhitelist());
    QCOMPARE(copy.getWhitelist(), filter.getWhitelist());
}

void TestHttpAccessFilter::invalidEntries()
{
    RHttpAccessFilter filter;
    filter.setBlacklist({"203.0.113.5"});

    const QStringList invalidLists[] = {
        {"not-an-address"},
        {"203.0.113.6", "300.1.2.3"},
        {"10.0.0.0/33"},
        {"fd00::/129"},
        {""},
    };
    for (const QStringList &invalidList : invalidLists)
    {
        bool thrown = false;
        try
        {
            filter.setBlacklist(invalidList);
        }
        catch (const RError &error)
        {
            thrown = true;
            QCOMPARE(error.getType(), RError::InvalidInput);
        }
        QVERIFY2(thrown, qPrintable(invalidList.join(",")));
        // Filter is left unchanged.
        QCOMPARE(filter.getBlacklist(), QStringList({"203.0.113.5/32"}));
    }
}

void TestHttpAccessFilter::modeStrings()
{
    QCOMPARE(RHttpAccessFilter::modeFromString("blacklist"), RHttpAccessFilter::BlockBlacklisted);
    QCOMPARE(RHttpAccessFilter::modeFromString(" Whitelist "), RHttpAccessFilter::AllowWhitelistedOnly);
    QCOMPARE(RHttpAccessFilter::modeToString(RHttpAccessFilter::BlockBlacklisted), QString("blacklist"));
    QCOMPARE(RHttpAccessFilter::modeToString(RHttpAccessFilter::AllowWhitelistedOnly), QString("whitelist"));

    bool thrown = false;
    try
    {
        RHttpAccessFilter::modeFromString("both");
    }
    catch (const RError &)
    {
        thrown = true;
    }
    QVERIFY(thrown);
}

void TestHttpAccessFilter::jsonUpdate()
{
    RHttpAccessFilter filter;
    filter.setBlacklist({"203.0.113.5"});

    // Only keys present are replaced; original is left untouched.
    RHttpAccessFilter updated = filter.updated(QJsonObject{
        {"mode", "whitelist"},
        {"whitelist", QJsonArray{"10.0.0.0/8", "::1"}},
    });
    QCOMPARE(filter.getMode(), RHttpAccessFilter::BlockBlacklisted);
    QVERIFY(filter.getWhitelist().isEmpty());

    QCOMPARE(updated.getMode(), RHttpAccessFilter::AllowWhitelistedOnly);
    QCOMPARE(updated.getWhitelist(), QStringList({"10.0.0.0/8", "::1/128"}));
    QCOMPARE(updated.getBlacklist(), QStringList({"203.0.113.5/32"}));

    QJsonObject json = updated.toJson();
    QCOMPARE(json["mode"].toString(), QString("whitelist"));
    QCOMPARE(json["whitelist"].toArray().size(), 2);
    QCOMPARE(json["blacklist"].toArray().first().toString(), QString("203.0.113.5/32"));

    // Empty array clears a list.
    RHttpAccessFilter cleared = updated.updated(QJsonObject{{"blacklist", QJsonArray()}});
    QVERIFY(cleared.getBlacklist().isEmpty());
    QCOMPARE(cleared.getWhitelist(), updated.getWhitelist());

    // Assignment replaces all rules.
    filter = cleared;
    QCOMPARE(filter.toJson(), cleared.toJson());
}

void TestHttpAccessFilter::jsonUpdateInvalid()
{
    RHttpAccessFilter filter;
    const QJsonObject invalidUpdates[] = {
        QJsonObject(),
        QJsonObject{{"unknown", "x"}},
        QJsonObject{{"mode", "both"}},
        QJsonObject{{"mode", 1}},
        QJsonObject{{"whitelist", "10.0.0.1"}},
        QJsonObject{{"whitelist", QJsonArray{"10.0.0.1", 5}}},
        QJsonObject{{"mode", "whitelist"}, {"blacklist", QJsonArray{"bad"}}},
    };
    for (const QJsonObject &invalidUpdate : invalidUpdates)
    {
        bool thrown = false;
        try
        {
            filter.updated(invalidUpdate);
        }
        catch (const RError &error)
        {
            thrown = true;
            QCOMPARE(error.getType(), RError::InvalidInput);
        }
        QVERIFY(thrown);
        QCOMPARE(filter.getMode(), RHttpAccessFilter::BlockBlacklisted);
    }
}

void TestHttpAccessFilter::copyIsIndependent()
{
    RHttpAccessFilter filter;
    filter.setWhitelist({"10.0.0.1"});
    RHttpAccessFilter copy(filter);
    copy.setWhitelist({"10.0.0.2"});
    QCOMPARE(filter.getWhitelist(), QStringList({"10.0.0.1/32"}));
    QCOMPARE(copy.getWhitelist(), QStringList({"10.0.0.2/32"}));
}

QTEST_GUILESS_MAIN(TestHttpAccessFilter)

#include "tst_http_access_filter.moc"
