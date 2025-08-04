#ifndef RESTIC_BACKEND_H
#define RESTIC_BACKEND_H

#include "../interfaces/backup_backend.h"
#include <QMap>
#include <QProcess>
#include <QTemporaryDir>

class ResticBackend : public BackupBackend
{
    Q_OBJECT

public:
    explicit ResticBackend(QObject *parent = nullptr);
    ~ResticBackend() override;

    void initialize(const QMap<QString, QString>& params) override;
    BackupResult createBackup(const QString& sourcePath, const QString& destination) override;
    BackupResult restoreBackup(const QString& backupPath, const QString& destinationPath) override;
    BackupResult listBackups(const QString& repositoryPath) override;
    BackupResult deleteBackup(const QString& backupId) override;
    QString getName() const override;

private:
    QMap<QString, QString> m_params;
    QString m_resticPath;
    QString m_repositoryPath;
    QString m_password;
    
    BackupResult executeCommand(const QStringList& arguments, const QString& workingDir = QString());
    void setupEnvironment(QProcess& process);
    
signals:
    void passwordRequired();
};

#endif // RESTIC_BACKEND_H