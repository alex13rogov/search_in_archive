#ifndef TESTSEARCHINZIP_H
#define TESTSEARCHINZIP_H

#include <QObject>
#include <QtTest/QtTest>

class TestSearchInZip : public QObject {
    Q_OBJECT

private slots:
    void testRun_GetRangeInfo1_1();
    void testRun_GetRangeInfo1_N();
    void testRun_GetRangeInfo2_N();
    void testRun_GetRangeInfoPreLast_N();
    void testRun_GetRangeInfoLast_N();
    void testRun_GetRangeInfoProcessMoreThanFiles1_N();
    void testRun_GetRangeInfoProcessMoreThanFilesLast_N();
};

// QTEST_MAIN(TestSearchInZip)

#endif  // TESTSEARCHINZIP_H
