#include <QJsonArray>

#include "rcl_report_info.h"

RReportInfo::RReportInfo()
    : size{0}
{

}

const QUuid &RReportInfo::getId() const
{
    return this->id;
}

void RReportInfo::setId(const QUuid &id)
{
    this->id = id;
}

const QString &RReportInfo::getUser() const
{
    return this->user;
}

void RReportInfo::setUser(const QString &user)
{
    this->user = user;
}

const QString &RReportInfo::getAddress() const
{
    return this->address;
}

void RReportInfo::setAddress(const QString &address)
{
    this->address = address;
}

const QDateTime &RReportInfo::getReceivedDateTime() const
{
    return this->receivedDateTime;
}

void RReportInfo::setReceivedDateTime(const QDateTime &receivedDateTime)
{
    this->receivedDateTime = receivedDateTime;
}

qint64 RReportInfo::getSize() const
{
    return this->size;
}

const RReportRecord &RReportInfo::getRecord() const
{
    return this->record;
}

void RReportInfo::setRecord(const RReportRecord &record)
{
    this->record = record;
    this->size = record.getReport().toUtf8().size();
}

RReportInfo RReportInfo::fromJson(const QJsonObject &json)
{
    RReportInfo reportInfo;

    if (const QJsonValue &v = json["id"]; v.isString())
    {
        reportInfo.id = QUuid(v.toString());
    }
    if (const QJsonValue &v = json["user"]; v.isString())
    {
        reportInfo.user = v.toString();
    }
    if (const QJsonValue &v = json["address"]; v.isString())
    {
        reportInfo.address = v.toString();
    }
    if (const QJsonValue &v = json["received"]; v.isString())
    {
        reportInfo.receivedDateTime = QDateTime::fromString(v.toString(),Qt::ISODateWithMs);
    }
    if (const QJsonValue &v = json["record"]; v.isObject())
    {
        reportInfo.setRecord(RReportRecord::fromJson(v.toObject()));
    }
    else
    {
        // Summary: "type" and "created" have the same form as in the report record.
        QJsonObject recordJson;
        recordJson["type"] = json["type"];
        recordJson["created"] = json["created"];
        reportInfo.record = RReportRecord::fromJson(recordJson);
        reportInfo.record.setComment(json["commentPreview"].toString());
        reportInfo.size = json["size"].toInteger();
    }

    return reportInfo;
}

QList<RReportInfo> RReportInfo::listFromJson(const QJsonObject &json)
{
    QList<RReportInfo> reports;
    const QJsonArray reportsArray = json["reports"].toArray();
    reports.reserve(reportsArray.size());
    for (const QJsonValue &report : reportsArray)
    {
        reports.append(RReportInfo::fromJson(report.toObject()));
    }
    return reports;
}

QJsonObject RReportInfo::toJson() const
{
    QJsonObject json;

    json["id"] = this->id.toString(QUuid::WithoutBraces);
    json["user"] = this->user;
    json["address"] = this->address;
    json["received"] = this->receivedDateTime.toUTC().toString(Qt::ISODateWithMs);
    json["record"] = this->record.toJson();

    return json;
}

QJsonObject RReportInfo::toSummaryJson() const
{
    QJsonObject json(this->toJson());

    json["type"] = json["record"].toObject()["type"];
    json["created"] = json["record"].toObject()["created"];
    json.remove("record");
    json["size"] = this->size;
    json["commentPreview"] = this->record.getComment().left(RReportInfo::commentPreviewLength);

    return json;
}
