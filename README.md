# Navigation Task Assistant

Wtyczka do **OpenCPN** wspierająca naukę nawigacji terrestrycznej przez rozwiązywanie zadań bezpośrednio na mapie. Łączy narzędzia kreślarskie, obliczenia nawigacyjne, ocenę kolejnych kroków i graficzny kreator zadań dla prowadzącego.

Uczeń pracuje na własnych wynikach: zaakceptowana pozycja lub odcinek może stać się punktem wyjścia następnego kroku. Rozwiązanie wzorcowe służy do oceny i porównania wyników.

## Możliwości

- **Rozwiązywanie zadań:** wczytywanie plików JSON, instrukcje krok po kroku, kontrola tolerancji i cofanie zaakceptowanych kroków.
- **Praca na mapie:** zaznaczanie pozycji, wykreślanie kursów i namiarów, wyznaczanie pozycji z namiarów, cyrkiel nawigacyjny i dwa trójkąty nawigacyjne.
- **Obliczenia:** przeliczanie kursów, deklinacja magnetyczna, dewiacja kompasu i poprawka na dryf od wiatru. Projekt zawiera model magnetyczny WMM2025.
- **Dane zadania:** opis, obszar mapy, punkty POI, dane nawigacyjne i notatki.
- **Kreator:** edycja metadanych, danych nawigacyjnych, obszaru i POI, rozwiązania wzorcowego oraz kroków ucznia; walidacja, podgląd, zapis szkicu i eksport zadania.
- **Prezentacja wyników:** diagnostyka instruktora, historia kroków i podsumowanie ćwiczenia samodzielnego.
- **Eksport mapy:** przechwytywanie obszaru zadania, składanie obrazu z kafelków i zapis mapy do PDF.

### Tryby pracy

| Tryb | Zachowanie |
|---|---|
| **Guided practice** | Informacja zwrotna po każdym kroku. Błędny wynik wymaga poprawienia przed przejściem dalej. |
| **Independent practice** | Rozwiązywanie bez bieżącej informacji o poprawności. Ocena jest prezentowana po zakończeniu zadania. |
| **Tryb instruktora / diagnostyczny** | Dostęp do rozwiązania wzorcowego i szczegółowych informacji diagnostycznych. |

## Platformy i zależności

Wtyczka korzysta z **OpenCPN Plugin API 1.18** i renderowania OpenGL.

| Element | Wymaganie / aktualna konfiguracja |
|---|---|
| OpenCPN | Instalacja aplikacji z włączonym renderowaniem OpenGL i mapami obszaru ćwiczenia. |
| Kompilator | Obsługa C++17 oraz C dla biblioteki WMM2025. |
| CMake | Konfiguracja i budowanie projektu; lokalnie zweryfikowano CMake 4.3.3. |
| wxWidgets | Wariant zgodny z OpenCPN; lokalnie używany jest 3.2.5, workflow Windows używa 3.2.6. |
| Gettext | Narzędzia lokalizacji wymagane przez konfigurację CMake. |
| OpenGL i zlib | Renderowanie oraz kompresja używana przy eksporcie. |
| nlohmann/json | Pakiet wykrywany przez CMake. Jeśli go brakuje, CMake pobiera wersję 3.11.3 podczas konfiguracji. |
| Python 3 | Wymagany przez skrypt wdrożenia macOS. Dla dodatkowych narzędzi JSON należy użyć Pythona 3.10 lub nowszego. |

**macOS:** budowanie i ładowanie wtyczki sprawdzono lokalnie na Apple Silicon z OpenCPN 5.12.4. Skrypt `deploy.sh` obsługuje standardową instalację w katalogach użytkownika.

**Windows:** repozytorium zawiera workflow budowania i instalator Inno Setup. Workflow obecnie buduje DLL dla **Win32**, mimo końcówki `Windows-x64` w nazwie instalatora. Nazwa instalatora nie określa architektury DLL — przed instalacją trzeba dopasować bibliotekę do architektury procesu OpenCPN. Budowanie i instalator Windows wymagają osobnej weryfikacji na tej platformie.

**Linux:** pliki CMake zawierają gałęzie konfiguracji tej platformy, ale nie stanowią one potwierdzenia przetestowanego wydania.

## Budowanie na macOS

Polecenia wykonuj z katalogu głównego projektu, zawierającego `CMakeLists.txt`.

1. Przygotuj narzędzia kompilacji Apple, CMake, wxWidgets, Gettext i pozostałe zależności z tabeli. Programy `cmake`, `wx-config` i narzędzia Gettext powinny być dostępne w `PATH`.
2. Jeżeli pracujesz na kopii repozytorium Git, zainicjalizuj biblioteki zewnętrzne:

   ```sh
   git submodule update --init --recursive
   ```

   Przy pracy z archiwum źródeł upewnij się, że zawiera ono katalog `opencpn-libs`. Windows korzysta z biblioteki importowej w `opencpn-libs/api-18`.

3. Skonfiguruj projekt i zbuduj wtyczkę:

   ```sh
   cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
   cmake --build build --target task_assistant_pi --parallel 8
   ```

Wynik:

```text
build/libtask_assistant_pi.dylib
```

Jeżeli masz kilka instalacji wxWidgets, wskaż właściwy `wx-config` przez parametr `-DwxWidgets_CONFIG_EXECUTABLE=/pełna/ścieżka/do/wx-config`. Sama zgodność numeru wersji nie zastępuje zgodności architektury i wariantu biblioteki z OpenCPN.

### Instalacja lokalna

Przed pierwszym wdrożeniem uruchom i zamknij OpenCPN, aby utworzyć jego konfigurację. Zapisz rozpoczętą pracę przed wykonaniem skryptu:

```sh
./deploy.sh
```

Skrypt:

1. Konfiguruje i buduje target `task_assistant_pi`.
2. Zamyka OpenCPN i czeka na zakończenie procesu.
3. Kopiuje bibliotekę do katalogu wtyczek użytkownika.
4. Włącza nową bibliotekę w konfiguracji OpenCPN, tworząc kopię konfiguracji przed pierwszą zmianą.
5. Usuwa poprzednią bibliotekę `libdemo_pi.dylib`, jeżeli jest obecna.
6. Ponownie uruchamia OpenCPN.

Używane ścieżki:

```text
Biblioteka:
~/Library/Application Support/OpenCPN/Contents/PlugIns/libtask_assistant_pi.dylib

Konfiguracja:
~/Library/Preferences/opencpn/opencpn.ini

Kopia konfiguracji:
~/Library/Preferences/opencpn/opencpn.ini.before-task-assistant

Log aplikacji:
~/Library/Logs/opencpn.log
```

`deploy.sh` służy do lokalnego wdrażania na macOS. Nie jest instalatorem dla pozostałych platform.

## Pierwsze zadanie

1. Uruchom OpenCPN i sprawdź, czy **Navigation Task Assistant** jest włączony na liście wtyczek.
2. Otwórz panel wtyczki przyciskiem na pasku narzędzi.
3. Wybierz **Open task (.json)...** i plik [demo_aurora.json](data/demo_aurora.json).
4. Wybierz **Guided practice** albo **Independent practice**.
5. Zapoznaj się z opisem i danymi zadania. Wykonuj kolejne kroki narzędziami wskazanymi w panelu.

Plik JSON nie zawiera mapy. Odpowiednie mapy należy wcześniej dodać w OpenCPN.

### Wbudowane demo: Wachta Aurora

W **Task settings** wybierz **Load demo: Aurora watch**. Zadanie obejmuje osiem kroków: pozycję startową, dwie pary obliczeń kursu i drogi, dwa odcinki zliczenia, dwa namiary na fikcyjne boje ALFA i BRAVO oraz pozycję z ich przecięcia. Kursy i drogi z formularzy są przekazywane do kolejnych odcinków. Czas ćwiczenia: około 15–25 minut.

Ten sam plik [data/demo_aurora.json](data/demo_aurora.json) można otworzyć w panelu rozwiązywania lub zaimportować do kreatora. CMake osadza JSON we wtyczce, więc wbudowane demo nie wymaga odczytu plików z katalogu projektu. Po zmianie tego JSON-a ponownie zbuduj wtyczkę.

### Przygotowanie własnego ćwiczenia

W panelu wybierz **Create new task**, a następnie uzupełnij dane zadania, obszar mapy i POI, rozwiązanie wzorcowe oraz kroki ucznia. Strona **Review and export** pozwala sprawdzić walidację przed eksportem. Podgląd umożliwia uruchomienie zadania w panelu rozwiązywania.

| Operacja | Przeznaczenie |
|---|---|
| **Save draft** | Zapis bieżącego stanu kreatora, także niekompletnego, zwykle jako `*.taskdraft.json`. |
| **Eksport zadania** | Zapis zwalidowanego zadania `*.json`, przeznaczonego do wczytania i rozwiązania. |

Szkic kreatora i zadanie do rozwiązania to różne formaty. Szkic otwieraj w kreatorze; uczniowi przekazuj wyeksportowane zadanie.

## Format zadań

Aktualny loader obsługuje `schema_version: "2.0.0"`. Główne elementy dokumentu to:

| Pole | Zawartość |
|---|---|
| `schema_version` | Wersja formatu JSON, niezależna od wersji wtyczki. |
| `task` | Metadane, dane nawigacyjne i obszar mapy. |
| `solution` | Rozwiązanie wzorcowe i definicje kroków. |
| `poi` | Punkty obiektów wykorzystywane w ćwiczeniu. |

Schemat znajduje się w [data/navigation_task_v2.schema.json](data/navigation_task_v2.schema.json). Przykłady:

- [demo_three_step_task.json](src/examples/demo_three_step_task.json) — zaznaczenie pozycji i kolejne odcinki zliczenia.
- [demo_calculation_form_task.json](src/examples/demo_calculation_form_task.json) — formularz odpowiedzi obliczeniowych.
- [demo_bearing_line_task.json](src/examples/demo_bearing_line_task.json) — praca z linią namiaru.
- [demo_bearing_fix_task.json](src/examples/demo_bearing_fix_task.json) — przykład związany z namiarami i wyznaczaniem pozycji.

Loader dodatkowo rozwiązuje referencje między krokami i rozwiązaniem wzorcowym. Zgodność ze schematem JSON nie zastępuje walidacji semantycznej i sprawdzenia przebiegu zadania we wtyczce.

### Sprawdzenie zgodności ze schematem

Utwórz środowisko Pythona i zainstaluj zależność narzędzia walidacyjnego:

```sh
python3 -m venv .venv-schema
.venv-schema/bin/python -m pip install jsonschema
.venv-schema/bin/python tests/validate_task_schema.py \
  data/navigation_task_v2.schema.json \
  src/examples/demo_three_step_task.json
```

Kod wyjścia `0` oznacza poprawną walidację. Na Windows interpreter środowiska znajduje się w `.venv-schema\Scripts\python.exe`.

## Testy

Zbuduj wszystkie targety, w tym programy testowe, a następnie uruchom CTest:

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --parallel 8
ctest --test-dir build --output-on-failure
```

Zestaw obejmuje obecnie 19 testów: obliczenia nawigacyjne, WMM, deklinację i dewiację, poprawkę na dryf, parsowanie współrzędnych, odczyt i zapis JSON, kreator oraz przebieg sesji i namiary. Test `demo_task` dodatkowo sprawdza zgodność demo wbudowanego z JSON-em, walidację kreatora, geometrię, ukończenie obu trybów i cofnięcie ostatniego kroku. Walidator schematu Pythona jest uruchamiany osobno.

Przed wydaniem należy również sprawdzić działanie w OpenCPN: załadowanie biblioteki, otwarcie przykładu, oba tryby ćwiczenia, zapis i ponowne otwarcie szkicu oraz eksport mapy do PDF. Testy C++ nie obejmują całej integracji z aplikacją i interfejsem.

## Windows

Konfigurację narzędzi, wxWidgets i budowania opisuje [workflow Windows](.github/workflows/windows-build.yml). W obecnym workflow testy są wyłączone przez `BUILD_TESTING=OFF`.

Po przygotowaniu `task_assistant_pi.dll` i zainstalowaniu Inno Setup 6 można utworzyć instalator:

```powershell
.\installer\windows\build-installer.ps1 `
  -DllPath 'C:\sciezka\do\task_assistant_pi.dll'
```

Wersja jest domyślnie odczytywana z `CMakeLists.txt`. Szczegóły lokalizacji plików i działania instalatora znajdują się w [instrukcji Windows](installer/windows/README.md).

## Struktura kodu

| Ścieżka | Odpowiedzialność |
|---|---|
| `src/task_assistant_pi.cpp`, `.h` | Klasa `TaskAssistantPlugin`: integracja z OpenCPN, zdarzenia i koordynacja interfejsu. |
| `src/task/` | Model zadania, sesja rozwiązywania, walidacja, JSON i renderowanie wyników. |
| `src/navigation/` | Współrzędne, geometria, kursy, magnetyzm, dewiacja i poprawka na dryf. |
| `src/tool/` | Narzędzia obsługiwane na mapie i renderowanie ich oznaczeń. |
| `src/ui/` | Panel rozwiązywania, dane zadania, historia i formularze. |
| `src/taskcreator/` | Model szkicu, kontroler, strony i podgląd kreatora. |
| `src/export/` | Przechwytywanie mapy, kafelki, układ strony i PDF. |
| `src/examples/` | Przykładowe zadania oraz dane wejściowe generatora. |
| `src/utils/` | Pomocnicze skrypty Pythona, w tym konfiguracja lokalnie wdrażanej wtyczki. |
| `tests/` | Testy C++ i walidator schematu JSON. |
| `data/` | Schemat zadania i dodatkowe pliki danych. |
| `third_party/wmm2025/` | Źródła i dane modelu magnetycznego WMM2025. |
| `opencpn-libs/` | Biblioteki zewnętrzne, w tym API używane przy budowaniu na Windows. |
| `cmake/`, `installer/`, `.github/` | Konfiguracja budowania, lokalizacji, pakowania i CI. |

Podstawowe modele to `TaskDefinition` — definicja ćwiczenia, `TaskSolution` — wzorzec, `UserSolution` — bieżąca próba oraz `AcceptedStepResult` — zapis wyniku ukończonego kroku. Ich przebiegiem zarządza `TaskSession`.

Starsze opisy w `src/docs/` zawierają również informacje sprzed wdrożenia kreatora, namiarów i eksportu PDF. Przy sprawdzaniu bieżącego zachowania należy kierować się aktualnym kodem, schematem i przykładami.

## Rozwiązywanie problemów

| Objaw | Co sprawdzić |
|---|---|
| Wtyczka nie pojawia się po zmianie nazwy | Uruchom aktualny `deploy.sh`. Włączenie jest zapisane pod nazwą biblioteki: `[PlugIns/libtask_assistant_pi.dylib]`, `bEnabled=1`. |
| Wtyczka jest włączona, ale nie rysuje na mapie | Sprawdź OpenGL, aktywne zadanie i obszar mapy. Otwórz panel wtyczki i rozpocznij krok. |
| CMake nie znajduje wxWidgets lub Gettext | Sprawdź dostępność narzędzi w `PATH` i wybór właściwego `wx-config`. |
| Konfiguracja próbuje pobrać JSON | Zainstaluj pakiet CMake `nlohmann_json` albo zapewnij dostęp do pobrania zależności. |
| `deploy.sh` nie znajduje konfiguracji | Uruchom i zamknij OpenCPN. Sprawdź, czy używasz standardowego katalogu konfiguracji macOS. |
| JSON nie daje się wczytać | Sprawdź wersję `2.0.0`, walidację schematu oraz to, czy plik jest zadaniem, a nie szkicem kreatora. |

Na macOS log można obserwować poleceniem:

```sh
tail -f "$HOME/Library/Logs/opencpn.log"
```

Komunikat `task_assistant: Init complete` potwierdza zakończenie inicjalizacji wtyczki. Błędy ładowania biblioteki są zapisywane przez `plugin_loader`.

## Wersjonowanie i informacje licencyjne

Wersja wtyczki jest definiowana przez `VERSION_MAJOR`, `VERSION_MINOR` i `VERSION_PATCH` w [CMakeLists.txt](CMakeLists.txt); obecnie jest to **1.0.3**. CMake generuje nagłówek `task_assistant_version.h` w katalogu budowania. Nie należy edytować go ręcznie.

Repozytorium zawiera [tekst licencji GPL v2](cmake/gpl.txt) oraz informacje o autorach i licencjach w poszczególnych plikach. Informacje o pochodzeniu kodu i danych WMM znajdują się w [third_party/wmm2025/README.md](third_party/wmm2025/README.md). Biblioteki w `opencpn-libs/` zawierają własne informacje licencyjne.
