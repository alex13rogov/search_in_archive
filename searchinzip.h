#ifndef SEARCHINZIP_H
#define SEARCHINZIP_H

#include <libzip/zip.h>
#include "searchinarchiveinterface.h"
#include "qobjectdefs.h"
#include <QFutureWatcher>

/**
 * @brief Класс для поиска строк и распаковки файлов внутри ZIP-архива.
 *
 * Реализует функционал разархивации, поиска и упаковки файлов.
 */
class SearchInZip : public SearchInArchiveInterface {
    Q_OBJECT
public:
    /**
     * @brief Конструктор класса.
     * @param bufferSize     Размер буфера для чтения файла.
     * @param sourceArchive  Путь к исходному ZIP-архиву.
     * @param resultArchive  Путь к архиву-результату.
     */
    SearchInZip(int64_t bufferSize, const QString &sourceArchive, const QString &resultArchive);

    /**
     * @brief Получение количества файлов в архиве
     * @return int количество файлов в архиве.
     */
    int getNumEntries() const override;

    /**
     * @brief Упаковывает файлы в архив из определенной папки.
     * @return true, если упаковка прошла успешно; false — в противном случае.
     */
    bool packFromFolder(const QString &folderPath) override;

public slots:
    /**
     * @brief Распаковка архива.
     * @return true, если распаковка прошла успешно.
     */
    bool extract(int startIndex = 0, int count = -1) override;

protected:
    /**
     * @brief Создаёт полный путь директорий для извлекаемого файла.
     * @param filePath Полный путь до файла, для которого нужно создать папки.
     * @return true, если папки были созданы или уже существуют.
     */
    bool createFoldersPath(const QString &filePath);

    /**
     * @brief Извлекает файл из архива и проверяет его содержимое на наличие искомой подстроки.
     * @param fileSize      Размер извлекаемого файла.
     * @param zfile         Указатель на открытый файл из ZIP-архива.
     * @param tempFilePath  Полный путь до временного файла для сохранения извлечённого содержимого.
     * @return 0 успешно, но не найдено, 1 успешно и найдено, отрицательное значение при ошибке.
     */
    int extractAndCheckFile(int64_t fileSize, zip_file_t *zfile, const QString &tempFilePath);

    uint64_t _filesCount = 0; ///< Количество файлов в архиве.
    bool _stop = false;       ///< Флаг досрочного завершения процесса.

};

#endif  // SEARCHINZIP_H
