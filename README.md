# Cosmonix-Terminal (WIP)

Cosmonix is a modern, cross-platform terminal and remote connectivity suite built with Qt 6.8 and C++20. It provides a unified, high-performance interface for secure remote access (SSH, SFTP) and serial communication, designed for developers and embedded engineers.

## Key Features & Strengths

### Core Strengths
- **High Performance:** Built on a custom C++ terminal engine with GPU-accelerated rendering (`TerminalRenderer`), ensuring smooth scrolling and low latency even with heavy data throughput.
- **Modular Architecture:** Protocol support is plugin-based (SSH, Serial), allowing for easy extension to new communication standards without touching the core.
- **Cross-Platform Native:** Compiles to native code on Linux, Windows, and macOS via Qt 6, providing a consistent, high-performance experience.

## Architecture Overview

The application follows a modular architecture separating the core logic, protocol implementations (plugins), and the QML frontend.

```mermaid
graph TD
    APP["App Entry (main.cpp)"] --> ENGINE[QML Engine]
    ENGINE --> QML[QML Frontend]
    
    subgraph Core Modules
        SM[Session Manager]
        PM[Plugin Manager]
        TE[Terminal Engine]
        PI[Protocol Interface]
    end
    
    subgraph Plugins
        SSH["SSH Client (libssh)"]
        SER[Serial Port]
    end
    
    QML --> SM
    QML --> TE
    SM --> PM
    PM --> SSH
    PM --> SER
    SSH -- "ISession" --> PI
    SER -- "ISession" --> PI
    PI -- "Data Stream" --> TE
```

## Core Modules (`src/modules/core`)

### Session Manager
The central hub for managing the lifecycle of active connections. It handles:
- Creating and destroying `ISession` instances.
- maintaining the list of active sessions exposed to QML.
- Managing the "Active Session" state for the UI.

### Terminal Engine
A high-performance VT100/ANSI terminal emulator.
- **TerminalBuffer:** Maintains the screen grid, history, and selection state.
- **TerminalRenderer:** A custom `QQuickItem` that renders the buffer to the screen using optimized painting.

### Protocol Interface
Defines the `ISession` abstract base class. All protocols (SSH, Serial, etc.) must implement this interface to integration with the Terminal Engine.
- Key methods: `connectSession()`, `disconnectSession()`, `writeData()`.
- Signals: `dataReceived()`, `stateChanged()`, `errorOccurred()`.

### Plugin Manager
Responsible for discovering and loading protocol plugins. It abstracts the creation of concrete `ISession` types (e.g., creating an `SSHSession` when "SSH" is requested).

## Plugins (`src/modules/plugins`)

### SSH Client
Implements the `ISession` interface using `libssh`.
- Handles SSH handshake, authentication, and channel management.
- Supports pseudo-terminal (PTY) allocation.
- **Location:** `src/modules/plugins/ssh-client`

### Serial
Implements the `ISession` interface using `QSerialPort`.
- Provides direct access to local serial devices.
- **Location:** `src/modules/plugins/serial`

## Frontend (`src/qml`)

The UI is built entirely in QML for fluidity and hardware acceleration.

## Interconnectivity & Data Flow

1.  **User Input:** Key events in `ScreenTerminal` are sent to the `TerminalBuffer`.
2.  **Transmission:** `TerminalBuffer` forwards input to the active `ISession` via `writeData()`.
3.  **Network/Device:** The `ISession` implementation (e.g., SSH) sends data over the network or serial port.
4.  **Reception:** Incoming data is emitted via `ISession::dataReceived`.
5.  **Emulation:** `TerminalEngine` processes the raw stream, updates the internal buffer (handling escape sequences), and triggers a repaint in `TerminalRenderer`.

## Build Instructions

```bash
mkdir build && cd build
cmake ..
cmake --build .
```
