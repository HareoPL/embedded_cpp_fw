# Changelog

All notable changes to this project will be documented in this file.
The format is inspired by [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and commits follow [Conventional Commits](https://www.conventionalcommits.org/).

## [Unreleased]

## [0.2.0] - 2026-12-28

### Added
- `IOutputPin` hardware contract (`interfaces/`) and bare-metal CMSIS `GpioPin` driver with atomic `BSRR` writes.
- Portable non-blocking `Blinker` (`app/`) driving `LD2` (`PA5`) from the 1 ms `SysTick` timebase.
- GoogleTest + GoogleMock suite for `Blinker`, verified with manual mutation testing.
- `ADR-08` (virtual interface vs C++20 concept) and mutation testing rules in `AGENTS.md`.

### Removed
- `docs/cpp_notes.md` is no longer tracked (local symlink to personal notes).

## [0.1.0] - 2026-12-17

### Added
- 170 MHz PLL clock configuration (HSE 24 MHz, Boost Mode, 4 Flash wait states) and 1 ms `SysTick` timebase.
- ETL submodule with MCU and host profiles.

## [0.0.2] - 2026-12-15

### Added
- Project guidance (`AGENTS.md`, `GEMINI.md`, `CLAUDE.md`) for mentor-driven bare-metal C++20 development.
- CMake + Ninja + `arm-none-eabi-g++` C++20 bare-metal build configuration with host-native test target (`-DBUILD_HOST_TESTS=ON`).
- Lightweight Git hooks (`.githooks/commit-msg`, `.githooks/pre-commit`) and shared firmware policy check (`scripts/check_firmware_policy.sh`).
- GitHub Actions CI workflow (`.github/workflows/ci.yml`) for policy check, ARM Debug/Release builds with size report, and host-native tests.
- Architecture Decision Records (`docs/decisions.md`) and project overview (`README.md`).
- Doxygen configuration (`Doxyfile`) with `WARN_AS_ERROR = YES`, CI validation job, and GitHub Pages deployment workflow (`.github/workflows/docs-pages.yml`).
- VS Code Dev Container configuration (`.devcontainer/`) matching the GitHub Actions Linux toolchain (ARM GCC, native `g++`, CMake, Ninja, `clang-tidy`, `cppcheck`, `doxygen`, `openocd`) plus headless Docker build wrappers (`docker_build.bat` / `docker_build.sh`) integrated with VS Code Tasks.
- Dual-level test templates: host-native **GoogleTest + GoogleMock** (`tests/host/`) and zero-heap on-target MCU runner (`tests/hw/`).
- Multi-target directory layout (`targets/nucleo_g474re/`) isolating all MCU-specific CMSIS, startup, linker, and driver files behind `-DTARGET=<target>`.
- Repository `README.md` (HareoPL v2 standard), `SECURITY.md`, and GitHub Linguist vendoring rules in `.gitattributes`.
- Long-term 3-phase `docs/ROADMAP.md` (Bare-Metal C++20 -> Static FreeRTOS & NVS -> Bootloader & OTA), `ADR-06`, and `.gitkeep` markers for empty architecture directories.
