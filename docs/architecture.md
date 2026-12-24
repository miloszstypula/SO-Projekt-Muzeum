# Architektura projektu

## Procesy

- Dyrektor - uruchamianie i nadzorowanie symulacji.
- Kasjer - sprzedaż, rezerwacja i zwrot biletów.
- Pracownik techniczny - kontrola bezpieczeństwa i obsługa ewakuacji.
- Zwiedzający - zakup biletu, kontrola bezpieczeństwa i zwiedzanie.

## Mechanizmy systemowe

- fork() i exec() - tworzenie i uruchamianie procesów.
- waitpid() - odbieranie statusów procesów potomnych.
- Pamięć dzielona System V - przechowywanie wspólnego stanu muzeum.
- Semafory System V - synchronizacja procesów.
- Kolejki komunikatów System V - wymiana informacji między procesami.
- Sygnały - sterowanie przebiegiem symulacji.

## Założenia implementacyjne

- Brak aktywnego oczekiwania (busy waiting).
- Sprawdzanie wyników wywołań systemowych.
- Usuwanie zasobów IPC po zakończeniu symulacji.
- Minimalne wymagane uprawnienia do zasobów.

## Cykl życia procesów

- Dyrektor tworzy procesy potomne za pomocą fork().
- Procesy potomne uruchamiają odpowiednie programy za pomocą execl().
- Dyrektor przechowuje identyfikatory PID utworzonych procesów.
- Funkcja waitpid() umożliwia odbieranie statusów procesów potomnych.
- Obsługiwane są błędy wywołań systemowych oraz zakończenia
  procesów niezerowym kodem wyjścia lub wskutek sygnału.
- W przypadku błędu tworzenia procesu dyrektor oczekuje na
  zakończenie wcześniej utworzonych procesów.
