# embedded_cpp_fw

**Bare-metal C++20 firmware for STM32G474RE (NUCLEO-G474RE) built directly on CMSIS with zero heap allocation, multi-target DIP architecture, host GoogleTest/GoogleMock suites, and automated CI.**

[![CI](https://github.com/HareoPL/embedded_cpp_fw/actions/workflows/ci.yml/badge.svg)](https://github.com/HareoPL/embedded_cpp_fw/actions/workflows/ci.yml)
![Platform](https://img.shields.io/badge/platform-STM32G474RE%20(Cortex--M4F)-03234B?style=flat)
![Language](https://img.shields.io/badge/language-Bare--Metal%20C%2B%2B20-00599C?style=flat)
[![Docs](https://img.shields.io/badge/docs-Doxygen%20API-0284c7?style=flat)](https://hareopl.github.io/embedded_cpp_fw/)

📚 [**API Documentation (Doxygen)**](https://hareopl.github.io/embedded_cpp_fw/) &nbsp;·&nbsp; 🗺️ [**Roadmap**](docs/ROADMAP.md) &nbsp;·&nbsp; 📐 [**Architecture Decisions (ADR)**](docs/decisions.md) &nbsp;·&nbsp; 🧪 [**Testing Guide**](https://github.com/HareoPL/embedded_cpp_fw/blob/main/tests/README.md)

---

## About the Project

This repository is a register-level **bare-metal C++20** firmware built from scratch against ST **CMSIS** headers and **RM0440** (no STM32 HAL, no LL, no RTOS, and zero dynamic heap allocation). It demonstrates how modern C++20 idioms (`constexpr`, `static_assert`, `std::span`, non-copyable RAII handles, Dependency Inversion, and **ETL** fixed-capacity containers) produce deterministic, maintainable embedded firmware that remains portable across MCUs.

All target-specific silicon assets (CMSIS, linker scripts, startup assembly, pinout, and drivers) are isolated under `targets/<target>/`, keeping `app/` and `interfaces/` 100% hardware-independent and directly testable on a host PC via **GoogleTest + GoogleMock**.

---

## Demo & Operation

<!-- Add real board photo / oscilloscope / logic analyzer capture once Stage 1-3 hardware measurements are recorded:
<div align="center">
  <img src="docs/assets/hero.jpg" alt="NUCLEO-G474RE bare-metal C++20 lab setup" width="760">
  <p><em>NUCLEO-G474RE running 170 MHz PLL clock with LPUART1 DMA telemetry captured on logic analyzer.</em></p>
</div>
-->

Target end-to-end runtime flow (Stage 3c–4: non-blocking `LPUART1` DMA + zero-heap CLI over ST-LINK VCP):

```mermaid
sequenceDiagram
    autonumber
    participant Host as PC Terminal (ST-LINK VCP)
    participant DMA as LPUART1 + DMAMUX1 / DMA1
    participant ISR as ISR & ETL Ring Buffer
    participant App as app/ CLI & Blinker (Portable C++20)
    participant HW as drivers/ GpioPin (PA5 BSRR)

    Host->>DMA: "led blink 250\r\n" (115200 bps, PA3 RX)
    DMA->>ISR: DMA TC / IDLE interrupt + __DMB()
    ISR->>App: Enqueue bytes into etl::circular_buffer
    App->>HW: IOutputPin::toggle() via DIP contract
    App->>DMA: Non-blocking TX response via DMA1 (PA2 TX)
    DMA-->>Host: "OK: blink=250ms\r\n"
```

---

## Technologies & Platform Overview

| Attribute | Specification |
| --- | --- |
| **Target / Runtime** | STM32G474RET6 (ARM Cortex-M4F, FPU `fpv4-sp-d16`, up to 170 MHz, 512 KB Flash, 128 KB SRAM) on NUCLEO-G474RE |
| **Language & Libraries** | Bare-Metal **C++20** (`-fno-exceptions -fno-rtti`), CMSIS (no HAL/LL), freestanding STL + **ETL** (from Stage 3b) |
| **Peripherals & Buses** | `RCC`/`PWR`/`FLASH` (HSE 24 MHz -> PLL 170 MHz, Boost Mode), `SysTick`, `GPIO` (`BSRR`), `LPUART1` (VCP), `DMA1` + `DMAMUX1` |
| **Build & Toolchain** | CMake >= 3.20 + Ninja + `arm-none-eabi-g++` (GCC 13+), VS Code Dev Container (`.devcontainer/`), GitHub Actions CI |
| **Verification** | Host (**GoogleTest + GoogleMock** via `CTest`), zero-heap on-target MCU runner (`tests/hw/`), Doxygen (`WARN_AS_ERROR=YES`) |
| **Status** | Active Development (Stage 0 complete: toolchain, multi-target layout, CI, Dev Container, test templates) |

---

## Key Features

* **Strict Zero-Heap Determinism:** `_Min_Heap_Size = 0x0`, `-fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit`, enforced automatically by `scripts/check_firmware_policy.sh` in local Git hooks and CI.
* **Multi-Target Portability (`targets/<target>/`):** Switching or porting to a new MCU requires adding a single self-contained folder under `targets/` with its `target.cmake`, linker script, startup, CMSIS, and drivers — zero edits to `app/`, `interfaces/`, or root `CMakeLists.txt`.
* **Register-Level Mastery (RM0440):** Direct CMSIS control over 170 MHz Range 1 Boost Mode, 4 Flash Wait States, atomic `GPIOx->BSRR`, `LPUART1` 20-bit `BRR`, `DMAMUX1` request routing, and Cortex-M `__DMB()` memory barriers.
* **Dual-Level Verification:** Host-native **GoogleTest + GoogleMock** unit tests for portable `app/` logic combined with a zero-heap on-target C++20 test binary (`hw_tests.elf`) for real silicon checks.
* **Disciplined AI-Assisted Workflow:** `AGENTS.md` defines a strict mentor/reviewer contract shared by `GEMINI.md` and `CLAUDE.md` (no unasked code generation, inline `// TODO(mentor):` hints blocked on `main`, every register verified against `RM0440`).

---

## System Architecture & Design Decisions

```mermaid
flowchart TB
    subgraph APP["app/ — Portable Domain Logic (Zero CMSIS)"]
        Core["Blinker / State Machines / CLI Parser"]
    end

    subgraph IF["interfaces/ — Hardware Contracts (DIP)"]
        PortPin["IOutputPin"]
        PortUart["IUart"]
    end

    subgraph TGT["targets/nucleo_g474re/ — Self-Contained MCU Target"]
        Main["main.cpp (Composition Root)"]
        Drv["drivers/ (Clock, GpioPin, LpUart, DmaChannel)"]
        Cmsis["cmsis/ + startup/ + linker/"]
    end

    subgraph TEST["tests/host/ — PC Unit Tests (x64 g++)"]
        Mock["GoogleMock (MockPin, MockUart)"]
    end

    Main --> Core
    Main --> Drv
    Core --> PortPin
    Core --> PortUart
    Drv --> PortPin
    Drv --> PortUart
    Drv --> Cmsis
    Mock --> PortPin
    Mock --> PortUart
    Mock --> Core
```

### Design Patterns & Engineering Decisions

| Pattern / Decision | Problem Solved | Trade-off / Rationale |
| --- | --- | --- |
| **Multi-Target Layout (`targets/<target>/`)** | Isolates all silicon, CMSIS, startup, linker, and pinout files from portable application code (`ADR-05`). | Requires a thin `target.cmake` per board; enables `-DTARGET=<board>` switching with zero `#ifdef` sprawl in `app/`. |
| **Bare-Metal C++20 without Exceptions/RTTI** | Guarantees bounded Flash/RAM footprint and deterministic execution without heap fragmentation (`ADR-01`). | Errors are returned explicitly (`[[nodiscard]]` + `enum class` / `etl::expected`) instead of `try`/`catch`. |
| **Freestanding STL + ETL** | Eliminates hidden dynamic allocations from STL containers while keeping modern fixed-capacity data structures (`ADR-02`). | Buffer capacities are fixed at compile time via template arguments (`etl::circular_buffer<uint8_t, N>`). |
| **Dual Test Strategy (GoogleTest Host + Zero-Heap MCU)** | GoogleMock enables expressive C++20 interface mocking on PC without forcing heap usage onto the MCU (`ADR-04`). | On-target driver verification uses a 400-byte zero-heap `hw_test::Runner` instead of running GoogleTest on silicon. |

Full decision log: [docs/decisions.md](docs/decisions.md).

---

## Code Quality & Testing (QA)

* **Host Unit Tests:** [GoogleTest + GoogleMock](https://github.com/google/googletest) (fetched via CMake `FetchContent` `v1.15.2`, integrated with `CTest`) testing portable `app/` logic against mocked `interfaces/`.
* **On-Target MCU Tests:** Zero-heap C++20 `hw_test::Runner` (`tests/hw/`) compiled with `arm-none-eabi-g++` into `hw_tests.elf` for register and peripheral checks on real hardware.
* **Automated Gates (`.githooks/` + GitHub Actions CI):**
  * `-Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror` across ARM Debug, ARM Release, HW Tests, and Host Tests.
  * `scripts/check_firmware_policy.sh`: blocks heap allocations (`new`/`malloc`/`<vector>`/`<string>`/`<iostream>`), trailing whitespace, missing EOF `LF`, and leftover mentor markers on `main`.
  * Conventional Commits enforcement (`.githooks/commit-msg`) and Doxygen `WARN_AS_ERROR = YES`.

```bash
# 1. Run host-native GoogleTest + GoogleMock unit tests (no hardware required)
cmake -DBUILD_HOST_TESTS=ON -DENABLE_WERROR=ON -S . -B out/HostTests -G Ninja
cmake --build out/HostTests
ctest --test-dir out/HostTests --output-on-failure

# 2. Build zero-heap on-target MCU hardware tests
cmake -DTARGET=nucleo_g474re -DBUILD_HW_TESTS=ON -DCMAKE_BUILD_TYPE=Debug -S . -B out/HwTests -G Ninja
cmake --build out/HwTests --target hw_tests
```

---

## Installation, Build & Setup

### Prerequisites

* **Hardware:** ST NUCLEO-G474RE (on-board ST-LINK-V3E)
* **Toolchain:** `arm-none-eabi-g++` (GCC 13+), native `g++` (for host tests), `cmake` >= 3.20, `ninja`, `doxygen`
* **Optional Container:** VS Code + Docker (**Dev Container** in `.devcontainer/` matches the GitHub Actions Linux toolchain 1:1)

### Option A: One-Command Headless Docker Build (No Dev Container Session Needed)

Build directly from your host VS Code (preserving native Windows ST-LINK debugging) using the single-shot wrapper around `.devcontainer/Dockerfile`. On first run, the `embedded-cpp-fw-builder` image is built automatically; compiled artifacts are synced into `out/App/` for immediate flashing/debugging.

```powershell
# Windows (or use VS Code Tasks: "[Docker] App Build", "[Docker] Full CI Check (All)")
.\.devcontainer\docker_build.bat app         # ARM firmware -> out/App/
.\.devcontainer\docker_build.bat rebuild     # Clean ARM firmware rebuild
.\.devcontainer\docker_build.bat hw-tests    # On-target MCU test binary -> out/HwTests/
.\.devcontainer\docker_build.bat host-tests  # GoogleTest + GoogleMock (CTest)
.\.devcontainer\docker_build.bat docs        # Doxygen HTML -> out/docs/html/
.\.devcontainer\docker_build.bat all         # Full CI-equivalent check
.\.devcontainer\docker_build.bat clean       # Remove out/Docker/
```

```bash
# Linux / macOS / Git Bash
./.devcontainer/docker_build.sh all

# Long-term offline toolchain archival (export / restore embedded-cpp-fw-builder image)
./.devcontainer/export_image.sh              # -> out/embedded-cpp-fw-builder.tar.gz (+ .sha256)
./.devcontainer/import_image.sh              # restores image from archive (also .bat on Windows)
```

### Option B: Interactive VS Code Dev Container (Zero Local Toolchain Setup)

Requires **Docker** and the VS Code **Dev Containers** extension (`ms-vscode-remote.remote-containers`). The container mirrors the GitHub Actions Ubuntu 24.04 environment (`arm-none-eabi-g++`, `g++`, `cmake`, `ninja`, `clang-tidy`, `cppcheck`, `doxygen`, `openocd`).

1. Clone the repository and open it in VS Code:
   ```bash
   git clone --recursive https://github.com/HareoPL/embedded_cpp_fw.git
   code embedded_cpp_fw
   ```
2. Open the Command Palette (`Ctrl+Shift+P`) and run **`Dev Containers: Reopen in Container`**.
   *(On first open, `postCreateCommand` automatically activates `.githooks`.)*
3. Build ARM firmware, on-target HW tests, host GoogleTest suite, or API docs inside the container terminal (or via VS Code Tasks):
   ```bash
   # ARM firmware (Debug)
   cmake -DTARGET=nucleo_g474re -DCMAKE_BUILD_TYPE=Debug -DENABLE_WERROR=ON -S . -B out/App -G Ninja
   cmake --build out/App --target embedded_cpp_fw

   # On-target MCU hardware tests
   cmake -DTARGET=nucleo_g474re -DBUILD_HW_TESTS=ON -DCMAKE_BUILD_TYPE=Debug -S . -B out/HwTests -G Ninja
   cmake --build out/HwTests --target hw_tests

   # Host-native GoogleTest + GoogleMock suite
   cmake -DBUILD_HOST_TESTS=ON -DENABLE_WERROR=ON -S . -B out/HostTests -G Ninja
   cmake --build out/HostTests
   ctest --test-dir out/HostTests --output-on-failure

   # API documentation
   doxygen
   ```

> **Note (Windows Docker Desktop + ST-LINK):** Build artifacts (`out/App/embedded_cpp_fw.elf`) are written directly to the bind-mounted workspace folder, so you can build inside Docker (Option A or B) and flash/debug via ST-LINK from Windows (or forward USB to WSL2 via `usbipd-win`).

### Option C: Local Native Build (Windows / Linux)

#### 1. Clone & Activate Local Git Hooks

```bash
git clone --recursive https://github.com/HareoPL/embedded_cpp_fw.git
cd embedded_cpp_fw
git config core.hooksPath .githooks
```

#### 2. Configure Target Firmware

```bash
cmake -DTARGET=nucleo_g474re -DCMAKE_BUILD_TYPE=Debug -S . -B out/App -G Ninja
```

#### 3. Build Firmware & API Documentation

```bash
cmake --build out/App --target embedded_cpp_fw
doxygen
```

#### 4. Flash & Debug

Use the VS Code Cortex-Debug launch configuration (`Cmake APP launch - STlink` in `.vscode/launch.json`) or flash `out/App/embedded_cpp_fw.elf` via OpenOCD / STM32CubeProgrammer.

---

## Repository Structure

```text
embedded_cpp_fw/
├── app/                          # 100% hardware-independent C++20 domain logic & CLI
├── interfaces/                   # Abstract hardware contracts (DIP: IOutputPin, IUart, ...)
├── targets/
│   └── nucleo_g474re/            # Self-contained MCU/board target (copy to port to a new MCU)
│       ├── target.cmake          # Core/FPU flags, defines, linker script, startup & drivers
│       ├── main.cpp / main.hpp   # Composition Root wiring target drivers into app/
│       ├── drivers/              # STM32G474RE bare-metal CMSIS drivers
│       ├── cmsis/                # Vendor CMSIS Core & STM32G4 Device headers
│       ├── startup/              # startup_stm32g474retx.s vector table
│       └── linker/               # STM32G474RETX_FLASH.ld (_Min_Heap_Size = 0x0)
├── tests/
│   ├── host/                     # Host-native GoogleTest + GoogleMock suites (CTest)
│   └── hw/                       # Zero-heap on-target MCU test runner & templates
├── cmake/                        # Generic ARM GCC toolchain & bare-metal C++20 flags
├── docs/                         # Architecture Decision Records (docs/decisions.md)
├── scripts/                      # Shared firmware policy & hygiene checker
├── .devcontainer/                # Reproducible Ubuntu 24.04 ARM/Host/Doxygen container
├── .githooks/                    # Local commit-msg & pre-commit quality gates
├── .github/workflows/            # GitHub Actions CI + GitHub Pages Doxygen deployment
├── CMakeLists.txt                # Multi-target entry point (-DTARGET, -DBUILD_HOST_TESTS, -DBUILD_HW_TESTS)
├── Doxyfile                      # Strict Doxygen configuration (WARN_AS_ERROR = YES)
├── AGENTS.md                     # Single Source of Truth for AI mentor workflow (GEMINI.md / CLAUDE.md)
└── SECURITY.md                   # Responsible vulnerability disclosure policy
```

---

<details>
<summary><b>🔬 Hardware Pinout, Memory Footprint & Verification Notes</b></summary>

**Pinout / Interface Mapping (NUCLEO-G474RE — UM2505)**

| Signal | Pin | Peripheral / Role | Notes |
| --- | --- | --- | --- |
| `OSC_IN` / `OSC_OUT` | `PF0` / `PF1` | `HSE` 24 MHz crystal (`X3`) | Input to PLL for 170 MHz SYSCLK (Range 1 Boost, 4 Flash WS) |
| `LD2` (User LED) | `PA5` | `GPIOA` Output | Atomic set/reset via `GPIOA->BSRR` |
| `B1` (User Button) | `PC13` | `GPIOC` Input | Optional EXTI / input experiments |
| `VCP_TX` / `VCP_RX` | `PA2` / `PA3` | `LPUART1` (ST-LINK-V3E VCP) | `BRR = 256 * f_CK / baud`; routed via `DMAMUX1` in Stage 3c |

**Memory Footprint (Stage 0 Baseline — `arm-none-eabi-size`, Debug `-Og`)**

* **Main Firmware (`embedded_cpp_fw.elf`):** Flash `804 B / 512 KB (0.15%)`, RAM `4128 B / 128 KB (3.15%, incl. 4 KB stack)`
* **On-Target HW Test Runner (`hw_tests.elf`):** Flash `1216 B / 512 KB (0.23%)`, RAM `4144 B / 128 KB (3.16%)`
* **Heap Allocation:** `0 B` (`_Min_Heap_Size = 0x0`)

</details>

---

## Roadmap

### Delivered
* [x] **Stage 0:** Multi-target `targets/nucleo_g474re/` layout, CMake/Ninja C++20 bare-metal toolchain, Dev Container, Git hooks, GitHub Actions CI, Doxygen (`WARN_AS_ERROR`), GoogleTest/GoogleMock host template, and zero-heap MCU test runner.

### Planned (Full Roadmap: [docs/ROADMAP.md](docs/ROADMAP.md))

**Phase 1 — Bare-Metal C++20 Foundation**
* [ ] **Stage 1 (`v0.1.0-clocks`):** `SystemInit` (FPU enable), HSE 24 MHz -> PLL 170 MHz (Range 1 Boost, 4 Flash WS), `SysTick` 1 ms.
* [ ] **Stage 2 (`v0.2.0-led`):** `GpioPin` driver (`LD2` `PA5`, `BSRR`), `IOutputPin` DIP contract, portable `Blinker` + host GoogleMock tests.
* [ ] **Stage 3a (`v0.3.0-lpuart-polling`):** `LPUART1` polling TX/RX (`std::span`, `constexpr` BRR, `enum class` errors).
* [ ] **Stage 3b (`v0.4.0-lpuart-irq`):** `LPUART1` IRQ + **ETL** `etl::circular_buffer` + RAII `InterruptGuard`.
* [ ] **Stage 3c (`v0.5.0-lpuart-dma`):** `LPUART1` + `DMA1` + `DMAMUX1` + `__DMB()` memory barriers.
* [ ] **Stage 4 (`v1.0.0-cli`):** Zero-heap interactive CLI over `LPUART1` DMA (`led`, `stats`, `uptime`) + full host `CTest` suite and lab captures.

**Phase 2 — RTOS & Non-Volatile Storage**
* [ ] **Stage 5 (`v1.1.0-freertos`):** Static-only FreeRTOS (`third_party/freertos/` + `middleware/freertos/` OSAL), task-aware `IWDG`, thread-safe logging.
* [ ] **Stage 6 (`v1.2.0-flash-nvs`):** Internal Flash driver (Bank 2 RWW, 2 KB pages) + portable wear-leveled NVS with CRC32 (`IFlash`/`INvs`, host-tested on `RamFlash`).

**Phase 3 — Bootloader, OTA & Anti-Brick**
* [ ] **Stage 7 (`v2.0.0-bootloader`):** Portable Flash partitioning (`BOOT` 32 KB + `APP_ACTIVE` + `APP_OTA_STAGING` + `NVS` + `BOOT_STAGE`), `SCB->VTOR`, `.noinit` anti-brick recovery.
* [ ] **Stage 8 (`v2.1.0-ota`):** Transport-agnostic OTA updates (App rollback + staged Bootloader self-update via `.RamFunc`).

**Phase 4 — Secure Core Migration (Cortex-M4 → Cortex-M33 TrustZone)**
* [ ] **Stage 9 (`v3.0.0-m33-port`):** Port to a Cortex-M33 board as a new `targets/<m33_board>/` with zero edits to `app/` and `interfaces/`.
* [ ] **Stage 10 (`v3.1.0-trustzone`):** Secure / Non-secure split with keys and crypto behind `ICryptoService` / `IKeyStore`.
* [ ] **Stage 11 (`v3.2.0-secure-boot`):** Hardware Root of Trust, secure boot, HW crypto + TRNG, hardware anti-rollback.

---

## Related Repositories

| Repository | Role | Target / Stack |
| --- | --- | --- |
| [`embedded_cpp_fw`](https://github.com/HareoPL/embedded_cpp_fw) | Bare-metal C++20 learning-to-portfolio firmware | STM32G474RE / CMSIS / C++20 / ETL / GoogleTest |

---

## Security, License & Contact

* **Security:** Please report vulnerabilities privately — see [SECURITY.md](https://github.com/HareoPL/embedded_cpp_fw/blob/main/SECURITY.md) for disclosure guidelines.
* **Author & Project Contact:** Jan Łukaszewicz · [plhareo@gmail.com](mailto:plhareo@gmail.com) · [GitHub](https://github.com/HareoPL) · [LinkedIn](https://linkedin.com/in/jan-luk) · [hareo.pl](https://hareo.pl/)
