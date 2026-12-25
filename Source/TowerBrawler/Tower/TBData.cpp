// Tower Brawler – dane gry.
#include "TBData.h"

namespace TBData
{
	const FWeaponDef Weapons[WeaponCount] = {
		// Nazwa, ikona, opis, cena, wręcz, obrażenia, odnowienie, zasięg, łuk, prędkość, grawitacja, przebicie, wybuch, pocisk
		{ TEXT("Pięści"), TEXT("icon_fists"), TEXT("Szybkie ciosy z bliska. Celujesz myszką."),
			0, true, 10.f, 0.32f, 130.f, 100.f, 0.f, 0.f, 0, 0.f, 0 },
		{ TEXT("Topór"), TEXT("icon_axe"), TEXT("Wolny, ale tnie szerokim łukiem kilku wrogów naraz."),
			60, true, 24.f, 0.6f, 175.f, 140.f, 0.f, 0.f, 0, 0.f, 0 },
		{ TEXT("Łuk"), TEXT("icon_bow"), TEXT("Strzały lecą łukiem tam, gdzie celujesz."),
			75, false, 13.f, 0.45f, 0.f, 0.f, 1150.f, 900.f, 1, 0.f, 0 },
		{ TEXT("Różdżka ognia"), TEXT("icon_wand"), TEXT("Kule ognia wybuchają i ranią wszystkich wokół."),
			130, false, 16.f, 0.7f, 0.f, 0.f, 720.f, 0.f, 1, 120.f, 2 },
		{ TEXT("Kusza"), TEXT("icon_crossbow"), TEXT("Potężne bełty przebijają trzech wrogów."),
			170, false, 34.f, 1.0f, 0.f, 0.f, 1600.f, 250.f, 3, 0.f, 1 },
	};

	const TCHAR* WeaponHowTo[WeaponCount] = {
		TEXT("Klik LPM = cios. Przytrzymaj LPM = mocny cios. Ciosem odbijasz pociski wrogów."),
		TEXT("Klik LPM = szerokie cięcie. Przytrzymaj = potężne cięcie dookoła. Gałąź Topora: atak Wir (F)."),
		TEXT("Celuj kursorem, strzały opadają łukiem - mierz trochę wyżej. Przytrzymaj = przebijająca strzała."),
		TEXT("Kula wybucha przy pierwszym wrogu. Przytrzymaj = ogromna kula. Gałąź Różdżki: Meteor (F)."),
		TEXT("Wolna, ale bełt leci prawie prosto i przebija kilku wrogów. Przytrzymaj = bełt przebija wszystko."),
	};

	const FStatDef Stats[StatCount] = {
		{ TEXT("Maks. zdrowie"), TEXT(" maks. HP"), 15.f },
		{ TEXT("Pancerz"), TEXT("% pancerza"), 4.f },
		{ TEXT("Obrażenia wręcz"), TEXT("% obrażeń wręcz"), 8.f },
		{ TEXT("Obrażenia dystansowe"), TEXT("% obrażeń dystansowych"), 8.f },
		{ TEXT("Szansa na krytyk"), TEXT("% szansy na krytyk"), 3.f },
		{ TEXT("Siła krytyka"), TEXT("% siły krytyka"), 20.f },
		{ TEXT("Szybkość ataku"), TEXT("% szybkości ataku"), 6.f },
		{ TEXT("Szybkość biegu"), TEXT("% szybkości biegu"), 4.f },
		{ TEXT("Siła skoku"), TEXT("% siły skoku"), 3.f },
		{ TEXT("Odnowienie uniku"), TEXT("% szybsze odnowienie uniku"), 8.f },
		{ TEXT("Regeneracja"), TEXT(" HP na sekundę"), 0.4f },
		{ TEXT("Kradzież życia"), TEXT("% kradzieży życia"), 2.f },
		{ TEXT("Złoto"), TEXT("% złota z wrogów"), 10.f },
		{ TEXT("Doświadczenie"), TEXT("% doświadczenia"), 10.f },
		{ TEXT("Siła mikstur"), TEXT("% leczenia z mikstur"), 15.f },
		{ TEXT("Ładowanie ataku"), TEXT("% szybsze ładowanie ataku"), 15.f },
		{ TEXT("Promień wybuchów"), TEXT("% promienia wybuchów"), 12.f },
		{ TEXT("Przebicie"), TEXT(" przebicia pocisków"), 1.f },
		{ TEXT("Odrzut"), TEXT("% odrzutu"), 15.f },
		{ TEXT("Odporność na mgłę"), TEXT("% odporności na mgłę"), 12.f },
		{ TEXT("Odnowienie ataku specjalnego"), TEXT("% szybsze odnowienie ataku F"), 8.f },
		{ TEXT("Zasięg zbierania"), TEXT("% zasięgu zbierania łupów"), 40.f },
		{ TEXT("Szybki atak"), TEXT("% obrażeń szybkich ataków"), 8.f },
		{ TEXT("Mocny atak"), TEXT("% obrażeń mocnych ataków"), 12.f },
		{ TEXT("Mana"), TEXT(" maks. many"), 15.f },
		{ TEXT("Odnowa many"), TEXT(" many na sekundę"), 0.8f },
		{ TEXT("Moc umiejętności"), TEXT("% mocy umiejętności"), 10.f },
		{ TEXT("Pośpiech"), TEXT("% szybsze odnowienie umiejętności"), 5.f },
		{ TEXT("Łamanie gardy"), TEXT("% łamania gardy bossów"), 10.f },
		{ TEXT("Jad i krew"), TEXT("% obrażeń z trucizny, krwi i ognia"), 14.f },
		{ TEXT("Pogromca bossów"), TEXT("% obrażeń bossom"), 6.f },
		{ TEXT("Lina"), TEXT(" dodatkowe użycie liny"), 1.f },
		{ TEXT("Więź"), TEXT("% siły towarzyszy"), 15.f },
		{ TEXT("Trwałość"), TEXT("% dłuższe działanie umiejętności"), 10.f },
	};

	const TCHAR* FlagNames[FlagCount] = {
		TEXT("Podwójny skok (skok w powietrzu)"), TEXT("Wielostrzał: 3 pociski naraz"), TEXT("Drugie życie raz na punkt kontrolny"),
		TEXT("Trafienia czasem przywołują piorun"), TEXT("Feniks: przy niskim HP wybuch ognia i leczenie"), TEXT("+2 miejsca w sakiewce na mikstury"),
		TEXT("Dwa uniki w powietrzu"), TEXT("Kolce: wrogowie, którzy cię dotkną, obrywają"), TEXT("Ciosy pięściami leczą"),
		TEXT("Egzekucja: wrogowie poniżej 15% HP giną od razu"), TEXT("Fala uderzeniowa: dalszy zasięg i odrzut ciosów"),
		TEXT("Berserker: im mniej HP, tym większe obrażenia"), TEXT("Szczęściarz: ruletka wypłaca +25%"),
		TEXT("Bełt burzy przeskakuje na kolejnych wrogów"), TEXT("Ulepszony atak specjalny"),
		TEXT("Seria: co trzeci szybki atak z rzędu jest podwójny"), TEXT("Mistrz ślizgu: dłuższy ślizg zrzuca każdego wroga"),
		TEXT("Mocne ataki zawsze trafiają krytycznie"), TEXT("W pełni naładowany atak wypuszcza falę mocy"),
		TEXT("Cios w plecy: +60% obrażeń"), TEXT("Zablokowany cios rani napastnika"), TEXT("Zabicie wroga oddaje 8 many"),
		TEXT("Pociski z daleka zawsze trafiają krytycznie"), TEXT("Pokonani wrogowie wybuchają"), TEXT("Poniżej 30% życia: +40% obrażeń"),
	};

	const FItemDef Items[ItemCount] = {
		{ TEXT("Mikstura"), TEXT("icon_potion"), TEXT("Do sakiewki. Leczy 50 HP."), 20, 0, 0 },
		{ TEXT("Serce"), TEXT("icon_heart"), TEXT("+20 do maksymalnego HP."), 50, 25, 10 },
		{ TEXT("Osełka"), TEXT("icon_sharpen"), TEXT("+15% obrażeń wszystkich broni."), 45, 30, 10 },
		{ TEXT("Kowal"), TEXT("icon_armor"), TEXT("Otrzymujesz o 6% mniej obrażeń."), 55, 35, 5 },
		{ TEXT("Granat"), TEXT("icon_grenade"), TEXT("Wybucha i rani wszystkich wokół."), 25, 0, 0 },
		{ TEXT("Granat lodowy"), TEXT("icon_icegrenade"), TEXT("Zamraża wrogów na 2,5 s."), 35, 0, 0 },
		{ TEXT("Pas na granaty"), TEXT("icon_grenadebelt"), TEXT("Uniesiesz +2 granaty i +1 lodowy."), 60, 40, 3 },
		{ TEXT("Pas na mikstury"), TEXT("icon_potionbelt"), TEXT("+1 miejsce w sakiewce na mikstury."), 70, 50, 3 },
		{ TEXT("Kryształ many"), TEXT("icon_manacrystal"), TEXT("+15 maksymalnej many."), 60, 35, 5 },
		{ TEXT("Księga mocy"), TEXT("icon_spelltome"), TEXT("+10% mocy wszystkich czarów."), 80, 50, 5 },
		{ TEXT("Kamień runiczny"), TEXT("icon_runestone"), TEXT("+1,5 many na sekundę."), 70, 45, 4 },
	};

	const TCHAR* ItemHowTo[ItemCount] = {
		TEXT("Trafia do sakiewki (3 miejsca, z Alchemikiem 5). Wciśnij Q, żeby wypić - przez chwilę stoisz w miejscu!"),
		TEXT("Działa od razu i na stałe. Do 10 razy, każde kolejne droższe."),
		TEXT("Działa na każdą broń, także pięści i ataki specjalne. Do 10 razy."),
		TEXT("Każdy poziom to 6% mniej obrażeń, łączy się z pancerzem z ekwipunku. Do 5 razy."),
		TEXT("Klawisz G: rzut w stronę kursora. Odbija się od platform i wybucha po chwili albo przy wrogu. Maks. 5 sztuk."),
		TEXT("Klawisz V: rzut w stronę kursora. Zamrożeni wrogowie nic nie robią i obrywają mocniej. Maks. 3 sztuki."),
		TEXT("Działa samo - więcej granatów G i V w zapasie."),
		TEXT("Działa samo - kupujesz i nosisz więcej mikstur (Q)."),
		TEXT("Działa samo - większy niebieski pasek many."),
		TEXT("Działa samo na każdą umiejętność."),
		TEXT("Działa samo - mana szybciej się odnawia."),
	};

#define NS NoStat
	const FSkillDef Skills[SkillCount] = {
		// ------------------------------------------------ 0: WALKA
		{ TEXT("Trening walki"), TEXT("icon_power"), TEXT("+10% obrażeń wręcz."), TEXT("Działa samo przy każdym ciosie pięściami i toporem."), 1, -1, -1, 0, 1, 0, MeleeDamage, 10.f, NS, 0.f, 0 },
		{ TEXT("Mocne ciosy"), TEXT("icon_fists"), TEXT("+15% obrażeń wręcz."), TEXT("Działa samo. Łączy się z mocnym (przytrzymanym) ciosem."), 1, 0, -1, 0, 0, 1, MeleeDamage, 15.f, NS, 0.f, 0 },
		{ TEXT("Precyzja"), TEXT("icon_crit"), TEXT("+6% szansy na trafienie krytyczne."), TEXT("Krytyk zadaje podwójne obrażenia i pokazuje żółtą liczbę."), 1, 0, -1, 0, 2, 1, CritChance, 6.f, NS, 0.f, 0 },
		{ TEXT("Fala uderzeniowa"), TEXT("icon_wave"), TEXT("Ciosy wręcz sięgają o 30% dalej i mocno odrzucają."), TEXT("Spychaj wrogów z platform - spadają i giną."), 1, 1, -1, 0, 0, 2, Knockback, 40.f, NS, 0.f, FlagShockwave },
		{ TEXT("Zabójcze trafienia"), TEXT("icon_skull"), TEXT("+50% siły krytyka."), TEXT("Krytyki bolą jeszcze mocniej. Najlepsze z Precyzją."), 2, 2, -1, 0, 2, 2, CritDamage, 50.f, NS, 0.f, 0 },
		{ TEXT("Berserker"), TEXT("icon_rage"), TEXT("Im mniej HP, tym więcej obrażeń (do +60%)."), TEXT("Działa samo. Przy połowie zdrowia masz +30%. Ryzykuj!"), 2, 3, -1, 0, 0, 3, NS, 0.f, NS, 0.f, FlagBerserker },
		{ TEXT("Egzekucja"), TEXT("icon_skull"), TEXT("Wrogowie poniżej 15% HP giną od jednego trafienia."), TEXT("Działa samo na zwykłych wrogach (nie na bossach)."), 2, 4, -1, 0, 2, 3, NS, 0.f, NS, 0.f, FlagExecute },
		{ TEXT("Mistrz walki"), TEXT("icon_star"), TEXT("+20% obrażeń wręcz i +5% krytyka."), TEXT("Zwieńczenie drzewka Walki. Wymaga Berserkera albo Egzekucji."), 3, 5, 6, 0, 1, 4, MeleeDamage, 20.f, CritChance, 5.f, 0 },
		// ------------------------------------------------ 1: ZRĘCZNOŚĆ
		{ TEXT("Lekki krok"), TEXT("icon_boots"), TEXT("+6% szybkości biegu."), TEXT("Działa samo. Szybszy bieg = wyższe skoki z rozbiegu."), 1, -1, -1, 1, 1, 0, MoveSpeed, 6.f, NS, 0.f, 0 },
		{ TEXT("Szybkie ręce"), TEXT("icon_speed"), TEXT("+15% szybkości ataku."), TEXT("Działa na wszystkie bronie i ładowanie mocnego ataku."), 1, 8, -1, 1, 0, 1, AttackSpeed, 15.f, ChargeSpeed, 10.f, 0 },
		{ TEXT("Sprężyste nogi"), TEXT("icon_doublejump"), TEXT("+8% siły skoku."), TEXT("Wyższe skoki - także ładowane (przytrzymaj skok stojąc)."), 1, 8, -1, 1, 2, 1, JumpPower, 8.f, NS, 0.f, 0 },
		{ TEXT("Wielostrzał"), TEXT("icon_multishot"), TEXT("Łuk, różdżka i kusza strzelają 3 pociskami."), TEXT("Działa samo przy broniach dystansowych. Pociski lecą wachlarzem."), 2, 9, -1, 1, 0, 2, NS, 0.f, NS, 0.f, FlagMultishot },
		{ TEXT("Podwójny skok"), TEXT("icon_doublejump"), TEXT("Drugi skok w powietrzu."), TEXT("Wciśnij skok drugi raz w locie. Ratuje przed upadkiem."), 2, 10, -1, 1, 2, 2, NS, 0.f, NS, 0.f, FlagDoubleJump },
		{ TEXT("Sokole oko"), TEXT("icon_bow"), TEXT("+25% obrażeń dystansowych i +1 przebicia."), TEXT("Działa samo. Pociski przelatują przez kolejnego wroga."), 2, 11, -1, 1, 0, 3, RangedDamage, 25.f, Pierce, 1.f, 0 },
		{ TEXT("Akrobata"), TEXT("icon_wind"), TEXT("Dwa uniki w powietrzu, unik odnawia się o 25% szybciej."), TEXT("Unik: PPM albo Shift. W locie możesz go użyć dwa razy."), 2, 12, -1, 1, 2, 3, DashCooldown, 25.f, NS, 0.f, FlagAirDashTwice },
		{ TEXT("Cień"), TEXT("icon_star"), TEXT("+40% szybkości ładowania i +10% szybkości ataku."), TEXT("Zwieńczenie Zręczności. Mocne ataki prawie od razu."), 3, 13, 14, 1, 1, 4, ChargeSpeed, 40.f, AttackSpeed, 10.f, 0 },
		// ------------------------------------------------ 2: PRZETRWANIE
		{ TEXT("Twarda skóra"), TEXT("icon_toughskin"), TEXT("+30 maksymalnego HP."), TEXT("Działa od razu."), 1, -1, -1, 2, 1, 0, MaxHealth, 30.f, NS, 0.f, 0 },
		{ TEXT("Regeneracja"), TEXT("icon_regen"), TEXT("+1,5 HP na sekundę."), TEXT("Działa samo, także w walce."), 1, 16, -1, 2, 0, 1, Regen, 1.5f, NS, 0.f, 0 },
		{ TEXT("Gruba skóra"), TEXT("icon_armor"), TEXT("+10% pancerza."), TEXT("Każde trafienie zabiera mniej HP. Łączy się z ekwipunkiem."), 1, 16, -1, 2, 2, 1, Armor, 10.f, NS, 0.f, 0 },
		{ TEXT("Wampiryzm"), TEXT("icon_vampire"), TEXT("5% zadanych obrażeń wraca jako HP."), TEXT("Działa samo przy każdym trafieniu."), 2, 17, -1, 2, 0, 2, LifeSteal, 5.f, NS, 0.f, 0 },
		{ TEXT("Kolce"), TEXT("icon_thorns"), TEXT("Wrogowie, którzy cię dotkną, dostają podwójne obrażenia."), TEXT("Działa samo przy zderzeniu z wrogiem."), 2, 18, -1, 2, 2, 2, Armor, 5.f, NS, 0.f, FlagThorns },
		{ TEXT("Alchemik"), TEXT("icon_potion"), TEXT("Mikstury leczą o 50% mocniej, +2 miejsca w sakiewce."), TEXT("Pij mikstury klawiszem Q."), 2, 19, -1, 2, 0, 3, PotionPower, 50.f, NS, 0.f, FlagExtraPotion },
		{ TEXT("Oddech mgły"), TEXT("icon_mist"), TEXT("Mgła zadaje o 60% mniej obrażeń."), TEXT("Działa samo, gdy mgła cię dogoni."), 2, 20, -1, 2, 2, 3, MistResist, 60.f, NS, 0.f, 0 },
		{ TEXT("Drugie życie"), TEXT("icon_revive"), TEXT("Gdy HP spadnie do zera, wstajesz z połową zdrowia."), TEXT("Odnawia się na każdym punkcie kontrolnym. Wymaga Alchemika albo Oddechu mgły."), 3, 21, 22, 2, 1, 4, NS, 0.f, NS, 0.f, FlagSecondLife },
		// ------------------------------------------------ 3: MAGIA I SZCZĘŚCIE
		{ TEXT("Chciwość"), TEXT("icon_coin"), TEXT("+20% złota z wrogów."), TEXT("Działa samo. Więcej złota = więcej zakupów i zakładów."), 1, -1, -1, 3, 1, 0, GoldFind, 20.f, NS, 0.f, 0 },
		{ TEXT("Nauka"), TEXT("icon_book"), TEXT("+20% doświadczenia."), TEXT("Szybciej awansujesz - każdy poziom to punkt umiejętności."), 1, 24, -1, 3, 0, 1, XpGain, 20.f, NS, 0.f, 0 },
		{ TEXT("Magnes"), TEXT("icon_magnet"), TEXT("Łupy (serca, mikstury) zbierasz z 2x większej odległości."), TEXT("Działa samo."), 1, 24, -1, 3, 2, 1, PickupRange, 100.f, NS, 0.f, 0 },
		{ TEXT("Burza"), TEXT("icon_lightning"), TEXT("15% trafień przywołuje piorun raniący wrogów obok."), TEXT("Działa samo przy każdej broni."), 2, 25, -1, 3, 0, 2, NS, 0.f, NS, 0.f, FlagLightning },
		{ TEXT("Szczęściarz"), TEXT("icon_dice"), TEXT("+3% krytyka, a wygrane w ruletce są o 25% większe."), TEXT("Hazardzista czeka na każdym punkcie kontrolnym."), 2, 26, -1, 3, 2, 2, CritChance, 3.f, NS, 0.f, FlagLucky },
		{ TEXT("Ognista dusza"), TEXT("icon_flame"), TEXT("+40% promienia wybuchów i +10% obrażeń dystansowych."), TEXT("Najlepsze z różdżką i Meteorem."), 2, 27, -1, 3, 0, 3, SplashRadius, 40.f, RangedDamage, 10.f, 0 },
		{ TEXT("Skupienie"), TEXT("icon_hourglass"), TEXT("Ataki specjalne (F) odnawiają się o 30% szybciej."), TEXT("Działa na atak specjalny każdej broni."), 2, 28, -1, 3, 2, 3, SpecialCooldown, 30.f, NS, 0.f, 0 },
		{ TEXT("Feniks"), TEXT("icon_phoenix"), TEXT("Przy 20% HP wybuchasz ogniem i leczysz 40% zdrowia."), TEXT("Raz na punkt kontrolny, działa samo. Wymaga Ognistej duszy albo Skupienia."), 3, 29, 30, 3, 1, 4, NS, 0.f, NS, 0.f, FlagPhoenix },
		// ------------------------------------------------ 4: PIĘŚCI
		{ TEXT("Grad ciosów"), TEXT("icon_flurry"), TEXT("Atak specjalny: seria 6 szybkich ciosów."), TEXT("Wciśnij F z pięściami. Ostatni cios mocno odrzuca."), 1, -1, -1, 4, 1, 0, NS, 0.f, NS, 0.f, 0 },
		{ TEXT("Kastety"), TEXT("icon_fists"), TEXT("+35% obrażeń pięściami."), TEXT("Działa tylko, gdy walczysz pięściami."), 1, 32, -1, 4, 1, 1, MeleeDamage, 35.f, NS, 0.f, 0 },
		{ TEXT("Burza pięści"), TEXT("icon_flurry"), TEXT("Grad ciosów ma 10 uderzeń i większy zasięg."), TEXT("Ulepsza atak F pięściami."), 2, 33, -1, 4, 1, 2, NS, 0.f, NS, 0.f, FlagSpecialPlus },
		{ TEXT("Żelazna pięść"), TEXT("icon_star"), TEXT("Pięściami +10% krytyka, a każdy cios leczy 1 HP."), TEXT("Mistrzostwo pięści - działa, gdy walczysz pięściami."), 3, 34, -1, 4, 1, 3, CritChance, 10.f, NS, 0.f, FlagFistHeal },
		// ------------------------------------------------ 5: TOPÓR
		{ TEXT("Wir"), TEXT("icon_spin"), TEXT("Atak specjalny: kręcisz się z toporem i tniesz wszystko wokół."), TEXT("Wciśnij F z toporem. Podczas Wiru możesz biegać!"), 1, -1, -1, 5, 1, 0, NS, 0.f, NS, 0.f, 0 },
		{ TEXT("Ciężkie ostrze"), TEXT("icon_axe"), TEXT("+35% obrażeń toporem."), TEXT("Działa tylko z toporem."), 1, 36, -1, 5, 1, 1, MeleeDamage, 35.f, NS, 0.f, 0 },
		{ TEXT("Huragan"), TEXT("icon_spin"), TEXT("Wir trwa dłużej i tnie częściej."), TEXT("Ulepsza atak F toporem."), 2, 37, -1, 5, 1, 2, NS, 0.f, NS, 0.f, FlagSpecialPlus },
		{ TEXT("Rzeźnik"), TEXT("icon_star"), TEXT("Toporem +60% siły krytyka i +50% odrzutu."), TEXT("Mistrzostwo topora."), 3, 38, -1, 5, 1, 3, CritDamage, 60.f, Knockback, 50.f, 0 },
		// ------------------------------------------------ 6: ŁUK
		{ TEXT("Deszcz strzał"), TEXT("icon_rain"), TEXT("Atak specjalny: grad strzał spada w miejsce kursora."), TEXT("Wyceluj kursorem w grupę wrogów i wciśnij F z łukiem."), 1, -1, -1, 6, 1, 0, NS, 0.f, NS, 0.f, 0 },
		{ TEXT("Napięta cięciwa"), TEXT("icon_bow"), TEXT("+35% obrażeń łukiem."), TEXT("Działa tylko z łukiem."), 1, 40, -1, 6, 1, 1, RangedDamage, 35.f, NS, 0.f, 0 },
		{ TEXT("Ulewa"), TEXT("icon_rain"), TEXT("Deszcz strzał ma 18 strzał zamiast 10."), TEXT("Ulepsza atak F łukiem."), 2, 41, -1, 6, 1, 2, NS, 0.f, NS, 0.f, FlagSpecialPlus },
		{ TEXT("Łowca"), TEXT("icon_star"), TEXT("Łukiem +2 przebicia i +10% krytyka."), TEXT("Mistrzostwo łuku."), 3, 42, -1, 6, 1, 3, Pierce, 2.f, CritChance, 10.f, 0 },
		// ------------------------------------------------ 7: RÓŻDŻKA
		{ TEXT("Meteor"), TEXT("icon_meteor"), TEXT("Atak specjalny: wielki meteor spada w miejsce kursora."), TEXT("Wyceluj kursorem i wciśnij F z różdżką. Ogromny wybuch!"), 1, -1, -1, 7, 1, 0, NS, 0.f, NS, 0.f, 0 },
		{ TEXT("Żar"), TEXT("icon_flame"), TEXT("+35% obrażeń różdżką."), TEXT("Działa tylko z różdżką."), 1, 44, -1, 7, 1, 1, RangedDamage, 35.f, NS, 0.f, 0 },
		{ TEXT("Deszcz meteorów"), TEXT("icon_meteor"), TEXT("Spadają trzy meteory zamiast jednego."), TEXT("Ulepsza atak F różdżką."), 2, 45, -1, 7, 1, 2, NS, 0.f, NS, 0.f, FlagSpecialPlus },
		{ TEXT("Arcymag"), TEXT("icon_star"), TEXT("Różdżką +50% promienia wybuchów i +15% szybkości ataku."), TEXT("Mistrzostwo różdżki."), 3, 46, -1, 7, 1, 3, SplashRadius, 50.f, AttackSpeed, 15.f, 0 },
		// ------------------------------------------------ 8: KUSZA
		{ TEXT("Bełt burzy"), TEXT("icon_lightning"), TEXT("Atak specjalny: piorunujący bełt przebija wszystkich w linii."), TEXT("Wciśnij F z kuszą. Leci tam, gdzie celujesz."), 1, -1, -1, 8, 1, 0, NS, 0.f, NS, 0.f, 0 },
		{ TEXT("Stalowe bełty"), TEXT("icon_crossbow"), TEXT("+35% obrażeń kuszą."), TEXT("Działa tylko z kuszą."), 1, 48, -1, 8, 1, 1, RangedDamage, 35.f, NS, 0.f, 0 },
		{ TEXT("Łańcuch piorunów"), TEXT("icon_lightning"), TEXT("Bełt burzy przeskakuje piorunem na pobliskich wrogów."), TEXT("Ulepsza atak F kuszą."), 2, 49, -1, 8, 1, 2, NS, 0.f, NS, 0.f, FlagSpecialPlus | FlagChain },
		{ TEXT("Snajper"), TEXT("icon_star"), TEXT("Kuszą +100% siły krytyka i +20% szybkości ataku."), TEXT("Mistrzostwo kuszy."), 3, 50, -1, 8, 1, 3, CritDamage, 100.f, AttackSpeed, 20.f, 0 },
		// ------------------------------------------------ 9: TECHNIKA (szybki atak, mocny atak, ślizg)
		{ TEXT("Technika"), TEXT("icon_power"), TEXT("+10% obrażeń szybkich i mocnych ataków."), TEXT("Szybki atak: klik LPM. Mocny atak: przytrzymaj LPM i puść."), 1, -1, -1, 9, 1, 0, QuickDamage, 10.f, HeavyDamage, 10.f, 0 },
		{ TEXT("Szybkie cięcia"), TEXT("icon_flurry"), TEXT("+20% obrażeń i +10% szybkości szybkich ataków."), TEXT("Klikaj LPM - krótkie, szybkie ataki."), 1, 52, -1, 9, 0, 1, QuickDamage, 20.f, AttackSpeed, 10.f, 0 },
		{ TEXT("Ciężka ręka"), TEXT("icon_fists"), TEXT("+30% obrażeń mocnych ataków."), TEXT("Przytrzymaj LPM, aż pasek zrobi się żółty, i puść."), 1, 52, -1, 9, 2, 1, HeavyDamage, 30.f, NS, 0.f, 0 },
		{ TEXT("Seria"), TEXT("icon_flurry"), TEXT("Co trzeci szybki atak z rzędu zadaje podwójne obrażenia."), TEXT("Atakuj szybko, bez przerw dłuższych niż sekunda."), 2, 53, -1, 9, 0, 2, NS, 0.f, NS, 0.f, FlagComboFinisher },
		{ TEXT("Rozpęd"), TEXT("icon_hourglass"), TEXT("Mocny atak ładuje się o 35% szybciej."), TEXT("Działa samo przy przytrzymaniu LPM."), 2, 54, -1, 9, 2, 2, ChargeSpeed, 35.f, HeavyDamage, 10.f, 0 },
		{ TEXT("Mistrz ślizgu"), TEXT("icon_wind"), TEXT("Ślizg trwa dłużej, rani i zrzuca w otchłań nawet dużych wrogów."), TEXT("Biegnij i wciśnij Shift."), 2, 55, -1, 9, 0, 3, MoveSpeed, 4.f, NS, 0.f, FlagSlideMaster },
		{ TEXT("Nieuchronny"), TEXT("icon_crit"), TEXT("Mocne ataki zawsze trafiają krytycznie."), TEXT("Przytrzymaj LPM i puść - każde trafienie to krytyk."), 3, 56, -1, 9, 2, 3, NS, 0.f, NS, 0.f, FlagHeavyCrit },
		{ TEXT("Fala mocy"), TEXT("icon_wave"), TEXT("W pełni naładowany atak wypuszcza latającą falę (dystans: 2 dodatkowe pociski) i +20% mocnych ataków."), TEXT("Puść LPM, gdy pasek jest żółty. Wymaga Mistrza ślizgu albo Nieuchronnego."), 3, 57, 58, 9, 1, 4, HeavyDamage, 20.f, NS, 0.f, FlagHeavyWave },
		// ------------------------------------------------ 10: RYCERZ
		{ TEXT("Hart"), TEXT("icon_class_knight"), TEXT("+25 maks. HP i +5% pancerza."), TEXT("Tylko dla Rycerza i jego dalszych klas. Działa samo."), 1, -1, -1, 10, 1, 0, MaxHealth, 25.f, Armor, 5.f, 0 },
		{ TEXT("Mur tarcz"), TEXT("icon_armor"), TEXT("Zablokowany cios rani napastnika. +8% pancerza."), TEXT("Trzymaj PPM, gdy wróg uderza od przodu."), 1, 60, -1, 10, 0, 1, Armor, 8.f, NS, 0.f, FlagBlockThorns },
		{ TEXT("Ciężka ręka"), TEXT("icon_power"), TEXT("+15% obrażeń wręcz i +30% odrzutu."), TEXT("Działa samo przy broni wręcz."), 1, 60, -1, 10, 2, 2, MeleeDamage, 15.f, Knockback, 30.f, 0 },
		{ TEXT("Szarża rycerza"), TEXT("icon_wave"), TEXT("+25% mocnych ataków, +20% szybsze ładowanie."), TEXT("Przytrzymaj LPM i puść."), 2, 61, 62, 10, 1, 3, HeavyDamage, 25.f, ChargeSpeed, 20.f, 0 },
		{ TEXT("Niezłomny"), TEXT("icon_heart"), TEXT("+60 maks. HP i +1,5 HP/s."), TEXT("Szczyt drzewka Rycerza. Działa samo."), 3, 63, -1, 10, 1, 4, MaxHealth, 60.f, Regen, 1.5f, 0 },
		// ------------------------------------------------ 11: ŁOTRZYK
		{ TEXT("Zwinne palce"), TEXT("icon_class_rogue"), TEXT("+10% szybkości ataku i +5% krytyka."), TEXT("Tylko dla Łotrzyka i jego dalszych klas. Działa samo."), 1, -1, -1, 11, 1, 0, AttackSpeed, 10.f, CritChance, 5.f, 0 },
		{ TEXT("Cios w plecy"), TEXT("icon_poison"), TEXT("Trafienie wroga od tyłu: +60% obrażeń. +25% siły krytyka."), TEXT("Przeskocz albo prześlizgnij się za wroga i uderz."), 1, 65, -1, 11, 0, 1, CritDamage, 25.f, NS, 0.f, FlagBackstab },
		{ TEXT("Lekka stopa"), TEXT("icon_blink"), TEXT("+10% szybkości biegu i +6% siły skoku."), TEXT("Działa samo."), 1, 65, -1, 11, 2, 2, MoveSpeed, 10.f, JumpPower, 6.f, 0 },
		{ TEXT("Krwawa stal"), TEXT("icon_power"), TEXT("+20% szybkich ataków i 3% kradzieży życia."), TEXT("Klikaj LPM szybko."), 2, 66, 67, 11, 1, 3, QuickDamage, 20.f, LifeSteal, 3.f, 0 },
		{ TEXT("Cień"), TEXT("icon_class_rogue"), TEXT("+12% krytyka i +50% siły krytyka."), TEXT("Szczyt drzewka Łotrzyka. Działa samo."), 3, 68, -1, 11, 1, 4, CritChance, 12.f, CritDamage, 50.f, 0 },
		// ------------------------------------------------ 12: MAG
		{ TEXT("Uczony"), TEXT("icon_class_mage"), TEXT("+30 maks. many i +2 many/s."), TEXT("Tylko dla Maga i jego dalszych klas. Działa samo."), 1, -1, -1, 12, 1, 0, MaxMana, 30.f, ManaRegen, 2.f, 0 },
		{ TEXT("Przepływ many"), TEXT("icon_spark"), TEXT("Każde zabicie oddaje 8 many. +2 many/s."), TEXT("Zabijaj czarami, a mana sama wraca."), 1, 70, -1, 12, 0, 1, ManaRegen, 2.f, NS, 0.f, FlagManaOnKill },
		{ TEXT("Moc żywiołów"), TEXT("icon_flame"), TEXT("+20% mocy czarów."), TEXT("Działa samo na R i T."), 1, 70, -1, 12, 2, 2, SpellPower, 20.f, NS, 0.f, 0 },
		{ TEXT("Wybuchowa magia"), TEXT("icon_quake"), TEXT("+25% promienia wybuchów i +15% obrażeń dystansowych."), TEXT("Działa samo."), 2, 71, 72, 12, 1, 3, SplashRadius, 25.f, RangedDamage, 15.f, 0 },
		{ TEXT("Arcymistrz"), TEXT("icon_class_mage"), TEXT("+40% mocy czarów i +50 maks. many."), TEXT("Szczyt drzewka Maga. Działa samo."), 3, 73, -1, 12, 1, 4, SpellPower, 40.f, MaxMana, 50.f, 0 },
		// ------------------------------------------------ 13: STRZELEC
		{ TEXT("Bystre oko"), TEXT("icon_class_ranger"), TEXT("+12% obrażeń dystansowych i +4% krytyka."), TEXT("Tylko dla Strzelca i jego dalszych klas. Działa samo."), 1, -1, -1, 13, 1, 0, RangedDamage, 12.f, CritChance, 4.f, 0 },
		{ TEXT("Strzał w głowę"), TEXT("icon_bow"), TEXT("Pociski, które przeleciały ponad 450 px, zawsze trafiają krytycznie. +20% siły krytyka."), TEXT("Strzelaj z daleka."), 1, 75, -1, 13, 0, 1, CritDamage, 20.f, NS, 0.f, FlagHeadshot },
		{ TEXT("Przeszycie"), TEXT("icon_crossbow"), TEXT("Pociski przebijają +1 wroga. +8% obrażeń dystansowych."), TEXT("Ustaw wrogów w linii."), 1, 75, -1, 13, 2, 2, Pierce, 1.f, RangedDamage, 8.f, 0 },
		{ TEXT("Myśliwy"), TEXT("icon_coin"), TEXT("+15% złota i +15% doświadczenia."), TEXT("Działa samo."), 2, 76, 77, 13, 1, 3, GoldFind, 15.f, XpGain, 15.f, 0 },
		{ TEXT("Deszcz strzał"), TEXT("icon_class_ranger"), TEXT("Strzelasz 3 pociskami naraz. +20% obrażeń dystansowych."), TEXT("Szczyt drzewka Strzelca."), 3, 78, -1, 13, 1, 4, RangedDamage, 20.f, NS, 0.f, FlagMultishot },
		// ------------------------------------------------ 14: PRZETRWANIE
		{ TEXT("Twarda skóra"), TEXT("icon_heart"), TEXT("+20 maks. HP."), TEXT("Działa samo."), 1, -1, -1, 14, 1, 0, MaxHealth, 20.f, NS, 0.f, 0 },
		{ TEXT("Druga skóra"), TEXT("icon_armor"), TEXT("+6% pancerza."), TEXT("Działa samo."), 1, 80, -1, 14, 0, 1, Armor, 6.f, NS, 0.f, 0 },
		{ TEXT("Szybkie gojenie"), TEXT("icon_heart"), TEXT("+1 HP na sekundę."), TEXT("Działa samo."), 1, 80, -1, 14, 2, 2, Regen, 1.f, NS, 0.f, 0 },
		{ TEXT("Ostatni bastion"), TEXT("icon_armor"), TEXT("Poniżej 30% życia zadajesz +40% obrażeń. +20 maks. HP."), TEXT("Im gorzej, tym mocniej bijesz."), 2, 81, 82, 14, 1, 3, MaxHealth, 20.f, NS, 0.f, FlagLastStand },
		{ TEXT("Nieśmiertelny"), TEXT("icon_heart"), TEXT("+80 maks. HP i +8% pancerza."), TEXT("Szczyt Przetrwania."), 3, 83, -1, 14, 1, 4, MaxHealth, 80.f, Armor, 8.f, 0 },
		// ------------------------------------------------ 15: FURIA
		{ TEXT("Szał"), TEXT("icon_power"), TEXT("+8% szybkości ataku."), TEXT("Działa samo."), 1, -1, -1, 15, 1, 0, AttackSpeed, 8.f, NS, 0.f, 0 },
		{ TEXT("Krwiożerczość"), TEXT("icon_poison"), TEXT("2% obrażeń wraca jako życie."), TEXT("Działa samo."), 1, 85, -1, 15, 0, 1, LifeSteal, 2.f, NS, 0.f, 0 },
		{ TEXT("Ciężkie ciosy"), TEXT("icon_wave"), TEXT("+20% obrażeń mocnych ataków."), TEXT("Przytrzymaj LPM."), 1, 85, -1, 15, 2, 2, HeavyDamage, 20.f, NS, 0.f, 0 },
		{ TEXT("Wybuchowy koniec"), TEXT("icon_quake"), TEXT("Pokonani wrogowie wybuchają i ranią sąsiadów."), TEXT("Łańcuchowe wybuchy w grupach!"), 2, 86, 87, 15, 1, 3, MeleeDamage, 5.f, NS, 0.f, FlagExplodeOnKill },
		{ TEXT("Rzeźnik"), TEXT("icon_power"), TEXT("+25% obrażeń wręcz i +15% dystansowych."), TEXT("Szczyt Furii."), 3, 88, -1, 15, 1, 4, MeleeDamage, 25.f, RangedDamage, 15.f, 0 },
		// ------------------------------------------------ 16: FORTUNA
		{ TEXT("Grosz do grosza"), TEXT("icon_coin"), TEXT("+15% złota."), TEXT("Działa samo."), 1, -1, -1, 16, 1, 0, GoldFind, 15.f, NS, 0.f, 0 },
		{ TEXT("Łowca nagród"), TEXT("icon_coin"), TEXT("+15% doświadczenia."), TEXT("Działa samo."), 1, 90, -1, 16, 0, 1, XpGain, 15.f, NS, 0.f, 0 },
		{ TEXT("Łut szczęścia"), TEXT("icon_power"), TEXT("+6% krytyka."), TEXT("Działa samo."), 1, 90, -1, 16, 2, 2, CritChance, 6.f, NS, 0.f, 0 },
		{ TEXT("Złota ręka"), TEXT("icon_coin"), TEXT("+25% złota i +10% doświadczenia."), TEXT("Działa samo."), 2, 91, 92, 16, 1, 3, GoldFind, 25.f, XpGain, 10.f, 0 },
		{ TEXT("Koło fortuny"), TEXT("icon_power"), TEXT("+60% siły krytyka."), TEXT("Szczyt Fortuny."), 3, 93, -1, 16, 1, 4, CritDamage, 60.f, NS, 0.f, 0 },
		// ------------------------------------------------ 17: ARKANA
		{ TEXT("Wiedza tajemna"), TEXT("icon_spark"), TEXT("+25 maks. many."), TEXT("Działa samo."), 1, -1, -1, 17, 1, 0, MaxMana, 25.f, NS, 0.f, 0 },
		{ TEXT("Skupienie"), TEXT("icon_spark"), TEXT("+2 many na sekundę."), TEXT("Działa samo."), 1, 95, -1, 17, 0, 1, ManaRegen, 2.f, NS, 0.f, 0 },
		{ TEXT("Moc runy"), TEXT("icon_flame"), TEXT("+15% mocy czarów."), TEXT("Działa na wszystkie umiejętności."), 1, 95, -1, 17, 2, 2, SpellPower, 15.f, NS, 0.f, 0 },
		{ TEXT("Rozprysk"), TEXT("icon_quake"), TEXT("+20% promienia wybuchów."), TEXT("Działa samo."), 2, 96, 97, 17, 1, 3, SplashRadius, 20.f, NS, 0.f, 0 },
		{ TEXT("Arcymag"), TEXT("icon_flame"), TEXT("+35% mocy czarów i +3 many/s."), TEXT("Szczyt Arkanów."), 3, 98, -1, 17, 1, 4, SpellPower, 35.f, ManaRegen, 3.f, 0 },
	};
#undef NS

	const TCHAR* BranchNames[BranchCount] = {
		TEXT("WALKA"), TEXT("ZRĘCZNOŚĆ"), TEXT("PRZETRWANIE"), TEXT("MAGIA I SZCZĘŚCIE"),
		TEXT("LEKKA BROŃ"), TEXT("CIĘŻKA BROŃ"), TEXT("ŁUKI"), TEXT("RÓŻDŻKI"), TEXT("KUSZE"), TEXT("TECHNIKA"),
		TEXT("RYCERZ"), TEXT("ŁOTRZYK"), TEXT("MAG"), TEXT("STRZELEC"),
		TEXT("PRZETRWANIE"), TEXT("FURIA"), TEXT("FORTUNA"), TEXT("ARKANA"),
	};

	const FSpecialDef Specials[WeaponCount] = {
		{ TEXT("Grad ciosów"), TEXT("F: seria szybkich ciosów w stronę kursora."), 8.f },
		{ TEXT("Wir"), TEXT("F: kręcisz się z toporem, tnąc wszystko dookoła. Możesz biegać."), 10.f },
		{ TEXT("Deszcz strzał"), TEXT("F: grad strzał spada tam, gdzie jest kursor."), 10.f },
		{ TEXT("Meteor"), TEXT("F: meteor spada tam, gdzie jest kursor."), 12.f },
		{ TEXT("Bełt burzy"), TEXT("F: piorunujący bełt przebija wszystko w linii."), 9.f },
	};

	const TCHAR* SlotNames[SlotCount] = { TEXT("Hełm"), TEXT("Zbroja"), TEXT("Buty"), TEXT("Amulet"), TEXT("Pierścień"), TEXT("Druga ręka") };
	const TCHAR* SlotIcons[SlotCount] = { TEXT("icon_helmet"), TEXT("icon_armor"), TEXT("icon_boots"), TEXT("icon_amulet"), TEXT("icon_ring"), TEXT("icon_look_s2") };
	const TCHAR* RarityNames[RarityCount] = { TEXT("Pospolity"), TEXT("Rzadki"), TEXT("Epicki"), TEXT("Legendarny") };
	const TCHAR* SlotBaseNames[SlotCount][4] = {
		{ TEXT("Skórzany kaptur"), TEXT("Żelazny hełm"), TEXT("Stalowy hełm"), TEXT("Hełm rycerski") },
		{ TEXT("Przeszywanica"), TEXT("Kolczuga"), TEXT("Napierśnik"), TEXT("Zbroja płytowa") },
		{ TEXT("Skórzane buty"), TEXT("Podkute buty"), TEXT("Stalowe trzewiki"), TEXT("Buty zwiadowcy") },
		{ TEXT("Amulet z kości"), TEXT("Srebrny amulet"), TEXT("Amulet z rubinem"), TEXT("Amulet mędrca") },
		{ TEXT("Miedziany pierścień"), TEXT("Srebrny pierścień"), TEXT("Złoty pierścień"), TEXT("Pierścień z szafirem") },
		{ TEXT("Drewniana tarcza"), TEXT("Okuta tarcza"), TEXT("Tarcza rycerska"), TEXT("Tarcza bohatera") },
	};
	const uint8 SlotStatPool[SlotCount][4] = {
		{ CritChance, XpGain, MaxHealth, MistResist },
		{ Armor, MaxHealth, Regen, Knockback },
		{ MoveSpeed, JumpPower, DashCooldown, PickupRange },
		{ MeleeDamage, RangedDamage, LifeSteal, PotionPower },
		{ CritChance, CritDamage, GoldFind, AttackSpeed },
		{ Armor, MaxHealth, Knockback, Regen },
	};
	const TCHAR* StatSuffix[StatCount] = {
		TEXT("niedźwiedzia"), TEXT("obrońcy"), TEXT("siły"), TEXT("celności"), TEXT("wilka"), TEXT("zabójcy"), TEXT("szybkości"),
		TEXT("wiatru"), TEXT("zająca"), TEXT("cienia"), TEXT("życia"), TEXT("wampira"), TEXT("chciwości"), TEXT("mędrca"),
		TEXT("alchemika"), TEXT("skupienia"), TEXT("ognia"), TEXT("łowcy"), TEXT("tarana"), TEXT("mgły"), TEXT("mistrza"), TEXT("sroki"), TEXT("błyskawicy"), TEXT("olbrzyma"), TEXT("maga"), TEXT("źródła"), TEXT("czarodzieja"),
		TEXT("pośpiechu"), TEXT("łamacza"), TEXT("jadu"), TEXT("pogromcy"), TEXT("linoskoczka"), TEXT("przyjaciela"), TEXT("trwałości"),
	};

#define NS NoStat
	const FLegendaryDef Legendaries[LegendaryCount] = {
		{ TEXT("Korona Króla Szczurów"), TEXT("Król nosił ją, licząc skradzione monety."), Helmet, GoldFind, 60.f, CritChance, 8.f, NS, 0.f, 0 },
		{ TEXT("Hełm Berserkera"), TEXT("Kto go założy, nie zna strachu ani litości."), Helmet, MeleeDamage, 30.f, RangedDamage, 30.f, MaxHealth, -20.f, FlagBerserker },
		{ TEXT("Serce Golema"), TEXT("Kamienna zbroja, która wciąż bije jak serce."), Chest, MaxHealth, 80.f, Armor, 15.f, NS, 0.f, FlagThorns },
		{ TEXT("Zbroja Feniksa"), TEXT("Płonie, ale nie parzy. Odradza właściciela."), Chest, Armor, 10.f, Regen, 1.f, NS, 0.f, FlagPhoenix },
		{ TEXT("Buty Wiatru"), TEXT("Lekkie jak piórko, szybkie jak wichura."), Boots, MoveSpeed, 18.f, DashCooldown, 40.f, NS, 0.f, FlagAirDashTwice },
		{ TEXT("Buty Skoczka"), TEXT("Podeszwy wypchane chmurami."), Boots, JumpPower, 16.f, MoveSpeed, 5.f, NS, 0.f, FlagDoubleJump },
		{ TEXT("Kielich Wampira"), TEXT("Pije za ciebie krew twoich wrogów."), Amulet, LifeSteal, 10.f, MeleeDamage, 15.f, NS, 0.f, 0 },
		{ TEXT("Amulet Czasu"), TEXT("Wskazówki kręcą się w drugą stronę."), Amulet, ChargeSpeed, 100.f, SpecialCooldown, 40.f, NS, 0.f, 0 },
		{ TEXT("Pierścień Burzy"), TEXT("Szumi jak niebo przed nawałnicą."), Ring, RangedDamage, 20.f, CritChance, 4.f, NS, 0.f, FlagLightning },
		{ TEXT("Pierścień Szczęściarza"), TEXT("Kiedyś wygrał wieżę w karty."), Ring, CritChance, 12.f, GoldFind, 25.f, NS, 0.f, FlagLucky },
	};
#undef NS

	const FEnemyDef Enemies[EnemyTypeCount] = {
		// Nazwa, HP, obrażenia, promień, złoto, od piętra, waga losowania
		{ TEXT("Gryzak"), 22.f, 12.f, 42.f, 4, 4, 4 },
		{ TEXT("Strzelec"), 18.f, 10.f, 40.f, 6, 12, 3 },
		{ TEXT("Nietoperz"), 12.f, 8.f, 36.f, 5, 20, 2 },
		{ TEXT("Szlam"), 30.f, 10.f, 44.f, 7, 32, 3 },
		{ TEXT("Tarczownik"), 40.f, 14.f, 46.f, 9, 40, 2 },
		{ TEXT("Bombiarz"), 24.f, 12.f, 44.f, 8, 26, 2 },
		{ TEXT("Upiór"), 26.f, 14.f, 40.f, 10, 55, 2 },
		{ TEXT("Pająk"), 20.f, 11.f, 38.f, 6, 14, 3 },
		{ TEXT("Szkielet"), 30.f, 12.f, 40.f, 8, 20, 3 },
		{ TEXT("Chochlik"), 18.f, 10.f, 36.f, 9, 35, 2 },
		{ TEXT("Mimik"), 60.f, 18.f, 48.f, 40, 15, 1 },
		{ TEXT("Żuk pancerny"), 55.f, 16.f, 46.f, 12, 45, 2 },
		{ TEXT("Jeż"), 34.f, 13.f, 42.f, 7, 9, 2 },
		{ TEXT("Kret"), 30.f, 15.f, 44.f, 9, 17, 2 },
		{ TEXT("Dynia z lontem"), 22.f, 20.f, 46.f, 8, 15, 2 },
		{ TEXT("Szaman"), 28.f, 10.f, 46.f, 14, 28, 1 },
		{ TEXT("Gołąb w kapeluszu"), 16.f, 10.f, 40.f, 8, 11, 2 },
		{ TEXT("Gargulec"), 70.f, 20.f, 52.f, 18, 48, 2 },
	};

	const FBossDef Bosses[BossCount] = {
		// Nazwa, tytuł, HP, obrażenia, promień, środek, złoto
		{ TEXT("Król Szczurów"), TEXT("Władca Piwnic"), 1500.f, 24.f, 95.f, 100.f, 90 },
		{ TEXT("Kamienny Golem"), TEXT("Strażnik Wieży"), 2100.f, 30.f, 125.f, 150.f, 110 },
		{ TEXT("Wiedźma Burzy"), TEXT("Pani Piorunów"), 1550.f, 22.f, 80.f, 0.f, 110 },
		{ TEXT("Sfinks"), TEXT("Strażnik Zagadek"), 1500.f, 20.f, 120.f, 130.f, 130 },
		{ TEXT("Król Strzelców"), TEXT("Dziewiątka z Piekła Rodem"), 1700.f, 22.f, 85.f, 110.f, 120 },
		{ TEXT("Borzymir"), TEXT("Mroźny Rycerz"), 3000.f, 28.f, 95.f, 120.f, 400 },
		{ TEXT("Morwid"), TEXT("Bestialski Czarownik"), 3000.f, 26.f, 95.f, 120.f, 400 },
		{ TEXT("Zenobiusz"), TEXT("Smok na Diecie"), 2700.f, 28.f, 150.f, 170.f, 260 },
		{ TEXT("Bogumił"), TEXT("Buldożer z Duszą"), 2900.f, 30.f, 150.f, 140.f, 260 },
		{ TEXT("Zegarmistrz Tik-Tak"), TEXT("Pan Straconego Czasu"), 2500.f, 24.f, 90.f, 125.f, 260 },
		{ TEXT("Krowa Sołtysa"), TEXT("Prastara Krasula"), 3200.f, 32.f, 150.f, 140.f, 300 },
	};

	const int32 RouletteOrder[RoulettePockets] = {
		0, 32, 15, 19, 4, 21, 2, 25, 17, 34, 6, 27, 13, 36, 11, 30, 8, 23, 10, 5, 24, 16, 33, 1, 20, 14, 31, 9, 22, 18, 29, 7, 28, 12, 35, 3, 26 };

	bool IsRed(int32 Number)
	{
		static const int32 Red[] = { 1, 3, 5, 7, 9, 12, 14, 16, 18, 19, 21, 23, 25, 27, 30, 32, 34, 36 };
		for (int32 Value : Red)
		{
			if (Value == Number)
			{
				return true;
			}
		}
		return false;
	}

	const TCHAR* RouletteBetNames[BetCount] = {
		TEXT("CZERWONE"), TEXT("CZARNE"), TEXT("ZERO"), TEXT("PARZYSTE"), TEXT("NIEPARZYSTE"),
		TEXT("1-18"), TEXT("19-36"), TEXT("1-12"), TEXT("13-24"), TEXT("25-36") };
	const int32 RouletteBetPayout[BetCount] = { 2, 2, 36, 2, 2, 2, 2, 3, 3, 3 };

	bool RouletteBetWins(int32 Bet, int32 Number)
	{
		if (Number == 0)
		{
			return Bet == BetZero;
		}
		switch (Bet)
		{
		case BetRed: return IsRed(Number);
		case BetBlack: return !IsRed(Number);
		case BetEven: return Number % 2 == 0;
		case BetOdd: return Number % 2 == 1;
		case BetLow: return Number <= 18;
		case BetHigh: return Number >= 19;
		case BetDozen1: return Number <= 12;
		case BetDozen2: return Number >= 13 && Number <= 24;
		case BetDozen3: return Number >= 25;
		default: return false;
		}
	}

	// ------------------------------------------------------------------ czary
	const FSpellDef Spells[SpellCount] = {
		{ TEXT("Iskra"), TEXT("icon_spark"), TEXT("Samonaprowadzający pocisk magii."), 8.0f, 0.8f, 3.0f },
		{ TEXT("Kula ognia"), TEXT("icon_flame"), TEXT("Wielka kula ognia - wybucha przy pierwszym wrogu."), 30.0f, 3.5f, 14.0f },
		{ TEXT("Mróz"), TEXT("icon_frost"), TEXT("Fala zimna wokół ciebie zamraża wrogów na ponad 2 s."), 40.0f, 11.0f, 16.0f },
		{ TEXT("Leczenie"), TEXT("icon_heal"), TEXT("Leczy 35% maksymalnego zdrowia."), 50.0f, 18.0f, 0.0f },
		{ TEXT("Tarcza światła"), TEXT("icon_holyshield"), TEXT("Przez 4 s obrywasz o 60% mniej, a pociski wrogów się odbijają."), 40.0f, 18.0f, 0.0f },
		{ TEXT("Zatrute ostrza"), TEXT("icon_poison"), TEXT("Przez 10 s każde trafienie zatruwa wroga."), 30.0f, 16.0f, 0.0f },
		{ TEXT("Skok cienia"), TEXT("icon_blink"), TEXT("Teleport w stronę kursora (także w górę!)."), 22.0f, 4.0f, 0.0f },
		{ TEXT("Salwa"), TEXT("icon_multishot"), TEXT("Wachlarz 7 strzał w stronę kursora."), 28.0f, 5.0f, 9.0f },
		{ TEXT("Łańcuch piorunów"), TEXT("icon_lightning"), TEXT("Piorun przeskakuje po 5 wrogach."), 40.0f, 8.0f, 14.0f },
		{ TEXT("Okrzyk bojowy"), TEXT("icon_warcry"), TEXT("Furia na 6 s i ogłuszenie wrogów obok."), 35.0f, 20.0f, 12.0f },
		{ TEXT("Wstrząs"), TEXT("icon_quake"), TEXT("Uderzasz w ziemię - wrogowie na twoim piętrze lecą w górę."), 35.0f, 9.0f, 26.0f },
		{ TEXT("Pijawka"), TEXT("icon_vampire"), TEXT("Wysysa życie z wrogów wokół i leczy cię."), 38.0f, 12.0f, 8.0f },
		{ TEXT("Deszcz meteorów"), TEXT("icon_meteor"), TEXT("Trzy meteory spadają w miejsce kursora."), 60.0f, 18.0f, 24.0f },
		{ TEXT("Strzał snajpera"), TEXT("icon_crossbow"), TEXT("Potężny bełt przebija wszystko w linii."), 40.0f, 10.0f, 26.0f },
		{ TEXT("Cios tarczą"), TEXT("icon_sk_bash"), TEXT("Doskok z tarczą: rani, ogłusza i mocno łamie gardę."), 18.0f, 5.0f, 30.0f },
		{ TEXT("Skok z łomotem"), TEXT("icon_sk_leap"), TEXT("Lecisz łukiem w stronę kursora i walisz w ziemię. Rani wszystko wokół lądowania."), 26.0f, 8.0f, 28.0f },
		{ TEXT("Wir ostrzy"), TEXT("icon_spin"), TEXT("Przez 2 s kręcisz się z bronią i tniesz wszystko obok. Możesz biegać."), 36.0f, 12.0f, 26.0f },
		{ TEXT("Kamienne kolce"), TEXT("icon_sk_spikes"), TEXT("Rząd kolców wyrasta z podłogi w stronę kursora i podbija wrogów."), 28.0f, 7.0f, 24.0f },
		{ TEXT("Sztandar"), TEXT("icon_sk_banner"), TEXT("Wbijasz sztandar na 8 s: obok niego +30% obrażeń i leczenie."), 34.0f, 24.0f, 0.0f },
		{ TEXT("Sąd ostateczny"), TEXT("icon_sk_judge"), TEXT("MOC: wielki miecz światła spada na kursor. Boss traci prawie całą gardę."), 70.0f, 45.0f, 85.0f },
		{ TEXT("Krok za plecy"), TEXT("icon_sk_step"), TEXT("Teleport za plecy najbliższego celu przy kursorze. Następny cios to krytyk x2."), 20.0f, 6.0f, 8.0f },
		{ TEXT("Wachlarz noży"), TEXT("icon_sk_fan"), TEXT("12 noży leci we wszystkie strony."), 24.0f, 5.0f, 14.0f },
		{ TEXT("Bomba dymna"), TEXT("icon_sk_smoke"), TEXT("Znikasz na 3 s: nikt cię nie widzi, a pierwszy cios z ukrycia bije x3."), 32.0f, 18.0f, 0.0f },
		{ TEXT("Chmura trucizny"), TEXT("icon_poison"), TEXT("Rzucasz fiolkę: przez 6 s trująca chmura zżera wszystko w środku."), 30.0f, 10.0f, 14.0f },
		{ TEXT("Znak śmierci"), TEXT("icon_sk_mark"), TEXT("Cel przy kursorze obrywa przez 7 s o 40% mocniej, a potem znak wybucha."), 30.0f, 16.0f, 20.0f },
		{ TEXT("Burza ostrzy"), TEXT("icon_sk_storm"), TEXT("MOC: przez 1,5 s skaczesz od wroga do wroga i zadajesz 12 cięć. Nic cię nie rani."), 70.0f, 45.0f, 70.0f },
		{ TEXT("Lodowe włócznie"), TEXT("icon_sk_ice"), TEXT("5 sopli samych szuka celu. Zamrażają słabszych wrogów."), 26.0f, 5.0f, 16.0f },
		{ TEXT("Ściana ognia"), TEXT("icon_sk_wall"), TEXT("Na 6 s przy kursorze staje ściana ognia. Pali wrogów i niszczy pociski."), 34.0f, 12.0f, 16.0f },
		{ TEXT("Kula tajemna"), TEXT("icon_sk_orb"), TEXT("Wielka powolna kula: przebija wszystko i razi po drodze."), 36.0f, 9.0f, 24.0f },
		{ TEXT("Czarna dziura"), TEXT("icon_sk_hole"), TEXT("Wciąga wrogów w jeden punkt przez 3 s, a na koniec wybucha."), 50.0f, 22.0f, 34.0f },
		{ TEXT("Zwolniony czas"), TEXT("icon_hourglass"), TEXT("Przez 5 s wrogowie, bossowie i pociski są dwa razy wolniejsi."), 45.0f, 26.0f, 0.0f },
		{ TEXT("Promień zagłady"), TEXT("icon_sk_beam"), TEXT("MOC: przez 2 s z dłoni leci promień, który idzie za kursorem."), 75.0f, 45.0f, 75.0f },
		{ TEXT("Grad strzał"), TEXT("icon_rain"), TEXT("Przez 3 s na miejsce kursora sypią się strzały."), 34.0f, 11.0f, 24.0f },
		{ TEXT("Mina pod nogą"), TEXT("icon_sk_trap"), TEXT("Kładziesz minę. Wybucha, gdy coś na nią wejdzie (do 3 naraz)."), 22.0f, 5.0f, 22.0f },
		{ TEXT("Lodowa strzała"), TEXT("icon_sk_farrow"), TEXT("Mocna strzała: zamraża wroga, a bossa spowalnia na 3 s."), 24.0f, 6.0f, 18.0f },
		{ TEXT("Sokół"), TEXT("icon_sk_falcon"), TEXT("Na 12 s przylatuje sokół i sam atakuje wrogów."), 36.0f, 22.0f, 12.0f },
		{ TEXT("Odskok ze strzałem"), TEXT("icon_sk_back"), TEXT("Odskakujesz do tyłu i w locie posyłasz 5 strzał."), 20.0f, 5.0f, 16.0f },
		{ TEXT("Wieżyczka"), TEXT("icon_sk_turret"), TEXT("MOC: stawiasz kuszę na nodze, która przez 12 s strzela sama."), 60.0f, 40.0f, 40.0f },
		{ TEXT("Bomba z góry"), TEXT("icon_sk_dive"), TEXT("W locie: spadasz jak kamień. Im wyżej byłeś, tym mocniej walisz."), 20.0f, 7.0f, 26.0f },
		{ TEXT("Drugi oddech"), TEXT("icon_sk_wind"), TEXT("Od razu odzyskujesz 60 many i 15% zdrowia, a wszystkie umiejętności wracają o 4 s szybciej."), 0.0f, 40.0f, 0.0f },
	};

	// ------------------------------------------------------------------ klasy
#define NS NoStat
	const FClassDef Classes[ClassCount] = {
		// Nazwa, opis, ikona, poziom drzewa, rodzic, drugi rodzic, kolor, 3 statystyki, efekty, czar
		{ TEXT("Nowicjusz"), TEXT("Biegasz w łachmanach z kijem i iskrą. Wybierz swoją drogę!"), TEXT("icon_class_novice"), 0, -1, -1, 150, 120, 90, NS, 0.f, NS, 0.f, NS, 0.f, 0, Spark },
		{ TEXT("Rycerz"), TEXT("Twardy i ciężki. Więcej zdrowia, pancerza i siły ciosów."), TEXT("icon_class_knight"), 1, 0, -1, 70, 120, 220, MaxHealth, 40.f, Armor, 10.f, MeleeDamage, 15.f, 0, HolyShield },
		{ TEXT("Łotrzyk"), TEXT("Szybki i zabójczy. Krytyki, szybkość i ślizgi."), TEXT("icon_class_rogue"), 1, 0, -1, 60, 170, 110, CritChance, 10.f, MoveSpeed, 10.f, AttackSpeed, 10.f, 0, Blink },
		{ TEXT("Mag"), TEXT("Mana, moc czarów i wielkie wybuchy."), TEXT("icon_class_mage"), 1, 0, -1, 170, 90, 230, MaxMana, 60.f, SpellPower, 25.f, ManaRegen, 3.f, 0, Fireball },
		{ TEXT("Strzelec"), TEXT("Łuk i kusza w ręku mistrza. Celność i przebicie."), TEXT("icon_class_ranger"), 1, 0, -1, 140, 170, 70, RangedDamage, 20.f, Pierce, 1.f, CritDamage, 25.f, 0, Volley },
		// --- czyste specjalizacje
		{ TEXT("Strażnik"), TEXT("Żywa ściana. Kolce ranią każdego, kto cię uderzy."), TEXT("icon_toughskin"), 2, Knight, -1, 90, 140, 230, MaxHealth, 60.f, Armor, 15.f, NS, 0.f, FlagThorns, Quake },
		{ TEXT("Berserker"), TEXT("Im mniej zdrowia, tym straszniejszy. Kradnie życie."), TEXT("icon_rage"), 2, Knight, -1, 220, 70, 60, MeleeDamage, 30.f, LifeSteal, 5.f, NS, 0.f, FlagBerserker, WarCry },
		{ TEXT("Zabójca"), TEXT("Krytyki i egzekucje słabych wrogów."), TEXT("icon_skull"), 2, Rogue, -1, 40, 120, 80, CritChance, 15.f, CritDamage, 60.f, NS, 0.f, FlagExecute, PoisonBlades },
		{ TEXT("Akrobata"), TEXT("Podwójny skok, dwa uniki w powietrzu, wiatr w nogach."), TEXT("icon_wind"), 2, Rogue, -1, 100, 220, 180, MoveSpeed, 15.f, DashCooldown, 40.f, NS, 0.f, FlagDoubleJump | FlagAirDashTwice, Blink },
		{ TEXT("Piromanta"), TEXT("Ogień i wybuchy. Większe eksplozje."), TEXT("icon_flame"), 2, Mage, -1, 255, 120, 40, SplashRadius, 40.f, SpellPower, 25.f, NS, 0.f, 0, MeteorRain },
		{ TEXT("Kriomanta"), TEXT("Lód i spokój. Zamraża wrogów wokół."), TEXT("icon_frost"), 2, Mage, -1, 120, 200, 255, SpellPower, 20.f, Armor, 10.f, ManaRegen, 3.f, 0, FrostNova },
		{ TEXT("Snajper"), TEXT("Jeden strzał, jeden trup. Ogromne krytyki."), TEXT("icon_crossbow"), 2, Ranger, -1, 200, 190, 90, CritDamage, 80.f, RangedDamage, 20.f, NS, 0.f, 0, SniperShot },
		{ TEXT("Łowca"), TEXT("Grad strzał: wielostrzał i szybkość."), TEXT("icon_multishot"), 2, Ranger, -1, 110, 150, 60, AttackSpeed, 15.f, RangedDamage, 10.f, NS, 0.f, FlagMultishot, Volley },
		// --- hybrydy (combo dwóch klas)
		{ TEXT("Paladyn"), TEXT("Rycerz + Mag: pancerz, leczenie i moc światła."), TEXT("icon_holyshield"), 2, Knight, Mage, 255, 220, 120, MaxHealth, 40.f, SpellPower, 20.f, Regen, 1.5f, 0, Heal },
		{ TEXT("Szermierz"), TEXT("Rycerz + Łotrzyk: siła i precyzja w jednym ostrzu."), TEXT("icon_axe"), 2, Knight, Rogue, 120, 200, 220, MeleeDamage, 20.f, CritChance, 10.f, AttackSpeed, 10.f, 0, WarCry },
		{ TEXT("Gwardzista"), TEXT("Rycerz + Strzelec: ciężka zbroja i kusza."), TEXT("icon_armor"), 2, Knight, Ranger, 160, 160, 190, Armor, 10.f, RangedDamage, 20.f, MaxHealth, 30.f, 0, Volley },
		{ TEXT("Czarnoksiężnik"), TEXT("Łotrzyk + Mag: kradzież życia i mroczne czary."), TEXT("icon_vampire"), 2, Rogue, Mage, 150, 40, 120, LifeSteal, 6.f, SpellPower, 25.f, CritChance, 5.f, 0, Drain },
		{ TEXT("Łowca cieni"), TEXT("Łotrzyk + Strzelec: zatrute strzały z ukrycia."), TEXT("icon_poison"), 2, Rogue, Ranger, 70, 110, 70, CritChance, 12.f, RangedDamage, 20.f, MoveSpeed, 8.f, 0, PoisonBlades },
		{ TEXT("Burzownik"), TEXT("Mag + Strzelec: pioruny przy każdym trafieniu."), TEXT("icon_lightning"), 2, Mage, Ranger, 120, 160, 255, RangedDamage, 15.f, SpellPower, 20.f, NS, 0.f, FlagLightning, ChainLightning },
		// --- mistrzostwa
		{ TEXT("Forteca"), TEXT("Mistrz Strażnika: prawie nie do zabicia."), TEXT("icon_toughskin"), 3, Guardian, -1, 60, 110, 230, MaxHealth, 120.f, Armor, 20.f, NS, 0.f, FlagThorns, Quake },
		{ TEXT("Rzeźnik"), TEXT("Mistrz Berserkera: każdy cios to rzeź."), TEXT("icon_rage"), 3, Berserk, -1, 230, 40, 40, MeleeDamage, 50.f, LifeSteal, 8.f, NS, 0.f, FlagBerserker, WarCry },
		{ TEXT("Cień"), TEXT("Mistrz Zabójcy: krytyki rozrywają wrogów."), TEXT("icon_skull"), 3, Assassin, -1, 30, 90, 60, CritChance, 20.f, CritDamage, 100.f, NS, 0.f, FlagExecute, PoisonBlades },
		{ TEXT("Wiatr"), TEXT("Mistrz Akrobaty: szybszy niż strzała."), TEXT("icon_wind"), 3, Acrobat, -1, 140, 240, 200, MoveSpeed, 25.f, JumpPower, 15.f, DashCooldown, 50.f, FlagDoubleJump | FlagAirDashTwice, Blink },
		{ TEXT("Arcymag ognia"), TEXT("Mistrz Piromanty: piekło na życzenie."), TEXT("icon_meteor"), 3, Pyromancer, -1, 255, 90, 20, SplashRadius, 60.f, SpellPower, 40.f, NS, 0.f, 0, MeteorRain },
		{ TEXT("Władca lodu"), TEXT("Mistrz Kriomanty: zima, która nie mija."), TEXT("icon_frost"), 3, Cryomancer, -1, 150, 220, 255, SpellPower, 40.f, Armor, 15.f, ManaRegen, 5.f, 0, FrostNova },
		{ TEXT("Oko orła"), TEXT("Mistrz Snajpera: przebija wszystko."), TEXT("icon_crossbow"), 3, Sniper, -1, 230, 210, 100, CritDamage, 150.f, Pierce, 2.f, NS, 0.f, 0, SniperShot },
		{ TEXT("Mistrz łowów"), TEXT("Mistrz Łowcy: deszcz strzał bez końca."), TEXT("icon_multishot"), 3, Hunter, -1, 90, 140, 40, AttackSpeed, 30.f, RangedDamage, 30.f, NS, 0.f, FlagMultishot, Volley },
		{ TEXT("Krzyżowiec"), TEXT("Mistrz Paladyna: wstaje nawet po śmierci."), TEXT("icon_holyshield"), 3, Paladin, -1, 255, 240, 160, SpellPower, 30.f, MaxHealth, 80.f, NS, 0.f, FlagSecondLife, Heal },
		{ TEXT("Mistrz miecza"), TEXT("Mistrz Szermierza: idealne cięcia."), TEXT("icon_axe"), 3, Swordmaster, -1, 160, 230, 240, MeleeDamage, 35.f, CritChance, 15.f, NS, 0.f, FlagComboFinisher, WarCry },
		{ TEXT("Strażnik wieży"), TEXT("Mistrz Gwardzisty: forteca z kuszą."), TEXT("icon_armor"), 3, Warden, -1, 190, 190, 220, Armor, 20.f, RangedDamage, 35.f, NS, 0.f, 0, Volley },
		{ TEXT("Licz"), TEXT("Mistrz Czarnoksiężnika: żywi się życiem wrogów."), TEXT("icon_vampire"), 3, Warlock, -1, 120, 20, 140, LifeSteal, 12.f, SpellPower, 50.f, NS, 0.f, 0, Drain },
		{ TEXT("Widmo"), TEXT("Mistrz Łowcy cieni: niewidzialny i śmiertelny."), TEXT("icon_blink"), 3, Shadowhunter, -1, 50, 80, 50, CritChance, 18.f, MoveSpeed, 15.f, NS, 0.f, 0, Blink },
		{ TEXT("Pan burzy"), TEXT("Mistrz Burzownika: niebo słucha twoich rozkazów."), TEXT("icon_lightning"), 3, Stormcaller, -1, 140, 190, 255, SpellPower, 50.f, RangedDamage, 20.f, NS, 0.f, FlagLightning, ChainLightning },
	};
#undef NS

	const int32 ClassLevel[4] = { 0, 1, 11, 24 };
	const int32 ClassStarterModel[5] = { -1, 5, 2, 15, 11 };   // miecz, sztylety, różdżka, łuk
	const TCHAR* ClassStyles[5] = {
		TEXT("Zwykłe ciosy pięściami."),
		TEXT("Miecz na start. Szersze cięcia wręcz, a mocny atak to szarża do przodu z chwilą nietykalności."),
		TEXT("Sztylety na start. Każdy szybki atak wręcz to podwójne cięcie, a co trzeci z rzędu zawsze trafia krytycznie."),
		TEXT("Różdżka na start. Twoje pociski same skręcają do wrogów, a mocny atak wypuszcza 3 pociski naraz."),
		TEXT("Łuk na start. Pociski lecą o 30% szybciej, a co trzeci szybki strzał wypuszcza dodatkową strzałę."),
	};
	const int32 RingOrder[14] = { Guardian, Berserk, Swordmaster, Assassin, Acrobat, Shadowhunter, Sniper, Hunter, Stormcaller, Pyromancer, Cryomancer, Paladin, Warden, Warlock };
	const TCHAR* MasterNames[4] = { TEXT("Mistrz Rycerzy"), TEXT("Mistrz Łotrów"), TEXT("Arcymag"), TEXT("Mistrz Łowów") };
	const TCHAR* MasterArt[4] = { TEXT("npc_master_knight"), TEXT("npc_master_rogue"), TEXT("npc_master_mage"), TEXT("npc_master_ranger") };

	// ------------------------------------------------------------------ v10
	const TCHAR* TraitNames[TraitCount] = {
		TEXT("DWURĘCZNA: bez tarczy - nie zablokujesz (PPM)"), TEXT("Krwawienie: trafiony traci życie przez 3 s"),
		TEXT("Ogłuszenie: 20% szans, że wróg się przewróci"), TEXT("Wampiryzm: trafienia leczą 4% obrażeń"),
		TEXT("Ogień: trafienia podpalają"), TEXT("Lód: 15% szans na zamrożenie"), TEXT("Burza: 15% szans na piorun"), TEXT("Łamacz: +50% łamania gardy bossów"),
	};

	const FWeaponModel WeaponModels[WeaponModelCount] = {
		// Nazwa, ikona, ramię, opis, grupa, cena, piętro, klasa, obrażenia, odnowienie, zasięg, kryt, siła krytyka, przebicie, wybuch, cechy
		{ TEXT("Pięści"), TEXT("icon_fists"), TEXT("arm_fists"), TEXT("Masz je zawsze. Szybkie i słabe."), 0, 0, 0, 0, 1.f, 1.f, 1.f, 0.f, 0.f, 0, 1.f, 0 },
		{ TEXT("Kastety"), TEXT("icon_w_knuckles"), TEXT("arm_knuckles"), TEXT("Pięści z metalu: mocniej i czasem ogłuszają."), 0, 90, 0, 0, 1.35f, 1.f, 1.f, 5.f, 0.f, 0, 1.f, TraitStun },
		{ TEXT("Sztylet"), TEXT("icon_w_daggers"), TEXT("arm_daggers"), TEXT("Błyskawiczny, celny, krwawiący. Drugi weź do lewej ręki."), 0, 140, 0, 2, 0.95f, 0.62f, 1.f, 15.f, 30.f, 0, 1.f, TraitBleed },
		{ TEXT("Zatruty sztylet"), TEXT("icon_w_poisondaggers"), TEXT("arm_poisondaggers"), TEXT("Jad na ostrzu: krwawienie i leczenie z każdego cięcia."), 0, 360, 50, 2, 1.1f, 0.62f, 1.f, 20.f, 40.f, 0, 1.f, TraitBleed | TraitVampire },
		{ TEXT("Topór"), TEXT("icon_axe"), TEXT("arm_axe"), TEXT("Wolny, ale tnie szerokim łukiem kilku wrogów naraz."), 1, 60, 0, 0, 1.f, 1.f, 1.f, 0.f, 0.f, 0, 1.f, 0 },
		{ TEXT("Miecz"), TEXT("icon_w_sword"), TEXT("arm_sword"), TEXT("Szybszy od topora, słabszy cios. Dobry na start."), 1, 90, 0, 0, 0.8f, 0.65f, 1.05f, 5.f, 0.f, 0, 1.f, 0 },
		{ TEXT("Długi miecz"), TEXT("icon_w_longsword"), TEXT("arm_longsword"), TEXT("Dwuręczny miecz rycerza: daleki zasięg i potężne cięcia, ale bez tarczy."), 1, 220, 0, 1, 1.5f, 1.05f, 1.3f, 5.f, 20.f, 0, 1.f, TraitTwoHanded },
		{ TEXT("Młot bojowy"), TEXT("icon_w_hammer"), TEXT("arm_hammer"), TEXT("Bardzo wolny, miażdży i często przewraca wrogów."), 1, 200, 0, 1, 1.75f, 1.45f, 0.95f, 0.f, 0.f, 0, 1.f, TraitStun },
		{ TEXT("Topór kata"), TEXT("icon_w_executioner"), TEXT("arm_executioner"), TEXT("Wolny i dwuręczny, ale krytyki wyrywają serce."), 1, 280, 25, 0, 1.35f, 1.35f, 1.1f, 15.f, 80.f, 0, 1.f, TraitTwoHanded },
		{ TEXT("Rapier"), TEXT("icon_w_rapier"), TEXT("arm_rapier"), TEXT("Pchnięcia łotrzyka: bardzo szybki, długi i celny."), 1, 180, 0, 2, 0.72f, 0.5f, 1.15f, 20.f, 40.f, 0, 1.f, 0 },
		{ TEXT("Halabarda"), TEXT("icon_w_halberd"), TEXT("arm_halberd"), TEXT("Drzewce dłuższe niż ty: trzymasz wrogów na dystans."), 1, 240, 25, 0, 1.25f, 1.2f, 1.55f, 0.f, 0.f, 0, 1.f, TraitTwoHanded },
		{ TEXT("Łuk"), TEXT("icon_bow"), TEXT("arm_bow"), TEXT("Strzały lecą łukiem tam, gdzie celujesz."), 2, 75, 0, 0, 1.f, 1.f, 1.f, 0.f, 0.f, 0, 1.f, 0 },
		{ TEXT("Krótki łuk"), TEXT("icon_w_shortbow"), TEXT("arm_shortbow"), TEXT("Lekki łuk: szybkie, słabsze strzały."), 2, 90, 0, 0, 0.75f, 0.6f, 1.f, 0.f, 0.f, 0, 1.f, 0 },
		{ TEXT("Długi łuk"), TEXT("icon_w_longbow"), TEXT("arm_longbow"), TEXT("Łuk strzelca: potężne strzały przebijające kilku wrogów. Dwuręczny."), 2, 230, 0, 4, 1.45f, 1.25f, 1.f, 5.f, 0.f, 1, 1.f, TraitTwoHanded },
		{ TEXT("Elfi łuk"), TEXT("icon_w_elfbow"), TEXT("arm_elfbow"), TEXT("Lekki jak piórko i zabójczo celny."), 2, 400, 50, 4, 1.15f, 0.8f, 1.f, 15.f, 30.f, 1, 1.f, 0 },
		{ TEXT("Różdżka"), TEXT("icon_wand"), TEXT("arm_wand"), TEXT("Kule ognia wybuchają przy trafieniu."), 3, 90, 0, 0, 1.f, 1.f, 1.f, 0.f, 0.f, 0, 1.f, 0 },
		{ TEXT("Kostur"), TEXT("icon_w_staff"), TEXT("arm_staff"), TEXT("Dwuręczny kostur maga: ogromne wybuchy."), 3, 220, 0, 3, 1.5f, 1.3f, 1.f, 0.f, 0.f, 0, 1.6f, TraitTwoHanded },
		{ TEXT("Berło ognia"), TEXT("icon_w_scepter"), TEXT("arm_scepter"), TEXT("Wybuchy wysysają życie z wrogów."), 3, 280, 25, 3, 1.2f, 1.f, 1.f, 5.f, 0.f, 0, 1.3f, TraitVampire },
		{ TEXT("Kryształowa różdżka"), TEXT("icon_w_crystalwand"), TEXT("arm_crystalwand"), TEXT("Szybkie, małe pociski magii."), 3, 160, 0, 0, 0.7f, 0.55f, 1.f, 10.f, 0.f, 0, 0.8f, 0 },
		{ TEXT("Kusza"), TEXT("icon_crossbow"), TEXT("arm_crossbow"), TEXT("Bełty lecą prosto i przebijają wrogów."), 4, 100, 0, 0, 1.f, 1.f, 1.f, 0.f, 0.f, 0, 1.f, 0 },
		{ TEXT("Ciężka kusza"), TEXT("icon_w_heavycrossbow"), TEXT("arm_heavycrossbow"), TEXT("Wolna i dwuręczna, bełt przebija wszystko i przewraca."), 4, 260, 0, 4, 1.8f, 1.6f, 1.f, 0.f, 20.f, 2, 1.f, TraitTwoHanded | TraitStun },
		{ TEXT("Kusza powtarzalna"), TEXT("icon_w_repeater"), TEXT("arm_repeater"), TEXT("Seria słabszych bełtów jeden po drugim."), 4, 240, 25, 0, 0.55f, 0.4f, 1.f, 0.f, 0.f, 0, 1.f, 0 },
		{ TEXT("Ręczna kusza"), TEXT("icon_w_handcrossbow"), TEXT("arm_handcrossbow"), TEXT("Mała kusza łotrzyka: szybka, krwawiące bełty."), 4, 150, 0, 2, 0.8f, 0.7f, 1.f, 10.f, 0.f, 0, 1.f, TraitBleed },
		{ TEXT("Katana"), TEXT("icon_w_katana"), TEXT("arm_katana"), TEXT("Zakrzywione ostrze: szybkie cięcia i ostre krytyki."), 1, 200, 25, 0, 0.9f, 0.55f, 1.1f, 15.f, 30.f, 0, 1.f, 0 },
		{ TEXT("Kosa"), TEXT("icon_w_scythe"), TEXT("arm_scythe"), TEXT("Kosa żniwiarza: ogromny zasięg, każde cięcie leczy. Dwuręczna."), 1, 320, 40, 0, 1.4f, 1.3f, 1.45f, 5.f, 30.f, 0, 1.f, TraitTwoHanded | TraitVampire },
		{ TEXT("Morgenstern"), TEXT("icon_w_morningstar"), TEXT("arm_morningstar"), TEXT("Kolczasta kula na drzewcu: miażdży i przewraca."), 1, 250, 25, 1, 1.5f, 1.25f, 1.f, 0.f, 0.f, 0, 1.f, TraitStun },
		{ TEXT("Włócznia"), TEXT("icon_w_spear"), TEXT("arm_spear"), TEXT("Długie pchnięcia z bezpiecznej odległości. Dwuręczna."), 1, 150, 0, 0, 1.f, 0.85f, 1.5f, 5.f, 0.f, 0, 1.f, TraitTwoHanded },
		{ TEXT("Kostur czaszki"), TEXT("icon_w_skullstaff"), TEXT("arm_skullstaff"), TEXT("Nekromancka magia: wybuchy wysysają życie. Dwuręczny."), 3, 340, 40, 3, 1.3f, 1.1f, 1.f, 5.f, 0.f, 0, 1.4f, TraitTwoHanded | TraitVampire },
		{ TEXT("Kukri"), TEXT("icon_w_kukri"), TEXT("arm_kukri"), TEXT("Zakrzywiony nóż: szybki, głębokie rany."), 0, 210, 25, 0, 1.05f, 0.7f, 1.05f, 12.f, 30.f, 0, 1.f, TraitBleed },
		{ TEXT("Pazury"), TEXT("icon_w_claws"), TEXT("arm_claws"), TEXT("Szpony na obu dłoniach. Najszybsza broń w grze."), 0, 520, 75, 2, 0.85f, 0.45f, 0.95f, 18.f, 20.f, 0, 1.f, TraitBleed },
		{ TEXT("Neonowa katana"), TEXT("icon_w_neonblade"), TEXT("arm_neonblade"), TEXT("Świeci, buczy i kosztuje jak nowy telefon."), 0, 1100, 200, 2, 1.7f, 0.6f, 1.15f, 22.f, 50.f, 0, 1.f, TraitShock },
		{ TEXT("Karp świąteczny"), TEXT("icon_w_carp"), TEXT("arm_carp"), TEXT("Dwa dni pływał w wannie. Teraz szuka zemsty."), 0, 240, 24, 0, 1.45f, 0.95f, 1.05f, 0.f, 0.f, 0, 1.f, TraitStun | TraitFrost },
		{ TEXT("Parasol babci"), TEXT("icon_w_umbrella"), TEXT("arm_umbrella"), TEXT("Babcia mówiła, że będzie padać. Pada. Wrogami."), 0, 330, 50, 0, 1.2f, 0.75f, 1.2f, 8.f, 20.f, 0, 1.f, TraitBreaker },
		{ TEXT("Miecz dwuręczny"), TEXT("icon_w_greatsword"), TEXT("arm_greatsword"), TEXT("Dłuższy od ciebie. Jeden zamach czyści platformę."), 1, 480, 75, 1, 1.95f, 1.35f, 1.4f, 5.f, 20.f, 0, 1.f, TraitTwoHanded | TraitBreaker },
		{ TEXT("Kotwica"), TEXT("icon_w_anchor"), TEXT("arm_anchor"), TEXT("Ukradziona ze statku. Statek też utonął."), 1, 560, 100, 1, 2.4f, 1.75f, 1.15f, 0.f, 0.f, 0, 1.f, TraitTwoHanded | TraitStun | TraitBreaker },
		{ TEXT("Kilof górnika"), TEXT("icon_w_pickaxe"), TEXT("arm_pickaxe"), TEXT("Bossowie to też tylko skały, tylko bardziej marudzą."), 1, 190, 20, 0, 1.15f, 1.05f, 1.f, 5.f, 20.f, 0, 1.f, TraitBreaker },
		{ TEXT("Znak STOP"), TEXT("icon_w_stopsign"), TEXT("arm_stopsign"), TEXT("Przepisy ruchu wieżowego. Mandat płatny w zębach."), 1, 420, 60, 0, 1.6f, 1.25f, 1.25f, 0.f, 0.f, 0, 1.f, TraitStun },
		{ TEXT("Gitara elektryczna"), TEXT("icon_w_guitar"), TEXT("arm_guitar"), TEXT("Solo, od którego odpadają głowy."), 1, 900, 150, 0, 1.75f, 1.05f, 1.15f, 8.f, 20.f, 0, 1.f, TraitShock },
		{ TEXT("Pała z gwoździami"), TEXT("icon_w_nailbat"), TEXT("arm_nailbat"), TEXT("Prosto spod trzepaka."), 1, 170, 15, 0, 1.05f, 0.85f, 1.f, 5.f, 10.f, 0, 1.f, TraitBleed },
		{ TEXT("Młot burzy"), TEXT("icon_w_stormhammer"), TEXT("arm_stormhammer"), TEXT("Wraca do ręki tylko w filmach. Tu trzeba trzymać."), 1, 1300, 225, 1, 2.6f, 1.4f, 1.1f, 8.f, 30.f, 0, 1.f, TraitTwoHanded | TraitShock | TraitBreaker },
		{ TEXT("Łuk bloczkowy"), TEXT("icon_w_compoundbow"), TEXT("arm_compoundbow"), TEXT("Kółka, linki i zero romantyzmu. Bije jak kusza."), 2, 460, 75, 0, 1.6f, 1.05f, 1.f, 10.f, 20.f, 1, 1.f, 0 },
		{ TEXT("Lodowy łuk"), TEXT("icon_w_icebow"), TEXT("arm_icebow"), TEXT("Cięciwa z zimna. Palce też."), 2, 640, 100, 4, 1.45f, 0.95f, 1.f, 8.f, 20.f, 1, 1.f, TraitFrost },
		{ TEXT("Łuk feniksa"), TEXT("icon_w_phoenixbow"), TEXT("arm_phoenixbow"), TEXT("Strzały palą się jeszcze przed wystrzałem."), 2, 1250, 225, 4, 2.1f, 0.9f, 1.f, 14.f, 40.f, 2, 1.f, TraitFire },
		{ TEXT("Harfa bojowa"), TEXT("icon_w_harp"), TEXT("arm_harp"), TEXT("Struny tną powietrze. I sąsiadów z dołu."), 2, 520, 60, 0, 0.9f, 0.5f, 1.f, 10.f, 0.f, 0, 1.f, 0 },
		{ TEXT("Kostur ognia"), TEXT("icon_w_firestaff"), TEXT("arm_firestaff"), TEXT("Dwuręczny żar. Trzymać z dala od siana."), 3, 560, 75, 3, 1.9f, 1.25f, 1.f, 5.f, 0.f, 0, 1.8f, TraitTwoHanded | TraitFire },
		{ TEXT("Kostur lodu"), TEXT("icon_w_icestaff"), TEXT("arm_icestaff"), TEXT("Zimny jak spojrzenie teściowej."), 3, 620, 100, 3, 1.6f, 1.05f, 1.f, 8.f, 0.f, 0, 1.5f, TraitTwoHanded | TraitFrost },
		{ TEXT("Kostur burzy"), TEXT("icon_w_stormstaff"), TEXT("arm_stormstaff"), TEXT("Pioruny w zestawie, uziemienie osobno."), 3, 1300, 225, 3, 2.2f, 1.05f, 1.f, 12.f, 30.f, 0, 1.6f, TraitTwoHanded | TraitShock },
		{ TEXT("Gwiezdna różdżka"), TEXT("icon_w_starwand"), TEXT("arm_starwand"), TEXT("Brokat nigdy się nie zmyje."), 3, 700, 120, 0, 1.25f, 0.6f, 1.f, 12.f, 20.f, 0, 1.1f, 0 },
		{ TEXT("Szczotka klozetowa"), TEXT("icon_w_brush"), TEXT("arm_brush"), TEXT("Najstraszniejsza różdżka świata. Nikt nie pyta, skąd ją masz."), 3, 280, 30, 0, 1.15f, 0.9f, 1.f, 0.f, 0.f, 0, 1.3f, TraitBleed },
		{ TEXT("Balista ręczna"), TEXT("icon_w_ballista"), TEXT("arm_ballista"), TEXT("Oblężnicza maszyna w wersji kieszonkowej (kieszeń XXL)."), 4, 680, 100, 4, 2.6f, 2.f, 1.f, 5.f, 40.f, 3, 1.f, TraitTwoHanded | TraitBreaker },
		{ TEXT("Proca"), TEXT("icon_w_slingshot"), TEXT("arm_slingshot"), TEXT("Kamyk, guma i złe zamiary."), 4, 130, 10, 0, 0.7f, 0.5f, 1.f, 8.f, 20.f, 0, 1.f, TraitStun },
		{ TEXT("Garłacz"), TEXT("icon_w_blunderbuss"), TEXT("arm_blunderbuss"), TEXT("Huk słychać trzy piętra niżej."), 4, 820, 150, 0, 2.1f, 1.5f, 1.f, 5.f, 20.f, 1, 1.f, TraitTwoHanded | TraitStun | TraitFire },
		{ TEXT("Krótki miecz"), TEXT("icon_w_shortsword"), TEXT("arm_shortsword"), TEXT("W sam raz na schody. Zostawia lewą rękę wolną na sztylet."), 0, 170, 0, 2, 1.3f, 0.78f, 1.2f, 8.f, 15.f, 0, 1.f, 0 },
		{ TEXT("Miecz skrytobójczy"), TEXT("icon_w_assassin"), TEXT("arm_assassin"), TEXT("Długie, ciche, dwuręczne. Sztylet z lewej ręki idzie za pas."), 0, 420, 30, 2, 2.6f, 1.35f, 1.45f, 22.f, 70.f, 0, 1.f, TraitTwoHanded | TraitBreaker },
	};
	const int32 DefaultModel[WeaponCount] = { 0, 4, 11, 15, 19 };
	// pięści/kastety/sztylety/rapier dźgają, topór i miecz tną zamachem, długie bronie walą z potęgą, kusze ładują bełt
	const uint8 ModelAnim[WeaponModelCount] = { AnimStab, AnimStab, AnimStab, AnimStab, AnimSwing, AnimSwing, AnimHeavy, AnimHeavy, AnimHeavy, AnimStab, AnimHeavy,
		AnimRanged, AnimRanged, AnimRanged, AnimRanged, AnimRanged, AnimRanged, AnimRanged, AnimRanged, AnimCrossbow, AnimCrossbow, AnimCrossbow, AnimCrossbow,
		AnimSwing, AnimHeavy, AnimHeavy, AnimStab, AnimRanged,
		AnimSwing, AnimStab, AnimSwing, AnimSwing, AnimStab, AnimHeavy, AnimHeavy, AnimHeavy, AnimHeavy, AnimHeavy, AnimSwing, AnimHeavy, AnimRanged, AnimRanged, AnimRanged, AnimRanged, AnimRanged, AnimRanged, AnimRanged, AnimRanged, AnimRanged, AnimCrossbow, AnimRanged, AnimCrossbow, AnimSwing, AnimHeavy };
	const TCHAR* WeaponGroupNames[WeaponCount] = { TEXT("Lekka broń"), TEXT("Ciężka broń"), TEXT("Łuki"), TEXT("Różdżki"), TEXT("Kusze") };

	const int32 SpellFamily[SpellCount] = { 0, 3, 3, 0, 1, 2, 0, 4, 3, 1, 1, 2, 3, 4,
		1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 0, 0 };
	const int32 SpellPrice[SpellCount] = { 0, 300, 340, 420, 380, 320, 400, 340, 480, 320, 420, 420, 900, 520,
		300, 340, 460, 360, 480, 1800, 340, 300, 460, 360, 480, 1800, 320, 420, 460, 700, 620, 1800, 460, 340, 360, 620, 300, 1600, 360, 600 };

	const TCHAR* ClassGearNames[4][SlotCount] = {
		{ TEXT("Hełm krzyżowca"), TEXT("Pancerz płytowy"), TEXT("Żelazne nagolenniki"), TEXT("Medalion zakonu"), TEXT("Sygnet rycerza"), TEXT("Tarcza zakonu") },
		{ TEXT("Kaptur cienia"), TEXT("Skórzany kaftan"), TEXT("Ciche buty"), TEXT("Amulet złodzieja"), TEXT("Pierścień trucizny"), TEXT("Puklerz łotra") },
		{ TEXT("Spiczasty kapelusz"), TEXT("Szata maga"), TEXT("Sandały pielgrzyma"), TEXT("Amulet many"), TEXT("Pierścień żywiołów"), TEXT("Tarcza runiczna") },
		{ TEXT("Kaptur tropiciela"), TEXT("Kurta myśliwego"), TEXT("Buty zwiadowcy"), TEXT("Kieł wilka"), TEXT("Pierścień sokoła"), TEXT("Tarcza z kory") },
	};
	const uint8 ClassGearStats[4][2] = { { Armor, MaxHealth }, { CritChance, CritDamage }, { SpellPower, MaxMana }, { RangedDamage, Pierce } };

	const TCHAR* HelmetLookNames[HelmetLooks + 1] = { TEXT(""), TEXT("Hełm garnczkowy"), TEXT("Złoty hełm"), TEXT("Kaptur cienia"), TEXT("Kaptur tropiciela"),
		TEXT("Kapelusz maga"), TEXT("Rogaty hełm"), TEXT("Kapelusz arcymaga"), TEXT("Smoczy hełm"),
		TEXT("Skrzydlaty hełm paladyna"), TEXT("Rogaty kaptur mroku"), TEXT("Wilczy łeb"), TEXT("Lodowa korona"), TEXT("Gogle burzy"), TEXT("Maska zabójcy") };
	const TCHAR* ChestLookNames[ChestLooks + 1] = { TEXT(""), TEXT("Zbroja płytowa"), TEXT("Złota zbroja"), TEXT("Skórzany kaftan"), TEXT("Szata maga"),
		TEXT("Kurta myśliwego"), TEXT("Czarna zbroja"), TEXT("Szata arcymaga"), TEXT("Smocza zbroja"),
		TEXT("Biała zbroja paladyna"), TEXT("Szata mroku"), TEXT("Wilcza skóra i pasy"), TEXT("Lodowa szata"), TEXT("Płaszcz burzy"), TEXT("Strój zabójcy") };
	const TCHAR* BootLookNames[BootLooks + 1] = { TEXT(""), TEXT("Stalowe buty"), TEXT("Złote buty"), TEXT("Skórzane buty"), TEXT("Czarne buty"), TEXT("Smocze buty"),
		TEXT("Buty arcymaga") };
	const TCHAR* ShieldLookNames[ShieldLooks + 1] = { TEXT(""), TEXT("Drewniana okrągła"), TEXT("Herbowa"), TEXT("Okuta żelazem"), TEXT("Puklerz"), TEXT("Wieżowa"),
		TEXT("Złota słoneczna"), TEXT("Czarna z czaszką"), TEXT("Runiczna"),
		TEXT("Pas z nożami"), TEXT("Bomba dymna"), TEXT("Haki na linie"), TEXT("Księga"), TEXT("Kryształowa kula"), TEXT("Krążące runy"), TEXT("Kołczan"), TEXT("Złoty kołczan"), TEXT("Róg myśliwski"),
		TEXT("Relikt strażnika"), TEXT("Relikt berserkera"), TEXT("Relikt zabójcy"), TEXT("Relikt akrobaty"), TEXT("Relikt piromanty"), TEXT("Relikt kriomanty"), TEXT("Relikt snajpera"), TEXT("Relikt łowcy"),
		TEXT("Relikt paladyna"), TEXT("Relikt szermierza"), TEXT("Relikt gwardzisty"), TEXT("Relikt czarnoksiężnika"), TEXT("Relikt łowcy cieni"), TEXT("Relikt burzownika"),
		TEXT("Ogniste groty"), TEXT("Lodowe groty"), TEXT("Wybuchowe groty"), TEXT("Zatrute groty"), TEXT("Groty z rykoszetem"),
		TEXT("Drugi sztylet"), TEXT("Sztylet żmii"), TEXT("Lewak"), TEXT("Krwawy nóż"), TEXT("Łamacz mieczy"), TEXT("Krótki miecz"), TEXT("Żądło Czarnej Listy"), TEXT("Pióro Ikara"), TEXT("Ostrze z Cienia") };

	int32 LookCount(uint8 Slot)
	{
		return Slot == Helmet ? HelmetLooks : (Slot == Chest ? ChestLooks : (Slot == Boots ? BootLooks : (Slot == OffHand ? ShieldLooks : 0)));
	}

	const TCHAR* LookName(uint8 Slot, int32 Look)
	{
		const int32 L = FMath::Clamp(Look, 1, FMath::Max(1, LookCount(Slot)));
		return Slot == Helmet ? HelmetLookNames[L] : (Slot == Chest ? ChestLookNames[L] : (Slot == Boots ? BootLookNames[L] : (Slot == OffHand ? ShieldLookNames[L] : TEXT(""))));
	}

	const FRiddle Riddles[RiddleCount] = {
		{ TEXT("Rano chodzi na czterech nogach, w południe na dwóch, wieczorem na trzech. Co to?"), { TEXT("Człowiek"), TEXT("Pies"), TEXT("Stół"), TEXT("Krzesło bujane") }, 0 },
		{ TEXT("Im więcej go zabierasz, tym większy się staje. Co to?"), { TEXT("Dług"), TEXT("Dół"), TEXT("Cień"), TEXT("Apetyt") }, 1 },
		{ TEXT("Ma klucze, ale nie otwiera żadnych drzwi. Co to?"), { TEXT("Woźny"), TEXT("Zamek"), TEXT("Pianino"), TEXT("Mapa") }, 2 },
		{ TEXT("Co ma oczy, a nie widzi?"), { TEXT("Ziemniak"), TEXT("Sowa w nocy"), TEXT("Kret"), TEXT("Lustro") }, 0 },
		{ TEXT("Co jest lżejsze od piórka, a nie utrzyma go najsilniejszy wojownik dłużej niż kilka minut?"), { TEXT("Oddech"), TEXT("Myśl"), TEXT("Bańka"), TEXT("Iskra") }, 0 },
		{ TEXT("Mówię bez ust, słyszę bez uszu, budzę się z wiatrem. Czym jestem?"), { TEXT("Duchem"), TEXT("Echem"), TEXT("Dzwonem"), TEXT("Plotką") }, 1 },
		{ TEXT("Co zawsze idzie, a nigdy nie przychodzi?"), { TEXT("Jutro"), TEXT("Pociąg"), TEXT("Zima"), TEXT("Odpowiedź") }, 0 },
		{ TEXT("Ile miesięcy ma 28 dni?"), { TEXT("Jeden"), TEXT("Dwa"), TEXT("Sześć"), TEXT("Wszystkie") }, 3 },
		{ TEXT("Co robi się mokre, gdy wyciera?"), { TEXT("Gąbka"), TEXT("Ręcznik"), TEXT("Deszcz"), TEXT("Mop") }, 1 },
		{ TEXT("Czego jest pełno w domu, a nie da się tego złapać?"), { TEXT("Kurzu"), TEXT("Myszy"), TEXT("Cieni"), TEXT("Zapachu") }, 2 },
		{ TEXT("Co ma szyję, ale nie ma głowy?"), { TEXT("Butelka"), TEXT("Żyrafa"), TEXT("Szalik"), TEXT("Rycerz bez hełmu") }, 0 },
		{ TEXT("Co można złamać, choć nikt tego nie dotknął?"), { TEXT("Lód"), TEXT("Obietnicę"), TEXT("Chleb"), TEXT("Kość") }, 1 },
		{ TEXT("Co ma jedno oko, ale nic nie widzi?"), { TEXT("Cyklop"), TEXT("Igła"), TEXT("Pirat"), TEXT("Huragan") }, 1 },
		{ TEXT("Kot ma cztery łapy. Ile łap ma pięć kotów i jeden kogut?"), { TEXT("20"), TEXT("22"), TEXT("24"), TEXT("26") }, 1 },
		{ TEXT("Co rośnie, gdy pada deszcz, a znika, gdy wyjdzie słońce?"), { TEXT("Kałuża"), TEXT("Grzyb"), TEXT("Chmura"), TEXT("Tęcza") }, 0 },
		{ TEXT("Im jest go więcej, tym mniej widzisz. Co to?"), { TEXT("Ciemność"), TEXT("Światło"), TEXT("Złoto"), TEXT("Mgła") }, 0 },
	};
	const TCHAR* PetNames[PetCount] = { TEXT("piesek Burek"), TEXT("królik Puszek"), TEXT("lisek Rudek"), TEXT("kaczuszka Kwacia") };
	const TCHAR* PetArt[PetCount] = { TEXT("pet_dog"), TEXT("pet_rabbit"), TEXT("pet_fox"), TEXT("pet_duck") };
}
