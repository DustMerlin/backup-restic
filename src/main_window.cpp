#include "main_window.h"
#include "core/backup_service.h"
#include "backend/restic_backend.h"
#include "interfaces/backup_backend.h"

#include <QApplication>
#include <QMenu>
#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QProgressBar>
#include <QTextEdit>
#include <QComboBox>
#include <QPushButton>
#include <QLineEdit>
#include <QCheckBox>
#include <QGroupBox>
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTabWidget>
#include <QLabel>
#include <QFileDialog>
#include <QMessageBox>
#include <QDateTime>
#include <QSettings>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_backupService(new BackupService(this))
{
    setWindowTitle(tr("Backup and Restore Application"));
    resize(800, 600);
    
    // Create backend instances
    QSharedPointer<ResticBackend> resticBackend(new ResticBackend());
    m_backupService->registerBackend("Restic", resticBackend);
    
    // Set default backend
    m_backupService->setBackend("Restic");
    
    createMenus();
    createToolBars();
    createStatusBar();
    createWidgets();
    setupLayout();
    setupConnections();
    
    // Load settings
    QSettings settings("BackupApp", "BackupRestore");
    m_repositoryPathEdit->setText(settings.value("repositoryPath").toString());
    m_passwordEdit->setText(settings.value("password").toString());
    m_savePasswordCheckBox->setChecked(settings.value("savePassword", false).toBool());
    
    // Update backend with loaded settings
    updateBackendParameters();
}

MainWindow::~MainWindow()
{
    // Save settings
    QSettings settings("BackupApp", "BackupRestore");
    settings.setValue("repositoryPath", m_repositoryPathEdit->text());
    
    if (m_savePasswordCheckBox->isChecked()) {
        settings.setValue("password", m_passwordEdit->text());
    } else {
        settings.remove("password");
    }
    
    settings.setValue("savePassword", m_savePasswordCheckBox->isChecked());
}

void MainWindow::createMenus()
{
    QMenu *fileMenu = menuBar()->addMenu(tr("&File"));
    
    m_exitAction = new QAction(tr("E&xit"), this);
    m_exitAction->setShortcuts(QKeySequence::Quit);
    m_exitAction->setStatusTip(tr("Exit the application"));
    connect(m_exitAction, &QAction::triggered, this, &MainWindow::close);
    fileMenu->addAction(m_exitAction);
    
    QMenu *helpMenu = menuBar()->addMenu(tr("&Help"));
    m_aboutAction = new QAction(tr("&About"), this);
    m_aboutAction->setStatusTip(tr("Show the application's About box"));
    connect(m_aboutAction, &QAction::triggered, this, &MainWindow::showAbout);
    helpMenu->addAction(m_aboutAction);
}

void MainWindow::createToolBars()
{
    m_toolBar = addToolBar(tr("Main"));
}

void MainWindow::createStatusBar()
{
    m_statusBar = statusBar();
    m_progressBar = new QProgressBar();
    m_progressBar->setVisible(false);
    m_statusBar->addPermanentWidget(m_progressBar);
    
    m_statusBar->showMessage(tr("Ready"));
}

void MainWindow::createWidgets()
{
    // Create tab widget
    m_tabWidget = new QTabWidget();
    
    // Backup tab
    QWidget *backupTab = new QWidget();
    
    m_sourcePathEdit = new QLineEdit();
    m_destinationPathEdit = new QLineEdit();
    m_selectSourceButton = new QPushButton(tr("Browse..."));
    m_selectDestinationButton = new QPushButton(tr("Browse..."));
    m_backupButton = new QPushButton(tr("Create Backup"));
    m_backupButton->setDefault(true);
    
    // Restore tab
    QWidget *restoreTab = new QWidget();
    
    m_backupPathEdit = new QLineEdit();
    m_restorePathEdit = new QLineEdit();
    m_selectBackupButton = new QPushButton(tr("Browse..."));
    m_selectRestoreButton = new QPushButton(tr("Browse..."));
    m_restoreButton = new QPushButton(tr("Restore Backup"));
    
    // Settings tab
    QWidget *settingsTab = new QWidget();
    
    m_backendComboBox = new QComboBox();
    m_backendComboBox->addItems(m_backupService->getAvailableBackends());
    
    m_repositoryPathEdit = new QLineEdit();
    m_passwordEdit = new QLineEdit();
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_selectRepositoryButton = new QPushButton(tr("Browse..."));
    m_applySettingsButton = new QPushButton(tr("Apply Settings"));
    m_savePasswordCheckBox = new QCheckBox(tr("Save password"));
    
    // Log output
    m_logOutput = new QTextEdit();
    m_logOutput->setReadOnly(true);
}

void MainWindow::setupLayout()
{
    // Backup tab layout
    QWidget *backupTab = m_tabWidget->widget(0);
    if (!backupTab) {
        backupTab = new QWidget();
        m_tabWidget->addTab(backupTab, tr("Backup"));
    }
    
    QFormLayout *backupLayout = new QFormLayout();
    backupLayout->addRow(tr("Source Path:"), m_sourcePathEdit);
    QHBoxLayout *sourceLayout = new QHBoxLayout();
    sourceLayout->addWidget(m_sourcePathEdit);
    sourceLayout->addWidget(m_selectSourceButton);
    backupLayout->addRow(tr("Source Path:"), sourceLayout);
    
    QHBoxLayout *destinationLayout = new QHBoxLayout();
    destinationLayout->addWidget(m_destinationPathEdit);
    destinationLayout->addWidget(m_selectDestinationButton);
    backupLayout->addRow(tr("Destination:"), destinationLayout);
    
    backupLayout->addRow(m_backupButton);
    backupTab->setLayout(backupLayout);
    
    // Restore tab layout
    QWidget *restoreTab = m_tabWidget->widget(1);
    if (!restoreTab) {
        restoreTab = new QWidget();
        m_tabWidget->addTab(restoreTab, tr("Restore"));
    }
    
    QFormLayout *restoreLayout = new QFormLayout();
    QHBoxLayout *backupPathLayout = new QHBoxLayout();
    backupPathLayout->addWidget(m_backupPathEdit);
    backupPathLayout->addWidget(m_selectBackupButton);
    restoreLayout->addRow(tr("Backup Path:"), backupPathLayout);
    
    QHBoxLayout *restorePathLayout = new QHBoxLayout();
    restorePathLayout->addWidget(m_restorePathEdit);
    restorePathLayout->addWidget(m_selectRestoreButton);
    restoreLayout->addRow(tr("Restore Path:"), restorePathLayout);
    
    restoreLayout->addRow(m_restoreButton);
    restoreTab->setLayout(restoreLayout);
    
    // Settings tab layout
    QWidget *settingsTab = m_tabWidget->widget(2);
    if (!settingsTab) {
        settingsTab = new QWidget();
        m_tabWidget->addTab(settingsTab, tr("Settings"));
    }
    
    QFormLayout *settingsLayout = new QFormLayout();
    settingsLayout->addRow(tr("Backend:"), m_backendComboBox);
    
    QHBoxLayout *repoLayout = new QHBoxLayout();
    repoLayout->addWidget(m_repositoryPathEdit);
    repoLayout->addWidget(m_selectRepositoryButton);
    settingsLayout->addRow(tr("Repository Path:"), repoLayout);
    
    settingsLayout->addRow(tr("Password:"), m_passwordEdit);
    settingsLayout->addRow(m_savePasswordCheckBox);
    settingsLayout->addRow(m_applySettingsButton);
    settingsTab->setLayout(settingsLayout);
    
    // Main layout
    QWidget *centralWidget = new QWidget();
    QVBoxLayout *mainLayout = new QVBoxLayout();
    mainLayout->addWidget(m_tabWidget);
    mainLayout->addWidget(new QLabel(tr("Log Output:")));
    mainLayout->addWidget(m_logOutput);
    centralWidget->setLayout(mainLayout);
    
    setCentralWidget(centralWidget);
}

void MainWindow::setupConnections()
{
    connect(m_selectSourceButton, &QPushButton::clicked, this, &MainWindow::selectSourcePath);
    connect(m_selectDestinationButton, &QPushButton::clicked, this, &MainWindow::selectDestinationPath);
    connect(m_selectBackupButton, &QPushButton::clicked, this, &MainWindow::selectRepositoryPath);
    connect(m_selectRestoreButton, &QPushButton::clicked, this, &MainWindow::selectDestinationPath);
    connect(m_selectRepositoryButton, &QPushButton::clicked, this, &MainWindow::selectRepositoryPath);
    
    connect(m_backupButton, &QPushButton::clicked, this, &MainWindow::backupButtonClicked);
    connect(m_restoreButton, &QPushButton::clicked, this, &MainWindow::restoreButtonClicked);
    
    // Qt5 compatible connection syntax
    connect(m_backendComboBox, SIGNAL(currentIndexChanged(int)),
            this, SLOT(backendChanged(int)));
    
    connect(m_applySettingsButton, &QPushButton::clicked, this, &MainWindow::updateBackendParameters);
    
    connect(m_backupService.data(), &BackupService::operationCompleted,
            this, &MainWindow::operationCompleted);
}

void MainWindow::backupButtonClicked()
{
    QString sourcePath = m_sourcePathEdit->text();
    QString destination = m_destinationPathEdit->text();
    
    if (sourcePath.isEmpty()) {
        QMessageBox::warning(this, tr("Missing Source"), 
                             tr("Please select a source path to backup."));
        return;
    }
    
    m_backupButton->setEnabled(false);
    m_statusBar->showMessage(tr("Creating backup..."));
    m_progressBar->setVisible(true);
    m_progressBar->setRange(0, 0); // Indeterminate progress
    
    m_backupService->createBackup(sourcePath, destination);
}

void MainWindow::restoreButtonClicked()
{
    QString backupPath = m_backupPathEdit->text();
    QString destinationPath = m_restorePathEdit->text();
    
    if (backupPath.isEmpty()) {
        QMessageBox::warning(this, tr("Missing Backup"), 
                             tr("Please select a backup to restore."));
        return;
    }
    
    if (destinationPath.isEmpty()) {
        QMessageBox::warning(this, tr("Missing Destination"), 
                             tr("Please select a destination path for restore."));
        return;
    }
    
    m_restoreButton->setEnabled(false);
    m_statusBar->showMessage(tr("Restoring backup..."));
    m_progressBar->setVisible(true);
    m_progressBar->setRange(0, 0); // Indeterminate progress
    
    m_backupService->restoreBackup(backupPath, destinationPath);
}

void MainWindow::selectSourcePath()
{
    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Source Directory"));
    if (!dir.isEmpty()) {
        m_sourcePathEdit->setText(dir);
    }
}

void MainWindow::selectDestinationPath()
{
    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Destination Directory"));
    if (!dir.isEmpty()) {
        m_destinationPathEdit->setText(dir);
        m_restorePathEdit->setText(dir);
    }
}

void MainWindow::selectRepositoryPath()
{
    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Repository Directory"));
    if (!dir.isEmpty()) {
        m_repositoryPathEdit->setText(dir);
        m_backupPathEdit->setText(dir);
    }
}

void MainWindow::backendChanged(int index)
{
    Q_UNUSED(index)
    QString backendName = m_backendComboBox->currentText();
    m_backupService->setBackend(backendName);
}

void MainWindow::updateBackendParameters()
{
    QMap<QString, QString> params;
    params["repositoryPath"] = m_repositoryPathEdit->text();
    params["password"] = m_passwordEdit->text();
    
    m_backupService->initializeBackend(params);
    
    m_statusBar->showMessage(tr("Settings applied"), 2000);
}

void MainWindow::operationCompleted(const BackupResult& result)
{
    m_backupButton->setEnabled(true);
    m_restoreButton->setEnabled(true);
    m_progressBar->setVisible(false);
    
    QDateTime currentTime = QDateTime::currentDateTime();
    QString timestamp = currentTime.toString("yyyy-MM-dd hh:mm:ss");
    
    if (result.success) {
        m_statusBar->showMessage(tr("Operation completed successfully"), 5000);
        m_logOutput->append(QString("[%1] SUCCESS: %2").arg(timestamp, result.message));
    } else {
        m_statusBar->showMessage(tr("Operation failed"), 5000);
        m_logOutput->append(QString("[%1] ERROR: %2").arg(timestamp, result.message));
    }
    
    if (!result.output.isEmpty()) {
        m_logOutput->append(QString("Output: %1").arg(result.output));
    }
}

void MainWindow::showAbout()
{
    QMessageBox::about(this, tr("About Backup and Restore Application"),
                       tr("<h3>Backup and Restore Application</h3>"
                          "<p>This application provides a graphical interface for backup and restore operations.</p>"
                          "<p>It uses modular backend design allowing different backup tools to be used, "
                          "with RESTIC as the default implementation.</p>"));
}