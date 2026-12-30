# ESP32 Embedded Components

## Overview

A reusable embedded software library providing modular, hardware-independent components and ESP-IDF platform implementations.

The project is structured to separate hardware interfaces, communication transports, protocols and device drivers.

## Architecture

### Hardware Interfaces
Platform-independent interfaces for accessing hardware peripherals.

- GPIO
- UART
- I2C
- SPI

### Transports
Communication transport implementations built on top of hardware interfaces.

- RS485

### Protocols
Reusable communication protocol implementations.

- Modbus RTU
- Modbus RTU Master

### Device Drivers
Drivers for specific hardware devices.

- Growatt SPF inverter
- Relay modules

## Design Principles

- Modular component architecture.
- Separation of hardware interfaces and protocol logic.
- Reusable platform-independent components.
- Hardware-specific implementations isolated behind interfaces.
- Documented public APIs.
- Testable components using mock hardware and devices.

## Documentation

API documentation is generated using Doxygen.

To regenerate:

```bash
doxygen Doxyfile
```

Generated HTML documentation is available under:

```text
docs/doxygen/html/index.html
```
