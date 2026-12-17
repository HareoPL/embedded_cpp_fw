# Notatki C++20 (porównanie C vs nowoczesny C++20 Embedded)

Osobiste notatki z nauki nowoczesnego C++20 w bare-metal — każde nowe pojęcie zapisane w zestawieniu z odpowiednikiem w języku C. Plik jest wykluczony z Doxygena (`Doxyfile`), więc można go swobodnie rozbudowywać podczas nauki.

---

## 1. `extern "C"` i *name mangling*

| Język C | Język C++20 |
|---|---|
| Nazwa symbolu dla linkera to dokładnie nazwa funkcji (`SystemInit`). | Kompilator koduje typy parametrów w nazwie symbolu (np. `_Z10SystemInitv`), aby wspierać przeciążanie funkcji (*function overloading*). |
| Brak przeciążania funkcji. | Funkcje wywoływane z asemblera (startup, wektory przerwań `*_IRQHandler`) lub współdzielone z kodem C **muszą** być w bloku `extern "C" { ... }`, aby wyłączyć *name mangling*. |

**Przykład (z `system_init.cpp`):**
```cpp
extern "C" {
    std::uint32_t SystemCoreClock = 16'000'000U;
    void SystemInit() { /* ... */ }
}
```

---

## 2. Anonimowy `namespace { ... }` zamiast `static` w pliku źródłowym

| Język C (`.c`) | Język C++20 (`.cpp`) |
|---|---|
| `static const uint32_t kMask = ...;` | `namespace { constexpr std::uint32_t kMask = ...; }` |
| `static void helper(void) { ... }` | `namespace { void helper() { ... } }` |
| `static` działa tylko na zmienne i funkcje (nie na `struct` / `enum`). | Anonimowy `namespace` nadaje *internal linkage* (prywatność w obrębie jednego pliku `.cpp`) wszystkiemu w środku: stałym, funkcjom, strukturom, klasom i `enum class`. |

> **Zasada:** używaj anonimowego `namespace` wyłącznie w plikach `.cpp` (nigdy w nagłówkach `.hpp`, bo każdy plik dołączający nagłówek dostałby własną osobną kopię!).

---

## 3. `constexpr` zamiast `#define` (i różnica względem `const`)

| Podejście | Kiedy liczone | Kontrola typów | Koszt Flash/RAM |
|---|---|---|---|
| `#define MASK (0x3U << 20U)` (C) | Preprocesor (tekstowe wklejenie) | **Brak** (nie widzi `namespace`, łatwo o błędy priorytetów) | 0 B |
| `const uint32_t mask = ...;` (C/C++) | Czasem w runtime (może zająć pamięć) | Tak | Zależy od kontekstu |
| `constexpr std::uint32_t kMask = ...;` (C++20) | **Gwarantowanie w czasie kompilacji** | **Pełna** (respektuje `namespace` i typy) | **0 B** (jak stała w kodzie maszynowym) |

---

## 4. Bezpieczne operacje bitowe: `<cstdint>`, sufiks `U` i separator `'`

- **Stałe szerokości typów:** w C++ używamy nagłówka `<cstdint>` i typów z przestrzeni `std::` (`std::uint32_t`, `std::uint8_t`, `std::size_t`), zamiast gołego `int` czy `unsigned long` (których rozmiar zależy od architektury).
- **Pułapka przesunięcia bitowego ze znakiem (`0x3 << 20U`):**
  - W C i C++ o typie wyniku operatora `<<` decyduje **lewy operand**, a nie prawy!
  - `0x3` bez sufiksu ma typ `int` (ze znakiem) — przesunięcie jedynki w bit 31 na typie ze znakiem to *Undefined Behavior (UB)*, a przy `-Wconversion` generuje ostrzeżenia.
  - **Zasada:** zawsze dodawaj sufiks `U` do masek i wartości przesuwanych (`0x3U << 20U`), a najlepiej przypisz je najpierw do `constexpr std::uint32_t`.
- **Separator cyfr `'` (od C++14):**
  - Zamiast trudnego do odczytania `170000000U` piszemy `170'000'000U` (kompilator ignoruje apostrofy — służą wyłącznie czytelności dla człowieka).

---

## 5. `static_assert` — asercje w czasie kompilacji

| Język C (`assert`) | Język C++20 (`static_assert`) |
|---|---|
| Sprawdza warunek **w czasie działania MCU** (kosztuje Flash/CPU i potrafi dociągnąć `fprintf` z `newlib`). | Sprawdza warunek **podczas kompilacji** — jeśli warunek jest fałszywy, budowanie przerywa się z Twoim komunikatem błędu. |
| Błąd wykrywasz dopiero po wgraniu na płytkę. | Błąd (np. błędne dzielniki PLL lub zły rozmiar struktury) wyłapuje kompilator. **Koszt na MCU: 0 B Flash, 0 cykli CPU.** |

**Przykład (z naszego smoke-testu ETL):**
```cpp
static_assert(!etl::traits::using_exceptions, "ETL exceptions must stay disabled");
```

---

## 6. `enum class` vs zwykły `enum` z C

| Język C (`enum`) | Język C++20 (`enum class`) |
|---|---|
| Wartości są globalne (`Div2`) — łatwo o kolizję nazw. | Wartości mają własny zasięg (`PllR::Div2`). |
| Niejawnie zamienia się w `int` (można pomylić dwa różne enumy!). | **Nie zamienia się sam w liczbę** — wymaga jawnego `static_cast<std::uint32_t>(r)`. |
| Rozmiar zależy od kompilatora. | Jawny typ bazowy: `enum class PllR : std::uint8_t` (zawsze 1 B). |

> **Zasada projektowa:** `enum class` stosuj do małych, dyskretnych zbiorów legalnych opcji (`{2, 4, 6, 8}`, źródło zegara, tryb pinu). Dla szerokich zakresów (np. `N = 8..127`) używaj `std::uint8_t` + walidacji `is_valid()`.

---

## 7. `struct` z metodami, `const`, `[[nodiscard]]`, `noexcept` i `static constexpr`

| Język C | Język C++20 |
|---|---|
| `typedef struct { ... } Foo;` + osobna funkcja `uint32_t foo_calc(const Foo* self);` | `struct Foo { ... constexpr std::uint32_t calc() const noexcept { ... } };` |
| Wskaźnik `const Foo* self` przekazywany ręcznie do każdej funkcji. | Metoda wewnątrz `struct` widzi pola bezpośrednio; `const` **na końcu** nagłówka oznacza to samo co `const Foo* self` (metoda nie zmienia obiektu). |
| `#define FOO_MAX 100U` poza strukturą. | `static constexpr std::uint32_t kMax{100U};` wewnątrz `struct` (nie zajmuje pamięci w obiektach — nie zwiększa `sizeof`). |

- **`[[nodiscard]]`:** kompilator wygeneruje ostrzeżenie/błąd (przy `-Werror`), jeśli wywołasz metodę i zignorujesz jej wynik.
- **`noexcept`:** obietnica, że funkcja nie rzuci wyjątku C++. W naszym bare-metal mamy `-fno-exceptions`, więc nie zmienia kodu maszynowego na MCU, ale dokumentuje kontrakt i wspiera optymalizacje w testach hosta.
- **`inline constexpr` (od C++17):** pozwala zdefiniować stały obiekt w nagłówku `.hpp` (np. `inline constexpr PllConfig kClock170MHz{...};`) dołączanym do wielu plików `.cpp` bez błędu linkera *multiple definition*.

---

## 8. Inicjalizacja klamrowa `{}` i C++20 *designated initializers*

- **`std::uint8_t x{1U};`** — nowoczesny zapis równoważny `= 1U`, który dodatkowo **blokuje ciche obcinanie liczb** (*narrowing conversion*, np. `std::uint8_t x{300};` to błąd kompilacji).
- **`std::uint32_t hse_hz{};`** — puste klamry zerują pole domyślnie (brak śmieci ze stosu).
- **C++20 *designated initializers*:**
  ```cpp
  inline constexpr PllConfig kClock170MHz{
      .hse_hz = 24'000'000U,
      .m      = 6U,
      .n      = 85U,
      .r      = PllR::Div2,
  };
  ```
  Uwaga na różnicę względem C99: w C++20 kolejność pól `.pole = ...` **musi** zgadzać się z kolejnością ich deklaracji w `struct`.

---

## 9. `static_cast<T>(x)` vs rzutowanie w stylu C `(T)x`

- W C `(uint32_t)x` potrafi bez ostrzeżenia zdjąć `const` albo zamienić wskaźnik na liczbę.
- W C++ używamy **`static_cast<std::uint32_t>(x)`** — kompilator pozwala tylko na bezpieczne, logiczne konwersje (np. między typami liczbowymi albo z `enum class` na liczbę).

---

## 10. `auto` w C++ Embedded — czy to dobra praktyka?

`auto` każe kompilatorowi samemu wywnioskować typ zmiennej z prawej strony `=`. W embedded (zgodnie z C++ Core Guidelines i MISRA C++:2023) stosujemy złotą zasadę:

- **TAK (dobra praktyka):**
  - gdy typ jest **widoczny wprost po prawej stronie** (nie powtarzamy go dwa razy):
    `const auto r_div = static_cast<std::uint32_t>(r);`
  - przy długich typach iteratorów / pętli zakresowych:
    `for (const auto& elem : buffer) { ... }`
- **NIE (lepiej jawny typ):**
  - gdy **szerokość bitowa ma znaczenie** (`uint8_t` vs `uint32_t` vs `uint64_t`), a prawa strona jej nie pokazuje:
    lepiej `const std::uint32_t vco_in = vco_in_hz();` niż `const auto vco_in = vco_in_hz();`.
- **Pułapka:** samo `auto` domyślnie **kopiuje wartość** i zdejmuje `const` oraz referencję `&` — dla referencji bez kopiowania pisz `const auto&`.

---

## 11. Nazwany `namespace` w `.hpp` i operator zasięgu `::`

| Język C (prefiksy w nazwach) | Język C++20 (`namespace` + `::`) |
|---|---|
| `DRV_PllConfig`, `DRV_clock_init()` — ręczne prefiksy, żeby uniknąć kolizji nazw z CMSIS/HAL. | `namespace drivers { struct PllConfig { ... }; }` — naturalne grupowanie bez brzydkich prefiksów. |
| Wywołanie: `DRV_PLL_DIV2`. | Wywołanie przez operator zasięgu `::`: `drivers::PllR::Div2`, `drivers::kClock170MHz`. |

- Operator **`::`** (*scope resolution*) służy do wchodzenia do:
  1. przestrzeni nazw (`std::uint32_t`, `drivers::PllConfig`),
  2. wartości `enum class` (`PllR::Div2`),
  3. stałych/metod `static` wewnątrz klasy lub struktury (`PllConfig::kMaxSysclkHz`).
- **Porównanie:** w `.hpp` używamy **nazwanego** `namespace drivers { ... }`, a w `.cpp` dla pomocników prywatnych — **anonimowego** `namespace { ... }`.

---

## 12. Sufiksy literałów: `U` vs `ULL`

- **`U`** (`unsigned int`, na Cortex-M4 ma 32 bity): np. `170'000'000U`, `0x3U`.
- **`ULL`** (`unsigned long long`, gwarantowane co najmniej 64 bity): np. `344'000'000ULL` — używane przy stałych typu `std::uint64_t` i obliczeniach pośrednich mogących przekroczyć 32 bity (~4.29 mld).

---

## 13. Komentarze Doxygen (`///`, `///<`) vs zwykłe komentarze (`//`)

| Składnia | Czy trafia do Doxygena? | Zastosowanie w tym projekcie |
|---|---|---|
| `/// @brief ...` (przed deklaracją) | **TAK** | Oficjalna dokumentacja API po angielsku w nagłówkach `.hpp` (publikowana na GitHub Pages). |
| `///< ...` (na końcu tej samej linii) | **TAK** | Krótki opis pola struktury lub wartości `enum class` stojącej po lewej stronie (np. `Div2 = 2U, ///< Divide by 2.`). |
| `// ...` (dwa ukośniki) | **NIE** (całkowicie ignorowane) | Prywatne notatki w kodzie, np. objaśnienia składni C++ po polsku (stawiaj nad blokiem `///` lub wewnątrz `{ ... }`). |

---

## 14. Obsługa błędów bez wyjątków: `etl::expected<T, E>` (C vs C++20/ETL)

| Język C (kod błędu + wskaźnik wyjściowy) | Język C++20 + ETL (`etl::expected`) |
|---|---|
| `Status calc(uint32_t* out_val);` — łatwo zapomnieć sprawdzić `Status` i odczytać niezainicjalizowane `out_val`. | `[[nodiscard]] etl::expected<std::uint32_t, Error> calc();` — jeden obiekt zawierający **albo** wynik, **albo** kod błędu. |
| Sprawdzanie ręczne po wywołaniu. | Sprawdzasz `if (res.has_value()) { ... res.value() ... } else { ... res.error() ... }`. Błąd zwracasz przez `etl::unexpected<Error>{Error::Timeout}`. |

- **Zero sterty i zero wyjątków** (`static_assert(!etl::traits::using_exceptions)`). Zastępuje wyjątki `try`/`catch` w kodzie bare-metal.

---

## 15. Alias typu `using` zamiast `typedef` z C

| Język C (`typedef`) | Język C++20 (`using`) |
|---|---|
| `typedef uint32_t FreqHz;` | `using FreqHz = std::uint32_t;` |
| Przy wskaźnikach na funkcje zapis `typedef void (*Cb)(int);` jest nieczytelny. | Zawsze ten sam czytelny układ `using NowaNazwa = StaryTyp;` (działa też z szablonami!). |

**Przykład (z `clock.hpp`):**
```cpp
using ClockResult = etl::expected<std::uint32_t, ClockError>;
```

---

## 16. Referencja `const T&` zamiast wskaźnika `const T*` z C

| Język C (wskaźnik `const T*`) | Język C++20 (referencja `const T&`) |
|---|---|
| `void init(const PllConfig* cfg);` | `void init(const PllConfig& cfg);` |
| Wywołanie: `init(&kClock170MHz);` | Wywołanie: `init(kClock170MHz);` (bez `&` przy wywołaniu!) |
| Wewnątrz funkcji: `cfg->m`, trzeba sprawdzać `if (cfg == NULL)`. | Wewnątrz funkcji: `cfg.m`, **referencja nie może być `nullptr`** — zawsze wskazuje na istniejący obiekt. |
| Nie kopiuje struktury (przekazuje adres). | Pod spodem też przekazuje adres (zero kopiowania!), ale bezpieczniej składniowo. |

---

## 17. Zagnieżdżony `namespace a::b` (C++17) i `using enum` (C++20)

- **Zagnieżdżona przestrzeń nazw (od C++17):**
  Zamiast pisać:
  ```cpp
  namespace drivers {
      namespace clock {
          // ...
      }
  }
  ```
  piszemy krótko w jednej linii:
  ```cpp
  namespace drivers::clock {
      // ...
  }
  ```
  Dzięki temu każdy moduł (`drivers::clock`, `drivers::gpio`, `drivers::lpuart`) może mieć własne, krótkie `Error`, `Result`, `Config` bez kolizji nazw.

- **`using enum` (nowość C++20!):**
  Wewnątrz krótkiego bloku (np. funkcji ze `switch`) możesz napisać:
  ```cpp
  using enum drivers::clock::PllR;
  switch (r) {
      case Div2: // zamiast case drivers::clock::PllR::Div2:
          ...
  }
  ```
  Daje pełną czytelność jak w C, ale zachowuje całe bezpieczeństwo typów `enum class` i działa wyłącznie w zasięgu tej jednej funkcji.




