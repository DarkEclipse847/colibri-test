#include "fileprocessor.h"
#include <QDebug>
#include <QThread>

FileProcessor::FileProcessor(QObject *parent)
    : QObject(parent), m_isPaused(false), m_isCancelled(false) {}

FileProcessor::~FileProcessor() {}

void FileProcessor::setParameters(const QString &sourceDir, const QString &targetDir,
                                  const QString &mask, bool deleteSource,
                                  bool overwriteTarget, const QString &hexKey)
{
    m_sourceDir = sourceDir;
    m_targetDir = targetDir;
    m_mask = mask;
    m_deleteSource = deleteSource;
    m_overwriteTarget = overwriteTarget;
    m_xorKey = hexToBytes(hexKey);
}

QByteArray FileProcessor::hexToBytes(const QString &hexStr) {
    return QByteArray::fromHex(hexStr.toUtf8());
}

QString FileProcessor::getTargetFilePath(const QString &targetDir, const QString &sourceFileName, bool overwrite) {
    QFileInfo fileInfo(sourceFileName);
    QString baseName = fileInfo.completeBaseName();
    QString extension = fileInfo.suffix();
    if (!extension.isEmpty()) extension = "." + extension;

    QString targetPath = QDir(targetDir).filePath(sourceFileName);

    if (QFile::exists(targetPath) && !overwrite) {
        int counter = 1;
        while (QFile::exists(targetPath)) {
            targetPath = QDir(targetDir).filePath(QString("%1_%2%3").arg(baseName).arg(counter).arg(extension));
            counter++;
        }
    }
    return targetPath;
}

void FileProcessor::pause() {
    QMutexLocker locker(&m_mutex);
    m_isPaused = true;
}

void FileProcessor::resume() {
    QMutexLocker locker(&m_mutex);
    if (m_isPaused) {
        m_isPaused = false;
        m_pauseCondition.wakeAll();
    }
}

void FileProcessor::cancel() {
    QMutexLocker locker(&m_mutex);
    m_isCancelled = true;
    m_isPaused = false;
    m_pauseCondition.wakeAll();
}

void FileProcessor::checkPauseAndCancel() {
    QMutexLocker locker(&m_mutex);
    while (m_isPaused && !m_isCancelled) {
        m_pauseCondition.wait(&m_mutex);
    }
    if (m_isCancelled) {
        throw QString("Операция прервана пользователем.");
    }
}

void FileProcessor::process() {
    try {
        m_isCancelled = false;

        QDir dir(m_sourceDir);
        QStringList filter;
        filter << m_mask;

        QStringList files = dir.entryList(filter, QDir::Files);
        if (files.isEmpty()) {
            emit statusMessage("Файлы для обработки не найдены.");
            emit finished();
            return;
        }

        if (m_xorKey.length() != 8) {
            emit statusMessage("Ошибка: Ключ должен быть строго 8 байт (16 HEX-символов).");
            emit finished();
            return;
        }

        const qint64 bufferSize = 8 * 1024 * 1024;
        QByteArray buffer;
        buffer.resize(bufferSize);

        for (const QString &fileName : files) {
            checkPauseAndCancel();

            QString srcPath = dir.filePath(fileName);
            QString dstPath = getTargetFilePath(m_targetDir, fileName, m_overwriteTarget);

            QFile srcFile(srcPath);
            QFile dstFile(dstPath);

            if (!srcFile.open(QIODevice::ReadOnly)) {
                emit statusMessage(QString("Не удалось открыть файл: %1").arg(fileName));
                continue;
            }
            if (!dstFile.open(QIODevice::WriteOnly)) {
                emit statusMessage(QString("Не удалось создать файл: %1").arg(dstPath));
                srcFile.close();
                continue;
            }

            emit statusMessage(QString("Обработка файла: %1").arg(fileName));

            qint64 totalBytes = srcFile.size();
            qint64 bytesProcessed = 0;
            int keyIndex = 0;

            while (!srcFile.atEnd()) {
                checkPauseAndCancel();

                qint64 bytesRead = srcFile.read(buffer.data(), bufferSize);
                if (bytesRead <= 0) break;

                for (qint64 i = 0; i < bytesRead; ++i) {
                    buffer.data()[i] ^= m_xorKey.at(keyIndex);
                    keyIndex = (keyIndex + 1) % 8;
                }

                dstFile.write(buffer.constData(), bytesRead);
                bytesProcessed += bytesRead;

                if (totalBytes > 0) {
                    double pct = (static_cast<double>(bytesProcessed) / totalBytes) * 100.0;
                    emit progressUpdated(pct);
                }
            }

            srcFile.close();
            dstFile.close();

            if (m_deleteSource && !m_isCancelled) {
                QFile::remove(srcPath);
            }
        }

        emit statusMessage("Обработка успешно завершена.");
    }
    catch (const QString &exMessage) {
        emit statusMessage(exMessage);
    }

    emit finished();
}
