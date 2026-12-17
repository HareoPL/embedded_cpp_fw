# Developer Notes (Bare-Metal C++20 & STM32G474RE)

Wspólny dziennik obserwacji niskopoziomowych, pułapek C++20 w bare-metal oraz mechanizmów rdzenia ARM Cortex-M4 odkrytych w trakcie budowy projektu.

---

## Etap 1 — Start rdzenia, `extern "C"`, FPU i zegary

### 1. Dlaczego `bl SystemInit` w `.lss` zamieniło się w `nop.w` (`.weak` + *name mangling*)

W pliku startupowym `startup_stm32g474retx.s` znajduje się:
- wywołanie `bl SystemInit` w `Reset_Handler`,
- deklaracja `.weak SystemInit` na końcu pliku.

Jeśli żaden plik `.c`/`.cpp` nie dostarczy symbolu o dokładnej nazwie `SystemInit`, linker GNU `ld` nie zgłasza błędu — zamiast tego w wynikowym kodzie maszynowym (`.lss`) zamienia skok `bl SystemInit` na instrukcję `nop.w`!

**Pułapka C++ (*name mangling*):**
Kompilator C++ koduje typy argumentów w nazwie symbolu (żeby wspierać przeciążanie funkcji), więc zwykłe `void SystemInit()` w pliku `.cpp` dostaje nazwę `_Z10SystemInitv`. Linker nadal nie dopasowuje go do `SystemInit` z asemblera i cicho zostawia `nop.w`.

**Rozwiązanie:** każda funkcja wołana z asemblera lub tablicy wektorów przerwań (`SystemInit`, `SysTick_Handler`, `LPUART1_IRQHandler`, `HardFault_Handler`) **musi** być zadeklarowana w bloku `extern "C"`.

---

### 2. Kolejność w `Reset_Handler`: dlaczego w `SystemInit()` nie inicjalizujemy zmiennych globalnych w RAM

Kolejność wykonania w `startup_stm32g474retx.s` po resecie:
1. Ustawienie wskaźnika stosu `SP` (`_estack`).
2. `bl SystemInit` (konfiguracja krytyczna rdzenia, np. włączenie FPU).
3. `CopyDataInit` — kopiowanie wartości początkowych sekcji `.data` z Flash do SRAM.
4. `FillZerobss` — zerowanie całej sekcji `.bss` w SRAM.
5. `bl __libc_init_array` — wywołanie konstruktorów statycznych/globalnych obiektów C++.
6. `bl main`.

**Wniosek:** jeśli wewnątrz `SystemInit()` zapiszesz jakąś zmienną globalną w RAM (np. `SystemCoreClock = ...`), chwile później pętla `CopyDataInit` albo `FillZerobss` **nadpisze ją** wartością domyślną z Flash lub zerem! Dlatego w `SystemInit()` konfigurujemy wyłącznie rejestry sprzętowe rdzenia (np. `SCB->CPACR`), a zmienna `SystemCoreClock` otrzymuje wartość startową (`16'000'000U` dla HSI16) przez normalną inicjalizację sekcji `.data`.

---

### 3. Bariery pamięci i instrukcji Cortex-M4: `__DMB()`, `__DSB()`, `__ISB()` (`PM0214`)

Rdzeń ARM Cortex-M4 korzysta z **potoku instrukcji (*pipeline*)** (pobiera kolejne instrukcje z wyprzedzeniem) oraz **bufora zapisu (*write buffer*)**. Zapis do rejestru sterującego rdzeniem (np. włączenie FPU w `SCB->CPACR`) może nie zakończyć się w tym samym cyklu, w którym CPU pobrał następną instrukcję.

CMSIS (`cmsis_gcc.h`) udostępnia trzy bariery z architektury ARMv7-M:

| Bariera | Pełna nazwa | Co robi | Typowe użycie w projekcie |
|---|---|---|---|
| `__DMB()` | *Data Memory Barrier* | Wymusza **kolejność** operacji na pamięci (wszystkie wcześniejsze odczyty/zapisy będą widoczne przed kolejnymi). | Przed uruchomieniem kanału **DMA** (dane muszą trafić do RAM, zanim DMA zacznie je czytać). |
| `__DSB()` | *Data Synchronization Barrier* | **Zatrzymuje CPU**, aż wszystkie wcześniejsze operacje na pamięci/rejestrach fizycznie się zakończą. | Po zapisie do rejestrów rdzenia (`SCB->CPACR`, `SCB->VTOR`, `NVIC`, `MPU`) lub przed `WFI`/`WFE`. |
| `__ISB()` | *Instruction Synchronization Barrier* | **Opróżnia potok instrukcji (*pipeline flush*)** i każe CPU pobrać kolejne instrukcje od nowa w nowej konfiguracji. | Zawsze bezpośrednio po `__DSB()`, gdy zmieniliśmy zachowanie rdzenia (FPU w `SCB->CPACR`, `SCB->VTOR`, `MPU`). |

**Złota para przy włączaniu FPU w `SCB->CPACR`:**
1. Zapis bitów `CP10` i `CP11` (*Full access*) w `SCB->CPACR`.
2. `__DSB();` — poczekaj, aż zapis fizycznie dotrze do rejestru.
3. `__ISB();` — opróżnij potok, aby żadna instrukcja pobrana „na zapas” nie wykonała się przy jeszcze wyłączonym FPU.

---

### 4. Anonimowy `namespace` w plikach `.cpp` zamiast `static` z języka C

W plikach źródłowych `.cpp` stałe pomocnicze i funkcje używane wyłącznie wewnątrz jednej jednostki translacji (np. pozycje bitów `CP10`/`CP11` w `system_init.cpp`) zamykamy w anonimowym `namespace { ... }`:
- nadaje im to *internal linkage* (niewidoczne dla linkera z innych plików `.cpp`),
- w przeciwieństwie do `static` działa spójnie nie tylko na zmienne/funkcje, ale też na typy (`struct`, `enum class`, klasy pomocnicze).

---

### 5. Dwustopniowy rozbieg zegara 16 MHz → 85 MHz → 170 MHz (`RM0440`)

Pobór prądu rdzenia CMOS rośnie proporcjonalnie do częstotliwości ($P \propto f \cdot V^2$). Nagły przeskok w jednym cyklu z 16 MHz (HSI16) na 170 MHz (>10× skok obciążenia) może spowodować chwilowy przysiad napięcia regulatora `VCORE` (*voltage undershoot*).

**Procedura z `RM0440` dla przełączania `SYSCLK > 80 MHz`:**
1. Przed przełączeniem źródła `SW` na PLL ustawiamy dzielnik AHB `HPRE = /2` (szyna CPU pracuje na `85 MHz`).
2. Przełączamy `SW` na PLL i czekamy na potwierdzenie `SWS == PLL`.
3. Odczekujemy **≥ 1 µs** przy `HCLK = 85 MHz` (regulator stabilizuje napięcie pod obciążeniem).
4. Zdejmujemy dzielnik (`HPRE = /1`) — kolejny skok (`85 → 170 MHz`) jest już tylko dwukrotny.

---

### 6. Pułapki rejestrowe CMSIS napotkane przy konfiguracji zegarów

- **RMW przez zmienną lokalną dla pól wielobitowych (np. `PWR_CR1::VOS`):**
  Dwuetapowe `PWR->CR1 &= ~PWR_CR1_VOS_Msk; PWR->CR1 |= PWR_CR1_VOS_0;` zapisuje na chwilę do sprzętu zabronioną kombinację `VOS = 00` (*Reserved*). Zawsze robimy odczyt do zmiennej lokalnej `cr1`, czyszczenie i ustawienie bitów w RAM/rejestrze CPU, i dopiero **jeden** zapis `PWR->CR1 = cr1;`.
- **Wartość resetu rejestrów NIE zawsze wynosi `0` (`RCC->PLLCFGR = 0x00001000`):**
  Po resecie STM32G474RE w `RCC->PLLCFGR` domyślnie siedzi `PLLN = 16` (`0x10 << 8`). Zrobienie `pllcfgr = RCC->PLLCFGR; pllcfgr |= (N << 8);` bez wyczyszczenia pola `PLLN` daje `16 | N` (podstępna pułapka: dla `N = 85` przypadkiem `16 | 85 == 85`, ale dla `N = 40` wyjdzie `56`!). Przy budowaniu `RCC->PLLCFGR` od zera zaczynamy od `std::uint32_t pllcfgr{0U};`.
- **Bity sterujące (`ON` / `SW`) vs flagi statusu (`RDY` / `SWS`):**
  Po włączeniu oscylatora/PLL (`HSEON`/`PLLON`) albo przełączeniu multipleksera (`SW`) nigdy nie czekamy na bit sterujący (bo zmienia się natychmiast po zapisie), tylko na sprzętową flagę potwierdzenia (`HSERDY`/`PLLRDY`/`SWS`).
- **CMSIS `*_Pos` vs `*_Msk`:**
  `*_Pos` to numer bitu (tylko do przesunięć `<<`), a `*_Msk` to maska bitowa (do `&`, `|`, `~`). Pomylenie `RCC_CR_HSERDY_Pos` z `RCC_CR_HSERDY_Msk` powoduje wieczny timeout!

