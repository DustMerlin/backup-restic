cmake_minimum_required(VERSION 3.16)
project(BackupRestoreApp)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find Qt packages
find_package(Qt5 REQUIRED COMPONENTS Core Widgets Sql)

# Enable automatic MOC, UIC, and RCC processing
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Add the executable
add_executable(${PROJECT_NAME}
    src/main.cpp
    src/main_window.cpp
    src/main_window.h
    src/core/backup_service.cpp
    src/core/backup_service.h
    src/core/database_manager.cpp
    src/core/database_manager.h
    src/interfaces/backup_backend.h
    src/backend/restic_backend.cpp
    src/backend/restic_backend.h
)

# Link Qt libraries
target_link_libraries(${PROJECT_NAME} 
    Qt5::Core
    Qt5::Widgets
    Qt5::Sql
)

# Include directories
target_include_directories(${PROJECT_NAME} PRIVATE 
    src
    src/core
    src/interfaces
    src/backend
    src/ui
)