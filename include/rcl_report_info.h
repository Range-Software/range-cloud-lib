#ifndef RCL_REPORT_INFO_H
#define RCL_REPORT_INFO_H

#include <QDateTime>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QUuid>

#include "rcl_report_record.h"

//! Report stored on the cloud server: submitted report record together with
//! information recorded by the server when the report was received.
class RReportInfo
{

    public:

        //! Maximum number of comment characters included in the summary.
        static constexpr qsizetype commentPreviewLength = 120;

    protected:

        //! Report ID.
        QUuid id;
        //! Name of the user who submitted the report.
        QString user;
        //! Address from which the report was submitted.
        QString address;
        //! Date and time when the server received the report.
        QDateTime receivedDateTime;
        //! Report size in bytes (UTF-8).
        qint64 size;
        //! Submitted report record.
        RReportRecord record;

    public:

        //! Constructor.
        RReportInfo();

        //! Return const reference to report ID.
        const QUuid &getId() const;

        //! Set new report ID.
        void setId(const QUuid &id);

        //! Return const reference to user name.
        const QString &getUser() const;

        //! Set new user name.
        void setUser(const QString &user);

        //! Return const reference to address.
        const QString &getAddress() const;

        //! Set new address.
        void setAddress(const QString &address);

        //! Return const reference to date and time when the report was received.
        const QDateTime &getReceivedDateTime() const;

        //! Set new date and time when the report was received.
        void setReceivedDateTime(const QDateTime &receivedDateTime);

        //! Return report size in bytes. Known also if the object was created from a summary.
        qint64 getSize() const;

        //! Return const reference to report record.
        //! If the object was created from a summary, the report is empty and the comment holds only its beginning.
        const RReportRecord &getRecord() const;

        //! Set new report record.
        void setRecord(const RReportRecord &record);

        //! Create report info object from Json (full or summary).
        static RReportInfo fromJson(const QJsonObject &json);

        //! Create list of report info objects from response Json ("reports" array).
        static QList<RReportInfo> listFromJson(const QJsonObject &json);

        //! Create Json including the whole report record.
        QJsonObject toJson() const;

        //! Create Json without the report content.
        QJsonObject toSummaryJson() const;

};

#endif // RCL_REPORT_INFO_H
