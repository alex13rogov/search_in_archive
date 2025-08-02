#ifndef EXTRACTPROCESSPOOL_H
#define EXTRACTPROCESSPOOL_H

#include "processpool.h"
#include <QObject>

struct processRange {
    int startIndex = -1;
    int lastIndex = -1;
    int currentIndex = -1;
    int startCount = 3;

    processRange() = default;
    processRange(int start, int last, int current = -1, int count = 3)
        : startIndex(start), lastIndex(last), currentIndex(current), startCount(count) {}
};

class ExtractProcessPool : public ProcessPool {
public:
    explicit ExtractProcessPool(QObject *parent = nullptr);
    void startExtractWorker(const QString &workerPath, int procNumber, int startIndex, int count, QStringList arguments);

protected slots:
    void crushedSlot(const QString &workerPath, int procNumber, const QStringList &arguments, int exitCode, QProcess::ExitStatus status) override;

protected:
    bool isFinished(int endProcNumber) override;
    void processWorkerData(const QByteArray &data) override;
    std::unordered_map<int, processRange> _ranges;
};

#endif // EXTRACTPROCESSPOOL_H
