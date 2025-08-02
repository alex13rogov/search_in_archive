#ifndef PROCESSPOOL_H
#define PROCESSPOOL_H

#include <QObject>
#include <QProcess>
#include <QHash>
#include <QLocalServer>

#include <memory>
#include <unordered_map>

namespace processpool {
constexpr auto socketName = "archive_search";
}

class ProcessPool : public QObject {
    Q_OBJECT
public:
    explicit ProcessPool(QObject *parent = nullptr);
    ~ProcessPool();

    void stopAll(bool force = false);
    void startWorker(const QString &workerPath, int procNumber, const QStringList &arguments = {});

    bool isAllSuccess() const;

protected slots:
    void onFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void handleConnection();
    virtual void crushedSlot(const QString &workerPath, int procNumber, const QStringList &arguments, int exitCode, QProcess::ExitStatus status);

signals:
    void workerMessage(int number, QString message);
    void workerSocketMessage(QByteArray data);
    void workersFinished();

protected:
    virtual bool isFinished(int /*endProcNumber*/) {return true;}
    virtual void processWorkerData(const QByteArray &data);

    QString serverName = processpool::socketName;
    std::unordered_map<int, std::unique_ptr<QProcess>> _processes;    
    QLocalServer *server = nullptr;
    bool _isAllSuccess = true;
};

#endif  // PROCESSPOOL_H
