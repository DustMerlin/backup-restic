#ifndef BACKUP_SERVICE_H
#define BACKUP_SERVICE_H

#include "../interfaces/backup_backend.h"
#include <QObject>
#include <QMap>
#include <QSharedPointer>

class BackupService : public QObject
{
    Q_OBJECT

public:
    explicit BackupService(QObject *parent = nullptr);
    ~BackupService() override;

    /**
     * @brief Register a new backend implementation
     * @param name Name of the backend
     * @param backend Shared pointer to the backend instance
     */
    void registerBackend(const QString& name, QSharedPointer<BackupBackend> backend);
    
    /**
     * @brief Set the active backend to use
     * @param name Name of the backend to use
     * @return true if successful, false otherwise
     */
    bool setBackend(const QString& name);
    
    /**
     * @brief Get the currently active backend
     * @return Pointer to the active backend, or nullptr if none is set
     */
    BackupBackend* getActiveBackend() const;
    
    /**
     * @brief Get a list of all registered backend names
     * @return QStringList containing all backend names
     */
    QStringList getAvailableBackends() const;
    
    /**
     * @brief Initialize the active backend with parameters
     * @param params Configuration parameters
     */
    void initializeBackend(const QMap<QString, QString>& params);

public slots:
    /**
     * @brief Create a backup using the active backend
     * @param sourcePath Path to backup
     * @param destination Backup destination
     */
    void createBackup(const QString& sourcePath, const QString& destination);
    
    /**
     * @brief Restore a backup using the active backend
     * @param backupPath Path to the backup
     * @param destinationPath Where to restore
     */
    void restoreBackup(const QString& backupPath, const QString& destinationPath);
    
    /**
     * @brief List available backups
     * @param repositoryPath Path to the backup repository
     */
    void listBackups(const QString& repositoryPath);
    
    /**
     * @brief Delete a backup
     * @param backupId ID of the backup to delete
     */
    void deleteBackup(const QString& backupId);

signals:
    /**
     * @brief Signal emitted when backup progress is updated
     * @param percentage Progress percentage
     * @param message Progress message
     */
    void progressUpdated(int percentage, const QString& message);
    
    /**
     * @brief Signal emitted when an operation is completed
     * @param result Result of the operation
     */
    void operationCompleted(const BackupResult& result);

private:
    QMap<QString, QSharedPointer<BackupBackend>> m_backends;
    BackupBackend* m_activeBackend;
};

#endif // BACKUP_SERVICE_H