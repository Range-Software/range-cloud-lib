#include <QJsonArray>
#include <QReadLocker>
#include <QWriteLocker>

#include <rbl_error.h>

#include "rcl_http_access_filter.h"

const QString RHttpAccessFilter::modeKey = "mode";
const QString RHttpAccessFilter::whitelistKey = "whitelist";
const QString RHttpAccessFilter::blacklistKey = "blacklist";

RHttpAccessFilter::RHttpAccessFilter()
    : mode{BlockBlacklisted}
{

}

RHttpAccessFilter::RHttpAccessFilter(const RHttpAccessFilter &accessFilter)
{
    QReadLocker locker(&accessFilter.lock);
    this->mode = accessFilter.mode;
    this->whitelist = accessFilter.whitelist;
    this->blacklist = accessFilter.blacklist;
}

RHttpAccessFilter &RHttpAccessFilter::operator =(const RHttpAccessFilter &accessFilter)
{
    if (this == &accessFilter)
    {
        return (*this);
    }

    Mode newMode;
    QList<Subnet> newWhitelist;
    QList<Subnet> newBlacklist;
    {
        QReadLocker locker(&accessFilter.lock);
        newMode = accessFilter.mode;
        newWhitelist = accessFilter.whitelist;
        newBlacklist = accessFilter.blacklist;
    }

    QWriteLocker locker(&this->lock);
    this->mode = newMode;
    this->whitelist = newWhitelist;
    this->blacklist = newBlacklist;
    return (*this);
}

RHttpAccessFilter::Mode RHttpAccessFilter::getMode() const
{
    QReadLocker locker(&this->lock);
    return this->mode;
}

void RHttpAccessFilter::setMode(Mode mode)
{
    QWriteLocker locker(&this->lock);
    this->mode = mode;
}

QStringList RHttpAccessFilter::getWhitelist() const
{
    QReadLocker locker(&this->lock);
    return RHttpAccessFilter::subnetsToStrings(this->whitelist);
}

void RHttpAccessFilter::setWhitelist(const QStringList &whitelist)
{
    QList<Subnet> subnets = RHttpAccessFilter::parseSubnets(whitelist);
    QWriteLocker locker(&this->lock);
    this->whitelist = subnets;
}

QStringList RHttpAccessFilter::getBlacklist() const
{
    QReadLocker locker(&this->lock);
    return RHttpAccessFilter::subnetsToStrings(this->blacklist);
}

void RHttpAccessFilter::setBlacklist(const QStringList &blacklist)
{
    QList<Subnet> subnets = RHttpAccessFilter::parseSubnets(blacklist);
    QWriteLocker locker(&this->lock);
    this->blacklist = subnets;
}

bool RHttpAccessFilter::isAllowed(const QHostAddress &address) const
{
    if (address.isNull())
    {
        return false;
    }

    QHostAddress hostAddress = RHttpAccessFilter::normalizeAddress(address);

    QReadLocker locker(&this->lock);

    if (RHttpAccessFilter::contains(this->whitelist,hostAddress))
    {
        return true;
    }
    if (RHttpAccessFilter::contains(this->blacklist,hostAddress))
    {
        return false;
    }
    return (this->mode == BlockBlacklisted);
}

RHttpAccessFilter RHttpAccessFilter::updated(const QJsonObject &json) const
{
    if (!json.contains(RHttpAccessFilter::modeKey) &&
        !json.contains(RHttpAccessFilter::whitelistKey) &&
        !json.contains(RHttpAccessFilter::blacklistKey))
    {
        throw RError(RError::InvalidInput,R_ERROR_REF,
                     "IP filter update must contain at least one of \"%s\", \"%s\" or \"%s\".",
                     RHttpAccessFilter::modeKey.toUtf8().constData(),
                     RHttpAccessFilter::whitelistKey.toUtf8().constData(),
                     RHttpAccessFilter::blacklistKey.toUtf8().constData());
    }

    RHttpAccessFilter accessFilter(*this);

    if (json.contains(RHttpAccessFilter::modeKey))
    {
        const QJsonValue value = json.value(RHttpAccessFilter::modeKey);
        if (!value.isString())
        {
            throw RError(RError::InvalidInput,R_ERROR_REF,"IP filter \"%s\" must be a string.",RHttpAccessFilter::modeKey.toUtf8().constData());
        }
        accessFilter.mode = RHttpAccessFilter::modeFromString(value.toString());
    }
    if (json.contains(RHttpAccessFilter::whitelistKey))
    {
        accessFilter.whitelist = RHttpAccessFilter::parseSubnets(json.value(RHttpAccessFilter::whitelistKey),RHttpAccessFilter::whitelistKey);
    }
    if (json.contains(RHttpAccessFilter::blacklistKey))
    {
        accessFilter.blacklist = RHttpAccessFilter::parseSubnets(json.value(RHttpAccessFilter::blacklistKey),RHttpAccessFilter::blacklistKey);
    }

    return accessFilter;
}

QJsonObject RHttpAccessFilter::toJson() const
{
    QReadLocker locker(&this->lock);
    QJsonObject json;
    json[RHttpAccessFilter::modeKey] = RHttpAccessFilter::modeToString(this->mode);
    json[RHttpAccessFilter::whitelistKey] = QJsonArray::fromStringList(RHttpAccessFilter::subnetsToStrings(this->whitelist));
    json[RHttpAccessFilter::blacklistKey] = QJsonArray::fromStringList(RHttpAccessFilter::subnetsToStrings(this->blacklist));
    return json;
}

QString RHttpAccessFilter::modeToString(Mode mode)
{
    switch (mode)
    {
        case AllowWhitelistedOnly:
        {
            return QStringLiteral("whitelist");
        }
        case BlockBlacklisted:
        default:
        {
            return QStringLiteral("blacklist");
        }
    }
}

RHttpAccessFilter::Mode RHttpAccessFilter::modeFromString(const QString &modeString)
{
    const QString value = modeString.trimmed().toLower();
    if (value == QStringLiteral("blacklist"))
    {
        return BlockBlacklisted;
    }
    if (value == QStringLiteral("whitelist"))
    {
        return AllowWhitelistedOnly;
    }
    throw RError(RError::InvalidInput,R_ERROR_REF,
                 "Invalid IP filter mode \"%s\". Valid values are \"blacklist\" and \"whitelist\".",
                 modeString.toUtf8().constData());
}

RHttpAccessFilter::Subnet RHttpAccessFilter::parseSubnet(const QString &entry)
{
    const QString value = entry.trimmed();

    if (!value.contains('/'))
    {
        QHostAddress address(value);
        if (address.isNull())
        {
            throw RError(RError::InvalidInput,R_ERROR_REF,"Invalid IP address \"%s\".",entry.toUtf8().constData());
        }
        address = RHttpAccessFilter::normalizeAddress(address);
        return Subnet(address,(address.protocol() == QAbstractSocket::IPv4Protocol) ? 32 : 128);
    }

    Subnet subnet = QHostAddress::parseSubnet(value);
    if (subnet.first.isNull() || subnet.second < 0)
    {
        throw RError(RError::InvalidInput,R_ERROR_REF,"Invalid IP subnet \"%s\".",entry.toUtf8().constData());
    }
    return subnet;
}

bool RHttpAccessFilter::contains(const QList<Subnet> &subnets, const QHostAddress &address)
{
    for (const Subnet &subnet : subnets)
    {
        if (address.isInSubnet(subnet))
        {
            return true;
        }
    }
    return false;
}

QHostAddress RHttpAccessFilter::normalizeAddress(const QHostAddress &address)
{
    if (address.protocol() == QAbstractSocket::IPv6Protocol)
    {
        bool isIPv4 = false;
        quint32 ipv4Address = address.toIPv4Address(&isIPv4);
        if (isIPv4)
        {
            return QHostAddress(ipv4Address);
        }
    }
    return address;
}

QList<RHttpAccessFilter::Subnet> RHttpAccessFilter::parseSubnets(const QStringList &entries)
{
    QList<Subnet> subnets;
    subnets.reserve(entries.size());
    for (const QString &entry : entries)
    {
        subnets.append(RHttpAccessFilter::parseSubnet(entry));
    }
    return subnets;
}

QList<RHttpAccessFilter::Subnet> RHttpAccessFilter::parseSubnets(const QJsonValue &jsonValue, const QString &key)
{
    if (!jsonValue.isArray())
    {
        throw RError(RError::InvalidInput,R_ERROR_REF,"IP filter \"%s\" must be an array of strings.",key.toUtf8().constData());
    }
    QStringList entries;
    const QJsonArray jsonArray = jsonValue.toArray();
    for (const QJsonValue &value : jsonArray)
    {
        if (!value.isString())
        {
            throw RError(RError::InvalidInput,R_ERROR_REF,"IP filter \"%s\" must be an array of strings.",key.toUtf8().constData());
        }
        entries.append(value.toString());
    }
    return RHttpAccessFilter::parseSubnets(entries);
}

QStringList RHttpAccessFilter::subnetsToStrings(const QList<Subnet> &subnets)
{
    QStringList entries;
    entries.reserve(subnets.size());
    for (const Subnet &subnet : subnets)
    {
        entries.append(subnet.first.toString() + "/" + QString::number(subnet.second));
    }
    return entries;
}
