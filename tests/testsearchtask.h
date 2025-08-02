#ifndef TESTSEARCHINTASK_H
#define TESTSEARCHINTASK_H

#include <QObject>
#include <QtTest/QtTest>

class TestSearchTask : public QObject {
    Q_OBJECT

private slots:
    void testRun_FoundStringInFile();
    void testRun_FoundStringInBuffer();
    void testRun_NotFoundStringInBuffer();
    void testRun_NotFoundString();

};

// QTEST_MAIN(TestSearchTask)

#endif  // TESTSEARCHINTASK_H
