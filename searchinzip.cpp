#include "searchinzip.h"

#include <QDir>
#include <QDirIterator>
#include <QtConcurrent/QtConcurrentRun>
#include <QFutureSynchronizer>
#include <utility>

SearchInZip::SearchInZip(int64_t bufferSize, const QString &sourceArchive, const QString &resultArchive)
    : SearchInArchiveInterface(bufferSize, sourceArchive, resultArchive) {
}

bool SearchInZip::extract(int startIndex, int count) {
    int error = 0;
    zip_t *zip = zip_open(_sourceArchive.toUtf8().constData(), ZIP_RDONLY, &error);
    if (!zip) {
        zip_error_t errorStruct;
        zip_error_init_with_code(&errorStruct, error);
        emit errorMessage(1,
                          tr("Не удалось открыть zip архив %1. Ошибка: %2")
                          .arg(_sourceArchive, QString(zip_error_strerror(&errorStruct))));
        return false;
    }
    zip_int64_t numEntries = zip_get_num_entries(zip, 0);
    if (count < 0) {
        count = numEntries;
    }
    auto sync = new QFutureSynchronizer<int>();
    sync->setCancelOnWait(true);
    const auto lastIndex = qMin(static_cast<zip_int64_t>(startIndex + count), numEntries);
    emit infoMessage(tr("Начинаем перебирать файлы в архиве %1 размером %2 файлов начиная с %3 количество %4")
                     .arg(_sourceArchive)
                     .arg(numEntries)
                     .arg(startIndex)
                     .arg(count));
    _filesCount = count;

    for (zip_uint64_t i = startIndex; i < lastIndex; i++) {
        if (_stop) {
            break;
        }
        const char *name = zip_get_name(zip, i, 0);
        if (!name) {
            emit errorMessage(
                1,
                tr("Не удалось получить имя файла #%1 из архива. Ошибка: %2").arg(i).arg(QString(zip_strerror(zip))));
            return false;
        }
        zip_stat_t stat;
        if (zip_stat_index(zip, i, 0, &stat) != 0) {
            emit errorMessage(
                1, tr("Не удалось получить информацию о файле %1 из архива. Ошибка: %2").arg(name, zip_strerror(zip)));
            return false;
        }
        zip_file_t *zfile = zip_fopen(zip, name, 0);
        if (!zfile) {
            emit errorMessage(1, tr("Не удалось открыть файл %1 из архива. Ошибка: %2").arg(name, zip_strerror(zip)));
            return false;
        }
        const QString tempFilePath = QString("%1%2%3").arg(tmpPath(), QDir::separator(), QString(name));
//        emit errorMessage(0, QString("Started extractAndCheckFile: index = %1 and fileName = %2, size = %3")
//                         .arg(i)
//                         .arg(name)
//                         .arg(stat.size));
        auto watcher = new QFutureWatcher<int>();
        connect(watcher, &QFutureWatcher<int>::finished, this, [watcher, this, zip, zfile, sync, i]() {
            zip_fclose(zfile);
            if (watcher->result() < 0) {
                _stop = true;
                delete sync;
                emit finishedSearch(false);
                return;
            }
            emit extractFile(i);
            _filesCount--;
            if (_filesCount == 0) {
                if (sync) {
                    delete sync;
                }
                zip_close(zip);
                emit finishedSearch(true);
            }
            watcher->deleteLater();
        });
        auto future = QtConcurrent::run(this, &SearchInZip::extractAndCheckFile, stat.size, zfile, tempFilePath);
        watcher->setFuture(future);
        sync->addFuture(future);
    }
    return _stop ? false : true;
}

int SearchInZip::getNumEntries() const {
    int error = 0;
    zip_t *zip = zip_open(_sourceArchive.toUtf8().constData(), ZIP_RDONLY, &error);
    if (!zip) {
        zip_error_t errorStruct;
        zip_error_init_with_code(&errorStruct, error);
        return -1;
    }
    zip_int64_t numEntries = zip_get_num_entries(zip, 0);
    zip_close(zip);
    return static_cast<int>(numEntries);
}

bool SearchInZip::packFromFolder(const QString &folderPath) {
    int error = 0;
    if (QFile::exists(_resultArchive)) {
        QFile::remove(_resultArchive);
    }
    zip_t *zip = zip_open(_resultArchive.toUtf8().constData(), ZIP_CREATE | ZIP_EXCL, &error);
    if (!zip) {
        zip_error_t errorStruct;
        zip_error_init_with_code(&errorStruct, error);
        emit errorMessage(1,
                          tr("Не удалось создать zip архив %1. Ошибка: %2")
                          .arg(_resultArchive, QString(zip_error_strerror(&errorStruct))));
        return false;
    }

    QDirIterator it(folderPath, QDir::Files, QDirIterator::Subdirectories);
    const int basePathLength = QDir(folderPath).absolutePath().length() + 1;
    bool hasError = false;
    while (it.hasNext()) {
        QString filePath = it.next();
        QFile file(filePath);

        if (!file.open(QIODevice::ReadOnly)) {
            emit errorMessage(
                1, tr("Ошибка при открытии файла '%1' для чтения: %2").arg(filePath, file.errorString()));
            hasError = true;
            break;
        }
        QString relativePath = filePath.mid(basePathLength).replace("\\", "/");
        zip_source_t *source = zip_source_file(zip, filePath.toUtf8().constData(), 0, 0);
        if (!source) {
            emit errorMessage(
                1, tr("Ошибка при создании файла '%1': %2").arg(filePath, QString(zip_strerror(zip))));
            file.close();
            hasError = true;
            break;
        }

        if (zip_file_add(zip, relativePath.toUtf8().constData(), source, ZIP_FL_OVERWRITE) < 0) {
            emit errorMessage(
                1, tr("Не удалось добавить файл '%1' в zip-архив: %2").arg(filePath, QString(zip_strerror(zip))));
            zip_source_free(source);
            file.close();
            hasError = true;
            break;
        }
        file.close();
    }

    if (zip_close(zip) < 0) {
        emit errorMessage(
            1, tr("Не удалось закрыть zip архив '%1': %2").arg(_resultArchive, QString(zip_strerror(zip))));
        return false;
    }
    return !hasError;
}

bool SearchInZip::createFoldersPath(const QString &filePath) {
    QDir dir(QFileInfo(filePath).absoluteDir());
    if (dir.exists()) {
        return true;
    }
    if (!dir.mkpath(".") && !dir.exists()) {
        emit errorMessage(1, tr("Не удалось создать путь %1.").arg(dir.absolutePath()));
        return false;
    }
    return true;
}

int SearchInZip::extractAndCheckFile(int64_t fileSize, zip_file_t *zfile, const QString &tempFilePath) {
    if (!createFoldersPath(tempFilePath)) {
        return -3;
    }    
    QFile tempFile(tempFilePath);
    if (!tempFile.open(QIODevice::WriteOnly)) {
        emit errorMessage(1, tr("Не удалось сохранить файл %1 [%3]. Ошибка: %2").arg(tempFilePath, tempFile.errorString()));
        return -4;
    }
    QByteArray buffer(_bufferSize < fileSize ? _bufferSize : fileSize, '0');
    zip_int64_t n = 0, offset = 0;
    bool founded = false;

    while ((n = zip_fread(zfile, buffer.data(), _bufferSize)) > 0) {
        if (!founded) {
            founded = search(buffer);
        }
        tempFile.write(buffer.data(), n);
        offset += n;
        if (offset < fileSize) {
            buffer.resize(_bufferSize < (fileSize - offset) ? _bufferSize : fileSize - offset);
        }
    }
    tempFile.close();
    if (!founded) {
        tempFile.remove();
    } else {
        _files++;
        emit foundInFile(tempFilePath);
    }
    return founded ? 1 : 0;
}
