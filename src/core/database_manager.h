#ifndef DATABASE_MANAGER_H
#define DATABASE_MANAGER_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDateTime>

struct BackupRecord {
    int id;
    QString sourcePath;
    QString destinationPath;
    QString backupType;  // "restic" or other backend types
    QDateTime backupTime;
    QString snapshotId;  // For restic, this would be the snapshot ID
    qint64 size;         // Size of backup in bytes
    QString comment;     // User comment
};

class DatabaseManager : public QObject
{
    Q_OBJECT

public:
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager();

    bool initialize();
    bool createTables();

    // Backup record operations
    bool addBackupRecord(const BackupRecord& record);
    bool updateBackupRecord(const BackupRecord& record);
    bool deleteBackupRecord(int id);
    QList<BackupRecord> getAllBackupRecords();
    BackupRecord getBackupRecordById(int id);

    QString lastError() const;

private:
    QSqlDatabase m_database;
    QString m_lastError;
};

#endif // DATABASE_MANAGER_H