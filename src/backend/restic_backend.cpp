#include "restic_backend.h"
#include <QProcess>
#include <QStandardPaths>
#include <QFileInfo>
#include <QDir>
#include <QDebug>

ResticBackend::ResticBackend(QObject *parent)
    : BackupBackend(parent)
{
}

ResticBackend::~ResticBackend()
{
}

void ResticBackend::initialize(const QMap<QString, QString>& params)
{
    m_params = params;
    m_resticPath = params.value("resticPath", "restic");
    m_repositoryPath = params.value("repositoryPath");
    m_password = params.value("password");
}

QString ResticBackend::getName() const
{
    return "Restic";
}

BackupResult ResticBackend::createBackup(const QString& sourcePath, const QString& destination)
{
    Q_UNUSED(destination) // Restic uses repository instead of destination
    
    // Make sure repository is initialized
    QStringList initArgs;
    initArgs << "init";
    
    BackupResult initResult = executeCommand(initArgs);
    if (!initResult.success && !initResult.message.contains("already initialized")) {
        return initResult;
    }
    
    // Perform backup
    QStringList args;
    args << "backup" << sourcePath;
    
    return executeCommand(args);
}

BackupResult ResticBackend::restoreBackup(const QString& backupPath, const QString& destinationPath)
{
    QStringList args;
    args << "restore" << backupPath << "--target" << destinationPath;
    
    return executeCommand(args);
}

BackupResult ResticBackend::listBackups(const QString& repositoryPath)
{
    Q_UNUSED(repositoryPath)
    
    QStringList args;
    args << "snapshots" << "--json";
    
    return executeCommand(args);
}

BackupResult ResticBackend::deleteBackup(const QString& backupId)
{
    QStringList args;
    args << "forget" << backupId << "--prune";
    
    return executeCommand(args);
}

BackupResult ResticBackend::executeCommand(const QStringList& arguments, const QString& workingDir)
{
    BackupResult result;
    
    QProcess process;
    setupEnvironment(process);
    
    if (!workingDir.isEmpty()) {
        process.setWorkingDirectory(workingDir);
    }
    
    QStringList args = arguments;
    
    // Add repository argument if not already present and we have a repository path
    if (!m_repositoryPath.isEmpty() && !arguments.contains("-r") && !arguments.contains("--repo")) {
        args.prepend("--repo");
        args.insert(1, m_repositoryPath);
    }
    
    qDebug() << "Executing:" << m_resticPath << args;
    
    process.start(m_resticPath, args);
    process.waitForFinished(-1);
    
    result.output = process.readAllStandardOutput();
    QString errorOutput = process.readAllStandardError();
    
    result.success = (process.exitCode() == 0);
    result.message = result.success ? "Command executed successfully" : errorOutput;
    
    if (!result.success) {
        qWarning() << "Restic command failed:" << errorOutput;
    }
    
    return result;
}

void ResticBackend::setupEnvironment(QProcess& process)
{
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    
    if (!m_password.isEmpty()) {
        env.insert("RESTIC_PASSWORD", m_password);
    } else if (m_params.contains("passwordFile")) {
        env.insert("RESTIC_PASSWORD_FILE", m_params.value("passwordFile"));
    }
    
    process.setProcessEnvironment(env);
}