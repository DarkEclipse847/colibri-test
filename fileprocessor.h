#ifndef FILEPROCESSOR_H
#define FILEPROCESSOR_H

#include <QObject>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QMutex>
#include <QWaitCondition>
#include <QByteArray>

class FileProcessor : public QObject
{
    Q_OBJECT
public:
    explicit FileProcessor(QObject *parent = nullptr);
    ~FileProcessor();

    // Настройки процесса
    void setParameters(const QString &sourceDir, const QString &targetDir,
                       const QString &mask, bool deleteSource,
                       bool overwriteTarget, const QString &hexKey);

public slots:
    void process();
    void pause();
    void resume();
    void cancel(); 

signals:
    void progressUpdated(double percentage);
    void statusMessage(const QString &message);
    void finished();

private:
    QString m_sourceDir;
    QString m_targetDir;
    QString m_mask;
    bool m_deleteSource;
    bool m_overwriteTarget;
    QByteArray m_xorKey;

    bool m_isPaused;
    bool m_isCancelled;
    QMutex m_mutex;
    QWaitCondition m_pauseCondition;

    QByteArray hexToBytes(const QString &hexStr);
    QString getTargetFilePath(const QString &targetDir, const QString &sourceFileName, bool overwrite);
    void checkPauseAndCancel();
};

#endif // FILEPROCESSOR_H
