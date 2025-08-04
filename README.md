# Backup and Restore Application

A modular backup and restore application built with C++ and Qt that uses RESTIC as the default backend but allows for easy switching to other tools.

## Features

- Modular design with interchangeable backend implementations
- RESTIC backend implementation included
- Graphical user interface built with Qt
- Support for creating backups and restoring from them
- SQLite database to store backup records
- Display of backup history in the UI
- Password management for encrypted repositories
- Easy to extend with other backup tools

## Architecture

The application follows a modular architecture with these key components:

1. **Interface Layer** (`src/interfaces/backup_backend.h`):
   - Defines the common interface for all backup backends
   - Allows for easy switching between different backup tools

2. **Backend Layer** (`src/backend/`):
   - Implementation of specific backup tools
   - RESTIC backend implementation included

3. **Core Service** (`src/core/backup_service.cpp`):
   - Manages different backend implementations
   - Provides a unified interface to the UI layer
   - Handles database operations for backup records

4. **Database Layer** (`src/core/database_manager.cpp`):
   - SQLite database management
   - Storage and retrieval of backup records

5. **UI Layer** (`src/main_window.cpp`):
   - Qt-based graphical interface
   - Allows users to perform backup and restore operations
   - Displays backup history in a table

## Building the Application

### Prerequisites

- C++17 compatible compiler
- CMake 3.16 or higher
- Qt 5 (Core, Widgets, and Sql modules)
- RESTIC (for the default backend)

### Build Steps

1. Clone or download the source code
2. Create a build directory:
   ```
   mkdir build
   cd build
   ```
3. Configure with CMake:
   ```
   cmake ..
   ```
4. Build the application:
   ```
   make
   ```

## Using the Application

1. Run the application:
   ```
   ./BackupRestoreApp
   ```

2. Configure the backend settings in the "Settings" tab:
   - Select the backend (Restic by default)
   - Set the repository path (default is `/tmp/restic-repo`)
   - Enter the password if required for encrypted repositories
   - Check "Save password" if you want to save the password (stored in plain text)

3. To create a backup:
   - Go to the "Backup" tab
   - Select the source directory to backup
   - Optionally set a destination repository (if different from the default)
   - Click "Create Backup"

4. To restore a backup:
   - Go to the "Restore" tab
   - Either:
     - Enter the backup path and restore path directly, or
     - Select a backup record from the table and click "Restore Selected"
   - Click "Restore Backup"

5. View backup history:
   - In the "Restore" tab, you can see a table of all backup records
   - Click "Refresh" to update the table if needed

## Password Management

RESTIC repositories can be encrypted with a password for security. The application handles password management in the following way:

1. **Password Entry**: Enter the password in the "Settings" tab under the "Password" field
2. **Password Storage**: Check "Save password" to store the password in the application settings
3. **Password Usage**: The password is automatically used when performing backup/restore operations
4. **Password Required Notifications**: If a password is required but not provided, the application will notify you

Note: Saved passwords are stored in plain text in the system's configuration files. Do not save passwords on shared or unsecured systems.

## Troubleshooting

### Graphics Issues

If you see graphics-related errors like:
```
MESA: error: ZINK: failed to choose pdev
glx: failed to create drisw screen
failed to load driver: zink
```

These are harmless warnings related to the graphics system and can be ignored. The application will function normally despite these messages.

### Restic Repository Error

If you see an error like:
```
Restic command failed: "Fatal: Please specify repository location (-r or --repository-file)\n"
```

By default, the application uses `/tmp/restic-repo` as the repository path. If you want to use a different location:
1. Go to the "Settings" tab
2. Set the repository path to your desired directory
3. Optionally set a password for encryption
4. Click "Apply Settings"

### Repository Already Exists

If you see an error like:
```
ERROR: Fatal: create repository at /path/to/repo failed: config file already exists
```

This is normal and expected when trying to initialize a repository that already exists. The application will continue with the backup operation.

## Extending with Other Backends

To add support for other backup tools:

1. Create a new class that inherits from [BackupBackend](file:///home/merlin/Desktop/backup-cpp/src/interfaces/backup_backend.h#L14-L57)
2. Implement all the required methods
3. Register the new backend in [MainWindow](file:///home/merlin/Desktop/backup-cpp/src/main_window.h#L49-L138) constructor:
   ```cpp
   QSharedPointer<YourBackend> backend(new YourBackend());
   m_backupService->registerBackend("YourBackendName", backend);
   ```

## License

This project is licensed under the MIT License - see the LICENSE file for details.