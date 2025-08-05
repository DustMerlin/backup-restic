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
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QHeaderView>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>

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
    
    // Initialize database
    if (!m_backupService->initializeDatabase()) {
        QMessageBox::warning(this, tr("Database Error"), 
                            tr("Failed to initialize database. Backup records will not be saved."));
    }
    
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
    
    // Backup records table
    m_backupRecordsTable = new QTableWidget(0, 6);
    m_backupRecordsTable->setHorizontalHeaderLabels(
        QStringList() << tr("ID") << tr("Source") << tr("Destination") 
                     << tr("Date") << tr("Type") << tr("Comment"));
    m_backupRecordsTable->horizontalHeader()->setStretchLastSection(true);
    m_backupRecordsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_backupRecordsTable->setSelectionMode(QAbstractItemView::SingleSelection);
    
    m_refreshRecordsButton = new QPushButton(tr("Refresh"));
    m_restoreSelectedButton = new QPushButton(tr("Restore Selected"));
    
    // Restic snapshots table
    m_resticSnapshotsTable = new QTableWidget(0, 5);
    m_resticSnapshotsTable->setHorizontalHeaderLabels(
        QStringList() << tr("Snapshot ID") << tr("Time") << tr("Paths") 
                     << tr("Hostname") << tr("Tags"));
    m_resticSnapshotsTable->horizontalHeader()->setStretchLastSection(true);
    m_resticSnapshotsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_resticSnapshotsTable->setSelectionMode(QAbstractItemView::SingleSelection);
    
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
    
    // Layout for direct restore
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
    
    // Layout for restore from records
    QVBoxLayout *recordsLayout = new QVBoxLayout();
    recordsLayout->addWidget(new QLabel(tr("Backup Records:")));
    recordsLayout->addWidget(m_backupRecordsTable);
    
    QHBoxLayout *recordsButtonLayout = new QHBoxLayout();
    recordsButtonLayout->addWidget(m_refreshRecordsButton);
    recordsButtonLayout->addWidget(m_restoreSelectedButton);
    recordsButtonLayout->addStretch();
    recordsLayout->addLayout(recordsButtonLayout);
    
    // Add a section for Restic snapshots
    recordsLayout->addWidget(new QLabel(tr("Restic Snapshots:")));
    recordsLayout->addWidget(m_resticSnapshotsTable);
    
    QPushButton *refreshSnapshotsButton = new QPushButton(tr("Refresh Snapshots"));
    
    QHBoxLayout *snapshotsButtonLayout = new QHBoxLayout();
    snapshotsButtonLayout->addWidget(refreshSnapshotsButton);
    snapshotsButtonLayout->addStretch();
    recordsLayout->addLayout(snapshotsButtonLayout);
    
    // Combine layouts
    QVBoxLayout *restoreTabLayout = new QVBoxLayout();
    restoreTabLayout->addLayout(restoreLayout);
    restoreTabLayout->addSpacing(20);
    restoreTabLayout->addWidget(new QLabel(tr("Or restore from backup records:")));
    restoreTabLayout->addLayout(recordsLayout);
    restoreTab->setLayout(restoreTabLayout);
    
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
    
    // Connect the refresh snapshots button
    connect(refreshSnapshotsButton, &QPushButton::clicked, this, &MainWindow::refreshResticSnapshots);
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
            
    connect(m_refreshRecordsButton, &QPushButton::clicked, this, &MainWindow::refreshBackupRecords);
    connect(m_restoreSelectedButton, &QPushButton::clicked, this, &MainWindow::restoreSelectedBackup);
    
    connect(m_backupService.data(), &BackupService::backupRecordsUpdated,
            this, &MainWindow::loadBackupRecords);
            
    connect(m_backupService.data(), &BackupService::passwordRequested,
            this, &MainWindow::handlePasswordRequest);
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
        
        // Check if this is a snapshots list operation
        if (result.output.startsWith("[") || result.output.contains("\"id\"")) {
            // This looks like JSON output from restic snapshots command
            loadResticSnapshots(result.output);
        }
    }
    
    // Refresh backup records after operations
    loadBackupRecords();
}

void MainWindow::showAbout()
{
    QMessageBox::about(this, tr("About Backup and Restore Application"),
                       tr("<h3>Backup and Restore Application</h3>"
                          "<p>This application provides a graphical interface for backup and restore operations.</p>"
                          "<p>It uses modular backend design allowing different backup tools to be used, "
                          "with RESTIC as the default implementation.</p>"));
}

void MainWindow::refreshBackupRecords()
{
    loadBackupRecords();
}

void MainWindow::restoreSelectedBackup()
{
    QList<QTableWidgetItem*> selectedItems = m_backupRecordsTable->selectedItems();
    if (selectedItems.isEmpty()) {
        QMessageBox::warning(this, tr("No Selection"), 
                             tr("Please select a backup record to restore."));
        return;
    }
    
    int row = selectedItems.first()->row();
    QString sourcePath = m_backupRecordsTable->item(row, 1)->text();
    QString backupType = m_backupRecordsTable->item(row, 4)->text();
    
    QString destinationPath = QFileDialog::getExistingDirectory(this, tr("Select Destination Directory"));
    if (destinationPath.isEmpty()) {
        return;
    }
    
    m_restoreSelectedButton->setEnabled(false);
    m_statusBar->showMessage(tr("Restoring backup..."));
    m_progressBar->setVisible(true);
    m_progressBar->setRange(0, 0); // Indeterminate progress
    
    // For now, we'll just use the source path as the backup identifier
    // In a real implementation, this would be the snapshot ID or other identifier
    m_backupService->restoreBackup(sourcePath, destinationPath);
}

void MainWindow::refreshResticSnapshots()
{
    if (!m_backupService->getActiveBackend()) {
        QMessageBox::warning(this, tr("No Backend"), 
                            tr("No active backend selected."));
        return;
    }
    
    m_statusBar->showMessage(tr("Refreshing snapshots..."));
    m_backupService->listBackups(m_repositoryPathEdit->text());
}

void MainWindow::loadResticSnapshots(const QString& output)
{
    // Clear the table
    m_resticSnapshotsTable->setRowCount(0);
    
    // Parse JSON output from restic snapshots --json
    QJsonDocument doc = QJsonDocument::fromJson(output.toUtf8());
    if (!doc.isArray()) {
        return;
    }
    
    QJsonArray snapshots = doc.array();
    m_resticSnapshotsTable->setRowCount(snapshots.size());
    
    for (int i = 0; i < snapshots.size(); ++i) {
        QJsonObject snapshot = snapshots[i].toObject();
        
        QString id = snapshot["id"].toString();
        QString time = snapshot["time"].toString();
        QString hostname = snapshot["hostname"].toString();
        
        // Format the time string to be more readable
        QDateTime dateTime = QDateTime::fromString(time, Qt::ISODate);
        QString formattedTime = dateTime.toString("yyyy-MM-dd hh:mm:ss");
        
        // Get paths
        QJsonArray pathsArray = snapshot["paths"].toArray();
        QStringList paths;
        for (const QJsonValue& pathValue : pathsArray) {
            paths.append(pathValue.toString());
        }
        QString pathsString = paths.join(", ");
        
        // Get tags
        QJsonArray tagsArray = snapshot["tags"].toArray();
        QStringList tags;
        for (const QJsonValue& tagValue : tagsArray) {
            tags.append(tagValue.toString());
        }
        QString tagsString = tags.join(", ");
        
        // Create table items
        QTableWidgetItem *idItem = new QTableWidgetItem(id.left(8)); // Show only first 8 chars
        idItem->setFlags(idItem->flags() & ~Qt::ItemIsEditable);
        idItem->setData(Qt::UserRole, id); // Store full ID in user data
        
        QTableWidgetItem *timeItem = new QTableWidgetItem(formattedTime);
        timeItem->setFlags(timeItem->flags() & ~Qt::ItemIsEditable);
        
        QTableWidgetItem *pathsItem = new QTableWidgetItem(pathsString);
        pathsItem->setFlags(pathsItem->flags() & ~Qt::ItemIsEditable);
        
        QTableWidgetItem *hostnameItem = new QTableWidgetItem(hostname);
        hostnameItem->setFlags(hostnameItem->flags() & ~Qt::ItemIsEditable);
        
        QTableWidgetItem *tagsItem = new QTableWidgetItem(tagsString);
        tagsItem->setFlags(tagsItem->flags() & ~Qt::ItemIsEditable);
        
        m_resticSnapshotsTable->setItem(i, 0, idItem);
        m_resticSnapshotsTable->setItem(i, 1, timeItem);
        m_resticSnapshotsTable->setItem(i, 2, pathsItem);
        m_resticSnapshotsTable->setItem(i, 3, hostnameItem);
        m_resticSnapshotsTable->setItem(i, 4, tagsItem);
    }
    
    m_resticSnapshotsTable->resizeColumnsToContents();
}

void MainWindow::loadBackupRecords()
{
    QList<BackupRecord> records = m_backupService->getBackupRecords();
    
    m_backupRecordsTable->setRowCount(records.size());
    
    for (int i = 0; i < records.size(); ++i) {
        const BackupRecord& record = records[i];
        
        QTableWidgetItem *idItem = new QTableWidgetItem(QString::number(record.id));
        idItem->setFlags(idItem->flags() & ~Qt::ItemIsEditable);
        
        QTableWidgetItem *sourceItem = new QTableWidgetItem(record.sourcePath);
        sourceItem->setFlags(sourceItem->flags() & ~Qt::ItemIsEditable);
        
        QTableWidgetItem *destItem = new QTableWidgetItem(record.destinationPath);
        destItem->setFlags(destItem->flags() & ~Qt::ItemIsEditable);
        
        QTableWidgetItem *dateItem = new QTableWidgetItem(record.backupTime.toString("yyyy-MM-dd hh:mm:ss"));
        dateItem->setFlags(dateItem->flags() & ~Qt::ItemIsEditable);
        
        QTableWidgetItem *typeItem = new QTableWidgetItem(record.backupType);
        typeItem->setFlags(typeItem->flags() & ~Qt::ItemIsEditable);
        
        QTableWidgetItem *commentItem = new QTableWidgetItem(record.comment);
        commentItem->setFlags(commentItem->flags() & ~Qt::ItemIsEditable);
        
        m_backupRecordsTable->setItem(i, 0, idItem);
        m_backupRecordsTable->setItem(i, 1, sourceItem);
        m_backupRecordsTable->setItem(i, 2, destItem);
        m_backupRecordsTable->setItem(i, 3, dateItem);
        m_backupRecordsTable->setItem(i, 4, typeItem);
        m_backupRecordsTable->setItem(i, 5, commentItem);
    }
    
    m_backupRecordsTable->resizeColumnsToContents();
}

void MainWindow::handlePasswordRequest()
{
    // In a complete implementation, we would show a password dialog
    // For now, we just inform the user to use the Settings tab
    QMessageBox::information(this, tr("Password Required"), 
                            tr("A password is required for this repository. "
                               "Please enter the password in the Settings tab and try again."));
}
