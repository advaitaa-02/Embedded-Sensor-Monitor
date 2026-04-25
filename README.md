# Embedded Sensor Monitor — Firmware Simulation

A PC-hosted firmware simulation that demonstrates core embedded software patterns
in pure C. No hardware required — all peripherals are modeled in software.

## What It Demonstrates

| Concept | Implementation | Why It Matters |
|---|---|---|
| **Cooperative scheduler** | Priority-based round-robin, period timers | RTOS fundamentals without preemption complexity |
| **Ring buffer** | Generic, ISR-safe (`volatile` indices), fixed-size elements | The #1 data structure in firmware |
| **State machine** | Table-driven with guard conditions, entry/exit actions | Every device mode controller uses this |
| **UART protocol** | Frame: `[START][LEN][CMD][PAYLOAD][CRC8][END]` with byte-stuffing escape | Real protocol work: framing, escaping, integrity |
| **CRC-8** | Lookup-table CRC-8/MAXIM (polynomial 0x31) | Data integrity at the byte level |
| **HAL abstraction** | GPIO/ADC/UART/Timer/WDT behind clean API | Portability and testability |
| **Watchdog timer** | Software WDT with feed/expire tracking | Reliability pattern |
| **Bit manipulation** | Register masks, pin set/clear, ADC value clamping | Daily embedded work |

## Architecture

```
┌─────────────────────────────────────────────────┐
│                   main.c                        │
│         HAL init → App init → Scheduler loop    │
├─────────────────────────────────────────────────┤
│                 Application Layer                │
│   task_sensor_read  task_monitor  task_comm      │
│   task_watchdog     task_heartbeat               │
├──────────────┬──────────────┬───────────────────┤
│  Scheduler   │   Drivers    │    Utilities       │
│  cooperative │  ring_buffer │    crc8            │
│  round-robin │  state_machine│    log            │
│              │  protocol    │                    │
├──────────────┴──────────────┴───────────────────┤
│           Hardware Abstraction Layer             │
│   hal_gpio  hal_adc  hal_uart  hal_timer hal_wdt│
│         (simulated peripheral registers)         │
└─────────────────────────────────────────────────┘
```

## System State Machine

```
  INIT ──init_done──► IDLE ──start──► MONITORING
                                       │      ▲
                                 threshold  clear
                                       ▼      │
                                      ALERT
                                       │
                                     fault
                                       ▼
                                      FAULT ──reset──► INIT
```

## Build & Run

**Requirements:** GCC (MinGW, MSYS2, or any C99 compiler)

```bash
# Build
gcc -Wall -Wextra -std=c99 -Iinclude -o build/sensor_monitor.exe \
    src/main.c src/hal.c src/ring_buffer.c src/state_machine.c \
    src/protocol.c src/scheduler.c src/crc8.c src/log.c src/app.c

# Run
./build/sensor_monitor.exe

# Or use the build script
bash build.sh run
```

## Project Structure

```
embedded-sensor-monitor/
├── include/
│   ├── hal.h              # Peripheral abstraction API
│   ├── ring_buffer.h      # Circular buffer interface
│   ├── state_machine.h    # Table-driven FSM engine
│   ├── protocol.h         # UART framing protocol
│   ├── scheduler.h        # Cooperative task scheduler
│   ├── crc8.h             # CRC-8 computation
│   ├── log.h              # Severity-tagged logging
│   └── app.h              # Application tasks and states
├── src/
│   ├── hal.c              # Simulated GPIO/ADC/UART/Timer/WDT
│   ├── ring_buffer.c      # Generic circular buffer
│   ├── state_machine.c    # FSM engine with guards
│   ├── protocol.c         # Frame build + byte parser
│   ├── scheduler.c        # Priority round-robin dispatcher
│   ├── crc8.c             # Lookup-table CRC
│   ├── log.c              # Timestamped colour logging
│   ├── app.c              # Tasks, state callbacks, pipeline
│   └── main.c             # Entry point
├── build.sh               # Build helper script
└── README.md
```

## Key Design Decisions

- **Volatile indices in ring buffer** — mirrors real ISR/main-loop shared data access
- **Table-driven state machine** — avoids nested switch/case, scales cleanly
- **Protocol loopback test** — the comm task parses its own output to verify round-trip integrity
- **HAL returns status codes** — enforces error checking discipline at the driver boundary
- **Designated initializers for state tables** — self-documenting, less error-prone than positional arrays
