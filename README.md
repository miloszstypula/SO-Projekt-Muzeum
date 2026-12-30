# Systemy Operacyjne – Projekt

## Temat 3 – Muzeum

Projekt realizowany w ramach przedmiotu Systemy Operacyjne na Politechnice Krakowskiej w roku akademickim 2026/2027.

Celem projektu jest opracowanie wieloprocesowej symulacji funkcjonowania muzeum z wykorzystaniem mechanizmów komunikacji i synchronizacji procesów w systemie Linux.

## Status projektu

W trakcie realizacji.


## Środowisko i kompilacja

Projekt jest realizowany w języku C++17 w środowisku Linux.
Docelowym środowiskiem uruchomieniowym jest serwer Torus.

### Kompilacja

```bash
make
```

### Uruchomienie

```bash
./bin/director
```

### Usunięcie plików wynikowych

```bash
make clean
```

## Parametry uruchomienia

Program dyrektora przyjmuje dwa opcjonalne argumenty:

- Pojemnosc muzeum (domyslnie 10).
- Laczna liczba zwiedzajacych (domyslnie 20).

Przykladowe uruchomienie: `./bin/director 5 12`.

Pozostale programy: `bin/cashier`, `bin/technician` i `bin/visitor`.

## Zarządzanie procesami

Dyrektor uruchamia jeden proces kasjera, dwa procesy pracowników
technicznych oraz osobny proces dla każdego zwiedzającego.

Program należy uruchamiać z głównego katalogu repozytorium.

Na obecnym etapie obowiązuje tymczasowy limit 50 zwiedzających.

## Pamięć dzielona

Proces dyrektora tworzy segment pamięci dzielonej System V,
którego identyfikator przekazuje procesom potomnym.

Kasjer i technicy mają dostęp do odczytu, a zwiedzający również do zapisu.
Segment jest automatycznie usuwany po odłączeniu ostatniego procesu.

Programy kasjera, technika i zwiedzającego wymagają identyfikatorów
segmentu pamięci, semafora i kolejki komunikatów oraz ścieżki
pliku dziennika przekazywanych przez dyrektora.

## Semafory

Dostęp do współdzielonych danych jest synchronizowany za pomocą
semafora System V. Każdy zwiedzający otrzymuje unikalny numer rejestracji.
Dyrektor usuwa semafor po zakończeniu procesów potomnych.

## Kolejki komunikatów

Każda instancja symulacji korzysta z niezależnej kolejki komunikatów
System V. Zwiedzający przesyłają dyrektorowi swój PID oraz numer
rejestracji. Dyrektor weryfikuje kompletność i unikalność komunikatów
oraz usuwa kolejkę po zakończeniu procesów potomnych.

## Zakończenie symulacji

Dyrektor obsługuje sygnały SIGINT (Ctrl+C) oraz SIGTERM.
W przypadku przerwania symulacji lub wykrycia błędu procesu
potomnego zatrzymuje pozostałe procesy i usuwa zasoby IPC.

Jeżeli proces potomny nie zakończy się w ciągu dwóch sekund
od wysłania SIGTERM, dyrektor wysyła do niego SIGKILL.

Obsługa nie obejmuje wymuszonego zakończenia samego dyrektora
sygnałem SIGKILL, którego program nie może przechwycić.

## Logowanie zdarzeń

Każde uruchomienie symulacji tworzy niezależny plik tekstowy
w katalogu logs/. Ścieżka pliku jest wyświetlana przez dyrektora.

Wpisy zawierają czas UTC z dokładnością do milisekund,
nazwę roli, PID procesu oraz opis zdarzenia.

Logi pozostają dostępne po zakończeniu symulacji.
Katalog logs/ jest pomijany przez Git.

Błąd zapisu do dziennika powoduje zakończenie symulacji
z kodem błędu i wykonanie procedury usuwania zasobów IPC.
