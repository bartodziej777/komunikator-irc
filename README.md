# Dokumentacja projektu zaliczeniowego SK2

1. Temat zadania.

**Komunikator internetowy typu IRC.** Wykonany w architekturze klient - serwer w języku C++ z wykorzystaniem protokołu komunikacyjnego TCP. System składa się z wielowątkowego serwera obsługującego kanały tematyczne oraz graficznego klienta umożliwiającego interakcję między użytkownikami w czasie rzeczywistym.

2\.  Opis protokołu komunikacyjnego.

Komunikator wykorzystuje autorski protokół tekstowy działający w warstwie aplikacji, oparty na protokole transportowym **TCP/IP**. Dane przesyłane są w formie ciągów znaków kodowanych w UTF-8/ASCII.

Nawiązywanie połączenia:

1. **Inicjacja:** Klient nawiązuje połączenie TCP z serwerem na porcie 8888 (domyślnie).
2. **Zapytanie:** Serwer wysyła prompt: `Enter your nickname: `.
3. **Odpowiedź:** Klient przesyła ciąg znaków (nick) zakończony znakiem nowej linii.
4. **Akceptacja:** Serwer przypisuje klienta do kanału `general`, dodaje go do tablicy aktywnych użytkowników i wysyła wiadomość powitalną wraz z listą dostępnych komend. Równocześnie do innych użytkowników kanału wysyłany jest komunikat o dołączeniu nowej osoby.

Serwer przetwarza przesyłane dane tekstowe w zależności od ich prefiksu:

- **Wiadomości publiczne:** Każdy tekst niebędący komendą jest formatowany przez serwer. Serwer dodaje znacznik czasu oraz identyfikator nadawcy i odsyła go do wszystkich użytkowników na tym samym kanale (z wyłączeniem nadawcy). Format: `[HH:MM:SS] Nick: Treść wiadomości`.
- **Wiadomości prywatne:** Dostarczane bezpośrednio do adresata z prefiksem informacyjnym. Format: `[PRIVATE from Nick] Treść wiadomości`.

1. Opis implementacji. 

Serwer (server.cpp) - aplikacja konsolowa napisana w C++ (z wykorzystaniem API POSIX i wątków `pthread`).

- **Wielowątkowość:** Model "One thread per client". Funkcja `handle_client` działa w osobnym wątku dla każdego połączenia, co umożliwia równoległą obsługę wielu użytkowników.
- **Synchronizacja i Bezpieczeństwo:** Dostęp do globalnej tablicy klientów jest chroniony muteksem (`pthread_mutex_t`). Wprowadzono poprawne zarządzanie pamięcią (`new`/`delete`) oraz bezpieczne funkcje formatowania tekstu (`snprintf`), eliminując ryzyko przepełnienia bufora.

Klient - został zrealizowany w języku C++ przy użyciu frameworka Qt ułatwiającego tworzenie graficznego interfejsu użytkownika.

- **Architektura:** Wykorzystano mechanizm sygnałów i slotów (Signals & Slots) do asynchronicznej obsługi zdarzeń sieciowych, co zapobiega „zamrażaniu” interfejsu graficznego.
- **Logika:** Klasa `Client` automatycznie wykrywa zapytanie o nick i odpowiada na nie, ukrywając ten proces przed użytkownikiem GUI.
- **Interfejs:** Aplikacja posiada dwa główne widoki: okno logowania (`MainWindow`) oraz okno czatu (`ChatWindow`), które są przełączane w zależności od stanu połączenia.

Krótki opis plików źródłowych.

Serwer:

- `server.cpp`: Główny plik serwera. Zawiera:
  - Definicję struktury `client_t` (gniazdo, nick, kanał, adres IP).
  - Funkcję `main`: inicjalizacja gniazda, pętla akceptująca połączenia.
  - Funkcję `handle_client`: główna pętla wątku klienta, odbierająca i parsująca komunikaty.
  - Funkcje pomocnicze: `send_message_to_channel` (broadcast), `send_private_message` (unicast), `list_users`, `trim_newline`.

Pliki klienta:

- `main.cpp`: Punkt wejścia aplikacji Qt, uruchamia pętlę zdarzeń.
- `client.h / client.cpp`: Warstwa logiczna sieci. Opakowuje `QTcpSocket`, obsługuje wysyłanie danych oraz odbieranie i buforowanie przychodzących komunikatów. Emituje sygnały `connected`, `messageReceived`, `connectionError`.
- `mainwindow.h / mainwindow.cpp`: Logika okna startowego. Pobiera parametry połączenia (IP, port, nick) i inicjuje sesję.
- `chatwindow.h / chatwindow.cpp`: Logika okna rozmowy. Odpowiada za wyświetlanie sformatowanego tekstu (HTML/Rich Text) w `QTextBrowser` oraz obsługę paska wprowadzania wiadomości.
- `CMakeLists.txt`: Skrypt budujący projekt, konfigurujący zależności od modułów `Qt::Widgets` i `Qt::Network`.

  
4. Sposób kompilacji, uruchamiania i obsługi projektu

a) kompilacja i uruchomienie 

Serwer jest kompilowany przy użyciu kompilatora gcc i narzędzia makefile.

```
g++ server.cpp -o server -Wall -pthread
```

Uruchomienie serwera: 

```
./server <port(domyślnie 8888)>
```

Kompilacja klienta odbywa się za pomocą narzędzia Qt Creator

Uruchomienie klienta

```
./irc_client
```

b) obsługa projektu 

Po uruchomieniu pliku wykonywalnego klienta pokazuje się okno programu z polami nazwa użytkownika, adresu oraz portu serwera, które trzeba odpowiedni uzupełnić i nacisnąć przycisk w celu nawiązania połączenia. Dalsza obsługa komunikacji odbywa się za pomocą poleceń tekstowych.

Serwer rozpoznaje polecenia rozpoczynające się od znaku `/`:

- `/join <kanał>` – zmiana bieżącego kanału (lub utworzenie nowego, jeśli nie istnieje).
- `/msg <nick> <treść>` – wysłanie wiadomości prywatnej.
- `/list` – wyświetlenie listy wszystkich zalogowanych użytkowników wraz z ich kanałami.
- `/channels` – wyświetlenie listy aktywnych kanałów tematycznych.
- `/help` – wyświetlenie listy dostępnych komend.
- `/quit` – zakończenie sesji i rozłączenie.

### 
