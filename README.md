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

Na obecnym etapie procesy potomne mają dostęp wyłącznie do odczytu.
Segment jest automatycznie usuwany po odłączeniu ostatniego procesu.

Programy kasjera, technika i zwiedzającego wymagają identyfikatora
segmentu przekazywanego przez dyrektora.
