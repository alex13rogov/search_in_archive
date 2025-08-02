#ifndef SEARCHINARCHIVEINTERFACE_H
#define SEARCHINARCHIVEINTERFACE_H

#include <QObject>
#include <cstdint>
#include <utility>
#include <memory>

class QLocalSocket;

/**
 * @brief Интерфейс для поиска внутри архивов.
 * Предоставляет базовые методы и поля для распаковки, упаковки и поиска файлов внутри архива.
 */
class SearchInArchiveInterface : public QObject {
    Q_OBJECT
public:
    /**
     * @brief Конструктор интерфейса.
     * @param bufferSize Размер буфера для чтения данных из архива.
     * @param sourceArchive Путь к исходному архиву.
     * @param tempFolderName Имя временной папки для извлечённых файлов.
     * @param resultArchive Путь к архиву для результатов.
     */
    SearchInArchiveInterface(int64_t bufferSize,
                             const QString &sourceArchive,
                             const QString &resultArchive);

    /**
     * @brief Деструктор интерфейса.
     */
    virtual ~SearchInArchiveInterface() {
    }

    /**
     * @brief Упаковывает файлы в архив из определенной папки.
     * @return true, если упаковка прошла успешно; false — в противном случае.
     */
    virtual bool packFromFolder(const QString &folderPath) = 0;

    /**
     * @brief Возвращает размер буфера для чтения данных.
     */
    int64_t bufferSize() const;

    /**
     * @brief Возвращает путь к временной директории.
     */
    QString tmpPath() const;

    /**
     * @brief Удаляет временную директорию.
     * @return true, если удаление прошло успешно.
     */
    bool removeTmpDir();

    /**
     * @brief Возвращает список файлов внутри архива.
     */
    uint64_t files() const;

    /**
     * @brief Просчет индекса с которого поиск будет стартовать в архиве и количество файлов,
     *        которое надо обработать данному процессу
     * @param numEntries Общее количество файлов в архиве.
     * @return std::pair<int, int>, first - индекс, second - количество.
     */
    std::pair<int, int> getRangeInfo(int64_t numEntries, uint processCount, uint processIndex) const;

    /**
     * @brief Получение количества файлов в архиве
     * @return int количество файлов в архиве.
     */
    virtual int getNumEntries() const = 0;

    void setTempFolderName(const QString &newTempFolderName);

public slots:
    /**
     * @brief Извлекает файлы из архива.
     * @return true, если извлечение прошло успешно.
     */
    virtual bool extract(int startIndex = 0, int count = -1) = 0;

signals:
    /**
     * @brief Сигнал для передачи информационных сообщений.
     * @param message Текст сообщения.
     */
    void infoMessage(QString message);

    /**
     * @brief Сигнал для передачи данных об обработаном файле.
     * @param index Индекс файла в архиве.
     */
    void extractFile(int index);

    /**
     * @brief Сигнал для передачи сообщений об ошибках.
     * @param errorCode Код ошибки.
     * @param message Описание ошибки.
     */
    void errorMessage(int errorCode, QString message);

    /**
     * @brief Сигнал найдено вхождение в файле.
     * @param fileName Имя файла.
     */
    void foundInFile(QString fileName);

    /**
     * @brief Сигнал о завершении операции (упаковки/распаковки).
     * @param status Статус выполнения (успех/неудача).
     * @param message Сообщение.
     */
    void finished(bool status, QString message);

    /**
     * @brief Сигнал о завершении поиска внутри архива.
     * @param status Статус выполнения поиска (успех/неудача).
     */
    void finishedSearch(bool status);    

protected:
    /**
     * @brief Поиск подстроки в буфере.
     * @param buffer Буфер для поиска.
     * @return true, если подстрока найдена.
     */
    bool search(QByteArray &buffer) const;

    int64_t _bufferSize = 0;       ///< Размер буфера для операций с архивом.
    QString _sourceArchive = "";   ///< Путь к исходному архиву.
    QString _resultArchive = "";   ///< Путь к архиву результатов.
    QString _tempFolderName = "";  ///< Имя временной папки для извлечённых файлов.
    uint64_t _files = 0;  ///< Количество файлов внутри архива, в которых найдено слово.
};

#endif  // SEARCHINARCHIVEINTERFACE_H
