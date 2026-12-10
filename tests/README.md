# Testing Guide (Host GoogleTest + On-Target MCU)

This project separates tests into **two complementary levels**:

| Level | Directory | Framework | Where it runs | What it tests |
|---|---|---|---|---|
| **Host Unit Tests** | `tests/host/` | **GoogleTest + GoogleMock** | PC (`g++` C++20) + GitHub Actions CI | Pure `app/` logic, state machines, CLI parser, protocols with mocked `interfaces/` |
| **On-Target HW Tests** | `tests/hw/` | Zero-heap C++20 `hw_test::Runner` | NUCLEO-G474RE (`arm-none-eabi-g++`) | Silicon registers (`RCC`, `GPIO`, `LPUART1`, `DMA1`/`DMAMUX1`) and real timing |

> **Why GoogleTest is NOT compiled for the MCU:** GoogleTest/GoogleMock depends on heap allocation, `std::string`, `std::vector`, and `<iostream>`, which violate our bare-metal constraints (`-fno-exceptions`, `-fno-rtti`, `_Min_Heap_Size = 0x0`). Using GoogleTest on the host + a zero-heap runner on the MCU is standard practice in professional embedded C++.

---

## 1. Host Unit Tests (GoogleTest + GoogleMock)

```bash
cmake -DBUILD_HOST_TESTS=ON -S . -B out/HostTests -G Ninja
cmake --build out/HostTests
ctest --test-dir out/HostTests --output-on-failure
```

### Quick GoogleTest / GoogleMock cheat sheet
- `TEST(Suite, Case)` — standalone unit test.
- `TEST_F(Fixture, Case)` — test using a shared fixture class (`SetUp()` / `TearDown()`).
- `EXPECT_*` vs `ASSERT_*` — `EXPECT_*` records failure and continues; `ASSERT_*` stops the test immediately.
- `MOCK_METHOD(ReturnType, method_name, (Args...), (override))` — defines a mock method for an abstract interface (`interfaces/`).
- `StrictMock<MockT>` — fails automatically on unexpected calls to hardware interfaces.
- `EXPECT_CALL(mock, method(arg)).Times(1)` — verifies exact interaction with the hardware contract.

See [host/template_gtest.cpp](host/template_gtest.cpp) for a complete runnable example.

---

## 2. On-Target MCU Tests (Zero-Heap)

```bash
cmake -DBUILD_HW_TESTS=ON -DCMAKE_BUILD_TYPE=Debug -S . -B out/HwTests -G Ninja
cmake --build out/HwTests --target hw_tests
```

Flash `out/HwTests/hw_tests.elf` to NUCLEO-G474RE and watch `g_hw_test_summary` in Cortex-Debug Live Watch (or pass an `LPUART1` print callback to `hw_test::Runner`).

See [hw/template_hw_test.cpp](hw/template_hw_test.cpp) and [hw/hw_test_runner.hpp](hw/hw_test_runner.hpp).
