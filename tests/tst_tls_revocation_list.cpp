#include <QFile>
#include <QSslCertificate>
#include <QTemporaryDir>
#include <QTest>

#include "rcl_tls_revocation_list.h"

// Self-signed test certificates (generated with openssl, valid for 100 years).
// Serial 9AB1C2D3E4F5061728394A5B6C7D8E9FA0B1C2D3 (high bit set: encoded with a leading zero byte).
static const char *revokedCertificatePem =
    "-----BEGIN CERTIFICATE-----\n"
    "MIIBfTCCASKgAwIBAgIVAJqxwtPk9QYXKDlKW2x9jp+gscLTMAoGCCqGSM49BAMC\n"
    "MBIxEDAOBgNVBAMMB3Jldm9rZWQwIBcNMjYxMjExMDgxMjExWhgPMjEyNjExMTcw\n"
    "ODEyMTFaMBIxEDAOBgNVBAMMB3Jldm9rZWQwWTATBgcqhkjOPQIBBggqhkjOPQMB\n"
    "BwNCAASG5hNgvuoQDzyq+xoAd3vMw5cN7H/2DxB1sj8pnUK1mD5PMfpXM/r421To\n"
    "9RjVj89HM0IlK0QYLJY0zPNDtggCo1MwUTAdBgNVHQ4EFgQUOm8bhzZGqrMzoY+d\n"
    "awx54m5rsfIwHwYDVR0jBBgwFoAUOm8bhzZGqrMzoY+dawx54m5rsfIwDwYDVR0T\n"
    "AQH/BAUwAwEB/zAKBggqhkjOPQQDAgNJADBGAiEA6KBPfJpIvwk9USIMbjVO5FZa\n"
    "VcKWff22RhUUm1x0Z0ICIQChG9RjoDxSUdgLpWZyIRkxPxsYUKfF7yhYdD2BoPrw\n"
    "hA==\n"
    "-----END CERTIFICATE-----\n";
// Serial 1000.
static const char *validCertificatePem =
    "-----BEGIN CERTIFICATE-----\n"
    "MIIBZDCCAQugAwIBAgICEAAwCgYIKoZIzj0EAwIwEDEOMAwGA1UEAwwFdmFsaWQw\n"
    "IBcNMjYxMjExMDgxMjExWhgPMjEyNjExMTcwODEyMTFaMBAxDjAMBgNVBAMMBXZh\n"
    "bGlkMFkwEwYHKoZIzj0CAQYIKoZIzj0DAQcDQgAEK8jTFOSpLNcJBYTuoGASYemm\n"
    "09lurog9A3NtZ7pdwqhrqijlOLqpFLQwDJ7kS4anxyLsJrdArGmwRM4kKZvuEqNT\n"
    "MFEwHQYDVR0OBBYEFCIs/SJf5yiQVHPgSu5Oc0Q4Vr2qMB8GA1UdIwQYMBaAFCIs\n"
    "/SJf5yiQVHPgSu5Oc0Q4Vr2qMA8GA1UdEwEB/wQFMAMBAf8wCgYIKoZIzj0EAwID\n"
    "RwAwRAIgMhb/3aqk8g+xseBrB6KBAeCpeRxAXRhNZOrFyVoFgjwCIEiUjqFslkq7\n"
    "WN8aDnsXXQNsMSI+MAWK+VOZ1Tz1DX6A\n"
    "-----END CERTIFICATE-----\n";

class TestTlsRevocationList : public QObject
{
    Q_OBJECT

private slots:

    void normalizeSerialNumber();
    void parseDatabase();
    void emptyListRevokesNothing();
    void missingDatabase();
    void certificates();
    void reloadOnChange();
    void keepListWhenDatabaseRemoved();

private:

    static void writeFile(const QString &path, const QByteArray &content);
    static QSslCertificate certificate(const char *pem);
};

static const QByteArray databaseValid =
    "V\t270609080947Z\t\t9AB1C2D3E4F5061728394A5B6C7D8E9FA0B1C2D3\tunknown\t/CN=revoked\n"
    "V\t270609080947Z\t\t1000\tunknown\t/CN=valid\n";

static const QByteArray databaseRevoked =
    "R\t270609080947Z\t261211080947Z,keyCompromise\t9AB1C2D3E4F5061728394A5B6C7D8E9FA0B1C2D3\tunknown\t/CN=revoked\n"
    "V\t270609080947Z\t\t1000\tunknown\t/CN=valid\n";

void TestTlsRevocationList::writeFile(const QString &path, const QByteArray &content)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
    QCOMPARE(file.write(content), content.size());
}

QSslCertificate TestTlsRevocationList::certificate(const char *pem)
{
    return QSslCertificate(QByteArray(pem), QSsl::Pem);
}

void TestTlsRevocationList::normalizeSerialNumber()
{
    QCOMPARE(RTlsRevocationList::normalizeSerialNumber("9a:b1:c2"), QString("9AB1C2"));
    QCOMPARE(RTlsRevocationList::normalizeSerialNumber("00:9A:B1"), QString("9AB1"));
    QCOMPARE(RTlsRevocationList::normalizeSerialNumber("10:00"), QString("1000"));
    QCOMPARE(RTlsRevocationList::normalizeSerialNumber(" 0100 "), QString("100"));
    QCOMPARE(RTlsRevocationList::normalizeSerialNumber("00"), QString("0"));
}

void TestTlsRevocationList::parseDatabase()
{
    QSet<QString> serials = RTlsRevocationList::parseDatabase(
        "R\t270609080947Z\t261211080947Z,unspecified\t0A1B\tunknown\t/CN=a\n"
        "V\t270609080947Z\t\t1000\tunknown\t/CN=b\n"
        "E\t200609080947Z\t\t2000\tunknown\t/CN=c\n"
        "R\t270609080947Z\t261211080947Z\tff00\tunknown\t/CN=d\n"
        "garbage line\n"
        "\n");
    QCOMPARE(serials.size(), 2);
    QVERIFY(serials.contains("A1B"));
    QVERIFY(serials.contains("FF00"));
}

void TestTlsRevocationList::emptyListRevokesNothing()
{
    RTlsRevocationList list;
    QVERIFY(!list.isRevoked(TestTlsRevocationList::certificate(revokedCertificatePem)));
    QVERIFY(!list.isRevoked(QSslCertificate()));
    QCOMPARE(list.getRevokedCount(), 0);
}

void TestTlsRevocationList::missingDatabase()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    RTlsRevocationList list(dir.filePath("index.txt"));
    QVERIFY(!list.isRevoked(TestTlsRevocationList::certificate(revokedCertificatePem)));
}

void TestTlsRevocationList::certificates()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString databaseFile = dir.filePath("index.txt");
    TestTlsRevocationList::writeFile(databaseFile, databaseRevoked);

    const QSslCertificate revoked = TestTlsRevocationList::certificate(revokedCertificatePem);
    const QSslCertificate valid = TestTlsRevocationList::certificate(validCertificatePem);
    QVERIFY(!revoked.isNull());
    QVERIFY(!valid.isNull());

    RTlsRevocationList list(databaseFile);
    QCOMPARE(list.getRevokedCount(), 1);
    QVERIFY2(list.isRevoked(revoked), revoked.serialNumber().constData());
    QVERIFY2(!list.isRevoked(valid), valid.serialNumber().constData());
}

void TestTlsRevocationList::reloadOnChange()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString databaseFile = dir.filePath("index.txt");
    TestTlsRevocationList::writeFile(databaseFile, databaseValid);

    const QSslCertificate revoked = TestTlsRevocationList::certificate(revokedCertificatePem);

    RTlsRevocationList list(databaseFile);
    QVERIFY(!list.isRevoked(revoked));

    // Revocation changes the size of the database, so it is detected even within the same second.
    TestTlsRevocationList::writeFile(databaseFile, databaseRevoked);
    QVERIFY(list.isRevoked(revoked));
}

void TestTlsRevocationList::keepListWhenDatabaseRemoved()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString databaseFile = dir.filePath("index.txt");
    TestTlsRevocationList::writeFile(databaseFile, databaseRevoked);

    const QSslCertificate revoked = TestTlsRevocationList::certificate(revokedCertificatePem);

    RTlsRevocationList list(databaseFile);
    QVERIFY(list.isRevoked(revoked));

    QVERIFY(QFile::remove(databaseFile));
    QVERIFY(list.isRevoked(revoked));
}

QTEST_GUILESS_MAIN(TestTlsRevocationList)
#include "tst_tls_revocation_list.moc"
