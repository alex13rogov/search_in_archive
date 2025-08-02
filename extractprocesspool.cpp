#include "extractprocesspool.h"

#include <iostream>
#include <QTimer>
#include <QJsonDocument>
#include <QJsonObject>

ExtractProcessPool::ExtractProcessPool(QObject *parent) : ProcessPool{parent} {
}

void ExtractProcessPool::startExtractWorker(
    const QString &workerPath, int procNumber, int startIndex, int count, QStringList arguments) {
    auto item = _ranges.find(procNumber);
    if (item == _ranges.end()) {
        _ranges[procNumber] = processRange(startIndex, startIndex + count - 1, startIndex - 1);
    } else {
        item->second.startIndex = startIndex;
        item->second.lastIndex = startIndex + count - 1;
        item->second.currentIndex = startIndex - 1;
    }
    int index = arguments.indexOf("-i");
    if (index >= 0) {
        arguments.removeAt(index + 1);
        arguments.removeAt(index);
    }
    index = arguments.indexOf("-c");
    if (index >= 0) {
        arguments.removeAt(index + 1);
        arguments.removeAt(index);
    }
    index = arguments.indexOf("-n");
    if (index >= 0) {
        arguments.removeAt(index + 1);
        arguments.removeAt(index);
    }
    startWorker(workerPath,
                procNumber,
                arguments << "-i" << QString::number(startIndex) << "-c" << QString::number(count) << "-n"
                          << QString::number(procNumber));
}

void ExtractProcessPool::crushedSlot(const QString &workerPath,
                                     int procNumber,
                                     const QStringList &arguments,
                                     int exitCode,
                                     QProcess::ExitStatus status) {
    ProcessPool::crushedSlot(workerPath, procNumber, arguments, exitCode, status);
    //std::cout << "Процесс #" << procNumber << ", start_count = " << _ranges[procNumber].startCount << std::endl;
    if (0 >= --_ranges[procNumber].startCount) {
        _ranges.erase(procNumber);
        _isAllSuccess = false;
        if (isFinished(procNumber) && _processes.empty()) {
            emit workersFinished();
        }
        return;
    }
    QTimer::singleShot(1000, this, [this, procNumber, arguments, workerPath]() {
        startExtractWorker(workerPath,
                           procNumber,
                           _ranges[procNumber].currentIndex + 1,
                           _ranges[procNumber].lastIndex - _ranges[procNumber].currentIndex,
                           arguments);
        std::cout << QString("Автоматический перезапуск процесса #%1 после падения").arg(procNumber).toStdString()
                  << std::endl;
    });
}

bool ExtractProcessPool::isFinished(int endProcNumber) {
    _ranges.erase(endProcNumber);
    return _ranges.size() == 0;
}

void ExtractProcessPool::processWorkerData(const QByteArray &data) {
    QJsonParseError err;
    const QStringList splitData = QString(data).replace("}{", "}:delimeter:{").split(":delimeter:");
    for (const auto &item : qAsConst(splitData)) {
        QJsonObject message = QJsonDocument::fromJson(item.toUtf8(), &err).object();
        if (message.isEmpty()) {
            std::cout
                << QString("[ERROR] Сообщение от процесса '%1' не является json.").arg(QString(data)).toStdString()
                << std::endl;
            return;
        }
        const auto workerIndex = message.value("proc_index").toInt(0);
        if (message.value("type") == "system") {
            if (message.value("system") == "extract") {
                // std::cout << "ВАЖНО: процесс: " << workerIndex << " индекс обработанного файла "
                //           << message.value("index").toInt() << std::endl;
                _ranges.at(workerIndex).currentIndex = message.value("index").toInt();
                return;
            }
        }
    }
}
