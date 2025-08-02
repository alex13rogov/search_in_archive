#include "searchtask.h"

#include <QFile>

SearchTask::SearchTask(int64_t bufferSize, const QString &filePath, const QString &searchString)
    : _bufferSize(bufferSize), _filePath(filePath) {
    if (!searchString.isEmpty()) {
        addSearchString(searchString);
    }
}

SearchTask::SearchTask(int64_t bufferSize, const QString &searchString) : _bufferSize(bufferSize) {
    if (!searchString.isEmpty()) {
        addSearchString(searchString);
    }
}

void SearchTask::addSearchString(const QString &searchString) {
    _searchStrings << searchString.toUtf8();
    _maxSearchStringSize = qMax(_maxSearchStringSize, _searchStrings[_searchStrings.count() - 1].count());
}

const QList<QByteArray> &SearchTask::searchStrings() const {
    return _searchStrings;
}

bool SearchTask::search(QFile &file) {
    QByteArray buffer;
    QByteArray prevBufferEnd(_maxSearchStringSize, '0');
    bool found = false;
    while (!file.atEnd()) {
        buffer = file.read(_bufferSize);
        for (const auto &searchString : qAsConst(_searchStrings)) {
            buffer = prevBufferEnd.right(searchString.count()) + buffer;
            if (buffer.contains(searchString)) {
                found = true;
                emit stringFound(_filePath, searchString);
                break;
            }
            buffer.remove(0, searchString.count());
        }
        if (found) {
            break;
        }
        prevBufferEnd = buffer.right(_maxSearchStringSize);
    }
    return found;
}

bool SearchTask::search(QByteArray &buffer) {
    if (_prevBufferEnd.isEmpty()) {
        _prevBufferEnd = QByteArray(_maxSearchStringSize, '0');
    }
    bool found = false;
    for (const auto &searchString : qAsConst(_searchStrings)) {
        buffer = _prevBufferEnd.right(searchString.count()) + buffer;
        if (buffer.contains(searchString)) {
            found = true;
            emit stringFound(_filePath, searchString);
            buffer.remove(0, searchString.count());
            break;
        }
        buffer.remove(0, searchString.count());
    }
    _prevBufferEnd = buffer.right(_maxSearchStringSize);
    return found;
}
