#include "mainwindow.h"

#include <iostream>
#include <memory>
#include <QApplication>
#include <QCommandLineParser>
#include <QFile>
#include <QThreadPool>
#include <QThread>
#include <QElapsedTimer>
#include <QUuid>
#include <QJsonObject>
#include <QJsonDocument>
#include <QObject>
#include <ostream>
#include <QLocalSocket>

#include "qthreadpool.h"
#include "qglobal.h"
#include "systemhelper.h"
#include "searchinzip.h"
#include "extractprocesspool.h"

#ifdef WIN32
#include <windows.h>
#endif

// -s d:/projects/edu/zdk20.zip -d d:/projects/edu/zdk20_4_result.zip -p 2 -l info
// -s d:/projects/edu/zdk20.zip -l info -m search -t 603f1c01-1d0a-4885-bcf1-c848558d6f81 -i 0 -c 10 -n 1
// -d d:/projects/edu/zdk20_4_result.zip -l info -m pack -t 1a262c2e-5def-4e69-9e37-5f4cb5076035

constexpr auto WORKER_PATH = "./archive_search";

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);
    QCommandLineParser parser;
    parser.setApplicationDescription("ZipSearch");
    parser.addHelpOption();

    QCommandLineOption sourceOption(QStringList() << "s"
                                                  << "source",
                                    QCoreApplication::translate("main", "Path to source zip file."),
                                    QCoreApplication::translate("main", "source"));
    QCommandLineOption destinationOption(QStringList() << "d"
                                                       << "destination",
                                         QCoreApplication::translate("main", "Path to result zip file."),
                                         QCoreApplication::translate("main", "destination"));
    QCommandLineOption logOption(QStringList() << "l"
                                               << "log",
                                 QCoreApplication::translate("main", "Log level."),
                                 QCoreApplication::translate("main", "log"));
    QCommandLineOption modeOption(QStringList() << "m"
                                                << "mode",
                                  QCoreApplication::translate("main", "Operating mode."),
                                  QCoreApplication::translate("main", "mode"));
    QCommandLineOption startIndexOption(QStringList() << "i"
                                                      << "start-index",
                                        QCoreApplication::translate("main", "Start index for extract"),
                                        QCoreApplication::translate("main", "start-index"));
    QCommandLineOption countFilesOption(QStringList() << "c"
                                                      << "files-count",
                                        QCoreApplication::translate("main", "Count extract files"),
                                        QCoreApplication::translate("main", "files-count"));
    QCommandLineOption procCountOption(QStringList() << "p"
                                                     << "proc-count",
                                       QCoreApplication::translate("main", "Extract proc count"),
                                       QCoreApplication::translate("main", "proc-count"));
    QCommandLineOption procIndexOption(QStringList() << "n"
                                                     << "proc-number",
                                       QCoreApplication::translate("main", "Worker proc number"),
                                       QCoreApplication::translate("main", "proc-number"));
    QCommandLineOption tmpFolderNameOption(QStringList() << "t"
                                                         << "tmp-folder",
                                           QCoreApplication::translate("main", "Temp folder name"),
                                           QCoreApplication::translate("main", "tmp-folder"));

    parser.addOption(sourceOption);
    parser.addOption(destinationOption);
    parser.addOption(logOption);
    parser.addOption(modeOption);
    parser.addOption(startIndexOption);
    parser.addOption(countFilesOption);
    parser.addOption(procCountOption);
    parser.addOption(tmpFolderNameOption);
    parser.addOption(procIndexOption);

    parser.process(a);

    const QString sourceFilePath = parser.isSet(sourceOption) ? parser.value(sourceOption) : "";
    const QString destinationFilePath = parser.isSet(destinationOption) ? parser.value(destinationOption) : "";
    const QString logLevel = parser.isSet(logOption) ? parser.value(logOption) : "error";
    const QString mode = parser.isSet(modeOption) ? parser.value(modeOption) : "main";
    const int64_t maxByteArraySize = 1024 * 1024 * 1024;
    if (!sourceFilePath.isEmpty()) {
#ifdef WIN32
        SetConsoleOutputCP(CP_UTF8);
#endif
        if (!QFile::exists(sourceFilePath)) {
            std::cout << "Source file does not exists" << std::endl;
            return 1;
        }
        QElapsedTimer timer;
        timer.start();

        if (mode == "main") {
            const QString tempFolderName = QUuid::createUuid().toString().replace("{", "").replace("}", "");
            ExtractProcessPool pool;
            QObject::connect(&a, &QCoreApplication::aboutToQuit, &a, [&]() { pool.stopAll(); });
            auto archiveWorker = new SearchInZip(0, sourceFilePath, destinationFilePath);
            QObject::connect(archiveWorker,
                             &SearchInArchiveInterface::finished,
                             &a,
                             [archiveWorker, &timer, destinationFilePath](bool result, QString message) {
                                 if (result) {
                                     if (!message.isEmpty()) {
                                         std::cout << message.toStdString() << std::endl;
                                     }
                                     std::cout << "Поиск успешно завершен за " << timer.elapsed() << " милисекунд"
                                               << std::endl;
                                 } else {
                                     std::cout << "[ERROR] Поиск завершился ошибкой" << std::endl;
                                 }
                                 std::cout << std::flush;
                                 delete archiveWorker;
                                 qApp->quit();
                             });
            QObject::connect(
                &pool, &ProcessPool::workerMessage, archiveWorker, [archiveWorker](int procNumber, QString message) {
                    std::cout << QString("Сообщение от процесса #%1: %2").arg(procNumber).arg(message).toStdString();
                });
            QObject::connect(&pool, &ProcessPool::workerSocketMessage, archiveWorker, [archiveWorker](QByteArray data) {
                QJsonObject message = QJsonDocument::fromJson(data).object();
                if (message.isEmpty()) {
                    std::cout << QString("[ERROR] Сообщение от процесса '%1' не является json.")
                                     .arg(QString(data))
                                     .toStdString()
                              << std::endl;
                    return;
                }
                int workerIndex = message.value("proc_index").toInt(0);
                std::cout << QString("Сообщение от процесса #%1: %2").arg(workerIndex).arg(QString(data)).toStdString();
            });
            QObject::connect(
                &pool,
                &ProcessPool::workersFinished,
                archiveWorker,
                [&timer, archiveWorker, &a, destinationFilePath, logLevel, tempFolderName, &pool]() {
                    if (!pool.isAllSuccess()) {
                        std::cout << QString("[ERROR] Не все потоки поиска завершились удачно. Упаковка отменена.")
                                         .toStdString()
                                  << std::endl;
                        std::cout << "[ERROR] Временная папка не удалена, можно запустить процессы отдельно и после "
                                     "этого запустить упаковку командой: "
                                  << WORKER_PATH << "-d " << destinationFilePath.toStdString() << " -l "
                                  << logLevel.toStdString() << " -m pack"
                                  << " -t " << tempFolderName.toStdString() << std::endl;
                        std::cout << std::flush;
                        delete archiveWorker;
                        qApp->quit();
                        return;
                    }
                    std::cout << "Поиск успешно завершены за " << timer.elapsed() << " милисекунд" << std::endl;
                    auto packPool = new ProcessPool();
                    QObject::connect(
                        packPool, &ProcessPool::workersFinished, archiveWorker, [&timer, archiveWorker, packPool]() {
                            packPool->deleteLater();
                            delete archiveWorker;
                            std::cout << "Поиск и упаковка успешно завершены за " << timer.elapsed() << " милисекунд"
                                      << std::endl;
                            qApp->quit();
                        });
                    QStringList arguments{
                        "-d", destinationFilePath, "-l", logLevel, "-m", "pack", "-t", tempFolderName};
                    packPool->startWorker(QString(WORKER_PATH), 1, arguments);
                });
            const int procCount = parser.isSet(procCountOption) ? parser.value(procCountOption).toUInt()
                                                                : QThreadPool::globalInstance()->maxThreadCount();

            QStringList arguments{
                "-s", sourceFilePath, "-l", logLevel, "-m", "search", "-i", "0", "-t", tempFolderName};
            const int numEntries = archiveWorker->getNumEntries();
            for (int i = 0; i < procCount; i++) {
                std::pair<int, int> range = archiveWorker->getRangeInfo(numEntries, procCount, i + 1);
                pool.startExtractWorker(QString(WORKER_PATH), i + 1, range.first, range.second, arguments);
            }
            return a.exec();
        }
        if (mode == "search") {
            int64_t bufferSize = qMin((SystemHelper::getOperationMemorySize() - (1024 * 1024 * 1024)) /
                                          QThreadPool::globalInstance()->maxThreadCount(),
                                      maxByteArraySize - 100);
            QLocalSocket socket;
            socket.connectToServer(processpool::socketName);
            if (!socket.waitForConnected(3000)) {
                std::cout << "Worker: Could not connect to server!" << std::endl;
            }
            auto writeToSocket = [&socket](const QJsonObject &dataObject) {
                const QByteArray data = QJsonDocument(dataObject).toJson(QJsonDocument::Compact);
                socket.write(data);
                socket.flush();
            };
            QObject::connect(&socket, &QLocalSocket::readyRead, [&socket, &a]() {
                // TODO: управляющие команды от сервера
            });
            auto archiveWorker = new SearchInZip(bufferSize, sourceFilePath, destinationFilePath);
            if (parser.isSet(tmpFolderNameOption)) {
                archiveWorker->setTempFolderName(parser.value(tmpFolderNameOption));
            }
            const int procIndex = parser.isSet(procIndexOption) ? parser.value(procIndexOption).toUInt() : 1;
            QObject::connect(archiveWorker,
                             &SearchInArchiveInterface::errorMessage,
                             &a,
                             [&writeToSocket, procIndex](int code, QString message) {
                                 std::cout << "[ERROR] message = " << message.toStdString() << ", code = " << code
                                           << std::endl;
                             });
            QObject::connect(
                archiveWorker, &SearchInArchiveInterface::extractFile, &a, [&writeToSocket, procIndex](int index) {
                    writeToSocket(QJsonObject{
                        {"proc_index", procIndex}, {"type", "system"}, {"system", "extract"}, {"index", index}});
                });
            const int count = parser.isSet(countFilesOption) ? parser.value(countFilesOption).toInt() : -1;
            QObject::connect(archiveWorker,
                             &SearchInArchiveInterface::finishedSearch,
                             &a,
                             [archiveWorker, timer, destinationFilePath, count](bool result) {
                                 const QString message =
                                     result
                                         ? QString("Поиск успешно завершен за %1 милисекунд, найдено: %2 в %3 файлах")
                                               .arg(timer.elapsed())
                                               .arg(archiveWorker->files())
                                               .arg(count)
                                         : "[ERROR] Поиск завершился ошибкой";
                                 std::cout << message.toStdString() << std::endl;
                                 delete archiveWorker;
                                 qApp->exit(result ? 0 : 10);
                             });
            if (logLevel == "info") {
                QObject::connect(archiveWorker, &SearchInArchiveInterface::infoMessage, &a, [](QString message) {
                    std::cout << "[INFO] " << message.toStdString() << std::endl;
                });
            }
            const QString message = QString("Поиск запущен в архиве %1").arg(sourceFilePath);
            writeToSocket(QJsonObject{{"type", "message"}, {"message", message}});
            const int startIndex = parser.isSet(startIndexOption) ? parser.value(startIndexOption).toInt() : 0;
            const QString destinationFilePath = parser.isSet(destinationOption) ? parser.value(destinationOption) : "";
            archiveWorker->extract(startIndex, count);
            return a.exec();
        }
    }
    if (mode == "pack") {
        const int64_t bufferSize = qMin((SystemHelper::getOperationMemorySize() - (1024 * 1024 * 1024)) /
                                            QThreadPool::globalInstance()->maxThreadCount(),
                                        maxByteArraySize - 100);
        auto archiveWorker = std::make_unique<SearchInZip>(bufferSize, sourceFilePath, destinationFilePath);
        if (parser.isSet(tmpFolderNameOption)) {
            archiveWorker->setTempFolderName(parser.value(tmpFolderNameOption));
        } else {
            std::cout << "Не указана временная папка" << std::endl;
            return 1;
        }
        if (archiveWorker->packFromFolder(archiveWorker->tmpPath())) {
            archiveWorker->removeTmpDir();
            std::cout << "Результаты поиска успешно упакованы в архив " << archiveWorker->tmpPath().toStdString()
                      << std::endl;
            std::cout << std::flush;
            return 0;
        }
        std::cout << "[ERROR] Ошибка упаковки результатов поиска в архив " << archiveWorker->tmpPath().toStdString()
                  << std::endl;
        return 1;
    }
    //    MainWindow w;
    //    w.showMaximized();
    return a.exec();
}
