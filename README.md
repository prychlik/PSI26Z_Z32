# PSI 26Z Zespół 32

## Zadanie 1B
Aby uruchomić serwer oraz klienta należy wejść do folderu `/zad1b` oraz uruchomić skrypt `run.sh`

```shell
cd zad1b
./run.sh
```

Docker compose uruchomi kontenery serwera i klienta, po zakończeniu działania jednego z nich, kontenery zostaną automatycznie zatrzymane.
Program kliencki na koniec swojego działania wypisuje podsumowanie.
Aby zmodyfikować rozmiar bufora programu klienta należy przekazać jego rozmiar jako 3 argument pola `command` w serwisie klienta w pliku `docker-compose.yml`. W przypadku braku podania tej wartości, program przyjmie domyślny rozmiar 10KB.

`docker-compose.yml`
```yaml
name: z32_zad1b

services:
  server:
    build: ./server
    image: z32_zad1b_server
    container_name: z32_zad1b_server
    command: ["5000"]
    networks:
      z32net:
        ipv4_address: 172.21.32.10

  client:
    build: ./client
    image: z32_zad1b_client
    container_name: z32_zad1b_client
    command: ["172.21.32.10", "5000", "100"]
    depends_on: [server]
    networks:
      z32net:
        ipv4_address: 172.21.32.11

networks:
  z32net:
    external: true
    name: z32_network

```

Aby zatrzymać kontenery można użyć skryptu `stop.sh` również z folderu `/zad1b`

```shell
./stop.sh
```

## Zadanie 2A
Aby uruchomić serwer oraz klienta należy wejść do folderu `/zad2a` oraz uruchomić skrypt `run.sh`

```shell
cd zad2a
./run.sh
```

Docker compose uruchomi kontenery serwera i klienta, po zakończeniu działania jednego z nich, kontenery zostaną automatycznie zatrzymane.

W naszym rozwiązaniu serwer został napisany w C, a klient w Pythonie, aby ułatwić analizę danych, które to według treści zadania mają być zbierane po stronie klienta. Klient wysyła datagramy i oczekuje odpowiedzi, na ich podstawie (lub ich braku) oblicza statystki i generuje wykresy. Serwer w C nasłuchuje na podanym porcie i weryfikuje poprawność otrzymanych datagramów, jeśli datagram jest prawidłowy odsyła do klienta odpowiedni komunikat. Weryfikacja datagramu odbywa się na podstawie porównania zadeklarowanego rozmiaru oraz faktycznej liczby odczytanych bajtów. Sprawozdanie znajduje się w folderze `/zad2a`.

Aby zatrzymać kontenery można użyć skryptu `stop.sh` również z folderu `/zad2a`

```shell
./stop.sh
```