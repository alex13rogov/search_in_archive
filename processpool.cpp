#include "processpool.h"

#include <QTimer>
#include <QLocalSocket>
#include <iostream>
#include <QJsonObject>
#include <QJsonDocument>

ProcessPool::ProcessPool(QObject *parent) : QObject(parent) {
    server = new QLocalServer(this);
    connect(server, &QLocalServer::newConnection, this, &ProcessPool::handleConnection);
    QLocalServer::removeServer(processpool::socketName);
    if (!server->listen(processpool::socketName)) {
        exit(1);
    }
}

ProcessPool::~ProcessPool() {
    stopAll(true);
}

void ProcessPool::stopAll(bool force) {
    for (const auto &item : _processes) {
        auto proc = item.second.get();
        if (proc && proc->state() != QProcess::NotRunning) {
            proc->terminate();
            if (!force) {
                if (!proc->waitForFinished(2000))
                    proc->kill();
            } else {
                proc->kill();
            }
        }
    }
    _processes.clear();
}

void ProcessPool::onFinished(int exitCode, QProcess::ExitStatus exitStatus) {
}

void ProcessPool::handleConnection() {
    QLocalSocket *clientConnection = server->nextPendingConnection();
    connect(clientConnection, &QLocalSocket::readyRead, this, [clientConnection, this]() {
        const auto data = clientConnection->readAll();
        processWorkerData(data);
    });
    connect(clientConnection, &QLocalSocket::disconnected, clientConnection, &QLocalSocket::deleteLater);
}

void ProcessPool::crushedSlot(const QString &workerPath, int procNumber, const QStringList &arguments, int exitCode, QProcess::ExitStatus status) {
    std::cout << QString("[ERROR] Процесс #%1 упал. Код выхода: %2, статус: %3. Строка запуска: %4 %5")
              .arg(procNumber)
              .arg(exitCode)
              .arg(int(status))
              .arg(workerPath, arguments.join(" "))
              .toStdString()
              << std::endl;
}

void ProcessPool::processWorkerData(const QByteArray &/*data*/) {

}

bool ProcessPool::isAllSuccess() const {
    return _isAllSuccess;
}

void ProcessPool::startWorker(const QString &workerPath, int procNumber, const QStringList &arguments) {
    auto proc = std::make_unique<QProcess>();
    connect(proc.get(), &QProcess::readyReadStandardOutput, this, [procNumber, proc = proc.get(), this]() {
        emit workerMessage(procNumber, QString::fromUtf8(proc->readAllStandardOutput()));
    });
    connect(
        proc.get(),
        static_cast<void (QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished),
        this,
    [this, procNumber, arguments, workerPath](int exitCode, QProcess::ExitStatus status) {
        _processes.erase(procNumber);
        if (status == QProcess::CrashExit) {
            crushedSlot(workerPath, procNumber, arguments, exitCode, status);
            return;
        }
        if (exitCode != 0) {
            std::cout << QString("[ERROR] Процесс #%1 завершился с ошибкой!! Код выхода: %2, статус: %3")
                      .arg(procNumber)
                      .arg(exitCode)
                      .arg(int(status))
                      .toStdString()
                      << std::endl;
            _isAllSuccess = false;
        }
        if (isFinished(procNumber) && _processes.empty()) {
            emit workersFinished();
        }
    });
    QObject::connect(proc.get(), &QProcess::errorOccurred, [procNumber](QProcess::ProcessError err) {
        std::cout << QString("[ERROR] Процесс #%1 завершился с ошибкой %2").arg(procNumber).arg(int(err)).toStdString() << std::endl;
    });
    std::cout << "Запускаем процесс " << workerPath.toStdString() << " " << arguments.join(" ").toStdString() << std::endl;
    proc->start(workerPath, arguments);
    if (!proc->waitForStarted(2000)) {
        std::cout << QString("[ERROR] Не удалось запустить процесс #%1").arg(procNumber).toStdString() << std::endl;
    }
    _processes[procNumber] = std::move(proc);
}

