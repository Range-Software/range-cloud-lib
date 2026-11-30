#ifndef RCL_HTTP_ACCESS_FILTER_H
#define RCL_HTTP_ACCESS_FILTER_H

#include <QHostAddress>
#include <QJsonObject>
#include <QList>
#include <QPair>
#include <QReadWriteLock>
#include <QString>
#include <QStringList>

//! IP address filter applied to incoming connections.
//!
//! One filter object can be shared by several servers, so the same rules apply on every port.
//!
//! Rules, in order of precedence:
//!  1. An address in the whitelist is always allowed.
//!  2. An address in the blacklist is always blocked.
//!  3. Any other address is allowed in mode BlockBlacklisted and blocked in mode AllowWhitelistedOnly.
//!
//! List entries are single addresses ("192.168.1.10", "::1") or subnets in CIDR notation ("10.0.0.0/8", "fd00::/8").
//! IPv4 addresses mapped to IPv6 ("::ffff:192.168.1.10") are matched as IPv4 addresses.
//! Methods are thread-safe.
class RHttpAccessFilter
{

    public:

        enum Mode
        {
            //! Allow every address except blacklisted ones.
            BlockBlacklisted = 0,
            //! Allow only whitelisted addresses.
            AllowWhitelistedOnly
        };

        typedef QPair<QHostAddress,int> Subnet;

    protected:

        //! Lock protecting the rules.
        mutable QReadWriteLock lock;

        //! Filter mode.
        Mode mode;
        //! Always allowed subnets.
        QList<Subnet> whitelist;
        //! Always blocked subnets.
        QList<Subnet> blacklist;

    public:

        //! Constructor.
        RHttpAccessFilter();

        //! Copy constructor.
        RHttpAccessFilter(const RHttpAccessFilter &accessFilter);

        //! Assignment operator. Replaces all rules at once.
        RHttpAccessFilter &operator =(const RHttpAccessFilter &accessFilter);

        //! Return filter mode.
        Mode getMode() const;

        //! Set filter mode.
        void setMode(Mode mode);

        //! Return whitelist as strings in CIDR notation.
        QStringList getWhitelist() const;

        //! Set whitelist. Throws RError if any entry is invalid; the filter is then left unchanged.
        void setWhitelist(const QStringList &whitelist);

        //! Return blacklist as strings in CIDR notation.
        QStringList getBlacklist() const;

        //! Set blacklist. Throws RError if any entry is invalid; the filter is then left unchanged.
        void setBlacklist(const QStringList &blacklist);

        //! Return true if connection from given address is allowed.
        bool isAllowed(const QHostAddress &address) const;

        //! Return copy of this filter with rules present in given Json replaced.
        //! Recognized keys are "mode", "whitelist" and "blacklist"; keys which are not present are kept.
        //! Throws RError if Json contains none of the keys or any value is invalid.
        RHttpAccessFilter updated(const QJsonObject &json) const;

        //! Return rules in Json form ({"mode": "...", "whitelist": [...], "blacklist": [...]}).
        QJsonObject toJson() const;

    public:

        static const QString modeKey;
        static const QString whitelistKey;
        static const QString blacklistKey;

        //! Convert mode to string ("blacklist" or "whitelist").
        static QString modeToString(Mode mode);

        //! Convert string to mode. Throws RError if string is not a valid mode.
        static Mode modeFromString(const QString &modeString);

        //! Parse address or subnet. Throws RError if entry is invalid.
        static Subnet parseSubnet(const QString &entry);

        //! Return true if given address is within any of the subnets.
        static bool contains(const QList<Subnet> &subnets, const QHostAddress &address);

        //! Convert IPv4 address mapped to IPv6 into plain IPv4 address.
        static QHostAddress normalizeAddress(const QHostAddress &address);

    protected:

        //! Parse list of addresses or subnets. Throws RError if any entry is invalid.
        static QList<Subnet> parseSubnets(const QStringList &entries);

        //! Parse Json array of addresses or subnets. Throws RError if any entry is invalid.
        static QList<Subnet> parseSubnets(const QJsonValue &jsonValue, const QString &key);

        //! Convert subnets to strings.
        static QStringList subnetsToStrings(const QList<Subnet> &subnets);

};

#endif // RCL_HTTP_ACCESS_FILTER_H
