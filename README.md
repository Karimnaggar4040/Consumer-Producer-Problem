# Producer-Consumer Commodity Dashboard

## Overview

This project is a C++ implementation of the classic **Bounded-Buffer Producer-Consumer Problem**. It simulates a real-time commodity trading dashboard where multiple "Producer" processes generate synthetic price data and push it to a shared buffer, while a single "Consumer" process reads this data and displays live statistics (Current Price, Average Price, Price Trends).

The system utilizes **System V IPC** mechanisms:

- **Shared Memory:** For the data buffer and index synchronization.
- **Semaphores:** For process synchronization (Mutex, Empty, Full) to ensure data integrity and prevent race conditions.

## Project Structure

- **`producer.cpp`**: Generates prices using a Normal Distribution and writes to the shared buffer.
- **`consumer.cpp`**: Initializes resources, reads from the buffer, calculates statistics, and displays the dashboard.
- **`Makefile`**: Automation script to compile the executables.

## Prerequisites

- **Operating System:** Linux (Ubuntu, Fedora, etc.) or WSL (Windows Subsystem for Linux).
- **Compiler:** `g++` (supporting C++11 standards).
- **Build Tool:** `make`

## Compilation

A `Makefile` is provided to simplify the build process.

To compile both programs:

```bash
make producer
make consumer
```

To remove the compiled executables (clean build):

```bash
make clean
```

## Usage Instructions

### 1\. Start the Consumer

**The Consumer must be started first.** It is responsible for creating the Shared Memory segment and initializing the Semaphore values.

**Syntax:**

```bash
./consumer <BufferSize>
```

- **BufferSize:** The number of slots in the shared circular buffer.

**Example:**

```bash
./consumer 10
```

---

### 2\. Start the Producer(s)

Once the consumer is running, you can start one or more producer processes (in separate terminal tabs).

**Syntax:**

```bash
./producer <Name> <Mean> <StdDev> <Sleep_ms> <BufferSize>
```

- **Name:** Commodity name (Max 10 chars, e.g., `GOLD`).
- **Mean:** The average price ($\mu$) for the distribution.
- **StdDev:** The standard deviation ($\sigma$).
- **Sleep_ms:** Time to wait between generating prices (in milliseconds).
- **BufferSize:** Must match the size provided to the Consumer.

**Example 1:**

```bash
./producer GOLD 1800.00 5.0 200 10
```

**Example 2 (Another terminal):**

```bash
./producer SILVER 24.00 0.5 500 10
```
