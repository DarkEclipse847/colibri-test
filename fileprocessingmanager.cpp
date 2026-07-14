#include "fileprocessingmanager.h"
#include <QDebug>

FileProcessingManager::FileProcessingManager(QObject *parent) : QObject(parent) {
    m_pollTimer = new QTimer(this);
    connect(m_pollTimer, &QTimer::timeout, this, &FileProcessingManager::onTimerTimeout);
}

FileProcessingManager::~FileProcessingManager() {
    shutdown();
}

void FileProcessingManager::start(const QString &sourceDir, const QString &targetDir,
                                  const QString &mask, bool deleteSource,
                                  bool overwriteTarget, const QString &hexKey,
                                  bool useTimer, int intervalMs)
{
    m_sourceDir = sourceDir;
    m_targetDir = targetDir;
    m_mask = mask;
    m_deleteSource = deleteSource;
    m_overwriteTarget = overwriteTarget;
    m_hexKey = hexKey;

    if (useTimer) {
        m_pollTimer->start(intervalMs);
        handleStatus("Запущен мониторинг папки по таймеру...");
    } else {
        startCoreProcessing();
    }
}

void FileProcessingManager::onTimerTimeout() {
    if (m_isProcessing) return;
    startCoreProcessing();
}

void FileProcessingManager::startCoreProcessing() {
    m_isProcessing = true;
    emit isProcessingChanged();

    m_workerThread = new QThread();
    m_processor = new FileProcessor();

    m_processor->setParameters(m_sourceDir, m_targetDir, m_mask, m_deleteSource, m_overwriteTarget, m_hexKey);
    m_processor->moveToThread(m_workerThread);

    connect(m_workerThread, &QThread::started, m_processor, &FileProcessor::process);
    connect(m_processor, &FileProcessor::progressUpdated, this, &FileProcessingManager::handleProgress);
    connect(m_processor, &FileProcessor::statusMessage, this, &FileProcessingManager::handleStatus);

    connect(m_processor, &FileProcessor::finished, this, &FileProcessingManager::handleThreadFinished);
    connect(m_processor, &FileProcessor::finished, m_workerThread, &QThread::quit);
    connect(m_processor, &FileProcessor::finished, m_processor, &QObject::deleteLater);
    connect(m_workerThread, &QThread::finished, m_workerThread, &QObject::deleteLater);

    m_workerThread->start();
}

void FileProcessingManager::pause() { if (m_processor) m_processor->pause(); }
void FileProcessingManager::resume() { if (m_processor) m_processor->resume(); }

void FileProcessingManager::stop() {
    m_pollTimer->stop();
    if (m_processor) m_processor->cancel();
}

void FileProcessingManager::shutdown() {
    m_pollTimer->stop();
    if (m_workerThread && m_workerThread->isRunning()) {
        m_processor->cancel();
        m_workerThread->wait(3000);
    }
}

void FileProcessingManager::handleProgress(double percentage) {
    m_progress = percentage;
    emit progressChanged();
}

void FileProcessingManager::handleStatus(const QString &message) {
    m_status = message;
    emit statusChanged();
}

void FileProcessingManager::handleThreadFinished() {
    m_isProcessing = false;
    emit isProcessingChanged();
    m_processor = nullptr;
    m_workerThread = nullptr;
}
