# Architecture Decision Records (ADR)

Krótki rejestr kluczowych, trudnych do odwrócenia decyzji architektonicznych projektu `embedded_cpp_fw`.

---

## ADR-01: C++20 bare-metal bez wyjątków, RTTI i dynamicznej alokacji

- **Status:** Zatwierdzona
- **Kontekst:** Firmware działa na STM32G474RE (512 KB Flash, 128 KB SRAM) bez systemu operacyjnego. Wymagana jest pełna deterministyczność pamięciowa i czasowa przy jednoczesnym wykorzystaniu nowoczesnego OOP i bezpieczeństwa typów C++20.
- **Decyzja:**
  - Kompilacja z `-std=c++20 -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit`.
  - `_Min_Heap_Size = 0x0` w skrypcie linkera oraz zakaz `new`/`delete`/`malloc`/`free` i alokujących nagłówków STL (egzekwowany przez `scripts/check_firmware_policy.sh` w `.githooks/pre-commit` i CI).
  - Obsługa błędów przez jawne typy zwracane (`enum class` / `etl::expected`) z `[[nodiscard]]`.
- **Konsekwencje:** Brak fragmentacji pamięci i narzutu `.eh_frame`; konieczność jawnej propagacji błędów oraz ostrożności przy metodach STL mogących rzucać wyjątki (np. zakaz `.at()` i `.value()`).

---

## ADR-02: Podzbiór freestanding STL + ETL zintegrowany w bazowym szablonie projektu

- **Status:** Zatwierdzona
- **Kontekst:** Standardowa biblioteka C++ (STL) domyślnie zakłada istnienie sterty dla kontenerów takich jak `std::vector` czy `std::string`, a nie zawiera deterministycznych struktur jak `circular_buffer`. Z kolei włączenie **ETL** już w bazowym szablonie repozytorium pozwala od Etapu 1 spójnie korzystać z `etl::expected` (obsługa błędów bez wyjątków) i nie przepisywać API sterowników w późniejszych etapach.
- **Decyzja:**
  - Korzystamy z bezpiecznego podzbioru *freestanding* STL (`<cstdint>`, `<array>`, `<span>`, `<string_view>`, `<type_traits>`, `<bit>`, `<atomic>`) w parze z **ETL (Embedded Template Library)** jako submodułem header-only w `third_party/etl/`.
  - Profile konfiguracyjne rozdzielamy na środowisko docelowe (`targets/<target>/config/etl_profile.h` z `ETL_NO_STD_OSTREAM`, `ETL_NO_STD_MUTEX`, `ETL_LOG_ERRORS`) oraz testy hosta (`tests/host/etl_profile.h` z `ETL_IN_UNIT_TEST`, `ETL_LOG_ERRORS`, `ETL_VERBOSE_ERRORS`). W obu profilach wyjątki ETL pozostają wyłączone (brak `ETL_THROW_EXCEPTIONS`, weryfikowane przez `static_assert(!etl::traits::using_exceptions)`).
- **Konsekwencje:** Pojemności wszystkich buforów i kolejek są znane w czasie kompilacji, asercje ETL kierują błędy do `etl::error_handler` zamiast ciężkiego `assert()`/`fprintf()` z `newlib-nano`, a narzut Flash/RAM wynosi 0 B dla nieużywanych nagłówków.

---

## ADR-03: LPUART1 (ST-LINK VCP PA2/PA3) oraz 4-warstwowy podział DIP z testami host-native

- **Status:** Zatwierdzona
- **Kontekst:** Na płytce NUCLEO-G474RE (UM2505) wirtualny port COM ze ST-LINK-V3E jest domyślnie podłączony do `LPUART1` (`PA2`/`PA3`). Jednocześnie chcemy weryfikować logikę aplikacji bez podłączonego sprzętu.
- **Decyzja:**
  - Komunikację szeregową realizujemy na `LPUART1` bez przeróbek zworek sprzętowych (kolejno: Polling -> IRQ -> DMA + `DMAMUX1`).
  - Kod dzielimy na 4 warstwy (`app/` -> `interfaces/` <- `drivers/` -> `Drivers/CMSIS/`), a `CMakeLists.txt` wspiera osobny cel `-DBUILD_HOST_TESTS=ON` kompilowany natywnym `g++` na PC i uruchamiany w GitHub Actions.
- **Konsekwencje:** `LPUART1` wymaga specyficznego wzoru na `BRR` (`256 * f_CK / baud`) i konfiguracji `DMAMUX1`; w zamian logika aplikacyjna jest w 100% testowalna w milisekundach na hoście.

---

## ADR-04: Rozdzielenie testów na GoogleTest/GoogleMock (Host) oraz lekki runner bez sterty (MCU)

- **Status:** Zatwierdzona
- **Kontekst:** Unity + FFF dobrze sprawdza się w czystym C, ale nie wspiera mockowania metod klas C++, interfejsów wirtualnych i szablonów. Z kolei GoogleTest/GoogleMock wymaga sterty i pełnego STL, co wyklucza jego uruchomienie na bare-metal STM32G474RE bez sterty.
- **Decyzja:**
  - **Host (`tests/host/`, `-DBUILD_HOST_TESTS=ON`):** **GoogleTest + GoogleMock** (pobierane przez CMake `FetchContent` v1.15.2) do testowania logiki `app/` z mockowaniem interfejsów `interfaces/`.
  - **MCU (`tests/hw/`, `-DBUILD_HW_TESTS=ON`):** minimalistyczny, bezstertowy runner C++20 (`hw_test::Runner`) budowany toolchainem ARM do testów rejestrów i sterowników bezpośrednio na płytce NUCLEO-G474RE.
- **Konsekwencje:** Pełna ekspresja C++20 i standard branżowy w testach hosta przy zachowaniu 100% dyscypliny zero-heap na mikrokontrolerze.

---

## ADR-05: Samowystarczalna struktura multi-target (`targets/<target>/`)

- **Status:** Zatwierdzona
- **Kontekst:** Rozrzucenie plików zależnych od MCU (`Drivers/`, `Startup/`, skrypty `.ld` w root, flagi `-mcpu` w `cmake/compiler_flags.cmake` oraz `#include "stm32g4xx.h"` w `app/src/main.cpp`) utrudnia portowanie aplikacji na inne mikrokontrolery i łamie czystość warstwy `app/`.
- **Decyzja:**
  - 100% plików zależnych od MCU i płytki przenosimy do jednego katalogu `targets/<target>/` (domyślnie `targets/nucleo_g474re/`), który zawiera `target.cmake`, `main.cpp` (Composition Root), `drivers/`, `cmsis/`, `startup/` oraz `linker/`.
  - `CMakeLists.txt` wybiera platformę jedną zmienną `-DTARGET=<target>`, a `cmake/compiler_flags.cmake` pobiera `TARGET_CORE_FLAGS` i `TARGET_LD_SCRIPT` z `target.cmake`.
  - Katalog `app/` pozostaje w 100% wolny od nagłówków sprzętowych.
- **Konsekwencje:** Portowanie na kolejne MCU sprowadza się do dodania nowego podkatalogu w `targets/` bez modyfikowania `app/`, `interfaces/`, `tests/host/` ani głównego `CMakeLists.txt`.

---

## ADR-06: Middleware (FreeRTOS, FatFS) i partycje Flash/NVS/OTA izolowane za `interfaces/`

- **Status:** Zatwierdzona (plan architektoniczny dla Faz 2–3)
- **Kontekst:** Projekt docelowo rozwinie się o FreeRTOS, NVS, Bootloader i OTA (a opcjonalnie FatFS) przy zachowaniu pełnej portowalności między mikrokontrolerami i testowalności na PC.
- **Decyzja:**
  - Czysty kod zewnętrznych bibliotek trafia do `third_party/` (bez lokalnych edycji), przenośne adaptery C++ i mostki (np. OSAL FreeRTOS, `diskio.cpp` -> `IBlockDevice`) do `middleware/`, a wyłącznie konfiguracja rdzenia (`FreeRTOSConfig.h`, `FREERTOS_PORT`, `flash_layout.hpp`, sterowniki peryferiów) do `targets/<target>/`.
  - FreeRTOS działa w 100% statycznej alokacji (`configSUPPORT_STATIC_ALLOCATION = 1`, `configSUPPORT_DYNAMIC_ALLOCATION = 0`, brak `heap_*.c`).
  - Kod NVS, Bootloadera i OTA operuje wyłącznie na abstrakcjach `IFlash` / `IBlockDevice` / `IPartition` / `INvs` / `ITransport` oraz symbolach eksportowanych z linkera — bez wpisywania gołych adresów Flash w `app/`. Na STM32G474RE (512 KB Dual-Bank, strony 2 KB) partycje zapisywane w locie (`APP_OTA_STAGING`, `NVS`, `BOOT_STAGE`) leżą w Banku 2 (sprzętowe RWW).
  - Partycję `NVS` traktujemy abstrakcyjnie jak dysk z plikami z obowiązkowym mechanizmem **TRIM / garbage collection (compaction)** i *wear-levelingiem* (oznaczanie usuniętych/nieaktualnych wpisów i odzyskiwanie stron Flash z odpornością na zanik zasilania — w Etapie 6 wybór między własnym log-structured NVS a LittleFS nad `IBlockDevice`).
- **Konsekwencje:** Na MCU z dedykowanym DataFlash/EEPROM lub innym rozmiarem stron kasowania podmienia się wyłącznie warstwę `targets/<target>/`; cała logika NVS i OTA jest w 100% testowalna w GoogleTest na atrapie `RamFlash`.

---

## ADR-07: Bezpieczeństwo OTA, format ramki binarnej, `ImageHeader` i diagnostyka awarii

- **Status:** Zatwierdzona (plan architektoniczny dla Faz 2–3, kierunek Embedded Security / CRA)
- **Kontekst:** Zdalna aktualizacja po UART (w tym przez zewnętrzny modem Wi-Fi/BLE np. ESP32) jest narażona na jitter czasowy, duplikaty pakietów, uszkodzenia transmisji, wgranie obrazu z innego MCU oraz zaniki zasilania w trakcie zapisu Flash.
- **Decyzja:**
  - **Framing OTA:** jawna ramka binarna odporna na jitter (COBS ze znacznikiem końca `0x00` albo `SOF + version + type + seq_num + offset + len + payload + CRC`), idempotentny zapis po `offset`/`seq_num` i wznawianie przez `STATUS`.
  - **Integralność i gotowość kryptograficzna:** każdy obraz posiada stały 64-bajtowy `ImageHeader` (`static_assert`, `magic`, `target_id`, SemVer + Git SHA, rozmiar, suma kontrolna) generowany przez `tools/pack_image.py` i weryfikowany przez abstrakcję `IImageVerifier` (na start sprzętowy `CRC-32` STM32G4, gotowy do podmiany na `SHA-256 + Ed25519/ECDSA`).
  - **Niezawodność i diagnostyka:** kontrakt `IWatchdog` (task-aware `IWDG` od Etapu 5 + jawne odświeżanie między stronami Flash w Bootloaderze/OTA), Boot Banner z przyczyną resetu (`RCC->CSR`) oraz zrzut `HardFault` (`PC`/`LR`/`CFSR`) do pamięci `.noinit`.
- **Konsekwencje:** Protokół OTA i weryfikator obrazu są testowalne w 100% w GoogleTest (w tym symulacja utraty pakietów i zaniku zasilania), a wdrożenie podpisu kryptograficznego w przyszłości nie wymaga zmiany logiki transportu.

---

## ADR-08: Kontrakt `IOutputPin` jako interfejs z metodami wirtualnymi zamiast *C++20 concept*

- **Status:** Zatwierdzona (Etap 2; porównanie z *concepts* wracamy w Etapie 3c)
- **Kontekst:** `app::Blinker` musi sterować pinem bez zależności od CMSIS i dawać się testować na hoście. Rozważane były dwa warianty DIP: polimorfizm dynamiczny (klasa abstrakcyjna) oraz statyczny (szablon `Blinker<Pin>` ograniczony *concept*).
- **Decyzja:**
  - `interfaces::io::IOutputPin` to klasa abstrakcyjna z metodami `virtual ... noexcept`; `Blinker` przechowuje referencję `IOutputPin&` wstrzykiwaną w konstruktorze.
  - `drivers::gpio::GpioPin` implementuje interfejs i jest oznaczony `final`; testy hosta podstawiają `MockOutputPin` (GoogleMock).
- **Konsekwencje:**
  - Zyski: `Blinker` jest zwykłą klasą z implementacją w `.cpp`, mockowanie przez `MOCK_METHOD` jest bezpośrednie, a implementację pinu można podmienić w czasie działania programu.
  - Koszty: `vtable` we Flash, wskaźnik na `vtable` w każdym obiekcie pinu i wywołanie pośrednie z `Blinker` (bez LTO kompilator zwykle go nie zdewirtualizuje mimo `final`). Przy przełączaniu LED co setki milisekund koszt czasowy jest pomijalny; dla ścieżek krytycznych czasowo decyzję należy ocenić osobno.
