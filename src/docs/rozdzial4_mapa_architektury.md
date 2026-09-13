# Rozdział 4 — mapa architektury i podstawa merytoryczna

Stan analizy: 12 września 2026 r. Projekt: `/Users/kamilpiskorz/Documents/magisterka/final_product`.

Materiał roboczy do rozdziału „Projekt systemu”. Podstawą jest analiza bieżących deklaracji, implementacji i wybranych testów. Odsyłacze wskazują miejsca w kodzie, z których wynikają ustalenia. Numery linii mogą zmienić się przy dalszej edycji projektu. Nie jest to protokół testowania aplikacji ani gotowa bibliografia pracy. W ramach tej analizy nie zmieniano kodu aplikacji i nie uruchamiano testów.

## 1. Główna teza rozdziału

System można opisać jako wtyczkę aplikacji desktopowej OpenCPN, działającą w jej procesie i reagującą na zdarzenia interfejsu oraz mapy. Wtyczka ma funkcjonalny podział na obsługę zadania, interfejs, narzędzia interaktywne, obliczenia nawigacyjne, renderowanie, obsługę plików i kreator. Główna klasa wtyczki koordynuje współpracę tych części z aplikacją gospodarza.

Najważniejszym zagadnieniem projektowym jest rozdzielenie:

1. definicji ćwiczenia i danych referencyjnych;
2. bieżącej, edytowalnej próby użytkownika;
3. zatwierdzonych wyników kroków, które tworzą historię i stanowią dane wejściowe dalszej pracy;
4. obliczenia oceny, dopuszczenia przejścia do kolejnego kroku oraz udostępnienia oceny użytkownikowi.

Taki opis wynika bezpośrednio z implementacji. Określenia „sterowana zdarzeniami” i „funkcjonalny podział na komponenty” są adekwatne. Nie ma podstaw do przedstawiania całej aplikacji jako ścisłej implementacji MVC, architektury heksagonalnej ani systemu o całkowicie niezależnej warstwie domenowej. Przykładowo modele i sesja używają typów wxWidgets, a `TaskAssistantPlugin` łączy integrację z gospodarzem z rozbudowaną koordynacją interfejsu.

Podstawa: [TaskAssistantPlugin](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task_assistant_pi.h:44), [TaskSession](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/TaskSession.h:25), [TaskPanel::Callbacks](/Users/kamilpiskorz/Documents/magisterka/final_product/src/ui/TaskPanel.h:26).

## 2. Zweryfikowane komponenty i odpowiedzialności

Poniższy podział jest modelem opisowym na potrzeby pracy. Nie oznacza, że każda pozycja tabeli jest osobną biblioteką albo że zależności między katalogami są ściśle jednokierunkowe.

| Komponent | Rzeczywista odpowiedzialność i współpraca | Podstawa w kodzie |
|---|---|---|
| Integracja i koordynacja | `TaskAssistantPlugin` obsługuje cykl życia wtyczki, zdarzenia OpenCPN, aktywację narzędzi, synchronizację ich wyników z sesją, aktualizację okien i wywołania renderowania. | [Deklaracja klasy](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task_assistant_pi.h:44), [Init](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task_assistant_pi.cpp:77), [SyncUserSolutionFromActiveTool](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task_assistant_pi.cpp:4271). |
| Interfejs wykonania zadania | `TaskPanel` prezentuje stan i udostępnia akcje przez funkcje zwrotne. Okna opisu, danych zadania, obiektów i historii uzupełniają panel. Główna klasa wtyczki decyduje, jakie informacje o ocenie przekazać do widoku. | [TaskPanel](/Users/kamilpiskorz/Documents/magisterka/final_product/src/ui/TaskPanel.h:24), [UpdateTaskPanel](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task_assistant_pi.cpp:3521), [prezentacja oceny](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task_assistant_pi.cpp:4080). |
| Model i sesja zadania | `TaskDefinition` opisuje ćwiczenie. `TaskSession` utrzymuje bieżący krok, próbę użytkownika, zatwierdzone rezultaty i politykę przechodzenia dalej. Rozwiązuje zależności potrzebne do oceny oraz obsługuje zatwierdzanie i cofanie. | [TaskDefinition](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/TaskDefinition.h:22), [TaskSession](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/TaskSession.h:25). |
| Ocena wykonania | `SolutionValidator` oblicza wyniki kontroli dla obsługiwanych typów kroków. `TaskSession` przygotowuje kontekst oceny, m.in. wartości pochodzące z wcześniejszych odpowiedzi. Decyzja o przejściu dalej należy do sesji. | [SolutionValidator](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/SolutionValidator.h:46), [ValidateCurrentStep](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/TaskSession.cpp:313), [CanGoToNextStep](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/TaskSession.cpp:1045). |
| Narzędzia interaktywne | Narzędzia przechowują stan manipulacji i podglądu oraz wytwarzają wynik geometryczny. `ObservedPositionTool` zaznacza pozycje, `CourseLineTool` tworzy odcinki, `BearingLineTool` tworzy obserwacje namiarowe. Trójkąty i cyrkiel pełnią funkcję pomocniczą. | [Tool](/Users/kamilpiskorz/Documents/magisterka/final_product/src/tool/Tool.h:58), [CourseLineTool](/Users/kamilpiskorz/Documents/magisterka/final_product/src/tool/CourseLineTool.h:19), [BearingLineTool](/Users/kamilpiskorz/Documents/magisterka/final_product/src/tool/BearingLineTool.h:42). |
| Obliczenia nawigacyjne | `NavigationEngine` dostarcza obliczenia geometrii, a wyspecjalizowane klasy obsługują przecięcie namiarów, przeliczenia kursów, dewiację, deklinację i poprawkę na wiatr. Wyniki wykorzystują narzędzia, sesja i walidatory. | [NavigationEngine](/Users/kamilpiskorz/Documents/magisterka/final_product/src/navigation/NavigationEngine.h:7), [BearingIntersectionCalculator](/Users/kamilpiskorz/Documents/magisterka/final_product/src/navigation/BearingIntersectionCalculator.h), [CourseConversionSolver](/Users/kamilpiskorz/Documents/magisterka/final_product/src/navigation/course/CourseConversionSolver.h). |
| Odczyt, zapis i przygotowanie definicji | `JsonTaskLoader` parsuje plik lub strumień i wykonuje kontrole definicji. `TaskStepResolver` uzupełnia oczekiwania kroków na podstawie referencji. `JsonTaskSerializer` zapisuje definicję do JSON. | [LoadFromStream](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/JsonTaskLoader.cpp:1274), [TaskStepResolver](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/TaskStepResolver.cpp:5), [JsonTaskSerializer](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/JsonTaskSerializer.h:10). |
| Kreator zadań | `TaskCreatorFrame` i jego strony korzystają z `TaskCreatorController`. Kontroler utrzymuje `TaskDraft`, obsługuje import, zapis szkicu i eksport. `TaskDraftValidator` sprawdza kompletność i spójność zadania. Podgląd korzysta z mechanizmu wykonania zadania. | [TaskCreatorController](/Users/kamilpiskorz/Documents/magisterka/final_product/src/taskcreator/TaskCreatorController.cpp:25), [TaskDraft](/Users/kamilpiskorz/Documents/magisterka/final_product/src/taskcreator/TaskDraft.h:9), [OnPreview](/Users/kamilpiskorz/Documents/magisterka/final_product/src/taskcreator/TaskCreatorFrame.cpp:1479). |
| Renderowanie i eksport mapy | Główna klasa wywołuje renderery obszaru zadania, zaakceptowanych pozycji i odcinków, namiarów, POI i rozwiązania referencyjnego. Narzędzia rysują własny stan. Eksport wykorzystuje przechwytywanie obrazu mapy, kontrolery widoku i składanie obrazu/PDF. | [RenderGLOverlayMultiCanvas](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task_assistant_pi.cpp:2004), [ChartCaptureService](/Users/kamilpiskorz/Documents/magisterka/final_product/src/export/ChartCaptureService.h:8), [TileChartExportController](/Users/kamilpiskorz/Documents/magisterka/final_product/src/export/TileChartExportController.h:34), [PdfExportService](/Users/kamilpiskorz/Documents/magisterka/final_product/src/export/PdfExportService.h:8). |

### Schemat komponentów do 4.1–4.2

Strzałki oznaczają główne wywołania lub przekazanie danych. Schemat celowo pomija część zależności pomocniczych i nie jest kompletnym grafem zależności nagłówków C++.

```mermaid
flowchart TB
    H["OpenCPN: mapa, widok, zdarzenia, cykl życia"]
    subgraph P["Navigation Task Assistant — wtyczka"]
        C["TaskAssistantPlugin: koordynacja"]
        U["TaskPanel i okna pomocnicze"]
        S["TaskSession i modele zadania"]
        T["Narzędzia interaktywne"]
        V["SolutionValidator"]
        N["Obliczenia nawigacyjne"]
        J["Loader, serializer, resolver"]
        E["Kreator: Frame, Controller, Draft, Validator"]
        R["Renderery nakładek i eksport mapy"]
    end
    F["Pliki JSON: zadanie lub szkic"]
    H <-->|"API i callbacki"| C
    C <-->|"akcje i prezentacja stanu"| U
    C --> S
    C <-->|"zdarzenia i wynik narzędzia"| T
    C --> J
    J -->|"TaskDefinition"| S
    S --> V
    S --> N
    V --> N
    T --> N
    C <-->|"wybór na mapie i podgląd zadania"| E
    E --> J
    E <--> F
    J <--> F
    C -->|"dane i aktualny widok"| R
```

## 3. Mapa podrozdziałów 4.1–4.14

Rozdział 3 powinien określać wymagane zachowanie. Rozdział 4 wyjaśnia model, odpowiedzialności, relacje i kontrakty. Rozdział 5 pokazuje realizację tych mechanizmów w C++, bibliotekach i API.

| Podrozdział | Teza i zakres merytoryczny | Podstawa w implementacji | Granica względem pozostałych rozdziałów |
|---|---|---|---|
| **4.1 Architektura wysokiego poziomu** | Wtyczka korzysta ze środowiska mapowego OpenCPN, a sama dostarcza mechanizmy ćwiczeń. Pokazać granicę gospodarza i wtyczki, zdarzeniowy charakter pracy oraz główne grupy komponentów. | [TaskAssistantPlugin](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task_assistant_pi.h:44), [Init](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task_assistant_pi.cpp:77). | Nie powtarzać przeglądu OpenCPN z 2.5 ani instrukcji budowania i szczegółów API z 5.1–5.2. |
| **4.2 Podział odpowiedzialności komponentów** | Wskazać właściciela każdego rodzaju stanu i decyzji: narzędzie — geometria próby; sesja — przebieg i wyniki; walidator — ocena; wtyczka i UI — prezentacja i integracja. Ująć kreator, I/O, obliczenia i renderowanie. | Tabela komponentów powyżej; [synchronizacja wyników](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task_assistant_pi.cpp:4271). | Opisywać odpowiedzialności, nie katalog wszystkich metod. Szczegóły funkcji pozostawić w rozdziale 5. |
| **4.3 Model domenowy zadania** | Zadanie składa się z metadanych, obszaru mapy, danych nawigacyjnych, POI, danych referencyjnych i uporządkowanych kroków. Rozróżnić dane referencyjne oraz oczekiwania obliczeniowe przypisane do kroków. | [TaskDefinition](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/TaskDefinition.h:22), [TaskSolution](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/TaskSolution.h:36), [TaskStep](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/TaskStep.h:601). | W 3.8 pozostawić opis zadania z perspektywy użytkownika; tutaj relacje i znaczenie encji. Składnia JSON należy do 4.4. |
| **4.4 Reprezentacja definicji zadania** | Przedstawić kontrakt plikowy, wersję formatu, identyfikatory i referencje oraz przygotowanie definicji do wykonania. Wyjaśnić, że układ pliku i model w pamięci nie są identyczne: w JSON kroki znajdują się w `solution.steps`, w C++ w `TaskDefinition::steps`. | [LoadFromStream](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/JsonTaskLoader.cpp:1274), [resolver](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/TaskStepResolver.cpp:5), [aktualne demo JSON](/Users/kamilpiskorz/Documents/magisterka/final_product/data/demo_aurora.json). | Pokazać krótki przykład kontraktu, nie pełny plik ćwiczenia. Operacje biblioteki JSON, wyjątki i zapis plików opisać w 5.8. |
| **4.5 Zarządzanie sesją wykonywania zadania** | Wyjaśnić cykl: załadowanie, praca nad bieżącym krokiem, uzyskanie wyniku, zatwierdzenie, następny krok lub zakończenie. Opisać cofnięcie ostatniego zatwierdzenia i usunięcie jego produktów. | [LoadTask](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/TaskSession.cpp:67), [GoToNextStep](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/TaskSession.cpp:1084), [UndoLastAcceptedStep](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/TaskSession.cpp:1635). | To kontrakt i zmiany stanu; kod obsługi przycisków należy do 5.10. Nie przedstawiać mechanizmu jako dowolnej edycji całej historii. |
| **4.6 Model rozwiązania użytkownika** | `UserSolution` oznacza bieżącą próbę, nie całość rozwiązania wszystkich kroków. Zawiera zaznaczoną pozycję, odcinek, odpowiedzi formularza lub obserwację namiarową; przejście do następnego kroku czyści próbę. | [UserSolution](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/UserSolution.h:21), [przejście kroku](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/TaskSession.cpp:1084). | W 3.9 wystarczy rozróżnienie funkcjonalne; tutaj omówić czas życia danych i ich związek ze stanem narzędzia. |
| **4.7 Model zaakceptowanego wyniku kroku** | Zatwierdzenie zapisuje rzeczywisty wynik użytkownika, ocenę, identyfikatory produktów i czas. Historia oraz mapy wyników pełnią różne role: chronologia i dostęp po ID. Wynik zaakceptowany może być błędny. | [AcceptedStepResult](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/AcceptedStepResult.h:14), [AcceptCurrentStepResult](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/TaskSession.cpp:1282). | Nie utożsamiać zatwierdzenia z oceną pozytywną ani historii w pamięci z trwałym zapisem sesji. Widok historii opisać w 5.10. |
| **4.8 Mechanizm walidacji** | Rozdzielić poprawność definicji od oceny wykonania. Dla oceny pokazać: przygotowanie kontekstu przez sesję, kontrolę typu kroku, `hasResult`, `isCorrect`, tolerancje i dane diagnostyczne. Oddzielić kryteria akceptacji od informacji o odchyleniu globalnym. | [ValidateCurrentStep](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/TaskSession.cpp:313), [SolutionValidator](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/SolutionValidator.h), [TaskDraftValidator](/Users/kamilpiskorz/Documents/magisterka/final_product/src/taskcreator/TaskDraftValidator.h). | Znaczenie tolerancji należy już do 3.11. Tutaj opisać ich miejsce w modelu; konkretne obliczenia i funkcje — w 5.5–5.6. |
| **4.9 Propagacja wyników pomiędzy krokami** | Kolejny odcinek może zaczynać się od zaakceptowanej pozycji. Kurs i droga mogą pochodzić z zaakceptowanej odpowiedzi formularza, a pozycja obserwowana — z przecięcia wcześniej zapisanych namiarów. Wyjaśnić oddzielne oceny błędu operacji i skumulowanego odchylenia. | [referencja odpowiedzi](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/TaskStep.h:567), [GetAcceptedCalculationAnswer](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/TaskSession.cpp:1761), [GetCurrentBearingFixIntersection](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/TaskSession.cpp:1957). | Opisać relacje producent–odbiorca i wymagane dane. Pętle wyszukiwania, jednostki i szczegóły wyznaczania wartości należą do 5.7. |
| **4.10 Zarządzanie narzędziami interaktywnymi** | Pokazać wybór głównego narzędzia, dopuszczalność dla typu kroku, stany narzędzia, anulowanie i przekazanie wyniku. Odróżnić fazy gestu od etapów oceny dydaktycznej. Trójkąty i cyrkiel mogą współistnieć z głównym narzędziem. | [ActiveTool](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task_assistant_pi.h:37), [SetActiveTool](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task_assistant_pi.cpp:271), [CourseLinePhase](/Users/kamilpiskorz/Documents/magisterka/final_product/src/tool/CourseLineTool.h:12). | W rozdziale 4 automat stanów i kontrakt wyniku; w 5.3–5.4 współrzędne, konkretne zdarzenia myszy i geometria podglądu. |
| **4.11 Architektura renderowania** | Wyjaśnić nakładanie treści zadania na mapę gospodarza, oddzielne renderowanie rezultatów zatwierdzonych i bieżącej próby, widoczność rozwiązania referencyjnego oraz zależność eksportu od wyrenderowanego widoku. | [RenderGLOverlayMultiCanvas](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task_assistant_pi.cpp:2004), [AcceptedRouteRenderer](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/AcceptedRouteRenderer.h:11), [ChartCaptureService](/Users/kamilpiskorz/Documents/magisterka/final_product/src/export/ChartCaptureService.h:8). | Architektura i źródła danych tutaj; wywołania OpenGL, skalowanie HiDPI i przechwytywanie pikseli — w rozdziale 5. |
| **4.12 Tryby pracy systemu** | Guided/Independent to polityka przechodzenia dalej i udostępniania oceny. Teacher/debug jest dodatkową flagą prezentacji diagnostyki. Tworzenie zadania i jego podgląd stanowią osobny kontekst pracy. Proponowany tytuł: „Polityki prowadzenia zadania i prezentacji wyników”. | [CanGoToNextStep](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/TaskSession.cpp:1045), [prezentacja oceny](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task_assistant_pi.cpp:4080), [podsumowanie](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task_assistant_pi.cpp:5156). | W 3.10 oczekiwane doświadczenie użytkownika; tutaj warunki i podział odpowiedzialności. Nie utożsamiać flagi Teacher/debug z systemem uprawnień użytkowników. |
| **4.13 Projekt edytora zadań** | Przedstawić model szkicu, oznaczanie zmian, strony edycji, walidację przed eksportem i podglądem, odrębność zapisu nieukończonego szkicu i zadania do wykonania. Podgląd przekazuje kopię definicji do sesji. | [TaskDraft](/Users/kamilpiskorz/Documents/magisterka/final_product/src/taskcreator/TaskDraft.h:9), [TaskCreatorController](/Users/kamilpiskorz/Documents/magisterka/final_product/src/taskcreator/TaskCreatorController.cpp:72), [StartTaskPreview](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task_assistant_pi.cpp:4764). | Model i przepływ tutaj; formularze, kontrolki oraz obsługa pól w 5.9. Zrzuty interfejsu ograniczyć do ilustracji decyzji. |
| **4.14 Najważniejsze decyzje projektowe** | Zebrać decyzje wraz z korzyściami i kosztami: integracja z OpenCPN, oddzielna próba i wyniki zatwierdzone, zależności po ID, wspólny mechanizm oceny dla obu trybów, odrębny szkic, ponowne wykorzystanie sesji w podglądzie. | Odwołania do 4.1–4.13 i właściwych plików. | Nie przypisywać autorowi nieudokumentowanych motywacji. Korzyści i koszty z poniższej tabeli są interpretacją projektu do zatwierdzenia przez autora. |

## 4. Model danych — najważniejsze rozróżnienia

`TaskDefinition` zawiera `TaskSolution`, ale rozwiązanie referencyjne w szerszym sensie nie mieści się wyłącznie w tej strukturze. `TaskSolution` obejmuje pozycje i odcinki; oczekiwane odpowiedzi obliczeniowe i część kryteriów zapisano w `TaskStep`. Dane nawigacyjne i POI są odrębnymi częściami definicji.

`TaskSession` utrzymuje własną kopię definicji i stan wykonania. Wylicza wartości potrzebne do walidacji, w tym wartości zależne od zaakceptowanych odpowiedzi. `UserSolution` zawiera próbę aktualnego kroku, natomiast historia `AcceptedStepResult` oraz mapy zaakceptowanych pozycji, odcinków i obserwacji przechowują produkty wcześniejszych kroków.

```mermaid
classDiagram
    TaskDefinition *-- TaskMeta
    TaskDefinition *-- TaskSolution
    TaskDefinition *-- TaskNavigationData
    TaskDefinition "1" *-- "0..*" TaskPoi
    TaskDefinition "1" *-- "0..*" TaskStep
    TaskSolution "1" *-- "0..*" SolutionPosition
    TaskSolution "1" *-- "0..*" SolutionLeg
    TaskStep "1" *-- "0..*" CalculationExpectedValue
    TaskStep ..> SolutionPosition : reference by ID
    TaskStep ..> SolutionLeg : reference by ID
    TaskSession *-- TaskDefinition
    TaskSession *-- UserSolution
    TaskSession "1" *-- "0..*" AcceptedStepResult
    AcceptedStepResult *-- ValidationResult
```

To diagram wybranych relacji modelu w pamięci, nie pełna dokumentacja klas. Przerywane strzałki oznaczają referencje identyfikatorowe, a nie wskaźniki C++. Mapy wyników pominięto dla czytelności; należy je omówić przy 4.7 i 4.9.

## 5. Zweryfikowany przepływ wykonania odcinka

Przykład do 4.5 i 4.9: krok `DeadReckoningLeg` w trybie `FullLeg`, po wcześniejszym zatwierdzeniu pozycji startowej i obliczeń.

1. Akcja panelu trafia do funkcji zwrotnej w `TaskAssistantPlugin`. Wtyczka sprawdza, czy narzędzie jest dozwolone i czy wymagane dane są dostępne.
2. `TaskSession` udostępnia zaakceptowaną pozycję wskazaną przez `lockedStartPositionId`. Narzędzie otrzymuje ją jako początek odcinka.
3. Zdarzenia myszy aktualizują podgląd, a zakończenie rysowania tworzy `Leg`.
4. `SyncUserSolutionFromActiveTool` przekazuje odcinek do `TaskSession::SetCourseLineLeg`. Aktualizacja próby wywołuje walidację.
5. Sesja przygotowuje kopię kroku do walidacji. Jeżeli kurs lub droga mają referencję do wcześniejszego formularza, podstawia zaakceptowaną odpowiedź użytkownika. `SolutionValidator` oblicza ocenę.
6. Interfejs prezentuje informację odpowiednią dla trybu. Samo utworzenie odcinka nie zapisuje jeszcze wyniku do historii zatwierdzonych kroków.
7. Akcja przejścia dalej prowadzi do sprawdzenia polityki i `AcceptCurrentStepResult`. Wynik użytkownika trafia do map i historii. Następnie sesja przechodzi do kolejnego kroku albo oznacza zadanie jako zakończone.

Podstawa: [akcja Course Line](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task_assistant_pi.cpp:3056), [SetCourseLineLeg](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/TaskSession.cpp:181), [walidacja kroku](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/TaskSession.cpp:313), [zatwierdzenie](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/TaskSession.cpp:1282).

```mermaid
sequenceDiagram
    actor U as Użytkownik
    participant P as TaskAssistantPlugin
    participant T as CourseLineTool
    participant S as TaskSession
    participant V as SolutionValidator
    U->>P: Uruchom Course Line
    P->>S: Pobierz zaakceptowany początek i sprawdź zależności
    S-->>P: Dane dostępne do wykonania kroku
    P->>T: Ustaw początek i rozpocznij próbę
    P->>S: Wyczyść poprzednią próbę odcinka
    U->>P: Zdarzenia myszy i zakończenie rysowania
    P->>T: Obsłuż zdarzenia
    T-->>P: Gotowy Leg
    P->>S: SetCourseLineLeg
    S->>S: Ustal kontekst walidacji
    S->>V: Oceń odcinek
    V-->>S: ValidationResult
    P->>S: Odczytaj stan do prezentacji
    P-->>U: Informacja zgodna z trybem ćwiczenia
    U->>P: Zatwierdź krok
    P->>S: GoToNextStep
    alt Polityka i warunki zatwierdzenia spełnione
        S->>S: Zapisz rzeczywisty wynik i ocenę
        S->>S: Następny krok albo zakończenie zadania
        P-->>U: Zaktualizuj panel i mapę
    else Zatwierdzenie niedopuszczalne
        P-->>U: Pozostań przy bieżącym kroku
    end
```

Diagram pomija powtarzane walidacje wykonywane przy odświeżaniu panelu i ponownym sprawdzaniu zatwierdzenia. Przedstawia odpowiedzialności i kolejność logiczną, a nie każde wywołanie funkcji.

## 6. Sformułowania wymagające szczególnej precyzji

| Unikać twierdzenia | Opis zgodny z kodem |
|---|---|
| „W Independent walidacja uruchamia się dopiero na końcu”. | Ocena powstaje również podczas pracy i jest zapisywana z wynikiem. Odroczone jest udostępnienie poprawności w zwykłym widoku użytkownika. Teacher/debug może ujawniać diagnostykę wcześniej. |
| „Zaakceptowany wynik jest poprawny”. | Guided wymaga dodatniej oceny. Independent pozwala zaakceptować wynik niepoprawny; pozostaje on niepoprawny w historii. |
| „Independent pozwala zawsze przejść dalej”. | `CanGoToNextStep` wymaga m.in. `hasResult`, a zatwierdzenie ma dodatkowe kontrole. Brak wymaganej odpowiedzi lub niewyznaczalne przecięcie namiarów może blokować dalszą pracę. `hasResult` nie jest samo w sobie uniwersalnym dowodem kompletności każdego pola. |
| „FullLeg oznacza narysowanie odcinka jednym kliknięciem”. | FullLeg wyłącza odrębne sprawdzanie kursu przed wyborem długości. Narzędzie nadal ma fazy wyboru kierunku i długości. Są to fazy interakcji, nie osobne etapy oceny. Oba odcinki demo Aurora używają FullLeg. |
| „Każdy błąd lokalny i globalny wpływa na ocenę”. | Dla odcinka ocena opiera się na kontrolach kierunku, drogi i ewentualnie początku. Lokalna zgodność końca i odchylenie globalne mają charakter diagnostyczny. Dla `BearingFix` lokalna odległość od przecięcia własnych namiarów jest kryterium oceny. |
| „Całe rozwiązanie referencyjne przechowuje TaskSolution”. | Pozycje i odcinki znajdują się w TaskSolution. Oczekiwane wartości formularzy oraz część kryteriów znajdują się w TaskStep. |
| „Każda zależność zawsze korzysta wyłącznie z wyników użytkownika”. | Referencje kursu i drogi wymagają zaakceptowanych odpowiedzi. Dla części dynamicznych obliczeń, np. deklinacji, kod preferuje zaakceptowaną pozycję, lecz przy jej braku dopuszcza pozycję referencyjną. |
| „Parser obsługuje wszystkie rodzaje kroków, więc wszystkie można wykonywać”. | Bieżąca sesja i walidator projektu obsługują pięć typów: PositionMarker, DeadReckoningLeg, CalculationForm, BearingLine, BearingFix. Enum i parser zawierają także inne nazwy. |
| „JSON Schema automatycznie waliduje każdy import w aplikacji”. | Bieżąca ścieżka importu używa kontroli zaimplementowanych w JsonTaskLoader i dodatkowo TaskDraftValidator. Obecność pliku schematu nie oznacza uruchamiania silnika JSON Schema podczas importu. |
| „Cały stan sesji jest zapisywany do JSON”. | Przejrzane mechanizmy zapisu dotyczą definicji zadania i szkicu kreatora. Historia wykonania i bieżąca próba są stanem sesji w pamięci. Nie należy deklarować trwałego zapisu i wznowienia sesji bez osobnego mechanizmu. |
| „OpenGL to niezależny silnik map wtyczki”. | Wtyczka korzysta z mapy i widoku OpenCPN. Sama rysuje treści zadania jako nakładkę. Narzędzia mają własny kod rysowania; nie wszystko przechodzi przez jeden wspólny renderer. |
| „Eksport PDF jest raportem wszystkich wyników ucznia”. | Potwierdzony eksport PDF zapisuje obraz przygotowanej mapy jako stronę. Nie należy z tego wywodzić istnienia kompletnego raportu ocen. |
| „WMM oblicza automatycznie każdą deklinację podczas ćwiczenia”. | Wywołanie modelu WMM występuje w edytorze danych deklinacji. Sesja korzysta z danych obszarowych zadania przez MagneticVariationResolver. |

Podstawa uzupełniająca: [kontrole odcinka](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/SolutionValidator.cpp:112), [kontrola pozycji z namiarów](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/SolutionValidator.cpp:554), [fallback pozycji](/Users/kamilpiskorz/Documents/magisterka/final_product/src/task/TaskSession.cpp:900), [wywołanie WMM w edytorze](/Users/kamilpiskorz/Documents/magisterka/final_product/src/taskcreator/pages/MagneticVariationEditor.cpp:1276), [wybór faz narzędzia](/Users/kamilpiskorz/Documents/magisterka/final_product/src/tool/CourseLineTool.cpp:1306).

Plik [src/docs/architecture.md](/Users/kamilpiskorz/Documents/magisterka/final_product/src/docs/architecture.md) zawiera opis wcześniejszego stanu projektu. Wymienia m.in. kreator, namiary i eksport PDF jako brakujące lub planowane, mimo że odpowiednie implementacje są już obecne. Nie powinien być samodzielną podstawą rozdziału bez aktualizacji i weryfikacji.

## 7. Decyzje projektowe — propozycje interpretacji do 4.14

Poniższe korzyści i koszty wynikają z analizy konstrukcji systemu. Nie stanowią dowodu, że właśnie takie były pierwotne motywacje autora, ani wyniku badania skuteczności dydaktycznej.

| Rozwiązanie obecne w kodzie | Korzyść, którą można uzasadnić | Koszt lub ograniczenie |
|---|---|---|
| Wtyczka OpenCPN | Wykorzystanie istniejącego środowiska mapowego i jego obsługi widoku. | Zależność od API gospodarza, jego zdarzeń, kontekstu renderowania i zachowania na platformach. |
| Oddzielna próba i wyniki zatwierdzone | Możliwość poprawiania bieżącej pracy przy zachowaniu danych potrzebnych następnym krokom. | Konieczność synchronizowania stanu narzędzia, próby w sesji i prezentacji. |
| Zależności wyników po ID | Jedna definicja może opisywać połączenia między pozycjami, obliczeniami i namiarami. | Potrzeba kontroli unikalności, kolejności producentów danych i brakujących referencji. |
| Wspólna ocena i osobna polityka progresji | Te same kryteria mogą służyć Guided i Independent. | Ochrona przed przedwczesnym ujawnieniem oceny obejmuje także interfejs i narzędzia, nie tylko sesję. |
| Osobny zapis szkicu kreatora | Można zachować niedokończoną pracę, a eksport zadania uzależnić od walidacji. | Dwie ścieżki zapisu/odczytu i potrzeba zachowania ich spójności. |
| Podgląd przez istniejącą sesję wykonania | Autor sprawdza zadanie przy użyciu tego samego mechanizmu wykonania. | Konieczne jest zachowanie szkicu i rozróżnienie kontekstu edycji od kontekstu rozwiązywania. |
| Centralna klasa integracyjna | Jawny punkt połączenia UI, sesji, narzędzi i OpenCPN. | Duża liczba odpowiedzialności utrudnia testowanie pełnej interakcji poza gospodarzem. |

## 8. Roboczy tekst otwierający 4.1 i 4.2

Poniższe akapity są propozycją redakcyjną opartą na analizie kodu. Wymagają dopasowania terminologii do wcześniejszych rozdziałów pracy. Odwołania do implementacji podano w tabelach powyżej; źródła dotyczące teorii architektury i dokumentacji technologii należy dobrać osobno, jeżeli zostaną wykorzystane w tekście pracy.

### 4.1 Architektura wysokiego poziomu — propozycja

Navigation Task Assistant zrealizowano jako wtyczkę aplikacji OpenCPN. Aplikacja gospodarza zapewnia środowisko mapowe, informacje o aktualnym widoku oraz mechanizmy przekazywania zdarzeń użytkownika. Wtyczka rozszerza to środowisko o definicję i przebieg ćwiczenia nawigacyjnego, narzędzia pracy na mapie, ocenę wykonanych czynności oraz przygotowanie własnych zadań. Granica pomiędzy tymi częściami przebiega zatem między udostępnianiem mapy i infrastruktury aplikacji a obsługą procesu wykonywania ćwiczenia.

Praca systemu jest sterowana zdarzeniami. Akcje interfejsu i zdarzenia mapy są obsługiwane przez główną klasę wtyczki, która przekazuje je do odpowiednich mechanizmów. Stan zadania utrzymuje sesja wykonania, natomiast narzędzia interaktywne przechowują stan bieżącej manipulacji na mapie. Wynik ukończonej czynności trafia do sesji, gdzie może zostać oceniony, a następnie zatwierdzony jako rezultat kroku. Aktualizacja interfejsu i nakładek mapowych odzwierciedla zmiany tego stanu.

W strukturze systemu wyodrębniono komponenty odpowiedzialne za model zadania i sesję, ocenę rozwiązania, obliczenia nawigacyjne, narzędzia interaktywne, reprezentację plikową, kreator oraz renderowanie. Podział ten opisuje główne odpowiedzialności funkcjonalne. Ich współpraca jest koordynowana przez klasę integrującą wtyczkę z OpenCPN. Istotną cechą modelu jest oddzielenie danych definiujących ćwiczenie od edytowalnej próby użytkownika i historii zatwierdzonych wyników.

### 4.2 Podział odpowiedzialności komponentów — propozycja

Klasa `TaskAssistantPlugin` stanowi punkt integracji z OpenCPN i koordynuje współpracę elementów wtyczki. Odpowiada za obsługę cyklu życia, kierowanie zdarzeń do narzędzi, powiązanie akcji panelu z operacjami sesji oraz wywołanie renderowania treści zadania. `TaskPanel` i okna pomocnicze prezentują dane oraz udostępniają działania użytkownika, przekazywane dalej za pomocą funkcji zwrotnych.

Za przebieg rozwiązywania odpowiada `TaskSession`. Sesja utrzymuje bieżący krok, aktualną próbę, zatwierdzone produkty wcześniejszych kroków i historię wykonania. Przygotowuje również kontekst oceny, rozwiązując referencje do danych zadania i odpowiedzi użytkownika. Sama kontrola wykonania jest realizowana przez funkcje `SolutionValidator`, natomiast decyzja o dopuszczeniu zatwierdzenia zależy od polityki sesji. Rozdzielenie tych odpowiedzialności pozwala zachować wspólne kryteria oceny dla trybów Guided Practice i Independent Practice, przy odmiennym sposobie prowadzenia użytkownika.

Narzędzia interaktywne odpowiadają za powstawanie i prezentację geometrii bieżącej próby. Po zakończeniu rysowania główna klasa wtyczki przekazuje ich rezultat do sesji. Narzędzie nie zarządza historią zadania ani przejściem między jego krokami. Obliczenia potrzebne do tworzenia i oceny geometrii wykonują klasy nawigacyjne. Odczyt i zapis definicji powierzono osobnym klasom obsługi JSON, a kreator utrzymuje edytowalny szkic, który przed eksportem lub podglądem podlega kontroli spójności.

## 9. Proponowany zestaw rysunków

| Rysunek | Miejsce | Co ma wyjaśniać |
|---|---|---|
| Granica OpenCPN–wtyczka i komponenty | 4.1–4.2 | Podział odpowiedzialności i główne zależności. Można wykorzystać pierwszy diagram z tego materiału. |
| Model zadania i stan wykonania | 4.3, z odwołaniem w 4.6–4.7 | Różnice między definicją, próbą a zatwierdzonym wynikiem. |
| Sekwencja wykonania i zatwierdzenia kroku | 4.5 | Rozdzielenie zakończenia rysowania od zatwierdzenia w sesji. |
| Przykład propagacji wyników | 4.9 | Pozycja użytkownika i odpowiedzi formularza prowadzą do kolejnego odcinka; wzorzec służy także diagnostyce globalnej. Wystarczy mały diagram danych. |
| Automat stanów narzędzia Course Line | 4.10 | Fazy Inactive, SelectingDirection, SelectingDistance, Finished oraz powrót do poprawiania. Odrębna adnotacja wyjaśnia politykę FullLeg. |

Nie ma potrzeby umieszczania rysunku w każdym podrozdziale. Ten sam diagram można przywołać w kilku miejscach, za każdym razem wyjaśniając inny aspekt modelu.

## 10. Materiał pomocniczy do późniejszej weryfikacji opisu

Wybrane istniejące testy dokumentują kontrakty, na które można powołać się podczas przygotowywania rozdziału o testach:

- [TaskSessionOutputConsistencyTest](/Users/kamilpiskorz/Documents/magisterka/final_product/tests/TaskSessionOutputConsistencyTest.cpp:504): akceptacja błędnego wyniku w Independent, propagacja pozycji użytkownika, referencyjny fallback i obliczenia zależne od pozycji.
- [TaskSessionBearingFlowTest](/Users/kamilpiskorz/Documents/magisterka/final_product/tests/TaskSessionBearingFlowTest.cpp:586): wykonanie kroków namiarowych, cofanie i ponowne wykonanie, powiązania z kolejnymi odcinkami.
- [DemoTaskTest](/Users/kamilpiskorz/Documents/magisterka/final_product/tests/DemoTaskTest.cpp:25): przekazywanie odpowiedzi obliczeniowych, polityka informacji o kursie, wykonanie demo w obu trybach oraz zgodność wersji wbudowanej z importowaną.
- [TaskDraftValidatorTest](/Users/kamilpiskorz/Documents/magisterka/final_product/tests/TaskDraftValidatorTest.cpp) i [TaskCreatorControllerTest](/Users/kamilpiskorz/Documents/magisterka/final_product/tests/TaskCreatorControllerTest.cpp): kontrakty walidacji i obsługi definicji przez kreator.

Istnienie testu nie dowodzi kompletności testowania. W szczególności testy sesji nie zastępują weryfikacji zdarzeń myszy, renderowania, HiDPI i zachowania okien wewnątrz OpenCPN. Również działanie mechanizmów programu nie stanowi samo w sobie dowodu skuteczności dydaktycznej.

Do redakcji rozdziału należy utrzymać trzy rozróżnienia: **fakt wynikający z kodu**, **interpretacja korzyści i kompromisów**, **ocena potwierdzona badaniem lub testem**. Przed oddaniem pracy warto ponownie sprawdzić zgodność tekstu ze stanem implementacji i przypisać dokumentację do konkretnej wersji projektu.
