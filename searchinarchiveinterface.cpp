#include "searchinarchiveinterface.h"

#include <QUuid>
#include <QDir>
#include <QFutureWatcher>
#include <QtConcurrent/QtConcurrentRun>
#include <QCoreApplication>
#include <utility>

#include "searchtask.h"

SearchInArchiveInterface::SearchInArchiveInterface(int64_t bufferSize,
        const QString &sourceArchive,
        const QString &resultArchive)
    : _bufferSize(bufferSize),
      _sourceArchive(sourceArchive),
      _resultArchive(resultArchive),
      _tempFolderName("sia_" + QUuid::createUuid().toString().replace("{", "").replace("}", "")) {    
}

int64_t SearchInArchiveInterface::bufferSize() const {
    return _bufferSize;
}

QString SearchInArchiveInterface::tmpPath() const {
    return QString("%1%2temp%2%3").arg(QCoreApplication::applicationDirPath(), QDir::separator(), _tempFolderName);
}

bool SearchInArchiveInterface::removeTmpDir() {
    QDir dir(tmpPath());
    if (dir.exists()) {
        return dir.removeRecursively();
    }
    return true;
}

bool SearchInArchiveInterface::search(QByteArray &buffer) const {
    SearchTask task(_bufferSize, "secret");
    return task.search(buffer);
}

void SearchInArchiveInterface::setTempFolderName(const QString &newTempFolderName) {
    _tempFolderName = QString("sia_%1").arg(newTempFolderName);
}

std::pair<int, int> SearchInArchiveInterface::getRangeInfo(int64_t numEntries, uint processCount, uint processIndex) const {
    int minCount = numEntries / processCount;
    int remainder = numEntries % processCount;
    int count = minCount + (remainder >= processIndex ? 1 : 0);
    int startIndex = 0;
    for (int i = 1; i < processIndex; i++) {
        startIndex += minCount + (remainder >= i ? 1 : 0);
    }
    return std::make_pair(startIndex, count);
}

uint64_t SearchInArchiveInterface::files() const {
    return _files;
}
