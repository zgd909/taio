Podział zbioru na dwa podzbiory o równych sumach
Bartosz Jemielity, Patryk Kustra, Bartosz Łojek

PROGRAMY
  Exe\dokladny.exe        algorytm dokładny (przegląd wszystkich podziałów), dla n <= 64
  Exe\aproksymacyjny.exe  algorytm aproksymacyjny (FPTAS z przycinaniem list)
Oba działają w czystym Windows (x64), nie wymagają żadnych bibliotek.

KOMPILACJA (Visual Studio 2022 lub nowsze, pakiet "Programowanie aplikacji klasycznych w C++")
  Sposób 1: uruchomić Source\build.bat (sam znajduje kompilator MSVC).
  Sposób 2: otworzyć Source\Podzial.sln, wybrać konfigurację Release x64, Kompiluj > Kompiluj rozwiązanie.
            W Visual Studio nowszym niż 2022 przy pierwszym otwarciu zaakceptować
            proponowaną aktualizację projektów (zmianę zestawu narzędzi).
  W obu przypadkach pliki wykonywalne trafiają do folderu Exe.

URUCHOMIENIE (z konsoli, cmd lub PowerShell)
  dokladny.exe <plik_wejsciowy> <k>
  aproksymacyjny.exe <plik_wejsciowy> <k> [eps]

  plik_wejsciowy  plik tekstowy: w pierwszym wierszu liczba zbiorów,
                  w każdym kolejnym wierszu jeden zbiór, liczby naturalne
                  (dowolnie duże) rozdzielone spacją
  k               liczba podzbiorów, ta wersja obsługuje tylko k = 2
  eps             dokładność aproksymacji z przedziału (0, 1], domyślnie 0.01;
                  mniejsze eps daje lepszy wynik kosztem dłuższego czasu

  Przykład:
    cd Exe
    aproksymacyjny.exe ..\Examples\TAiO_example_1.txt 2
    aproksymacyjny.exe ..\Examples\TAiO_example_1.txt 2 0.001
    dokladny.exe ..\Examples\TAiO_example_1.txt 2

WYNIKI
  Plik wynikowy powstaje w tym samym folderze co plik wejściowy, przez
  zamianę końcówki ".txt" na "_output.txt" (TAiO_example_1.txt daje
  TAiO_example_1_output.txt). Oba programy zapisują do tego samego pliku,
  więc uruchomienie drugiego nadpisuje wynik pierwszego.
  Na konsolę dla każdego zbioru wypisywane jest TAK lub NIE (czy znaleziono
  podział o równych sumach), różnica sum i czas obliczeń.
  TAK z programu aproksymacyjnego jest zawsze prawdziwe. NIE oznacza, że nie
  znalazł równego podziału, który jednak może istnieć (szczegóły w raporcie).

DOKUMENTACJA (folder Doc)
  raport.pdf             sprawozdanie
  Ibarra_Kim_1975.pdf    praca, na której opiera się algorytm aproksymacyjny

PRZYKŁADY (folder Examples)
  TAiO_example_1.txt, TAiO_example_2.txt, TAiOlab.txt  przykłady od prowadzącego
  TAiOlab_wzor_k5.txt          wzór formatu wyniku od prowadzącego (dla k = 5)
  przyklad_tak.txt             zbiory, które da się podzielić
  przyklad_nie.txt             zbiory, których nie da się podzielić
  przyklad_brzegowe.txt        jeden element, zera, zera wiodące, granice 10^9
  przyklad_duze_liczby.txt     liczby 40-cyfrowe (podział istnieje)
  przyklad_losowy_n20.txt      losowe zbiory po 20 elementów
  Pliki *_output.txt to wyniki programu aproksymacyjnego (eps = 0.01).
