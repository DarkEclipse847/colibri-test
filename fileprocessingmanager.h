#ifndef FILEPROCESSINGMANAGER_H
#define FILEPROCESSINGMANAGER_H

#include <QObject>
#include <QThread>
#include <QTimer>
#include "fileprocessor.h" // Используем класс FileProcessor из предыдущего ответа без изменений

class FileProcessingManager : public QObject
{
    Q_OBJECT
    // Регистрируем свойства для связи с элементами формы в QML
    Q_PROPERTY(double progress READ progress NOTIFY progressChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(bool isProcessing READ isProcessing NOTIFY isProcessingChanged)

public:
    explicit FileProcessingManager(QObject *parent = nullptr);
    ~FileProcessingManager();

    double progress() const { return m_progress; }
    QString status() const { return m_status; }
    bool isProcessing() const { return m_isProcessing; }

    // Методы, которые можно вызывать прямо из QML-кода
    Q_INVOKABLE void start(const QString &sourceDir, const QString &targetDir,
                           const QString &mask, bool deleteSource,
                           bool overwriteTarget, const QString &hexKey,
                           bool useTimer, int intervalMs);
    Q_INVOKABLE void pause();
    Q_INVOKABLE void resume();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void shutdown();

signals:
    void progressChanged();
    void statusChanged();
    void isProcessingChanged();

private slots:
    void handleProgress(double percentage);
    void handleStatus(const QString &message);
    void handleThreadFinished();
    void onTimerTimeout();

private:
    void startCoreProcessing();

    double m_progress = 0.0;
    QString m_status = "Готов к работе";
    bool m_isProcessing = false;
    QString m_sourceDir;
    QString m_targetDir;
    QString m_mask;
    bool m_deleteSource = false;
    bool m_overwriteTarget = false;
    QString m_hexKey;

    QThread *m_workerThread = nullptr;
    FileProcessor *m_processor = nullptr;
    QTimer *m_pollTimer = nullptr;
};

#endif // FILEPROCESSINGMANAGER_H