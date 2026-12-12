# Searcher — Lokalna Wyszukiwarka Plików (C++ & Java Swing)

Czysty szkielet projektu zespołowego przygotowany pod **macOS / Linux** oraz **Windows**.
Pełny opis koncepcji, wymagań (140/100 pkt) i podziału zadań znajduje się w [PROJECT_PLAN.md](PROJECT_PLAN.md).

## Wymagania wstępne

- **C++17** (macOS: Xcode Command Line Tools; Windows: Visual Studio Build Tools / MinGW-w64)
- **CMake 3.18+** (`brew install cmake` / `winget install Kitware.CMake`)
- **JDK 17+** (`brew install openjdk@17` / `winget install EclipseAdoptium.Temurin.17.JDK`)
- **Maven 3.8+** (`brew install maven` / `winget install Apache.Maven`)

> Przy pierwszym budowaniu CMake automatycznie pobierze `nlohmann/json` oraz `GoogleTest`, a Maven pobierze `Gson` oraz `JUnit 5`.

---

## 1. Test uruchomienia Backendu (C++)

### macOS / Linux
```bash
cd backend_cpp
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/searcher_server
```

### Windows (PowerShell / CMD)
```powershell
cd backend_cpp
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
.\build\Release\searcher_server.exe
```
*(Dla MinGW plik binarny powstanie jako `.\build\searcher_server.exe`.)*

---

## 2. Test uruchomienia Frontendu (Java Swing)

Identycznie na **macOS, Linux i Windows**:

```bash
cd frontend_java
mvn test
mvn compile exec:java
```

Powinno wyświetlić JSON w konsoli i otworzyć puste okno Swing z nazwą systemu operacyjnego.
