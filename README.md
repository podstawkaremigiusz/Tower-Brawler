# Tower Brawler

Wieża bez windy, porwana wieś i krowa na dachu. Skaczesz po platformach dookoła obracającej się wieży, bijesz potwory i im wyżej wejdziesz, tym głupiej się robi.

![Menu gry](docs/screeny/01_menu.png)

Retro gra 2.5D na Windowsa, zrobiona w C++ w Unreal Engine 5.8. Gra jest po polsku.

## Jak to wygląda

| Wspinaczka | Czary |
| --- | --- |
| ![Wspinaczka po wieży](docs/gify/1_wspinaczka.gif) | ![Czarodziej w ogrodzie](docs/gify/2_czary.gif) |

| Smok Zenobiusz | Krowa Sołtysa |
| --- | --- |
| ![Walka ze smokiem](docs/gify/3_smok.gif) | ![Walka z krową](docs/gify/4_krowa_soltysa.gif) |

| Wieża | Deszcz gratów |
| --- | --- |
| ![Rozmowa o diecie bezglutenowej](docs/gify/5_dieta_bezglutenowa.gif) | ![Szybkie zdarzenie](docs/gify/6_deszcz_gratow.gif) |

| Wyścig ślimaków | Głaskanie kota |
| --- | --- |
| ![Hazard na ślimakach](docs/gify/7_wyscig_slimakow.gif) | ![Głaskanie kota](docs/gify/8_kot.gif) |

| Samouczek | Śmierć i co dalej |
| --- | --- |
| ![Samouczek](docs/gify/9_samouczek.gif) | ![Okno śmierci z wyborem](docs/screeny/14_okno_smierci.png) |

## Co jest w środku

- **Fabuła i tryb bez końca.** Fabuła ma 15 poziomów z przerywnikami, bossami i wyborem strony na końcu.
- **Samouczek do wyboru.** Pokaże sterowanie, awans, obóz, relacje i ratowanie uwięzionych. Możesz go też pominąć.
- **Śmierć z wyborem.** Wracasz do bezpiecznego punktu bez plecaka albo zaczynasz od nowa.
- **Bossowie z własnymi sztuczkami.** Samo klikanie nie wystarczy, każdego trzeba rozgryźć.
- **Klasy i wielkie drzewko** z ponad 400 punktami do wykupienia.
- **Broń, zbroje, kowal i legendarne przedmioty.** Można też walczyć znakiem STOP.
- **Uwięzieni ludzie do uratowania**, chociaż nie każdy, kto krzyczy „ratunku”, jest człowiekiem.
- **Hazardzista** z ruletką, blackjackiem, kubkami i ślimakami. Tylko za złoto z gry.
- **Cztery poziomy trudności**, od spacerku po szalony.

| | |
| --- | --- |
| ![Lochy](docs/screeny/02_lochy.png) | ![Wieża lawy](docs/screeny/03_wieza_lawy.png) |
| ![Król Szczurów](docs/screeny/05_krol_szczurow.png) | ![Drzewko umiejętności](docs/screeny/08_drzewko.png) |
| ![Ekwipunek](docs/screeny/09_ekwipunek.png) | ![Zbrojmistrz](docs/screeny/10_zbrojmistrz.png) |

## Sterowanie

| Klawisz | Co robi |
| --- | --- |
| A / D | ruch |
| W | skok (przytrzymaj, żeby skoczyć wyżej) |
| S | zejście przez platformę |
| Spacja | lina z hakiem |
| Lewy przycisk myszy | cios albo strzał, przytrzymaj na mocny atak |
| Prawy przycisk myszy | blok, w ostatniej chwili parowanie |
| 1–5, R | umiejętności |
| T | drzewko umiejętności |
| Shift | ślizg |
| E | rozmowa, sklep, drzwi, kot |
| Q | mikstura |
| G / V | granaty |
| I / J / C | ekwipunek, nowe umiejętności, klasa |
| Esc | pauza i ustawienia |

## Jak uruchomić

Potrzebne są Unreal Engine 5.8 i Visual Studio 2022 z obsługą gier w C++.

1. Kliknij **Code → Download ZIP** i wypakuj całość.
2. Uruchom `1_Kompiluj_i_otworz_edytor.bat`. Skompiluje kod i otworzy projekt w edytorze.
3. Kliknij **Play**.

Pozostałe skrypty:

- `2_Graj_bez_edytora.bat` uruchamia grę w osobnym oknie.
- `3_Zbuduj_gre_dla_znajomych.bat` robi samodzielną grę i ZIP w folderze `Gotowa_gra`.

Jeśli Unreal jest zainstalowany w innym miejscu, popraw ścieżkę `UE` na początku plików `.bat`.

Kod gry jest w `Source/TowerBrawler/Tower`, grafiki w `GameArt`, a dźwięki w `GameSounds`.


Gra została stworzona w celach hobbystycznych
---

Gra używa Unreal® Engine. Unreal® jest znakiem towarowym lub zastrzeżonym znakiem towarowym Epic Games, Inc. w USA i innych krajach. Unreal® Engine, Copyright 1998–2026, Epic Games, Inc. Wszelkie prawa zastrzeżone.
