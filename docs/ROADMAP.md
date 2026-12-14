# Project Roadmap (`embedded_cpp_fw`)

Long-term engineering progression from bare-metal C++20 fundamentals to a portable, RTOS-capable embedded firmware with NVS storage, secure bootloader, and OTA updates.

All layers strictly follow **Dependency Inversion (`interfaces/`)** and **multi-target isolation (`targets/<target>/`)** so domain logic, NVS, OTA protocol, and middleware bridges remain portable across MCUs and 100% testable on a host PC via **GoogleTest + GoogleMock**.

---

## Phase 1 — Bare-Metal C++20 Foundation (Stages 0–4)

Goal: master modern C++20 (`constexpr`, `static_assert`, `std::span`, RAII, OOP, DIP), STM32G474RE registers (`RM0440`), ETL zero-heap containers, and host-native TDD.

| Stage | Tag | Hardware / System Scope | C++20 & Architecture Scope | Status |
| --- | --- | --- | --- | --- |
| **0. Toolchain & Infra** | `v0.0.1` | Multi-target `targets/nucleo_g474re/`, CMake/Ninja, Docker/DevContainer, CI, Doxygen, GoogleTest + zero-heap MCU runner | Bare-metal C++20 flags (`-fno-exceptions -fno-rtti`), zero heap (`_Min_Heap_Size = 0x0`), Git hooks | Done |
| **1. Clock System** | `v0.1.0-clocks` | `SystemInit` (FPU enable in `SCB->CPACR`), `PWR` Range 1 Boost Mode, `FLASH` 4 Wait States, HSE 24 MHz -> PLL 170 MHz, `SysTick` 1 ms | `constexpr` / `consteval` PLL calculation, `static_assert`, C++20 designated initializers, `extern "C"` | Planned |
| **2. Hello World #1 (LED)** | `v0.2.0-led` | `LD2` on `PA5` (`GPIOA`, atomic `BSRR`) | `GpioPin` class, non-copyable handles (`= delete`), `IOutputPin` DIP contract, portable `Blinker` + GoogleMock tests | Planned |
| **3a. LPUART1 Polling** | `v0.3.0-lpuart-polling` | `LPUART1` (`PA2`/`PA3` ST-LINK VCP), `BRR = 256 * f_CK / baud`, TX/RX status flags | `std::span`, `std::string_view`, `[[nodiscard]]`, `enum class` errors, `IUart` contract | Planned |
| **3b. LPUART1 IRQ + ETL** | `v0.4.0-lpuart-irq` | `NVIC`, `extern "C" LPUART1_IRQHandler`, `TXEIE`/`RXNEIE`, error flags (`ORE`/`FE`/`NE` in `ICR`) | **ETL** (`etl_profile.h`, `etl::circular_buffer`), RAII `InterruptGuard`, `std::atomic`, ISR-to-object bridge | Planned |
| **3c. LPUART1 DMA** | `v0.5.0-lpuart-dma` | `DMA1` + `DMAMUX1` (`LPUART1_TX`/`RX`), `TCIE`, optional `IDLE` detection | Composition (`LpUartDma` + `DmaChannel`), `__DMB()` barriers, async buffer lifetime, static vs dynamic polymorphism | Planned |
| **4. Zero-Heap CLI & QA** | `v1.0.0-cli` | Interactive CLI over `LPUART1` DMA (`led`, `stats`, `uptime`), Git-driven **Boot Banner** (`version.hpp`, `RCC->CSR` reset reason) + lab measurements | Portable `app/` CLI parser on `std::string_view`/ETL, full host `CTest` suite | Planned |

> **Governance Decision Gate (after `v1.0.0-cli` / before Phase 3):** Phase 1 uses the lightweight portfolio standard + manual mentor mode for learning C++20. Before Phase 2 (FreeRTOS & NVS) or at the latest before Phase 3 (Bootloader & OTA, where binary `ImageHeader` / OTA contracts and anti-brick invariants become safety-critical), decide whether to onboard the repository to the full Engineering Project Standard (machine-readable `contracts/*.json`, task fences, oracle/mutation gates).

---

## Phase 2 — RTOS & Non-Volatile Storage (Stages 5–6)

Goal: introduce deterministic multitasking and wear-leveled persistent storage while preserving 100% hardware independence of `app/`.

| Stage | Tag | Hardware / System Scope | Architecture & Portability Scope | Status |
| --- | --- | --- | --- | --- |
| **5. Static FreeRTOS** | `v1.1.0-freertos` | FreeRTOS-Kernel in `third_party/freertos/` (100% static allocation, `configSUPPORT_DYNAMIC_ALLOCATION=0`, no `heap_*.c`), `tasks_config.hpp`, task-aware hardware `IWDG`, thread-safe logging | `middleware/freertos/` C++ OSAL wrappers (`IMutex`, `StaticTask`, `StaticQueue`) + `IWatchdog` contract; target selects CPU port in `target.cmake` (`FREERTOS_PORT=GCC/ARM_CM4F`) + `targets/<target>/config/FreeRTOSConfig.h` | Planned |
| **6. Internal Flash & NVS** | `v1.2.0-flash-nvs` | STM32G474RE internal Flash driver (64-bit double-word programming, 2 KB page erase, Dual-Bank RWW in Bank 2) | `IFlash` / `IBlockDevice` / `INvs` contracts in `interfaces/`; file/disk-like NVS abstraction with **TRIM / garbage collection (compaction)**, wear-leveling, CRC32 & power-loss resilience (custom log-structured NVS or LittleFS over `IBlockDevice`), tested 100% on PC via `RamFlash` | Planned |

---

## Phase 3 — Bootloader, OTA & Anti-Brick Recovery (Stages 7–8)

Goal: split Flash cleanly for remote firmware updates (application and staged bootloader) with power-loss safety and rollback protection.

| Stage | Tag | Hardware / System Scope | Architecture & Portability Scope | Status |
| --- | --- | --- | --- | --- |
| **7. Bootloader & Partitioning** | `v2.0.0-bootloader` | Multi-image linker scripts (`BOOTLOADER` + `APP_ACTIVE` + `APP_OTA_STAGING` + `NVS` + `BOOT_STAGE`), `SCB->VTOR` relocation, `.noinit` shared RAM (boot counter + `HardFault` `PC`/`LR`/`CFSR` snapshot), per-page `IWDG` refresh during Flash erase/copy | Linker-exported partition symbols via `flash_layout.hpp`; 64 B `ImageHeader` (`static_assert`, `magic`, `target_id`, SemVer + Git SHA) + `IImageVerifier` (HW `CRC-32` -> upgradeable to `SHA-256 + Ed25519/ECDSA` for CRA) + `tools/pack_image.py` | Planned |
| **8. OTA Update Engine** | `v2.1.0-ota` | Jitter-resilient binary OTA over `LPUART1` (COBS or `SOF` + `seq_num` + `offset` + `len` + `CRC`, idempotent `DATA`/`ACK`/`STATUS` resume), App rollback, safe Bootloader self-update via `BOOT_STAGE` + `.RamFunc` | Transport-agnostic `ITransport` interface (ready for ESP32 Wi-Fi/BLE companion MCU or CAN-FD), host `tools/ota_uploader.py` (`pyserial`) + power-loss GoogleTest scenarios | Planned |

---

## Phase 4 — Secure Core Migration: Cortex-M4 → Cortex-M33 with TrustZone (Stages 9–11)

Goal: show a real migration from a classic core to a security-capable core. STM32G474RE (Cortex-M4F) was chosen **deliberately** for Phases 1–3: it has no TrustZone, no hardware-isolated key storage and no immutable secure boot chain, so image verification, key handling and rollback protection are implemented in software and their limits stay visible. Phase 4 ports the firmware to an Armv8-M Mainline **Cortex-M33** MCU with **TrustZone** and proves the DIP architecture: only `targets/<target>/` (plus the new secure image) changes, while `app/`, `interfaces/` and `tests/host/` stay untouched.

> **Decision Gate (before Stage 9):** select the Cortex-M33 MCU/board and the secure boot chain (vendor ROM secure boot, TF-M BL2 or MCUboot) and record them as an ADR, together with how signing keys are kept outside the repository.

| Stage | Tag | Hardware / System Scope | Architecture & Portability Scope | Status |
| --- | --- | --- | --- | --- |
| **9. Cortex-M33 Port** | `v3.0.0-m33-port` | New self-contained `targets/<m33_board>/` (Armv8-M flags, startup, linker, CMSIS, clock/GPIO/UART/Flash drivers), CI matrix building both targets | Zero edits to `app/`, `interfaces/` and `tests/host/` (verified with `git diff --stat` per directory); same host `CTest` suite green; flash/RAM footprint compared with STM32G474RE | Planned |
| **10. TrustZone Split** | `v3.1.0-trustzone` | Secure / Non-secure partitioning (SAU/IDAU, vendor security controller), Secure image with Non-Secure-Callable veneers (`-mcmse`, `cmse_nonsecure_entry`), MPU in both worlds | Keys and crypto live only in the Secure world behind `ICryptoService` / `IKeyStore` contracts; the Non-secure application calls them through `interfaces/` like any other port | Planned |
| **11. Hardware Root of Trust & Secure Boot** | `v3.2.0-secure-boot` | Immutable secure boot chain, hardware crypto accelerator (hash / public-key) and TRNG, device-unique keys, hardware-backed anti-rollback counter, debug port lockdown via product lifecycle state | Phase 3 OTA protocol and `ImageHeader` reused unchanged; only the `IImageVerifier` / `IKeyStore` implementations are swapped; signature verification and boot time measured against the software variant from Stage 7 | Planned |

### Why migrate: Cortex-M4 (Phases 1–3) vs Cortex-M33 with TrustZone (Phase 4)

| Security Concern | STM32G474RE (Cortex-M4F) | Cortex-M33 with TrustZone |
| --- | --- | --- |
| Root of Trust | Own bootloader in write-protected Flash (WRP) + readout protection (RDP); no isolation from application code | Immutable boot chain anchored in hardware |
| Image verification | `CRC-32` (integrity only) -> software `SHA-256 + Ed25519/ECDSA` | Hardware hash and public-key acceleration |
| Key storage | Public key in Flash, protected only by RDP/WRP | Keys isolated in the Secure world, device-unique key derivation |
| Isolation | MPU only, single security domain | SAU + security controller + MPU, Secure / Non-secure worlds |
| Anti-rollback | Version counter in NVS (software) | Hardware-backed monotonic counter |
| EU CRA relevance | Limitations documented in the risk assessment | Stronger mitigations for Annex I Part I (integrity, protection from unauthorised access) |

---

## Preliminary Portable Flash Partition Layout (STM32G474RE — 512 KB Dual-Bank)

STM32G474RE operates by default in **Dual-Bank mode (`DBANK = 1`, RM0440)**: two independent 256 KB banks with **2 KB erase pages** (4 KB in Single-Bank mode) and **8-byte double-word writes**. Placing writable partitions in **Bank 2** leverages hardware **Read-While-Write (RWW)** so code executing in Bank 1 does not stall during NVS or OTA writes.

```text
Bank 1 (256 KB: 0x0800_0000 - 0x0803_FFFF) — Active Execution
├── 0x0800_0000  [ 32 KB ]  BOOTLOADER       (16 x 2 KB pages; entry point, image verify, anti-brick)
└── 0x0800_8000  [224 KB ]  APP_ACTIVE       (112 x 2 KB pages; VTOR aligned to 32 KB >= 512 B min)

Bank 2 (256 KB: 0x0804_0000 - 0x0807_FFFF) — Writable RWW Region (No CPU Stall)
├── 0x0804_0000  [208 KB ]  APP_OTA_STAGING  (104 x 2 KB pages; downloaded App image before swap)
├── 0x0807_4000  [ 16 KB ]  NVS              (8 x 2 KB pages; disk/file-like storage with TRIM/GC & wear-leveling)
└── 0x0807_8000  [ 32 KB ]  BOOT_STAGE       (16 x 2 KB pages; verified Bootloader update staging)
```

### Portability Rules Across Future MCUs
1. **No hardcoded Flash addresses in `app/` or `middleware/`:** partition bases, sizes, erase page size, and write alignment come exclusively from `targets/<target>/linker/` symbols and `targets/<target>/flash_layout.hpp`.
2. **Flexible NVS backend:** on MCUs with dedicated high-endurance DataFlash / EEPROM (or external FRAM/QSPI), the target binds `INvs` / `IBlockDevice` to that dedicated memory region without modifying application code.
3. **Middleware ports stay thin:** third-party kernels live untouched in `third_party/`; portable C++ bridges (e.g., `middleware/fatfs/diskio.cpp` -> `IBlockDevice`) live in `middleware/`; only silicon-specific config and drivers live in `targets/<target>/`.
