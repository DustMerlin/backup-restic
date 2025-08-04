#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <QMainWindow>
#include <QScopedPointer>
#include <QSharedPointer>

#include "interfaces/backup_backend.h"
#include "core/database_manager.h"

QT_BEGIN_NAMESPACE
class QAction;
class QToolBar;
class QStatusBar;
class QProgressBar;
class QTextEdit;
class QComboBox;
class QPushButton;
class QLineEdit;
class QCheckBox;
class QGroupBox;
class QFormLayout;
class QVBoxLayout;
class QHBoxLayout;
class QTabWidget;
class QTableWidget;
class QTableWidgetItem;
QT_END_NAMESPACE

class BackupService;
class BackupBackend;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void backupButtonClicked();
    void restoreButtonClicked();
    void selectSourcePath();
    void selectDestinationPath();
    void selectRepositoryPath();
    void backendChanged(int index);
    void operationCompleted(const BackupResult& result);
    void showAbout();
    void refreshBackupRecords();
    void restoreSelectedBackup();
    void handlePasswordRequest();
    void refreshResticSnapshots();

private:
    void createMenus();
    void createToolBars();
    void createStatusBar();
    void createWidgets();
    void setupLayout();
    void setupConnections();
    void updateBackendParameters();
    void loadBackupRecords();
    void displayResticSnapshots(const QString& output);
    
    // Menu actions
    QAction *m_exitAction;
    QAction *m_aboutAction;
    
    // Toolbar
    QToolBar *m_toolBar;
    
    // Status bar and progress
    QStatusBar *m_statusBar;
    QProgressBar *m_progressBar;
    
    // UI elements
    QTabWidget *m_tabWidget;
    
    // Backup tab widgets
    QLineEdit *m_sourcePathEdit;
    QLineEdit *m_destinationPathEdit;
    QPushButton *m_selectSourceButton;
    QPushButton *m_selectDestinationButton;
    QPushButton *m_backupButton;
    QPushButton *m_refreshSnapshotsButton;
    QTableWidget *m_snapshotsTable;
    
    // Restore tab widgets
    QLineEdit *m_backupPathEdit;
    QLineEdit *m_restorePathEdit;
    QPushButton *m_selectBackupButton;
    QPushButton *m_selectRestoreButton;
    QPushButton *m_restoreButton;
    QTableWidget *m_backupRecordsTable;
    QPushButton *m_refreshRecordsButton;
    QPushButton *m_restoreSelectedButton;
    
    // Settings tab widgets
    QComboBox *m_backendComboBox;
    QLineEdit *m_repositoryPathEdit;
    QLineEdit *m_passwordEdit;
    QPushButton *m_selectRepositoryButton;
    QPushButton *m_applySettingsButton;
    QCheckBox *m_savePasswordCheckBox;
    
    // Log output
    QTextEdit *m_logOutput;
    
    // Core services
    QScopedPointer<BackupService> m_backupService;
};

#endif // MAIN_WINDOW_H