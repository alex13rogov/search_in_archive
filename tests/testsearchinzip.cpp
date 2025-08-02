#include "testsearchinzip.h"

#include "../searchinzip.h"

void TestSearchInZip::testRun_GetRangeInfo1_1() {
    SearchInZip search(0, "", "");
    std::pair<int, int> result = search.getRangeInfo(18, 1, 1);
    QVERIFY(result.first == 0 && result.second == 18);
}

void TestSearchInZip::testRun_GetRangeInfo1_N() {
    SearchInZip search(0, "", "");
    std::pair<int, int> result = search.getRangeInfo(18, 5, 1);
    QVERIFY(result.first == 0 && result.second == 4);
}

void TestSearchInZip::testRun_GetRangeInfo2_N() {
    SearchInZip search(0, "", "");
    std::pair<int, int> result = search.getRangeInfo(18, 5, 2);
    QVERIFY(result.first == 4 && result.second == 4);
}

void TestSearchInZip::testRun_GetRangeInfoPreLast_N() {
    SearchInZip search(0, "", "");
    std::pair<int, int> result = search.getRangeInfo(18, 5, 4);
    QVERIFY(result.first == 12 && result.second == 3);
}

void TestSearchInZip::testRun_GetRangeInfoLast_N() {
    SearchInZip search(0, "", "");
    std::pair<int, int> result = search.getRangeInfo(18, 5, 5);
    QVERIFY(result.first == 15 && result.second == 3);
}

void TestSearchInZip::testRun_GetRangeInfoProcessMoreThanFiles1_N() {
    SearchInZip search(0, "", "");
    std::pair<int, int> result = search.getRangeInfo(2, 5, 1);
    QVERIFY(result.first == 0 && result.second == 1);
}

void TestSearchInZip::testRun_GetRangeInfoProcessMoreThanFilesLast_N() {
    SearchInZip search(0, "", "");
    std::pair<int, int> result = search.getRangeInfo(2, 5, 5);
    QVERIFY(result.first == 2 && result.second == 0);
}
