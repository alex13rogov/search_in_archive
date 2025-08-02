#include "testsearchtask.h"
#include "mockfile.h"
#include "../searchtask.h"
#include <QTemporaryFile>

void TestSearchTask::testRun_FoundStringInFile() {
    bool found = false;
    QTemporaryFile mocFile;
    if (mocFile.open()) {
        mocFile.write("This file contains the target string.");
        mocFile.flush();
        mocFile.seek(0);
        SearchTask task(8, "mock.txt", "target");
        found = task.search(mocFile);
    }
    QVERIFY(found == true);
}

void TestSearchTask::testRun_FoundStringInBuffer() {
    SearchTask task(8, "target");
    QByteArray str("This file contains the target string.");
    QVERIFY(task.search(str) == true);
}

void TestSearchTask::testRun_NotFoundStringInBuffer() {
    SearchTask task(8, "missing");
    QByteArray str("This file contains the target string.");
    QVERIFY(task.search(str) == false);
}

void TestSearchTask::testRun_NotFoundString() {
    MockFile mockFile("This file does not contain the target string.");
    SearchTask task(1024, "mock.txt", "missing");
    bool found = mockFile.hasString(task.searchStrings()[0]);
    QVERIFY(found == false);
}
