# ==============================================================================
# 1. Połączenie i sterowanie MCU (konsolowy arm-none-eabi-gdb)
# ==============================================================================

# Podpięcie GDB do serwera ST-LINK nasłuchującego na porcie TCP 61234
target remote localhost:61234

# Reset mikrokontrolera przez debuger i natychmiastowe zatrzymanie CPU
# ('monitor' przekazuje komendę bezpośrednio do serwera ST-LINK / OpenOCD)
monitor reset halt

# Ustawienie breakpointu na początku funkcji main (b = break)
b main

# Ustawienie breakpointu w konkretnym pliku i linii
b main.cpp:32

# Wznowienie wykonywania programu do kolejnego breakpointu (c = continue)
c

# Wykonanie 1 linii kodu bez wchodzenia do wnętrza wywoływanej funkcji (n = next)
n

# Wykonanie 1 linii kodu z wejściem do wnętrza funkcji (s = step)
s

# ==============================================================================
# 2. Podgląd zmiennych i stanu CPU
# ==============================================================================

# Wypisanie wartości zmiennej w domyślnym formacie jej typu (p = print)
p clock_result
p SystemCoreClock

# Wypisanie wartości w formacie szesnastkowym (/x = hex)
p/x SystemCoreClock

# Wypisanie wartości w formacie binarnym (/t = two/binary — świetne do bitów!)
p/t ((RCC_TypeDef*)0x40021000)->CFGR

# Wypisanie rejestrów rdzenia Cortex-M4: r0-r12, sp, lr, pc, xpsr (info registers)
i r

# Wypisanie stosu wywołań — jak doszliśmy do bieżącej linii (bt = backtrace)
bt

# ==============================================================================
# 3. Podgląd rejestrów peryferiów (MMIO) — weryfikacja zegara STM32G474
# ==============================================================================
# Składnia: ((TypStruktury*)AdresBazowy)->Rejestr
# Rzutowanie jest potrzebne, bo makra CMSIS (np. RCC) znikają na etapie preprocesora.

# Wypisanie całej struktury rejestrów RCC (adres bazowy 0x40021000) w hex
p/x *(RCC_TypeDef*)0x40021000

# Odczyt pojedynczych rejestrów RCC (CR: HSERDY/PLLRDY, CFGR: SWS/preskalery, PLLCFGR: PLL)
p/x ((RCC_TypeDef*)0x40021000)->CR
p/x ((RCC_TypeDef*)0x40021000)->CFGR
p/x ((RCC_TypeDef*)0x40021000)->PLLCFGR

# Odczyt rejestru FLASH->ACR (adres bazowy 0x40022000) — sprawdzenie LATENCY (Wait States)
p/x ((FLASH_TypeDef*)0x40022000)->ACR

# Odczyt rejestrów PWR (adres bazowy 0x40007000) — VOS, R1MODE (Boost Mode), VOSF
p/x ((PWR_TypeDef*)0x40007000)->CR1
p/x ((PWR_TypeDef*)0x40007000)->CR5
p/x ((PWR_TypeDef*)0x40007000)->SR2

# Odczyt całej struktury SysTick (adres rdzeniowy Cortex-M: 0xE000E010) — CTRL, LOAD, VAL
p/x *(SysTick_Type*)0xE000E010

# ==============================================================================
# 4. Surowy podgląd pamięci (bez struktur CMSIS)
# ==============================================================================

# x/4wx <adres> — podgląd pamięci (x = examine):
#   4 = ile elementów wyświetlić
#   w = rozmiar elementu: word (32-bit); inne: b (8-bit), h (16-bit), g (64-bit)
#   x = format: hex; inne: d (decimal), u (unsigned), t (binary)
# Tutaj: 4 kolejne 32-bitowe rejestry od RCC_BASE (CR, ICSCR, CFGR, PLLCFGR)
x/4wx 0x40021000


# Weryfikacja zegara 170 MHz (STM32G474RE) w GDB

## 0. Przygotowanie sesji (VS Code / GDB)
1. W `.vscode/launch.json` ustaw `"showDevDebugOutput": "none"`, aby ukryć surowe logi protokołu GDB/MI.
2. Zatrzymaj procesor po wywołaniu `configure_system_clock(...)` (np. breakpoint w głównej pętli `while (true)`).
3. Opcjonalnie włącz ładne formatowanie struktur:
   ```gdb
   set print pretty on
   ```

## 1. Sprawdzenie stanu programu (RAM)
```gdb
# Wynik funkcji konfiguracji (w etl::expected: type_id = 0 oznacza sukces, head = wartość)
p clock_result
# Przykład: type_id = 0, head = 170000000

# Zmienna CMSIS aktualizowana przez sterownik
p SystemCoreClock
# Oczekiwane: $ = 170000000
```

## 2. Sprawdzenie rejestrów sprzętowych (MMIO)

### PWR->CR5 (`0x40007000`) — Range 1 Boost Mode
```gdb
p/x ((PWR_TypeDef*)0x40007000)->CR5
# Oczekiwane: 0x0
```
- **Bit 8 (`R1MODE`) = `0`** → aktywny **Range 1 Boost Mode** (wymagany powyżej 150 MHz, `RM0440 → PWR_CR5`).

### FLASH->ACR (`0x40022000`) — Wait States i cache Flash
```gdb
p/x ((FLASH_TypeDef*)0x40022000)->ACR
# Przykład: 0x40704
p/t ((FLASH_TypeDef*)0x40022000)->ACR
# Przykład: 1000000011100000100
```
- **Bity `[3:0]` (`LATENCY`) = `0x4` (`0100`)** → **4 Wait States** dla 170 MHz w Range 1 Boost (`RM0440 → FLASH_ACR`).
- **Bity `[10:8]` = `0x7` (`111`)** → włączone `PRFTEN`, `ICEN`, `DCEN` (Prefetch + Instruction/Data Cache).

### RCC->CR (`0x40021000`) — gotowość HSE i PLL
```gdb
p/x ((RCC_TypeDef*)0x40021000)->CR
# Przykład: 0x3030500
```
- **Bit 16 (`HSEON`) = `1`, Bit 17 (`HSERDY`) = `1`** (`0x00030000`) → kwarc HSE 24 MHz pracuje i jest stabilny.
- **Bit 24 (`PLLON`) = `1`, Bit 25 (`PLLRDY`) = `1`** (`0x03000000`) → pętla PLL jest włączona i zablokowana (*locked*).

### RCC->PLLCFGR (`0x40021000`) — parametry PLL (HSE 24 MHz → 170 MHz)
```gdb
p/x ((RCC_TypeDef*)0x40021000)->PLLCFGR
# Przykład: 0x1005553
```
Rozbicie `0x01005553` wg `RM0440 → RCC_PLLCFGR`:
- **Bity `[1:0]` (`PLLSRC`) = `0x3` (`11`)** → źródło = **HSE (24 MHz)**.
- **Bity `[7:4]` (`PLLM`) = `0x5` (`5`)** → dzielnik `M = PLLM + 1 = 6` (`24 MHz / 6 = 4 MHz`).
- **Bity `[14:8]` (`PLLN`) = `0x55` (`85`)** → mnożnik `N = 85` (`f_VCO = 4 MHz * 85 = 340 MHz`).
- **Bit 24 (`PLLREN`) = `1`** → wyjście `PLL_R` włączone.
- **Bity `[26:25]` (`PLLR`) = `0b00`** → dzielnik `R = 2` (`SYSCLK = 340 MHz / 2 = 170 MHz`).

### RCC->CFGR (`0x40021000`) — aktywne źródło SYSCLK i preskalery
```gdb
p/x ((RCC_TypeDef*)0x40021000)->CFGR
# Oczekiwane: 0xf

# Podgląd binarny (/t = binary) — najwygodniejszy do odczytu pól SW i SWS
p/t ((RCC_TypeDef*)0x40021000)->CFGR
# Oczekiwane: 1111
```
Rozbicie `0b1111` wg `RM0440 → RCC_CFGR`:
- **Bity `[1:0]` (`SW`) = `11`** → wybrano PLL jako `SYSCLK`.
- **Bity `[3:2]` (`SWS`) = `11`** → **hardware potwierdza, że PLL jest aktywnym `SYSCLK`**.
- **Bity `[13:4]` (`HPRE`, `PPRE1`, `PPRE2`) = `0`** → preskalery AHB / APB1 / APB2 = `/1` (wszystkie magistrale na 170 MHz).

## 3. Szybka checklista (copy-paste do Debug Console)
```gdb
p SystemCoreClock
p/x ((PWR_TypeDef*)0x40007000)->CR5
p/x ((FLASH_TypeDef*)0x40022000)->ACR
p/x ((RCC_TypeDef*)0x40021000)->CR
p/x ((RCC_TypeDef*)0x40021000)->PLLCFGR
p/t ((RCC_TypeDef*)0x40021000)->CFGR
```
