#!/bin/bash

# Build script for BackupRestoreApp

echo "Creating build directory..."
mkdir -p build
cd build

echo "Configuring with CMake..."
cmake ..

echo "Building the application..."
make

if [ $? -eq 0 ]; then
    echo "Build successful!"
    echo "Run the application with: ./BackupRestoreApp"
    ./BackupRestoreApp
else
    echo "Build failed!"
    exit 1
fi
