#include "testsearchinzip.h"
#include "testsearchtask.h"
#include <QtTest>

int main(int argc, char *argv[]) {
    int status = 0;
    {
        TestSearchTask tst;
        status |= QTest::qExec(&tst, argc, argv);
        TestSearchInZip searchInZip;
        status |= QTest::qExec(&searchInZip, argc, argv);
    }
    return status;
}
