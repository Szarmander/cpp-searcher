# Plan Projektu: Searcher — Lokalna Wyszukiwarka Plików (C++ & Java)

> Dokument stanowi podsumowanie koncepcji projektu oraz gotowy opis do przedstawienia zespołowi (3 osoby). Zawiera cel aplikacji, architekturę techniczną, mapę spełnienia wymagań zaliczeniowych (**140/100 pkt**) oraz konkretny plan wdrożenia.

---

## 1. Co to za projekt i jaki ma cel?

**Searcher** to błyskawiczna, lokalna wyszukiwarka plików inspirowana **macOS Spotlight** oraz **Windows Everything**.

Zamiast robić prostą grę czy jednorazową aplikację „tylko na zaliczenie”, budujemy **realnie użyteczne narzędzie desktopowe** (świetne również do portfolio na GitHubie), które w naturalny sposób wykorzystuje mocne strony obu wymaganych języków:

- **C++ (Backend / Silnik)** — odpowiada za wydajność: wielowątkowe skanowanie dysku, parsowanie plików, budowę struktur wyszukiwawczych w pamięci RAM oraz obsługę zapytań w ułamkach milisekundy.
- **Java (Frontend / Aplikacja GUI JavaFX)** — odpowiada za interfejs użytkownika, wygodną konfigurację, asynchroniczną komunikację z silnikiem i czytelne prezentowanie wyników.

### Co potrafi aplikacja?
1. **Szukanie po nazwach i ścieżkach plików** — działa dla każdego typu pliku (obrazy, PDF-y, archiwa, dokumenty).
2. **Szukanie po wzorcach (Regex)** — np. `.*_backup_\d+\.zip` znajduje wszystkie pasujące pliki w wybranym katalogu.
3. **Szukanie pełnotekstowe w zawartości plików** — przeszukuje treść plików tekstowych (`.txt`, `.csv`, `.log`, kod źródłowy), obsługuje wiele słów naraz (operacja `AND`), ignoruje wielkość liter i nieistotne słowa (*stop-words*).
4. **Tryb hybrydowy (jak Spotlight)** — jednym wpisaniem przeszukuje jednocześnie nazwy plików i ich zawartość, łączy wyniki bez duplikatów i pokazuje, dlaczego dany plik został znaleziony (podświetlona ścieżka lub fragment tekstu — *snippet*).

---

## 2. Architektura i jak to będzie działać

Aplikacja działa lokalnie na jednym komputerze w modelu **Klient–Serwer** przez gniazda sieciowe **TCP (localhost)** z wymianą danych w formacie **JSON**.

```mermaid
flowchart LR
    subgraph Java["Frontend (JavaFX)"]
        UI["Pasek wyszukiwania + filtry (FXML/CSS)"]
        Debounce["Debouncing (300 ms, PauseTransition) + Task"]
        Client["Klient TCP (AutoCloseable)"]
        Render["Polimorficzne karty wynikow"]
    end

    subgraph CPP["Backend (C++ Silnik)"]
        Server["Serwer TCP (JSON, port 8080)"]
        Strategies["Strategie: Path / Content / Regex / Both"]
        Paths["Wektor sciezek (fileId -> path)"]
        InvIdx["Odwrocony indeks (slowo -> lista fileId)"]
        Workers["Pula watkow + ThreadSafeQueue"]
        Parsers["Polimorficzne parsery (Text, CSV)"]
        Disk["Plik binarny index.dat"]
    end

    UI --> Debounce --> Client
    Client <-->|"TCP Localhost (JSON)"| Server
    Server --> Strategies
    Strategies --> Paths
    Strategies --> InvIdx
    Workers --> Parsers --> InvIdx
    Workers --> Paths
    InvIdx <--> Disk
    Client --> Render
```

### 3 fazy cyklu życia silnika C++
1. **Inicjalizacja (Start):** Konstruktor głównej klasy silnika wczytuje gotowy indeks z binarnego pliku `index.dat`.
2. **Indeksowanie w tle (Wielowątkowo):** Wątek skanujący wrzuca ścieżki do `ThreadSafeQueue<T>`, a pula wątków (`std::thread`) pobiera pliki, dobiera polimorficzny parser (`IFileParser`) i dopisuje słowa do indeksu pod ochroną `std::mutex`. Destruktor zapisuje indeks do `index.dat`.
3. **Wyszukiwanie na żywo (Live Search):** Java stosuje debouncing (`PauseTransition`, `300 ms`) i wysyła zapytanie JSON asynchronicznie przez `javafx.concurrent.Task` w `ExecutorService` bez zamrażania okna.

### Kontrakt komunikacyjny (API TCP / JSON — 1 JSON na linię, zakończony `\n`)

Zapytanie z Javy do C++:
```json
{"action": "search", "query": "raport c++", "mode": "BOTH"}
```

Odpowiedź z C++ do Javy:
```json
{
  "status": "ok",
  "engineState": "READY",
  "results": [
    {
      "file": "/Users/jan/docs/raport_projekt.txt",
      "matchType": "CONTENT",
      "score": 5,
      "line": 12,
      "preview": "...opisuje raport z projektu w C++..."
    }
  ]
}
```

Dodatkowe akcje: `{"action": "status"}` oraz `{"action": "index", "paths": [...]}`.

---

## 3. Mapa wymagań (140 / 100 pkt)

- **Ogólne (74 pkt):** Prezentacja i działający program (20), Obrona (24), Styl kodu (5), Podział na pliki (5), Git (10), UML (10).
- **C++ (35 pkt):** `std::unique_ptr` (2), `SearchEngineApp` (2), Konstruktor (1), Destruktor (1), Hermetyzacja (1), Dziedziczenie (2), Virtual (1), Polimorfizm `IFileParser` + `ISearchStrategy` (10), `SearchResult::operator<` (1), `enum class` (1), `<fstream>` (1), STL Algorithms (1), Error handling (2), `ThreadSafeQueue<T>` (3), GoogleTest (3), `std::thread` + `std::mutex` (3).
- **Java (31 pkt):** Konstruktor (1), `AutoCloseable` + Shutdown Hook (1), Hermetyzacja (1), Dziedziczenie (2), Interfejs/klasa abstrakcyjna (1), `@Override` (1), Polimorfizm kart wyników (10), `enum SearchMode` (1), Zapis/odczyt `config.properties` (1), `ArrayList` + `HashSet` (1), Error handling `ConnectException` (2), `ServerResponse<T>` (3), JUnit 5 (3), `javafx.concurrent.Task` + `ExecutorService` (3).

---

## 4. Podział pracy w zespole (3 osoby)

- **Osoba 1 — C++ Rdzeń, Algorytmy, Wielowątkowość i Sieć:**
  - Pakiet startowy: `Types.hpp`, `IFileParser`, `TextFileParser`, `ISearchStrategy`, `PathSearchStrategy` (gotowe wzory dla zespołu),
  - `SearchEngineApp`, `ContentSearchStrategy` (`std::sort` + `std::set_intersection`), tryb `BOTH` (`std::set_union`),
  - `ThreadSafeQueue<T>`, pula wątków (`std::thread`, `std::mutex`), skanowanie katalogów (`std::filesystem`),
  - Wieloplatformowy `TcpServer` (POSIX + Winsock `#ifdef _WIN32`) z `nlohmann/json` oraz wsparcie dla Javy.
- **Osoba 2 — C++ Moduły użytkowe i całe testowanie (GoogleTest):**
  - `CsvFileParser` (na wzór `TextFileParser`), fabryka parserów (`std::unique_ptr<IFileParser>`) oraz filtrowanie *stop-words*,
  - `RegexSearchStrategy` (na wzór `PathSearchStrategy`, z `<regex>` i `try/catch`),
  - `SnippetGenerator` (wyciąganie nr linii i fragmentu tekstu przez `<fstream>`) oraz zapis/odczyt indeksu `index.dat`,
  - Wszystkie testy jednostkowe C++ w GoogleTest (dla modułów własnych oraz rdzenia: `ContentSearchStrategy`, `ThreadSafeQueue<T>`, `SearchEngineApp`).
- **Osoba 3 — Java Frontend (JavaFX) i Klient TCP:**
  - **Architektura GUI (JavaFX, FXML + CSS):** główne okno aplikacji (pasek wyszukiwania, przełącznik trybów `enum SearchMode`, wybór katalogów do indeksowania, wskaźnik stanu silnika), debouncing wpisywania (`PauseTransition`, 300 ms) oraz obsługa akcji użytkownika (np. otwieranie znalezionego pliku/lokalizacji w systemie).
  - **Polimorficzne karty wyników i kolekcje:** hierarchia klas kart wyników (klasa abstrakcyjna/interfejs + podklasy dla dopasowań po ścieżce, zawartości ze snippetem i numerem linii oraz trybu hybrydowego), podświetlanie trafień oraz zarządzanie wynikami i filtrami (`ArrayList`, `HashSet`).
  - **Komunikacja sieciowa, asynchroniczność i konfiguracja:** `TcpClient` (`AutoCloseable` + Shutdown Hook), generyczny wrapper `ServerResponse<T>` z serializacją JSON (Gson), obsługa błędów połączenia (`ConnectException`, niedostępność silnika), asynchroniczne zapytania w tle (`javafx.concurrent.Task` + `ExecutorService` z anulowaniem nieaktualnych zapytań) oraz `ConfigManager` (zapis/odczyt `config.properties`).
  - **Testy i integracja (JUnit 5):** testy jednostkowe warstwy klienckiej i logiki (`ConfigManager`, parsowanie `ServerResponse<T>`, obsługa błędów `TcpClient`, filtrowanie wyników) oraz testy integracyjne kontraktu JSON i zachowania aplikacji na Windowsie (wobec macOS u pozostałych członków zespołu).
