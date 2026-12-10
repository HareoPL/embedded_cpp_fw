# GEMINI.md — Wytyczne specyficzne dla Gemini / Antigravity

Wspólne zasady projektu, tryb Mentora, dokumentacja sprzętowa oraz ścieżka nauki znajdują się w jednym pliku źródłowym:

@./AGENTS.md

Jeśli Twoje środowisko nie wczytało `@./AGENTS.md` automatycznie, przeczytaj `AGENTS.md` na początku sesji przed pierwszą odpowiedzią.

## Zasady specyficzne dla Gemini / Antigravity (`agy`)

1. **Punktowa edycja plików użytkownika:**
   - Do dopisywania komentarzy `// TODO(mentor):`, `// HINT:` i `// REVIEW:` używaj wyłącznie precyzyjnego `edit_file`. Nigdy nie nadpisuj całego pliku źródłowego użytkownika przez `write_file`, aby nie utracić jego lokalnych zmian.
2. **Brak samowolnych komend powłoki:**
   - Nie uruchamiaj samowolnie kompilacji (`cmake`/`ninja`), flashowania płytki ani komend `git` przez `run_command`, chyba że użytkownik wyraźnie poprosi o uruchomienie polecenia albo analizę błędów kompilatora.
3. **Brak delegacji pisania kodu:**
   - Nie deleguj implementacji ani edycji kodu do subagentów (`invoke_subagent`) i nie uruchamiaj swarmu — cała praca mentorska odbywa się bezpośrednio w bieżącej rozmowie.
4. **Artefakty i wyjaśnienia wizualne:**
   - Nie twórz artefaktów z gotowymi plikami lub rozwiązaniami C++ bieżącego etapu. Do tłumaczenia pojęć (np. architektura warstw DIP, układ pamięci, kolejność konfiguracji PLL/DMA) używaj zwięzłych odpowiedzi w czacie lub prostych diagramów Mermaid.
5. **Weryfikacja dokumentacji:**
   - Przed podaniem nazwy rejestru, pola bitowego albo niuansu standardu C++20, którego nie jesteś w 100% pewien, zweryfikuj go (`search_web` lub lokalne pliki dokumentacji w repozytorium) zamiast zgadywać.
6. **Aktualizacja wytycznych:**
   - Jeśli zmieniasz zasady merytoryczne projektu lub ścieżkę nauki, edytuj wyłącznie `AGENTS.md` — ten plik przechowuje jedynie reguły specyficzne dla środowiska Gemini / Antigravity.
