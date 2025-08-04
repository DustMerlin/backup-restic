#include "database_manager.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QStandardPaths>
#include <QDir>
#include <QDateTime>
#include <QDebug>

DatabaseManager::DatabaseManager(QObject *parent)
    : QObject(parent)
{
    QString dbPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir dir(dbPath);
    if (!dir.exists()) {
        dir.mkpath(".");
    }
    
    m_database = QSqlDatabase::addDatabase("QSQLITE");
    m_database.setDatabaseName(dbPath + "/backup_restore.db");
}

DatabaseManager::~DatabaseManager()
{
    if (m_database.isOpen()) {
        m_database.close();
    }
}

bool DatabaseManager::initialize()
{
    if (!m_database.open()) {
        m_lastError = m_database.lastError().text();
        qDebug() << "Failed to open database:" << m_lastError;
        return false;
    }

    if (!createTables()) {
        return false;
    }

    return true;
}

bool DatabaseManager::createTables()
{
    QSqlQuery query(m_database);
    
    // Create backup_records table
    QString createTableQuery = R"(
        CREATE TABLE IF NOT EXISTS backup_records (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            source_path TEXT NOT NULL,
            destination_path TEXT NOT NULL,
            backup_type TEXT NOT NULL,
            backup_time DATETIME NOT NULL,
            snapshot_id TEXT,
            size INTEGER DEFAULT 0,
            comment TEXT
        )
    )";
    
    if (!query.exec(createTableQuery)) {
        m_lastError = query.lastError().text();
        qDebug() << "Failed to create backup_records table:" << m_lastError;
        return false;
    }
    
    return true;
}

bool DatabaseManager::addBackupRecord(const BackupRecord& record)
{
    QSqlQuery query(m_database);
    query.prepare(R"(
        INSERT INTO backup_records (
            source_path, destination_path, backup_type, 
            backup_time, snapshot_id, size, comment
        ) VALUES (?, ?, ?, ?, ?, ?, ?)
    )");
    
    query.addBindValue(record.sourcePath);
    query.addBindValue(record.destinationPath);
    query.addBindValue(record.backupType);
    query.addBindValue(record.backupTime.toString(Qt::ISODate));
    query.addBindValue(record.snapshotId);
    query.addBindValue(record.size);
    query.addBindValue(record.comment);
    
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        qDebug() << "Failed to insert backup record:" << m_lastError;
        return false;
    }
    
    return true;
}

bool DatabaseManager::updateBackupRecord(const BackupRecord& record)
{
    QSqlQuery query(m_database);
    query.prepare(R"(
        UPDATE backup_records SET
            source_path = ?, destination_path = ?, backup_type = ?,
            backup_time = ?, snapshot_id = ?, size = ?, comment = ?
        WHERE id = ?
    )");
    
    query.addBindValue(record.sourcePath);
    query.addBindValue(record.destinationPath);
    query.addBindValue(record.backupType);
    query.addBindValue(record.backupTime.toString(Qt::ISODate));
    query.addBindValue(record.snapshotId);
    query.addBindValue(record.size);
    query.addBindValue(record.comment);
    query.addBindValue(record.id);
    
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        qDebug() << "Failed to update backup record:" << m_lastError;
        return false;
    }
    
    return true;
}

bool DatabaseManager::deleteBackupRecord(int id)
{
    QSqlQuery query(m_database);
    query.prepare("DELETE FROM backup_records WHERE id = ?");
    query.addBindValue(id);
    
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        qDebug() << "Failed to delete backup record:" << m_lastError;
        return false;
    }
    
    return true;
}

QList<BackupRecord> DatabaseManager::getAllBackupRecords()
{
    QList<BackupRecord> records;
    
    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM backup_records ORDER BY backup_time DESC");
    
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        qDebug() << "Failed to retrieve backup records:" << m_lastError;
        return records;
    }
    
    while (query.next()) {
        BackupRecord record;
        record.id = query.value("id").toInt();
        record.sourcePath = query.value("source_path").toString();
        record.destinationPath = query.value("destination_path").toString();
        record.backupType = query.value("backup_type").toString();
        record.backupTime = QDateTime::fromString(query.value("backup_time").toString(), Qt::ISODate);
        record.snapshotId = query.value("snapshot_id").toString();
        record.size = query.value("size").toLongLong();
        record.comment = query.value("comment").toString();
        
        records.append(record);
    }
    
    return records;
}

BackupRecord DatabaseManager::getBackupRecordById(int id)
{
    BackupRecord record;
    
    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM backup_records WHERE id = ?");
    query.addBindValue(id);
    
    if (!query.exec() || !query.next()) {
        m_lastError = query.lastError().text();
        qDebug() << "Failed to retrieve backup record:" << m_lastError;
        return record;
    }
    
    record.id = query.value("id").toInt();
    record.sourcePath = query.value("source_path").toString();
    record.destinationPath = query.value("destination_path").toString();
    record.backupType = query.value("backup_type").toString();
    record.backupTime = QDateTime::fromString(query.value("backup_time").toString(), Qt::ISODate);
    record.snapshotId = query.value("snapshot_id").toString();
    record.size = query.value("size").toLongLong();
    record.comment = query.value("comment").toString();
    
    return record;
}

QString DatabaseManager::lastError() const
{
    return m_lastError;
}