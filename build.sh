#!/bin/bash
# Build script for Embedded Sensor Monitor
# Usage: ./build.sh [clean|run]

PROJECT_DIR="$(cd "$(dirname "$0")" && pwd)"
SRC_DIR="$PROJECT_DIR/src"
INC_DIR="$PROJECT_DIR/include"
BUILD_DIR="$PROJECT_DIR/build"
TARGET="$BUILD_DIR/sensor_monitor.exe"

CC=gcc
CFLAGS="-Wall -Wextra -std=c99 -I$INC_DIR"

SRCS="$SRC_DIR/main.c $SRC_DIR/hal.c $SRC_DIR/ring_buffer.c \
      $SRC_DIR/state_machine.c $SRC_DIR/protocol.c \
      $SRC_DIR/scheduler.c $SRC_DIR/crc8.c $SRC_DIR/log.c \
      $SRC_DIR/app.c"

case "${1:-build}" in
    clean)
        echo "Cleaning..."
        rm -rf "$BUILD_DIR"
        echo "Done."
        ;;
    build|"")
        mkdir -p "$BUILD_DIR"
        echo "Compiling..."
        $CC $CFLAGS -o "$TARGET" $SRCS
        if [ $? -eq 0 ]; then
            echo "Build OK -> $TARGET"
        else
            echo "Build FAILED"
            exit 1
        fi
        ;;
    run)
        if [ ! -f "$TARGET" ]; then
            echo "Binary not found, building first..."
            "$0" build || exit 1
        fi
        echo ""
        "$TARGET"
        ;;
    *)
        echo "Usage: $0 [clean|build|run]"
        ;;
esac
