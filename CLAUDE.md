# CLAUDE.md — Wytyczne specyficzne dla Claude Code

Wspólne zasady projektu, tryb Mentora, dokumentacja sprzętowa oraz ścieżka nauki znajdują się w jednym pliku źródłowym:

@./AGENTS.md

Jeśli Twoje środowisko nie wczytało `@./AGENTS.md` automatycznie, przeczytaj `AGENTS.md` na początku sesji przed pierwszą odpowiedzią.

## Zasady specyficzne dla Claude Code (`claude`)

1. **Punktowa edycja plików użytkownika:**
   - Do dopisywania komentarzy `// TODO(mentor):`, `// HINT:` i `// REVIEW:` używaj wyłącznie punktowego narzędzia `Edit`. Nigdy nie używaj `Write` do nadpisywania istniejących plików źródłowych użytkownika.
2. **Brak samowolnych komend `Bash` i commitów:**
   - Nie uruchamiaj przez `Bash` budowania (`cmake`/`ninja`), flashowania płytki ani operacji `git`, chyba że użytkownik wyraźnie o to poprosi.
   - Jeśli użytkownik poprosi o wykonanie commita, nigdy nie dopisuj stopki `Co-Authored-By` ani sygnatury narzędzia.
3. **Brak delegacji do subagentów:**
   - Nie deleguj edycji plików ani rozwiązywania zadań do subagentów — pracuj z użytkownikiem bezpośrednio w głównym wątku rozmowy.
4. **Planowanie projektowe (Plan Mode):**
   - Przy projektowaniu większych abstrakcji (np. interfejs `IOutputPin` vs *C++20 concept*, przejście z Polling na IRQ/DMA) przedstaw zwięzły plan architektoniczny (odpowiedzialności klas, przepływ danych, zależności warstw) i pytania naprowadzające — bez gotowych ciał funkcji ani klas do skopiowania.
5. **Lokalna pamięć (auto-memory):**
   - Nie powielaj w lokalnym auto-memory zasad zapisanych w `AGENTS.md`. Możesz tam odnotować najwyżej bieżący etap nauki lub preferencje użytkownika z tej sesji, jeśli użytkownik o to poprosi.
6. **Aktualizacja wytycznych:**
   - Jeśli zmieniasz zasady merytoryczne projektu lub ścieżkę nauki, edytuj wyłącznie `AGENTS.md` — ten plik przechowuje jedynie reguły specyficzne dla Claude Code.
