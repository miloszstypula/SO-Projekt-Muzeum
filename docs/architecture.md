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

## Pamięć dzielona System V

- Wspólny stan muzeum jest przechowywany w strukturze MuseumState.
- Dyrektor tworzy segment za pomocą shmget() z kluczem IPC_PRIVATE
  i uprawnieniami 0600.
- Procesy przyłączają i odłączają pamięć za pomocą shmat() i shmdt().
- Identyfikator segmentu jest przekazywany przez execl().
- Kasjer i technicy korzystają z SHM_RDONLY, a zwiedzający mają
  dostęp do odczytu i zapisu.
- Segment jest oznaczany do usunięcia za pomocą shmctl() i IPC_RMID
  bezpośrednio po przyłączeniu przez dyrektora.
- Zastosowano charakterystyczną dla Linuksa możliwość późniejszego
  przyłączenia segmentu oznaczonego do usunięcia.
- Kolejne instancje symulacji korzystają z niezależnych segmentów.

## Semafory System V

- Dyrektor tworzy semafor za pomocą semget() z uprawnieniami 0600.
- Semafor jest inicjalizowany wartością 1 za pomocą semctl().
- Funkcja semop() zapewnia wzajemne wykluczanie bez aktywnego oczekiwania.
- Flaga SEM_UNDO umożliwia zwolnienie blokady po zakończeniu procesu.
- Zwiedzający aktualizują wspólny licznik rejestracji w sekcji krytycznej.
- Dyrektor usuwa semafor za pomocą semctl() i IPC_RMID po odebraniu
  statusów procesów potomnych.

## Kolejki komunikatów System V

- Dyrektor tworzy kolejkę za pomocą msgget() z IPC_PRIVATE
  oraz uprawnieniami 0600.
- Identyfikator kolejki jest przekazywany procesom potomnym przez execl().
- Komunikat zawiera typ, PID nadawcy oraz przesyłaną wartość.
- Zwiedzający przesyłają potwierdzenia rejestracji za pomocą msgsnd().
- Dyrektor odbiera komunikaty za pomocą msgrcv() po zakończeniu
  procesów potomnych.
- Zastosowanie IPC_NOWAIT zapobiega blokowaniu operacji na kolejce.
- Weryfikowane są typy komunikatów, PID nadawców oraz unikalność
  i zakres numerów rejestracji.
- Kolejka jest usuwana przez msgctl() z IPC_RMID również w przypadku
  wykrycia błędów podczas działania procesów potomnych.

## Obsługa sygnałów i zakończenie symulacji

- Dyrektor konfiguruje obsługę SIGINT, SIGTERM i SIGCHLD
  za pomocą sigaction() przed utworzeniem zasobów IPC.
- Funkcje obsługi sygnałów ustawiają wyłącznie flagi typu
  volatile sig_atomic_t.
- Funkcje sigprocmask() i sigpending() umożliwiają kontrolowanie
  dostarczania i wykrywanie oczekujących sygnałów.
- Procesy potomne przywracają domyślną obsługę sygnałów
  przed wywołaniem execl().
- Dyrektor odbiera statusy procesów przez waitpid() z WNOHANG.
- Funkcje sigsuspend() i pselect() umożliwiają oczekiwanie
  bez aktywnego sprawdzania stanu procesów.
- W przypadku przerwania symulacji lub błędu dyrektor wysyła
  SIGTERM do nieodebranych procesów potomnych.
- Po upływie dwóch sekund pozostałe procesy otrzymują SIGKILL.
- Zasoby IPC są usuwane po zakończeniu procesów potomnych.
- Przerwanie sygnałem SIGINT skutkuje kodem wyjścia 130,
  a sygnałem SIGTERM kodem 143, o ile sprzątanie IPC przebiegło poprawnie.

## System logowania zdarzeń

- Dyrektor tworzy katalog logs/ z uprawnieniami 0700,
  a unikalny plik dziennika za pomocą mkstemps().
- Pliki dzienników mają uprawnienia 0600.
- Ścieżka dziennika jest przekazywana wszystkim procesom
  potomnym przez execl().
- Procesy otwierają plik za pomocą open() z O_APPEND.
- Blokada fcntl() z F_SETLKW synchronizuje równoczesny zapis.
- Zamknięcie deskryptora zwalnia blokadę pliku.
- Funkcje clock_gettime() i gmtime_r() umożliwiają zapis
  znaczników czasu UTC z dokładnością do milisekund.
- Rejestrowane są uruchomienia procesów, rejestracje,
  statusy zakończenia, błędy i usuwanie zasobów IPC.
- Błąd logowania nie pomija procedury sprzątania zasobów IPC.
- W przypadku utraty możliwości zapisu dziennik może być
  niekompletny, a informacje o błędzie trafiają na stderr.
