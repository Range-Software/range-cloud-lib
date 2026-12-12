#ifndef RCL_REPORT_RECORD_H
#define RCL_REPORT_RECORD_H

#include <QString>
#include <QJsonObject>

class RReportRecord
{

    public:

        //! Report type. It is stated by the sender, so it is not a proof of the report origin.
        enum Type
        {
            Unknown = 0, //!< Type is not stated (older clients) or not known to this version.
            User,        //!< Report submitted by a user.
            Crash,       //!< Report of an application which has terminated unexpectedly.
            Usage        //!< Usage report sent automatically by an application.
        };

        static constexpr uint defaultMaxReportLength = 1048576;
        static constexpr uint defaultMaxCommentLength = 1024;

    protected:

        Type type;
        qint64 creationDateTime;
        QString report;
        QString comment;

    private:

        //! Internal initialization function.
        void _init(const RReportRecord *pReportRecord = nullptr);

    public:

        //! Constructor.
        RReportRecord();

        //! Copy constructor.
        RReportRecord(const RReportRecord &reportRecord);

        //! Destructor.
        ~RReportRecord() {};

        //! Assignment operator.
        RReportRecord &operator =(const RReportRecord &reportRecord);

        //! Return report type.
        Type getType() const;

        //! Set new report type.
        void setType(Type type);

        //! Return const reference to time stamp.
        qint64 getCreationDateTime() const;

        //! Set new time stamp.
        void setCreationDateTime(qint64 creationDateTime);

        //! Return const reference to report.
        const QString &getReport() const;

        //! Set new report.
        void setReport(const QString &report);

        //! Return const reference to comment.
        const QString &getComment() const;

        //! Set new comment.
        void setComment(const QString &comment);

        //! Return key identifying the report type in Json.
        static QString typeToKey(Type type);

        //! Return report type for given key. Return Unknown if the key is not known.
        static Type typeFromKey(const QString &key);

        //! To string.
        QString toString(const char delimiter = ',') const;

        //! Create report record object from Json.
        static RReportRecord fromJson(const QJsonObject &json);

        //! Create Json from report record object.
        QJsonObject toJson() const;

};

#endif // RCL_REPORT_RECORD_H
