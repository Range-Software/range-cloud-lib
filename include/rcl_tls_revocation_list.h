#ifndef RCL_TLS_REVOCATION_LIST_H
#define RCL_TLS_REVOCATION_LIST_H

#include <QDateTime>
#include <QMutex>
#include <QSet>
#include <QSslCertificate>
#include <QString>

//! List of revoked certificate serial numbers read from an OpenSSL CA database (index.txt).
//!
//! Range CA keeps the state of every certificate issued by its intermediate CA in
//! "<range-ca>/intermediateCA/index.txt". Reading this file instead of a CRL means a revocation
//! takes effect immediately, without waiting for a new CRL.
//!
//! The database is re-read whenever its modification time or size changes. If it cannot be read,
//! the last successfully loaded list stays in effect.
//!
//! All serial numbers are expected to come from the same CA (the one whose database is loaded).
//! Methods are thread-safe.
class RTlsRevocationList
{

    protected:

        //! Lock protecting all members.
        mutable QMutex mutex;
        //! Path to CA database file.
        QString databaseFile;
        //! Revoked serial numbers (normalized).
        mutable QSet<QString> revokedSerials;
        //! Modification time of the loaded database.
        mutable QDateTime loadedModified;
        //! Size of the loaded database.
        mutable qint64 loadedSize;
        //! Set when missing database was already reported.
        mutable bool missingReported;

    public:

        //! Constructor. Empty database file means no certificate is revoked.
        explicit RTlsRevocationList(const QString &databaseFile = QString());

        //! Return path to CA database file.
        QString getDatabaseFile() const;

        //! Set path to CA database file and load it.
        void setDatabaseFile(const QString &databaseFile);

        //! Return true if given certificate is revoked.
        bool isRevoked(const QSslCertificate &certificate) const;

        //! Return true if certificate with given serial number (hex, with or without colons) is revoked.
        bool isRevoked(const QString &serialNumber) const;

        //! Return number of revoked certificates.
        qsizetype getRevokedCount() const;

    public:

        //! Normalize hex serial number: remove colons and leading zeros, convert to upper case.
        static QString normalizeSerialNumber(const QString &serialNumber);

        //! Parse OpenSSL CA database and return normalized serial numbers of revoked certificates.
        //! Each line has tab separated fields: status (V, R or E), expiry, revocation, serial, file, subject.
        static QSet<QString> parseDatabase(const QByteArray &content);

    protected:

        //! Reload database if it changed. Caller must hold the mutex.
        void reloadIfChanged() const;

};

#endif // RCL_TLS_REVOCATION_LIST_H
