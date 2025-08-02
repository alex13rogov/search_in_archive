#ifndef SEARCHTASK_H
#define SEARCHTASK_H

#include <QString>
#include <QObject>
#include <QFile>

/**
 * @brief Класс для поиска строк в файле.
 * Проводит поиск заданных строк в файле с использованием буфера или в буфере на прямую.
 */
class SearchTask : public QObject {
    Q_OBJECT
public:
    /**
     * @brief Конструктор с указанием буфера, файла и строки поиска.
     * @param bufferSize Размер буфера, с которым читается файл.
     * @param filePath Путь к файлу для поиска.
     * @param searchString Строка поиска.
     */
    SearchTask(int64_t bufferSize, const QString &filePath, const QString &searchString);
    /**
     * @brief Конструктор с указанием только буфера и строки поиска.
     * @param bufferSize Размер буфера.
     * @param searchString Строка поиска.
     */
    SearchTask(int64_t bufferSize, const QString &searchString);
    /**
     * @brief Деструктор.
     */
    ~SearchTask() {}

    /**
     * @brief Добавить дополнительную искомую строку.
     * @param searchString Строка для поиска.
     */
    void addSearchString(const QString &searchString);
    /**
     * @brief Получить список всех строк для поиска.
     * @return Список строк (QByteArray), по которым ведётся поиск.
     */
    const QList<QByteArray> &searchStrings() const;
    /**
     * @brief Поиск строк в открытом файле.
     * @param file Открытый файл для анализа.
     * @return True, если хотя бы одна строка найдена.
     */
    bool search(QFile &file);
    /**
     * @brief Поиск строк в буфере.
     * @param buffer Буфер данных (байты), в котором идет поиск.
     * @return True, если хотя бы одна строка найдена.
     */
    bool search(QByteArray &buffer);

signals:
    /**
     * @brief Сигнал об ошибке.
     * @param error Код ошибки.
     * @param message Сообщение об ошибке.
     */
    void errorMessage(int error, QString message);

    /**
     * @brief Сигнал, если строка найдена.
     * @param fileName Имя файла, где найдена строка.
     * @param searchString Найденная строка.
     */
    void stringFound(QString fileName, QString searchString);

    /**
     * @brief Сигнал по завершении поиска.
     * @param fileName Имя файла, где проходил поиск.
     * @param isFound Найдена ли хотя бы одна строка.
     */
    void finished(QString fileName, bool isFound);

protected:
    int64_t _bufferSize = 0;             ///< Размер буфера для чтения файла
    QString _filePath = "";              ///< Путь к файлу
    QList<QByteArray> _searchStrings;    ///< Список строк для поиска, преобразованных в байты
    int _maxSearchStringSize = -1;       ///< Максимальная длина искомой строки (для обработки пересечений между буферами)
    QByteArray _prevBufferEnd = "";      ///< Хвост предыдущего буфера (для поиска строк, попадающих между буферами)
};

#endif // SEARCHTASK_H
