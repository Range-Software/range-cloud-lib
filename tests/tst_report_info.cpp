#include <QTest>
#include <QJsonArray>
#include <QTimeZone>

#include "rcl_cloud_action.h"
#include "rcl_http_message.h"
#include "rcl_report_info.h"

class tst_ReportInfo : public QObject
{
    Q_OBJECT

    private:

        static RReportInfo buildReportInfo()
        {
            RReportRecord record;
            record.setCreationDateTime(1790000000);
            record.setReport(QString::fromUtf8("Žluťoučký kůň\nsecond line"));
            record.setComment(QString(500,'c'));

            RReportInfo reportInfo;
            reportInfo.setId(QUuid("11111111-2222-3333-4444-555555555555"));
            reportInfo.setUser("alice@example.com");
            reportInfo.setAddress("127.0.0.1:1234");
            reportInfo.setReceivedDateTime(QDateTime::fromMSecsSinceEpoch(1790000001234,QTimeZone::UTC));
            reportInfo.setRecord(record);
            return reportInfo;
        }

    private slots:

        void fullJson_roundTrip()
        {
            const RReportInfo in = buildReportInfo();
            const RReportInfo out = RReportInfo::fromJson(in.toJson());

            QCOMPARE(out.getId(),in.getId());
            QCOMPARE(out.getUser(),in.getUser());
            QCOMPARE(out.getAddress(),in.getAddress());
            QCOMPARE(out.getReceivedDateTime(),in.getReceivedDateTime());
            QCOMPARE(out.getSize(),in.getRecord().getReport().toUtf8().size());
            QCOMPARE(out.getRecord().getReport(),in.getRecord().getReport());
            QCOMPARE(out.getRecord().getComment(),in.getRecord().getComment());
            QCOMPARE(out.getRecord().getCreationDateTime(),in.getRecord().getCreationDateTime());
        }

        void summaryJson_hasNoContent()
        {
            const RReportInfo in = buildReportInfo();
            const QJsonObject json = in.toSummaryJson();
            QVERIFY(!json.contains("record"));
            QVERIFY(!json.contains("report"));

            const RReportInfo out = RReportInfo::fromJson(json);
            QCOMPARE(out.getId(),in.getId());
            QCOMPARE(out.getSize(),in.getSize());
            QCOMPARE(out.getRecord().getCreationDateTime(),in.getRecord().getCreationDateTime());
            QVERIFY(out.getRecord().getReport().isEmpty());
            QCOMPARE(out.getRecord().getComment().size(),RReportInfo::commentPreviewLength);
        }

        void listFromJson()
        {
            QJsonObject json;
            json["reports"] = QJsonArray{buildReportInfo().toJson(),buildReportInfo().toSummaryJson()};
            QCOMPARE(RReportInfo::listFromJson(json).size(),2);
            QCOMPARE(RReportInfo::listFromJson(QJsonObject()).size(),0);
        }

        void actions_usePost()
        {
            // Filter is sent in the request body.
            QCOMPARE(RHttpMessage::findMethodForAction(RCloudAction::Action::ListReports::key),QHttpServerRequest::Method::Post);
            QCOMPARE(RHttpMessage::findMethodForAction(RCloudAction::Action::ReportDownload::key),QHttpServerRequest::Method::Post);
            QCOMPARE(RHttpMessage::findMethodForAction(RCloudAction::Action::ReportRemove::key),QHttpServerRequest::Method::Post);
        }
};

QTEST_APPLESS_MAIN(tst_ReportInfo)

#include "tst_report_info.moc"
