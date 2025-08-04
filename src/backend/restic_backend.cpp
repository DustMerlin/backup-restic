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
    // 如果没有提供仓库路径，则使用默认路径
    m_repositoryPath = params.value("repositoryPath", "/tmp/restic-repo");
    m_password = params.value("password");
    
    // 确保仓库目录存在
    QDir repoDir(m_repositoryPath);
    if (!repoDir.exists()) {
        repoDir.mkpath(".");
    }
}

QString ResticBackend::getName() const
{
    return "Restic";
}

BackupResult ResticBackend::createBackup(const QString& sourcePath, const QString& destination)
{
    // 如果提供了目标路径，则使用它作为仓库路径，否则使用已配置的仓库路径
    QString repoPath = !destination.isEmpty() ? destination : m_repositoryPath;
    
    // 确保仓库目录存在
    QDir repoDir(repoPath);
    if (!repoDir.exists()) {
        repoDir.mkpath(".");
    }
    
    // 初始化仓库
    QStringList initArgs;
    initArgs << "--repo" << repoPath << "init";
    
    BackupResult initResult = executeCommand(initArgs);
    
    // 检查是否因为仓库已存在而导致的"失败"
    bool repoAlreadyExists = !initResult.success && 
                            (initResult.message.contains("config file already exists", Qt::CaseInsensitive) ||
                             initResult.message.contains("already initialized", Qt::CaseInsensitive));
    
    // 如果初始化失败且提示需要密码，则发出信号
    if (!initResult.success && 
        !repoAlreadyExists && 
        initResult.message.contains("password", Qt::CaseInsensitive)) {
        emit passwordRequired();
    }
    
    // 如果仓库已经存在，这不是错误情况，继续执行备份
    if (!initResult.success && !repoAlreadyExists) {
        return initResult;
    }
    
    // 执行备份
    QStringList args;
    args << "--repo" << repoPath << "backup" << sourcePath;
    
    return executeCommand(args);
}

BackupResult ResticBackend::restoreBackup(const QString& backupPath, const QString& destinationPath)
{
    // backupPath 应该是快照ID，destinationPath是恢复目标
    QStringList args;
    args << "--repo" << m_repositoryPath << "restore" << backupPath << "--target" << destinationPath;
    
    BackupResult result = executeCommand(args);
    
    // 如果恢复失败且提示需要密码，则发出信号
    if (!result.success && result.message.contains("password", Qt::CaseInsensitive)) {
        emit passwordRequired();
    }
    
    return result;
}

BackupResult ResticBackend::listBackups(const QString& repositoryPath)
{
    QString repoPath = !repositoryPath.isEmpty() ? repositoryPath : m_repositoryPath;
    
    QStringList args;
    args << "--repo" << repoPath << "snapshots" << "--json";
    
    BackupResult result = executeCommand(args);
    
    // 如果列出备份失败且提示需要密码，则发出信号
    if (!result.success && result.message.contains("password", Qt::CaseInsensitive)) {
        emit passwordRequired();
    }
    
    return result;
}

BackupResult ResticBackend::deleteBackup(const QString& backupId)
{
    QStringList args;
    args << "--repo" << m_repositoryPath << "forget" << backupId << "--prune";
    
    BackupResult result = executeCommand(args);
    
    // 如果删除备份失败且提示需要密码，则发出信号
    if (!result.success && result.message.contains("password", Qt::CaseInsensitive)) {
        emit passwordRequired();
    }
    
    return result;
}

BackupResult ResticBackend::executeCommand(const QStringList& arguments, const QString& workingDir)
{
    BackupResult result;
    
    // 检查命令是否需要仓库路径
    bool requiresRepository = true;
    if (!arguments.isEmpty()) {
        QString command = arguments.first();
        // 这些命令不需要仓库路径
        if (command == "version" || command == "generate" || command == "help" || command == "--help") {
            requiresRepository = false;
        }
    }
    
    // 检查参数中是否已提供仓库路径
    bool hasRepoArg = false;
    for (int i = 0; i < arguments.size() - 1; ++i) {
        QString arg = arguments.at(i);
        if (arg == "-r" || arg == "--repo" || arg == "--repository-file") {
            hasRepoArg = true;
            break;
        }
    }
    
    // 如果命令需要仓库但未提供且未设置默认仓库路径
    if (requiresRepository && !hasRepoArg && m_repositoryPath.isEmpty()) {
        result.success = false;
        result.message = "Fatal: Please specify repository location (-r or --repository-file)\n"
                         "Configure the repository path in the Settings tab.";
        return result;
    }
    
    QProcess process;
    setupEnvironment(process);
    
    if (!workingDir.isEmpty()) {
        process.setWorkingDirectory(workingDir);
    }
    
    qDebug() << "Executing:" << m_resticPath << arguments;
    
    process.start(m_resticPath, arguments);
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

