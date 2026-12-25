// Tower Brawler – dane v14: strefy wieży, energetyki, towarzysze, poziomy trudności, zdarzenia, dialogi.
#include "TBData.h"

namespace TBData
{
	const FZoneDef Zones[ZoneCount] = {
		{ TEXT("STARA WIEŻA"), TEXT("Zwykłe mury. Na razie spokojnie."), { 22, 16, 56 }, { 126, 72, 140 }, { 255, 220, 150 } },
		{ TEXT("WIEŻA LAWY"), TEXT("Rozżarzone platformy parzą - nie stój na nich!"), { 40, 8, 14 }, { 214, 74, 30 }, { 255, 140, 50 } },
		{ TEXT("LODOWA WIEŻA"), TEXT("Ślisko! Hamuj wcześniej."), { 14, 34, 78 }, { 130, 190, 230 }, { 235, 248, 255 } },
		{ TEXT("GRZYBOWA WIEŻA"), TEXT("Czerwone grzyby wybijają cię w górę!"), { 18, 34, 48 }, { 96, 150, 110 }, { 140, 255, 170 } },
		{ TEXT("NEONOWA WIEŻA"), TEXT("Świecące platformy znikają i wracają. Patrz, kiedy migają."), { 14, 6, 40 }, { 150, 30, 140 }, { 90, 240, 255 } },
		{ TEXT("KOSMICZNA WIEŻA"), TEXT("Słaba grawitacja: skaczesz wyżej, spadasz wolniej."), { 3, 2, 14 }, { 50, 26, 96 }, { 220, 200, 255 } },
	};

	const FEnergyDef Energies[EnergyTypes] = {
		{ TEXT("Byczy Kop"), TEXT("icon_energy_0"), TEXT("+35% szybkości biegu i +8% siły skoku."), 35, 25.f, MoveSpeed, 35.f, JumpPower, 8.f, NoStat, 0.f, 255, 90, 80 },
		{ TEXT("Ryk Lwa"), TEXT("icon_energy_1"), TEXT("+45% obrażeń wręcz i na dystans."), 45, 25.f, MeleeDamage, 45.f, RangedDamage, 45.f, NoStat, 0.f, 255, 170, 50 },
		{ TEXT("Kofeinowy Kot"), TEXT("icon_energy_2"), TEXT("Leczy 3 HP na sekundę i daje +20 pancerza."), 45, 25.f, Regen, 3.f, Armor, 20.f, NoStat, 0.f, 90, 230, 120 },
		{ TEXT("Turbo Szczur"), TEXT("icon_energy_3"), TEXT("+50% szybkości ataku i +15% szans na krytyk."), 50, 25.f, AttackSpeed, 50.f, CritChance, 15.f, NoStat, 0.f, 130, 150, 255 },
		{ TEXT("CZARNA DZIURA"), TEXT("icon_energy_4"), TEXT("Szaleństwo w puszce: +60% obrażeń, +60% ataku i +40% biegu, ale tylko na 12 s."), 95, 12.f, MeleeDamage, 60.f, AttackSpeed, 60.f, MoveSpeed, 40.f, 235, 90, 255 },
	};

	const FCompanionDef Companions[CompanionTypes] = {
		{ TEXT("Wróżka Iskierka"), TEXT("Co kilka sekund leczy cię odrobiną magii."), 140, 5.f, 160, 255, 200 },
		{ TEXT("Gołąb Bombowiec"), TEXT("Zrzuca bomby na wrogów w pobliżu."), 160, 4.f, 200, 210, 235 },
		{ TEXT("Golem Kamyk"), TEXT("Co jakiś czas przyjmuje cios za ciebie."), 200, 14.f, 190, 200, 210 },
		{ TEXT("Duszek Grosik"), TEXT("Zwiększa zdobywane złoto i przyciąga łupy z daleka."), 150, 0.f, 255, 225, 120 },
		{ TEXT("Smoczek Popiołek"), TEXT("Pluje ogniem w najbliższego wroga."), 220, 2.4f, 140, 240, 110 },
		{ TEXT("Robot Śrubka"), TEXT("Razi wrogów prądem i odnawia ci manę."), 240, 3.4f, 130, 220, 255 },
	};

	const FDifficultyDef Difficulties[DifficultyCount] = {
		{ TEXT("SPACEREK"), TEXT("Mniej obrażeń, słabsi wrogowie, wolna mgła. Wynik x0,5."), 0.6f, 0.8f, 0.6f, 1.f, 0.5f, 0.8f, 90, 180, 100 },
		{ TEXT("NORMALNY"), TEXT("Tak, jak gra została pomyślana."), 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 90, 120, 210 },
		{ TEXT("TRUDNY"), TEXT("Wrogowie mocniejsi o jedną trzecią, za to +25% złota i XP. Wynik x1,5."), 1.35f, 1.3f, 1.25f, 1.25f, 1.5f, 1.3f, 220, 130, 50 },
		{ TEXT("SZALONY"), TEXT("Wszystko chce cię zabić, a zdarzenia lecą bez przerwy. +60% złota i XP. Wynik x2,5."), 1.7f, 1.6f, 1.5f, 1.6f, 2.5f, 2.f, 200, 40, 90 },
	};

	const FEventDef Events[EventCount] = {
		{ TEXT("DESZCZ METEORÓW"), TEXT("Patrz w górę! Odbij je ciosem albo tarczą."), 11.f, 20, 255, 120, 50 },
		{ TEXT("BRAK GRAWITACJI"), TEXT("Skacz, ile wlezie!"), 13.f, 8, 150, 200, 255 },
		{ TEXT("ZŁOTY DESZCZ"), TEXT("Łap monety!"), 11.f, 5, 255, 215, 70 },
		{ TEXT("DISCO"), TEXT("+25% biegu i +35% szybkości ataku. Tańcz!"), 14.f, 12, 255, 90, 220 },
		{ TEXT("DESZCZ KURCZAKÓW"), TEXT("Pieczone. Leczą. Nie pytaj."), 11.f, 5, 255, 180, 90 },
		{ TEXT("GIGANT"), TEXT("Jesteś wielki i bijesz dwa razy mocniej!"), 13.f, 15, 130, 255, 130 },
		{ TEXT("INWAZJA"), TEXT("Leci cała chmara. Za każdego podwójne doświadczenie!"), 14.f, 25, 230, 70, 90 },
	};

	const TCHAR* RelationNames[RelationCount] = { TEXT("Tajemniczy wędrowiec"), TEXT("Sprzedawca Bogdan"), TEXT("Czarodziej Alojzy"), TEXT("Hazardzista Lucek"), TEXT("Mistrz klas"),
		TEXT("Zbrojmistrz Helga"), TEXT("Płatnerz Zenon"), TEXT("Mistrz czarów Ildefons"), TEXT("Opiekunka Marysia") };

	const FDialog Dialogs[DialogCount] = {
		// ---------- sprzedawca
		{ 1, -100, 100, TEXT("Witaj! Powiedz szczerze: czy mój wąs dodaje mi powagi?"), {
			{ TEXT("Wyglądasz jak król handlu!"), TEXT("Wiedziałem! Dla ciebie zawsze znajdę lepszą cenę."), 18, FxNone, 0, -1, 0 },
			{ TEXT("Przypomina zdechłego szczura."), TEXT("...Ceny właśnie poszły w górę. Dla ciebie."), -22, FxNone, 0, 3, 8 },
			{ TEXT("Mój koń miał lepszy."), TEXT("Ha! Bezczelny. Masz tu miksturę, rozbawiłeś mnie."), 6, FxPotion, 1, -1, 0 } } },
		{ 1, -100, 100, TEXT("Lucek od ruletki jest mi winien pieniądze. Pożyczysz mi 40 złota, aż odda?"), {
			{ TEXT("Jasne, trzymaj. (-40 zł)"), TEXT("Prawdziwy przyjaciel! Nie zapomnę ci tego."), 30, FxGold, -40, -1, 0 },
			{ TEXT("Sam go nastraszę!"), TEXT("Odważnie. Lucek nie będzie zachwycony..."), 14, FxNone, 0, 3, -18 },
			{ TEXT("Nie jestem bankiem."), TEXT("No tak. Każdy sobie rzepkę skrobie."), -12, FxNone, 0, -1, 0 } } },
		{ 1, 35, 100, TEXT("Słuchaj, przyjacielu. Z ostatniej dostawy została mi jedna puszka. Bierz, na zdrowie!"), {
			{ TEXT("Jesteś wielki, Bogdan!"), TEXT("Tylko nie pij wszystkiego naraz. Serio."), 10, FxEnergy, 4, -1, 0 },
			{ TEXT("Wolałbym złoto."), TEXT("Ech, materialista. Masz, 60 złota."), -5, FxGold, 60, -1, 0 },
			{ TEXT("Zostaw dla dzieci."), TEXT("DLA DZIECI?! ...Masz dobre serce, ale słabe pomysły."), 4, FxXp, 60, 8, 5 } } },
		{ 1, -100, -25, TEXT("A, to ty. Czego? Nie dotykaj towaru, jak nie kupujesz."), {
			{ TEXT("Przepraszam za tamto. (-30 zł)"), TEXT("Hm. Pieniądz przeprasza najszczerzej. Zgoda."), 35, FxGold, -30, -1, 0 },
			{ TEXT("Uważaj, bo ci kram rozwalę."), TEXT("STRAŻ! ...Nie ma straży. Ale kamień mam!"), -20, FxHurt, 12, -1, 0 },
			{ TEXT("Spokojnie, tylko patrzę."), TEXT("Patrzenie też kosztuje. Ale niech ci będzie."), 5, FxNone, 0, -1, 0 } } },
		// ---------- czarodziej
		{ 2, -100, 100, TEXT("Moja różdżka zniknęła. Znowu. Widziałeś ją może?"), {
			{ TEXT("Masz ją za uchem."), TEXT("Na brodę Merlina! Bystry umysł. Naucz się czegoś ode mnie."), 18, FxXp, 90, -1, 0 },
			{ TEXT("Kot ją zjadł."), TEXT("MRUCZEK?! ...Kłamiesz. On jada tylko łososia."), -10, FxNone, 0, 8, -6 },
			{ TEXT("Magia to bajki dla dzieci."), TEXT("BAJKI?! *pstryk* Proszę, bajkowa błyskawica."), -20, FxHurt, 10, 7, -10 } } },
		{ 2, 30, 100, TEXT("Rzadko to mówię, ale widzę w tobie talent. Mogę ci coś pokazać."), {
			{ TEXT("Naucz mnie, mistrzu."), TEXT("Skup się... O! Czujesz? To był punkt umiejętności."), 5, FxSkillPoint, 1, -1, 0 },
			{ TEXT("Wolę coś do picia."), TEXT("Młodzież... Trzymaj miksturę."), 0, FxPotion, 1, -1, 0 },
			{ TEXT("Ulecz mnie lepiej."), TEXT("Praktycznie. Szanuję."), 3, FxHeal, 200, -1, 0 } } },
		{ 2, -100, 100, TEXT("Zagadka: co jest wyższe od tej wieży?"), {
			{ TEXT("Moje ambicje!"), TEXT("Ha! Dobra odpowiedź. Zła, ale dobra."), 12, FxXp, 60, -1, 0 },
			{ TEXT("Ceny u Bogdana."), TEXT("*chichocze przez trzy minuty* Powtórzę mu to!"), 16, FxNone, 0, 1, -8 },
			{ TEXT("Nie mam na to czasu."), TEXT("Czas ma ciebie. Przemyśl to, spadając."), -10, FxNone, 0, -1, 0 } } },
		// ---------- hazardzista
		{ 3, -100, 100, TEXT("Rzut monetą, kolego. Orzeł - daję ci 80 złota. Reszka - ty mi 40. Wchodzisz?"), {
			{ TEXT("Rzucaj!"), TEXT("...Orzeł! Niech mnie. Bierz i nie mów nikomu, że to działa."), 12, FxGold, 80, -1, 0 },
			{ TEXT("Pokaż najpierw obie strony."), TEXT("Eee... no dobra, miała dwie reszki. Cwany jesteś. Lubię cię."), 20, FxXp, 50, -1, 0 },
			{ TEXT("Hazard niszczy ludzi."), TEXT("Ludzie niszczą ludzi. Hazard tylko podaje karty."), -12, FxNone, 0, 8, 10 } } },
		{ 3, -100, 100, TEXT("Pssst. Bogdan rozcieńcza mikstury wodą. Pójdziesz ze mną go wydać?"), {
			{ TEXT("Bogdan to uczciwy gość."), TEXT("Naiwniak. Ale lojalny naiwniak."), -8, FxNone, 0, 1, 20 },
			{ TEXT("Wydajmy go!"), TEXT("Hehe. Masz tu działkę z tego interesu."), 18, FxGold, 50, 1, -25 },
			{ TEXT("Ile dasz za milczenie?"), TEXT("O, swój człowiek! Trzymaj."), 10, FxGold, 30, -1, 0 } } },
		{ 3, 30, 100, TEXT("Jesteś moim ulubionym klientem. Los coś ci dziś zostawił pod stołem."), {
			{ TEXT("Zajrzę."), TEXT("Tylko nie pytaj, czyje to było."), 5, FxItem, 1, -1, 0 },
			{ TEXT("Podejrzane. Oddaj właścicielowi."), TEXT("Właściciel spadł z 40. piętra. Ale szanuję zasady."), 0, FxXp, 120, 5, 10 },
			{ TEXT("Dzielimy na pół."), TEXT("Zawsze chciałem takiego wspólnika."), 14, FxGold, 70, -1, 0 } } },
		// ---------- mistrz klas
		{ 4, -100, 100, TEXT("Po co wspinasz się na tę wieżę, wojowniku?"), {
			{ TEXT("Dla chwały!"), TEXT("Chwała to dobry początek. Zły koniec, ale początek dobry."), 12, FxXp, 80, -1, 0 },
			{ TEXT("Dla złota."), TEXT("Szczerze. Masz, na zachętę."), 4, FxGold, 35, -1, 0 },
			{ TEXT("Zgubiłem się."), TEXT("...Najuczciwsza odpowiedź od stu lat."), 18, FxHeal, 60, -1, 0 } } },
		{ 4, 20, 100, TEXT("Twoja postawa jest coraz lepsza. Chcesz ostatnią lekcję na dziś?"), {
			{ TEXT("Tak, trenujmy!"), TEXT("Dobrze! Dobrze! Au! Wystarczy!"), 10, FxSkillPoint, 1, -1, 0 },
			{ TEXT("Odpocznijmy razem."), TEXT("Mądrość to także przerwa na herbatę."), 14, FxHeal, 200, -1, 0 },
			{ TEXT("Nie masz już czego mnie uczyć."), TEXT("*podcina ci nogi* Pokory, na przykład."), -14, FxHurt, 10, -1, 0 } } },
		// ---------- zbrojmistrz
		{ 5, -100, 100, TEXT("Trzymasz tę broń jak patelnię. Kto cię uczył?!"), {
			{ TEXT("Pokażesz, jak się to robi?"), TEXT("Nareszcie ktoś pyta! Patrz: stopa tu, łokieć tam."), 20, FxXp, 80, -1, 0 },
			{ TEXT("Patelnią też bym cię pokonał."), TEXT("HAHA! Podobasz mi się, świrze!"), 14, FxNone, 0, -1, 0 },
			{ TEXT("Pilnuj swojego młotka."), TEXT("Mój młotek właśnie pilnuje twoich palców."), -18, FxHurt, 8, -1, 0 } } },
		{ 5, -100, 100, TEXT("Zenon od zbroi twierdzi, że jego pancerz zatrzyma mój topór. Co ty na to?"), {
			{ TEXT("Topór wygra. Zawsze."), TEXT("Wiedziałam! Zniżka dla mądrych ludzi."), 22, FxNone, 0, 6, -14 },
			{ TEXT("Pancerz wytrzyma."), TEXT("Zdrajca. ZDRAJCA."), -16, FxNone, 0, 6, 22 },
			{ TEXT("Pobierzcie się w końcu."), TEXT("CO?! ...Czy on coś mówił? Nieważne. Idź już."), 10, FxGold, 25, 6, 10 } } },
		{ 5, 35, 100, TEXT("Wykułam coś i pomyślałam o tobie. Nie rób z tego wielkiej sprawy."), {
			{ TEXT("Jestem wzruszony."), TEXT("Mówiłam: bez wielkiej sprawy! *ociera oko*"), 10, FxItem, 1, -1, 0 },
			{ TEXT("Sprzedaj to i weź urlop."), TEXT("Urlop... co to jest urlop? Masz część zysku."), 6, FxGold, 80, -1, 0 },
			{ TEXT("Zenon robi ładniejsze."), TEXT("Wynocha. Zanim zacznę TESTOWAĆ."), -30, FxNone, 0, 6, 15 } } },
		// ---------- płatnerz
		{ 6, -100, 100, TEXT("Czy ta zbroja mnie pogrubia? Bądź szczery."), {
			{ TEXT("Wyglądasz groźnie i elegancko."), TEXT("Och! Od dziś jesteś moim modelem."), 20, FxNone, 0, -1, 0 },
			{ TEXT("Zbroja nie, za to pączki tak."), TEXT("...Auć. Ale w sumie prawda. Chcesz pączka?"), 2, FxHeal, 40, -1, 0 },
			{ TEXT("Helga wygląda w niej lepiej."), TEXT("Helga ją PRZYMIERZAŁA?! Przekaż jej... nie, nic."), 8, FxNone, 0, 5, 12 } } },
		{ 6, 25, 100, TEXT("Napisałem wiersz dla Helgi. Zaniesiesz jej? Boję się, że mnie zdzieli."), {
			{ TEXT("Zaniosę!"), TEXT("Bohater! Prawdziwy bohater! Masz na drogę."), 20, FxGold, 40, 5, 18 },
			{ TEXT("Przeczytam go wszystkim na głos."), TEXT("NIE! NIE STROFĘ O KOWADLE!"), -25, FxXp, 70, 5, -10 },
			{ TEXT("Powiedz jej sam. Dasz radę."), TEXT("Masz rację. Jutro. Może pojutrze."), 14, FxNone, 0, -1, 0 } } },
		{ 6, -100, -20, TEXT("Dla niemiłych klientów mam tylko dziurawe hełmy."), {
			{ TEXT("Przepraszam, poniosło mnie."), TEXT("No dobrze. Zbroja też czasem skrzypi."), 24, FxNone, 0, -1, 0 },
			{ TEXT("Dziura to wentylacja."), TEXT("Ha! Wentylacja! Zapisuję to na szyldzie."), 28, FxNone, 0, -1, 0 },
			{ TEXT("I tak przepłacam."), TEXT("Od teraz przepłacasz BARDZIEJ."), -16, FxNone, 0, -1, 0 } } },
		// ---------- mistrz czarów
		{ 7, -100, 100, TEXT("Ta księga gryzie. Potrzymasz ją chwilę?"), {
			{ TEXT("Dobra księga, dobra..."), TEXT("Polubiła cię! Ona nikogo nie lubi. Nawet mnie."), 20, FxXp, 70, 2, 5 },
			{ TEXT("Spalmy ją."), TEXT("Ona to SŁYSZAŁA. *chaps*"), -14, FxHurt, 9, -1, 0 },
			{ TEXT("Za opłatą."), TEXT("Rozsądnie. Ubezpieczenie nie obejmuje palców."), 3, FxGold, 30, -1, 0 } } },
		{ 7, 25, 100, TEXT("Opracowałem eliksir. Działa! Chyba. Królik przeżył. Chyba."), {
			{ TEXT("Wypiję."), TEXT("I jak? Zielenieją ci uszy, ale wyglądasz ZDROWO."), 16, FxHeal, 200, -1, 0 },
			{ TEXT("Daj, przyda się na później."), TEXT("Tylko nie wstrząsaj. Ani nie patrz na nią groźnie."), 6, FxEnergy, 2, -1, 0 },
			{ TEXT("Zostaw królika w spokoju!"), TEXT("To on MNIE zmusił do badań! Ale dobrze, dobrze."), -4, FxNone, 0, 8, 20 } } },
		{ 7, -100, 100, TEXT("Alojzy mówi, że moje czary to tanie sztuczki. Co powiesz?"), {
			{ TEXT("Twoje mają więcej iskier!"), TEXT("ISKRY to PODSTAWA! Wreszcie ktoś rozumie."), 20, FxNone, 0, 2, -10 },
			{ TEXT("Alojzy ma rację."), TEXT("Zamieniłbym cię w żabę, ale żab mam dość."), -18, FxNone, 0, 2, 16 },
			{ TEXT("Zróbcie pojedynek!"), TEXT("Pojedynek... z biletami... GENIALNE! Twoja działka."), 12, FxGold, 45, 2, 6 } } },
		// ---------- opiekunka schroniska
		{ 8, -100, 100, TEXT("Cześć! Zbieram na karmę. Zwierzaki jedzą więcej niż smoki."), {
			{ TEXT("Proszę, 35 złota. (-35 zł)"), TEXT("Dziękuję! Masz tu punkt sympatii od całej bandy."), 24, FxSympathy, 1, -1, 0 },
			{ TEXT("Mogę je pogłaskać?"), TEXT("Możesz? MUSISZ! Patrz, jak merda!"), 14, FxHeal, 50, -1, 0 },
			{ TEXT("Zwierzaki są bez sensu."), TEXT("*wszystkie zwierzaki patrzą na ciebie w ciszy*"), -30, FxNone, 0, -1, 0 } } },
		{ 8, 30, 100, TEXT("Rudek narysował twój portret. No... rozlał farbę. Ale to na pewno ty!"), {
			{ TEXT("Powieszę go nad łóżkiem!"), TEXT("On tak się cieszy! Weź to, znalazł w ogródku."), 14, FxItem, 1, -1, 0 },
			{ TEXT("Mam taki krzywy nos?"), TEXT("To nie nos, to ogon. Nieważne, sztuka!"), 8, FxXp, 90, -1, 0 },
			{ TEXT("Sprzedajmy to jako sztukę nowoczesną."), TEXT("Kupił to Zenon! Za 70 złota! Dzielimy się."), 10, FxGold, 45, 6, 6 } } },
		{ 8, -100, 100, TEXT("Czy to prawda, że syreny na wieży śpiewają ludziom, żeby spadali?"), {
			{ TEXT("Tak, ale mam refleks."), TEXT("Ćwicz palce: W, A, S, D. Tak mówiła babcia."), 10, FxXp, 60, -1, 0 },
			{ TEXT("Fałszują, da się wytrzymać."), TEXT("Haha! Tylko nie mów im tego w twarz."), 14, FxNone, 0, -1, 0 },
			{ TEXT("Może chcą się zaprzyjaźnić?"), TEXT("Masz dobre serce. Weź coś na wzmocnienie."), 16, FxPotion, 1, -1, 0 } } },
		// ---------- wędrowiec
		{ 0, -100, 100, TEXT("Widziałem, jak spadasz. W trzech różnych snach. Chcesz wiedzieć, co było w czwartym?"), {
			{ TEXT("Opowiedz."), TEXT("W czwartym to wieża spadała, a ty stałeś. Zapamiętaj to."), 16, FxXp, 100, -1, 0 },
			{ TEXT("Śnij o czymś innym."), TEXT("Sny same wybierają. Szkoda."), -10, FxNone, 0, -1, 0 },
			{ TEXT("Dołącz do mnie."), TEXT("Od dawna idę obok. Po prostu wolniej."), 20, FxHeal, 80, -1, 0 } } },
		{ 0, -100, 100, TEXT("Moja latarnia potrzebuje światła. Oddasz trochę swojego życia?"), {
			{ TEXT("Bierz, ile trzeba. (-20 HP)"), TEXT("Tak jasno nie świeciła od wieków. Nie zapomnę."), 34, FxHurt, 20, -1, 0 },
			{ TEXT("Mam lepszy pomysł: pochodnia."), TEXT("...Proste. Genialne. Zawstydzające."), 14, FxGold, 40, -1, 0 },
			{ TEXT("Nie ma mowy."), TEXT("Rozumiem. Ciemność też rozumie."), -14, FxNone, 0, -1, 0 } } },
		{ 0, 30, 100, TEXT("Zaufałeś mi. Teraz ja zaufam tobie. Wybierz jeden dar."), {
			{ TEXT("Mądrość."), TEXT("Niech prowadzi twoje stopy."), 5, FxSkillPoint, 1, -1, 0 },
			{ TEXT("Skarb."), TEXT("Ciężki. Uważaj przy skokach."), 5, FxItem, 1, -1, 0 },
			{ TEXT("Twoja przyjaźń wystarczy."), TEXT("*latarnia świeci tak mocno, że widać uśmiech pod kapturem*"), 30, FxXp, 200, -1, 0 } } },
		{ 2, -100, -20, TEXT("Niedowiarek wrócił. Czego dziś nie uznajesz? Grawitacji?"), {
			{ TEXT("Przepraszam. Magia istnieje."), TEXT("ISTNIEJE! Zapiszcie to! Wybaczam."), 32, FxNone, 0, 7, 5 },
			{ TEXT("Grawitacji najbardziej."), TEXT("Ha! No, z tym się akurat zgadzamy."), 18, FxNone, 0, -1, 0 },
			{ TEXT("Ciebie."), TEXT("*pstryk* A teraz?"), -12, FxHurt, 10, -1, 0 } } },
		{ 3, -100, -20, TEXT("Kabluś przyszedł. Karty zakryć, chłopaki."), {
			{ TEXT("Stawiam kolejkę. (-25 zł)"), TEXT("No i od razu inna rozmowa!"), 32, FxGold, -25, -1, 0 },
			{ TEXT("Zagrajmy o zgodę."), TEXT("Przegrałem. Celowo. Zgoda."), 24, FxNone, 0, -1, 0 },
			{ TEXT("Bogdan wszystko wie."), TEXT("To niech Bogdan ci pożycza na zakłady."), -14, FxNone, 0, 1, 8 } } },
	};
}
