# Backup and Restore Application

A modular backup and restore application built with C++ and Qt that uses RESTIC as the default backend but allows for easy switching to other tools.

## Features

- Modular design with interchangeable backend implementations
- RESTIC backend implementation included
- Graphical user interface built with Qt
- Support for creating backups and restoring from them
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

4. **UI Layer** (`src/main_window.cpp`):
   - Qt-based graphical interface
   - Allows users to perform backup and restore operations

## Building the Application

### Prerequisites

- C++17 compatible compiler
- CMake 3.16 or higher
- Qt 6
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
   - Set the repository path
   - Enter the password if required

3. To create a backup:
   - Go to the "Backup" tab
   - Select the source directory to backup
   - Click "Create Backup"

4. To restore a backup:
   - Go to the "Restore" tab
   - Select the backup to restore
   - Select the destination directory
   - Click "Restore Backup"

## Extending with Other Backends

To add support for other backup tools:

1. Create a new class that inherits from [BackupBackend](file:///home/merlin/Desktop/backup-cpp/src/interfaces/backup_backend.h#L14-L57)
2. Implement all the required methods
3. Register the new backend in [MainWindow](file:///home/merlin/Desktop/backup-cpp/src/main_window.h#L37-L118) constructor:
   ```cpp
   QSharedPointer<YourBackend> backend(new YourBackend());
   m_backupService->registerBackend("YourBackendName", backend);
   ```

## License

This project is licensed under the MIT License - see the LICENSE file for details.