#include <QFile>
#include <QFileInfo>
#include <QMutexLocker>

#include <rbl_logger.h>

#include "rcl_tls_revocation_list.h"

RTlsRevocationList::RTlsRevocationList(const QString &databaseFile)
    : loadedSize{-1}
    , missingReported{false}
{
    this->setDatabaseFile(databaseFile);
}

QString RTlsRevocationList::getDatabaseFile() const
{
    QMutexLocker locker(&this->mutex);
    return this->databaseFile;
}

void RTlsRevocationList::setDatabaseFile(const QString &databaseFile)
{
    QMutexLocker locker(&this->mutex);
    this->databaseFile = databaseFile;
    this->revokedSerials.clear();
    this->loadedModified = QDateTime();
    this->loadedSize = -1;
    this->missingReported = false;
    this->reloadIfChanged();
}

bool RTlsRevocationList::isRevoked(const QSslCertificate &certificate) const
{
    if (certificate.isNull())
    {
        return false;
    }
    return this->isRevoked(QString::fromLatin1(certificate.serialNumber()));
}

bool RTlsRevocationList::isRevoked(const QString &serialNumber) const
{
    const QString serial = RTlsRevocationList::normalizeSerialNumber(serialNumber);

    QMutexLocker locker(&this->mutex);
    this->reloadIfChanged();
    return this->revokedSerials.contains(serial);
}

qsizetype RTlsRevocationList::getRevokedCount() const
{
    QMutexLocker locker(&this->mutex);
    this->reloadIfChanged();
    return this->revokedSerials.size();
}

QString RTlsRevocationList::normalizeSerialNumber(const QString &serialNumber)
{
    QString serial = serialNumber.trimmed().remove(QLatin1Char(':')).toUpper();
    qsizetype firstNonZero = 0;
    while (firstNonZero < serial.size() - 1 && serial.at(firstNonZero) == QLatin1Char('0'))
    {
        firstNonZero++;
    }
    return serial.mid(firstNonZero);
}

QSet<QString> RTlsRevocationList::parseDatabase(const QByteArray &content)
{
    QSet<QString> serials;

    const QList<QByteArray> lines = content.split('\n');
    for (const QByteArray &line : lines)
    {
        const QList<QByteArray> fields = line.split('\t');
        if (fields.size() < 4 || fields.at(0) != "R")
        {
            continue;
        }
        const QString serial = RTlsRevocationList::normalizeSerialNumber(QString::fromLatin1(fields.at(3)));
        if (!serial.isEmpty())
        {
            serials.insert(serial);
        }
    }

    return serials;
}

void RTlsRevocationList::reloadIfChanged() const
{
    if (this->databaseFile.isEmpty())
    {
        return;
    }

    const QFileInfo fileInfo(this->databaseFile);
    if (!fileInfo.exists())
    {
        if (!this->missingReported)
        {
            RLogger::warning("Certificate database \"%s\" does not exist. %s\n",
                             this->databaseFile.toUtf8().constData(),
                             this->loadedSize < 0 ? "Revoked certificates cannot be detected."
                                                  : "Keeping previously loaded revocation list.");
            this->missingReported = true;
        }
        return;
    }
    this->missingReported = false;

    const QDateTime modified = fileInfo.lastModified();
    const qint64 size = fileInfo.size();
    if (modified == this->loadedModified && size == this->loadedSize)
    {
        return;
    }

    QFile file(this->databaseFile);
    if (!file.open(QIODevice::ReadOnly))
    {
        RLogger::warning("Failed to read certificate database \"%s\": %s. Keeping previously loaded revocation list.\n",
                         this->databaseFile.toUtf8().constData(),
                         file.errorString().toUtf8().constData());
        return;
    }

    this->revokedSerials = RTlsRevocationList::parseDatabase(file.readAll());
    this->loadedModified = modified;
    this->loadedSize = size;

    RLogger::info("Loaded certificate database \"%s\" (%lld revoked certificate(s)).\n",
                  this->databaseFile.toUtf8().constData(),
                  static_cast<long long>(this->revokedSerials.size()));
}
