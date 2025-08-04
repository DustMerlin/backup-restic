#include "backup_service.h"
#include <QDebug>

BackupService::BackupService(QObject *parent)
    : QObject(parent)
    , m_activeBackend(nullptr)
{
}

BackupService::~BackupService()
{
}

void BackupService::registerBackend(const QString& name, QSharedPointer<BackupBackend> backend)
{
    m_backends[name] = backend;
    
    // Connect signals
    connect(backend.data(), &BackupBackend::progressUpdated, 
            this, &BackupService::progressUpdated);
    connect(backend.data(), &BackupBackend::operationCompleted, 
            this, &BackupService::operationCompleted);
}

bool BackupService::setBackend(const QString& name)
{
    if (m_backends.contains(name)) {
        m_activeBackend = m_backends[name].data();
        return true;
    }
    return false;
}

BackupBackend* BackupService::getActiveBackend() const
{
    return m_activeBackend;
}

QStringList BackupService::getAvailableBackends() const
{
    return m_backends.keys();
}

void BackupService::initializeBackend(const QMap<QString, QString>& params)
{
    if (m_activeBackend) {
        m_activeBackend->initialize(params);
    }
}

void BackupService::createBackup(const QString& sourcePath, const QString& destination)
{
    if (!m_activeBackend) {
        BackupResult result;
        result.success = false;
        result.message = "No active backend selected";
        emit operationCompleted(result);
        return;
    }
    
    BackupResult result = m_activeBackend->createBackup(sourcePath, destination);
    emit operationCompleted(result);
}

void BackupService::restoreBackup(const QString& backupPath, const QString& destinationPath)
{
    if (!m_activeBackend) {
        BackupResult result;
        result.success = false;
        result.message = "No active backend selected";
        emit operationCompleted(result);
        return;
    }
    
    BackupResult result = m_activeBackend->restoreBackup(backupPath, destinationPath);
    emit operationCompleted(result);
}

void BackupService::listBackups(const QString& repositoryPath)
{
    if (!m_activeBackend) {
        BackupResult result;
        result.success = false;
        result.message = "No active backend selected";
        emit operationCompleted(result);
        return;
    }
    
    BackupResult result = m_activeBackend->listBackups(repositoryPath);
    emit operationCompleted(result);
}

void BackupService::deleteBackup(const QString& backupId)
{
    if (!m_activeBackend) {
        BackupResult result;
        result.success = false;
        result.message = "No active backend selected";
        emit operationCompleted(result);
        return;
    }
    
    BackupResult result = m_activeBackend->deleteBackup(backupId);
    emit operationCompleted(result);
}