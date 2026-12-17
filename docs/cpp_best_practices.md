# Embedded C++20 Best Practices (Skill-Ready Playbook)

Zwięzły zbiór wypracowanych reguł inżynierskich C++20 Bare-Metal. Plik jest pisany w formie normatywnych zasad (**Zawsze / Nigdy / Dlaczego**), aby w przyszłości można go było bezpośrednio przekształcić w `SKILL.md` dla agentów AI (*second-brain*). Wykluczony z Doxygena (`Doxyfile`).

---

## 1. Przestrzenie nazw (`namespace`) i struktura modułów

- **Zawsze** zamykaj każdy sterownik w zagnieżdżonej przestrzeni nazw `namespace drivers::<moduł>` (składnia C++17, np. `drivers::clock`, `drivers::gpio`, `drivers::lpuart`, `drivers::dma`).
  - *Dlaczego:* eliminuje prefiksy w stylu C (`ClockError`, `UartError`) — każdy moduł używa czystych, spójnych nazw `Error`, `Result`, `Config` bez kolizji z innymi modułami i CMSIS.
- **Zawsze** trzymaj typy pomocnicze (`enum class`, `using`) w pliku `.hpp` modułu, do którego należą — **nigdy** nie wrzucaj wszystkich enumów projektu do jednego globalnego pliku `all_types.hpp`.
- **Zawsze** używaj anonimowego `namespace { ... }` w plikach `.cpp` dla stałych i funkcji prywatnych (zamiast `static` z C) — **nigdy** w plikach `.hpp`.
- **Zawsze** w pliku `foo.cpp` dołączaj `"foo.hpp"` jako **pierwszy** `#include`.
  - *Dlaczego:* kompilator natychmiast wykryje, jeśli `foo.hpp` nie jest samowystarczalny i brakuje mu jakiegoś `#include`.
- **Nigdy** nie dołączaj nagłówków CMSIS (`stm32g4xx.h`) w publicznych plikach `.hpp` sterowników, jeśli nagłówek ich nie wymaga — zamykaj dostęp do rejestrów wewnątrz `.cpp`.

---

## 2. System typów, `enum class`, `auto` i rzutowanie

- **Zawsze** używaj `enum class <Nazwa> : std::uint8_t` (jawny rozmiar i brak niejawnej konwersji do `int`) dla małych, dyskretnych zbiorów opcji (np. `PllR`: `{2, 4, 6, 8}`, `Error`, tryb pinu).
- **Nie** twórz `enum class` dla szerokich ciągłych zakresów liczbowych (np. `PLLN`: `8..127`) — używaj `std::uint8_t` + walidacji `constexpr` i `static_assert`.
- **Zawsze** zaczynaj kody w `enum class Error` od `= 1U` (np. `InvalidConfig = 1U`).
  - *Dlaczego:* `0` pozostaje jednoznacznie zarezerwowane na „OK / brak błędu / wyzerowany RAM” w debuggerze (Live Watch) i logach diagnostycznych.
- **Zawsze** używaj `static_cast<T>(x)` zamiast rzutowania w stylu C `(T)x`, oraz `static_cast<void>(reg)` do *dummy read* zamiast `(void)reg`.
- **Stosuj `auto` selektywnie:**
  - **TAK**, gdy typ jest widoczny wprost po prawej stronie (`const auto r_div = static_cast<std::uint32_t>(r);`) lub dla długich iteratorów (`for (const auto& x : buf)`).
  - **NIE**, gdy szerokość bitowa (`uint32_t` vs `uint64_t`) ma znaczenie i nie widać jej po prawej stronie — pisz jawny typ (`const std::uint32_t vco_in = vco_in_hz();`).
- **Zawsze** preferuj `using Alias = Typ;` zamiast `typedef`.

---

## 3. Operacje bitowe, stałe i bezpieczeństwo w czasie kompilacji

- **Zawsze** zastępuj `#define` i *magic numbers* stałymi `constexpr` (`static constexpr` wewnątrz `struct`, `inline constexpr` w `.hpp`).
- **Zawsze** dodawaj sufiks `U` (lub `ULL` dla 64-bit) do **lewego** operandu przesunięcia bitowego (`0x3U << 20U`), aby uniknąć przesunięcia na typie ze znakiem (`int`).
- **Zawsze** otaczaj operacje bitowe nawiasami przed porównaniem: `if ((reg & mask) == expected)` — operator `==` ma wyższy priorytet niż `&`!
- **Zawsze** przenoś walidację parametrów sprzętowych (np. limity PLL/VCO, rozmiary nagłówków binarnych) do metod `constexpr` i sprawdzaj przez `static_assert` (0 B Flash / 0 cykli CPU).
- **Zawsze** inicjalizuj pola struktur klamrami `{}` z sensowną, legalną wartością domyślną (np. `PllR r{PllR::Div2};` zamiast zera spoza enuma).

---

## 4. Obsługa błędów i kontrakty funkcji (Bare-Metal bez wyjątków)

- **Zawsze** zwracaj wynik mogący się nie powieść przez `[[nodiscard]] etl::expected<T, Error>` (z krótkim aliasem `using Result = ...;`) zamiast pary `int` + wskaźnik wyjściowy.
- **Zawsze** przekazuj niemodyfikowane struktury przez referencję `const T&` zamiast `const T*` (zero kopiowania i brak ryzyka `nullptr`).
- **Zawsze** przekazuj rejestry MMIO do funkcji pomocniczych jako `const volatile std::uint32_t&` (lub `volatile std::uint32_t&`), aby optymalizator `-O2` nie skasował powtórnych odczytów.
- **Nigdy** nie pisz nieskończonych pętli oczekiwania na flagi sprzętowe bez timeoutu (`wait_for_flag` z limitem iteracji).
- **Zawsze** kończ `switch` klauzulą `default:` i stawiaj klamry `{}` w każdym `if`/`else`/`for`/`while`.

---

## 5. Start rdzenia ARM Cortex-M4, `extern "C"` i bariery

- **Zawsze** zamykaj funkcje wywoływane z asemblera i tablicy wektorów (`SystemInit`, `*_IRQHandler`, `SystemCoreClock`) w `extern "C" { ... }`, aby wyłączyć *name mangling* (i sprawdzaj w `.lss`, że `bl` nie zamieniło się w `nop.w` dla `.weak`).
- **Nigdy** nie inicjalizuj zmiennych globalnych w RAM wewnątrz `SystemInit()` — wykonuje się ono **przed** pętlami `.data` i `.bss` w `Reset_Handler`.
- **Zawsze** po zapisie krytycznych rejestrów rdzenia (`SCB->CPACR`, `SCB->VTOR`, `MPU`) wykonaj parę `__DSB(); __ISB();`.
- **Zawsze** używaj `__DMB()` przed uruchomieniem transferu DMA po zapisie bufora w RAM.

---

## 6. Dokumentacja i higiena repozytorium

- **Zawsze** rozdzielaj dokumentację API Doxygena (`///`, `///<` po angielsku, `WARN_AS_ERROR = YES`) od prywatnych notatek w kodzie (`//` ignorowane przez Doxygena).
- **Zawsze** rób **atomowe commity** (jedna spójna, budująca się i przetestowana zmiana) w formacie Conventional Commits (`feat`, `fix`, `build`, `docs`, `refactor`, `test`, `ci`) bez stopek AI.
- **Stosuj zasadę YAGNI:** nie dodawaj warstw ani peryferiów „na zapas”, zanim nie mają konkretnego zastosowania — świadome wyjątki (jak ETL w bazowym template'ie) zapisuj w `docs/decisions.md` (ADR).
