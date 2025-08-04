#include "backup_service.h"
#include "database_manager.h"
#include <QDebug>

BackupService::BackupService(QObject *parent)
    : QObject(parent)
    , m_activeBackend(nullptr)
    , m_databaseManager(new DatabaseManager(this))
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

bool BackupService::initializeDatabase()
{
    return m_databaseManager->initialize();
}

QList<BackupRecord> BackupService::getBackupRecords() const
{
    return m_databaseManager->getAllBackupRecords();
}

bool BackupService::addBackupRecord(const BackupRecord& record)
{
    bool result = m_databaseManager->addBackupRecord(record);
    if (result) {
        emit backupRecordsUpdated();
    }
    return result;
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
    
    // If backup was successful, add record to database
    if (result.success) {
        BackupRecord record;
        record.sourcePath = sourcePath;
        record.destinationPath = destination;
        record.backupType = m_activeBackend->getName();
        record.backupTime = QDateTime::currentDateTime();
        record.snapshotId = ""; // Would need to extract from result in a real implementation
        record.size = 0; // Would need to calculate in a real implementation
        record.comment = "Backup created successfully";
        
        addBackupRecord(record);
    }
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

// This slot would be called when a password is required
void BackupService::handlePasswordRequired()
{
    // In a more complete implementation, we would show a password dialog here
    // For now, we just emit a message to inform the user
    BackupResult result;
    result.success = false;
    result.message = "Password required for repository. Please set password in Settings tab and try again.";
    emit operationCompleted(result);
}
