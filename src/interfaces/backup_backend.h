#ifndef BACKUP_BACKEND_H
#define BACKUP_BACKEND_H

#include <QString>
#include <QProcess>
#include <QObject>

struct BackupResult {
    bool success;
    QString message;
    QString output;
};

class BackupBackend : public QObject
{
    Q_OBJECT

public:
    explicit BackupBackend(QObject *parent = nullptr) : QObject(parent) {}
    
    virtual ~BackupBackend() = default;
    
    /**
     * @brief Initialize the backend with necessary parameters
     * @param params Configuration parameters for the backend
     */
    virtual void initialize(const QMap<QString, QString>& params) = 0;
    
    /**
     * @brief Create a backup of the specified directory
     * @param sourcePath Path to the directory to backup
     * @param destination Path where the backup should be stored
     * @return BackupResult containing the result of the operation
     */
    virtual BackupResult createBackup(const QString& sourcePath, const QString& destination) = 0;
    
    /**
     * @brief Restore a backup to the specified directory
     * @param backupPath Path to the backup to restore
     * @param destinationPath Path where the backup should be restored
     * @return BackupResult containing the result of the operation
     */
    virtual BackupResult restoreBackup(const QString& backupPath, const QString& destinationPath) = 0;
    
    /**
     * @brief List available backups
     * @param repositoryPath Path to the backup repository
     * @return BackupResult containing the list of backups
     */
    virtual BackupResult listBackups(const QString& repositoryPath) = 0;
    
    /**
     * @brief Delete a specific backup
     * @param backupId Identifier of the backup to delete
     * @return BackupResult containing the result of the operation
     */
    virtual BackupResult deleteBackup(const QString& backupId) = 0;
    
    /**
     * @brief Get the name of the backend
     * @return QString with the backend name
     */
    virtual QString getName() const = 0;

signals:
    /**
     * @brief Signal emitted when backup progress is updated
     * @param percentage Progress percentage
     * @param message Progress message
     */
    void progressUpdated(int percentage, const QString& message);
    
    /**
     * @brief Signal emitted when the operation is completed
     * @param result Result of the operation
     */
    void operationCompleted(const BackupResult& result);
};

#endif // BACKUP_BACKEND_H