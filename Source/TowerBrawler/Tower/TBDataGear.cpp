// Tower Brawler – v23: ścieżki umiejętności, kuźnia, przedmioty drugiej ręki, relikty i komplety klas.
#include "TBData.h"

namespace TBData
{
#define NS NoStat
	const TCHAR* ActionKeys[ActionSlots] = { TEXT("1"), TEXT("2"), TEXT("3"), TEXT("4"), TEXT("5"), TEXT("R") };

	// umiejętność i poziom postaci, od którego można ją wziąć
	const FPathStep SkillPaths[5][PathLength] = {
		{ { Spark, 1 }, { SkyDive, 2 }, { Heal, 4 }, { Blink, 6 }, { SecondWind, 9 }, { -1, 0 }, { -1, 0 }, { -1, 0 }, { -1, 0 } },
		{ { ShieldBash, 1 }, { LeapSlam, 2 }, { Quake, 4 }, { WarCry, 6 }, { HolyShield, 8 }, { StoneSpikes, 10 }, { WarBanner, 13 }, { Whirl, 16 }, { Judgement, 20 } },
		{ { KnifeFan, 1 }, { ShadowStep, 2 }, { PoisonBlades, 4 }, { SmokeBomb, 6 }, { PoisonCloud, 8 }, { DeathMark, 11 }, { Drain, 14 }, { BladeStorm, 20 }, { -1, 0 } },
		{ { IceSpears, 1 }, { FireWall, 2 }, { Fireball, 3 }, { FrostNova, 5 }, { ChainLightning, 7 }, { ArcaneOrb, 10 }, { TimeWarp, 13 }, { BlackHole, 16 }, { DoomBeam, 20 } },
		{ { BackShot, 1 }, { ExplosiveTrap, 2 }, { Volley, 4 }, { FrostArrow, 6 }, { ArrowRain, 8 }, { Falcon, 11 }, { SniperShot, 14 }, { Turret, 20 }, { -1, 0 } },
	};

	const FRuneDef Runes[RuneTypes] = {
		{ TEXT("Puste miejsce"), TEXT("Wbij tu runę."), 90, 84, 110 },
		{ TEXT("Runa ognia"), TEXT("Trafienia podpalają na 3 s."), 255, 120, 50 },
		{ TEXT("Runa lodu"), TEXT("+8% szans na zamrożenie wroga."), 120, 210, 255 },
		{ TEXT("Runa burzy"), TEXT("+8% szans na piorun przy trafieniu."), 170, 150, 255 },
		{ TEXT("Runa jadu"), TEXT("Trafienia zatruwają. +15% obrażeń z trucizny i krwi."), 130, 230, 90 },
		{ TEXT("Runa krwi"), TEXT("+2% kradzieży życia."), 230, 60, 80 },
		{ TEXT("Runa młota"), TEXT("+25% łamania gardy bossów."), 240, 190, 90 },
		{ TEXT("Runa oka"), TEXT("+6% krytyka i +15% siły krytyka."), 255, 240, 140 },
		{ TEXT("Runa wiatru"), TEXT("+8% szybkości ataku i +3% pośpiechu umiejętności."), 170, 255, 210 },
	};

	int32 ForgeChance(int32 Plus)
	{
		static const int32 Table[MaxWeaponPlus] = { 100, 100, 100, 95, 90, 82, 74, 66, 58, 50, 44, 38, 32, 27, 22 };
		return Table[FMath::Clamp(Plus, 0, MaxWeaponPlus - 1)];
	}

	const FOffhandDef Offhands[4][OffhandCount] = {
		{ { TEXT("Tarcza zakonu"), 2, Armor, 5.f, MaxHealth, 15.f }, { TEXT("Tarcza wieżowa"), 5, Armor, 8.f, Knockback, 15.f }, { TEXT("Tarcza słońca"), 6, MaxHealth, 25.f, Stagger, 12.f } },
		{ { TEXT("Drugi sztylet"), BladeDagger, CritChance, 4.f, QuickDamage, 8.f }, { TEXT("Sztylet żmii"), BladeViper, DotDamage, 18.f, CritChance, 3.f }, { TEXT("Lewak"), BladeParry, Armor, 4.f, Stagger, 14.f },
			{ TEXT("Krwawy nóż"), BladeBlood, LifeSteal, 2.f, CritDamage, 20.f }, { TEXT("Łamacz mieczy"), BladeBreaker, Stagger, 20.f, BossDamage, 6.f }, { TEXT("Krótki miecz do lewej"), BladeShort, MeleeDamage, 14.f, HeavyDamage, 10.f } },
		{ { TEXT("Księga zaklęć"), 12, SpellPower, 12.f, MaxMana, 20.f }, { TEXT("Kryształowa kula"), 13, SpellPower, 9.f, SkillHaste, 6.f }, { TEXT("Krążące runy"), 14, ManaRegen, 1.5f, SplashRadius, 12.f } },
		{ { TEXT("Kołczan zwiadowcy"), AmmoPlain, RangedDamage, 10.f, AttackSpeed, 5.f }, { TEXT("Złote groty"), AmmoGold, RangedDamage, 12.f, Pierce, 1.f }, { TEXT("Ogniste groty"), AmmoFire, RangedDamage, 7.f, DotDamage, 15.f },
			{ TEXT("Lodowe groty"), AmmoIce, RangedDamage, 6.f, CritChance, 3.f }, { TEXT("Wybuchowe groty"), AmmoBlast, RangedDamage, 5.f, SplashRadius, 10.f }, { TEXT("Zatrute groty"), AmmoVenom, DotDamage, 20.f, AttackSpeed, 4.f },
			{ TEXT("Groty z rykoszetem"), AmmoBounce, RangedDamage, 8.f, CritDamage, 15.f } },
	};

	uint8 OffhandKind(int32 Look)
	{
		if (Look >= BladeDagger && Look <= BladeShadow)
		{
			return OffhandBlade;
		}
		return Look == AmmoPlain || Look == AmmoGold || (Look >= AmmoFire && Look <= AmmoBounce) ? OffhandAmmo : OffhandCharm;
	}

	const TCHAR* OffhandNote(int32 Look)
	{
		switch (Look)
		{
		case AmmoPlain: return TEXT("Strzały i bełty: porządne, proste, bez niespodzianek.");
		case AmmoGold: return TEXT("Strzały i bełty: przebijają jednego wroga więcej.");
		case AmmoFire: return TEXT("Strzały i bełty: podpalają trafionych.");
		case AmmoIce: return TEXT("Strzały i bełty: czasem zamrażają, bossa spowalniają.");
		case AmmoBlast: return TEXT("Strzały i bełty: wybuchają przy trafieniu.");
		case AmmoVenom: return TEXT("Strzały i bełty: trują długo i brzydko.");
		case AmmoBounce: return TEXT("Strzały i bełty: odbijają się do następnego wroga.");
		case BladeViper: return TEXT("Druga broń: jej cios zatruwa.");
		case BladeParry: return TEXT("Druga broń: okno parowania dłuższe o połowę.");
		case BladeBlood: return TEXT("Druga broń: jej cios leczy.");
		case BladeBreaker: return TEXT("Druga broń: jej cios mocno łamie gardę.");
		case BladeShort: return TEXT("Druga broń: cięższa, więc drugi cios bije mocniej.");
		default: return OffhandKind(Look) == OffhandBlade ? TEXT("Druga broń: ręce biją na zmianę, a cios jest podwójny.") : nullptr;
		}
	}

	const TCHAR* OffhandArm(int32 Look)
	{
		static const TCHAR* Arms[] = { TEXT("arm_off_dagger"), TEXT("arm_off_viper"), TEXT("arm_off_main"), TEXT("arm_off_blood"), TEXT("arm_off_breaker"), TEXT("arm_off_short"),
			TEXT("arm_off_list"), TEXT("arm_off_feather"), TEXT("arm_off_shadow") };
		return Arms[FMath::Clamp(Look - BladeDagger, 0, 8)];
	}

	const FRelicDef Relics[SpecCount] = {
		{ TEXT("Brama Twierdzy"), TEXT("Drzwi od zamku. Zamek już ich nie potrzebuje."), 18, Armor, 14.f, MaxHealth, 60.f, FlagThorns | FlagBlockThorns },
		{ TEXT("Czaszka Wodza"), TEXT("Kłóci się z tobą, kogo uderzyć najpierw."), 19, MeleeDamage, 30.f, LifeSteal, 4.f, FlagLastStand },
		{ TEXT("Żądło Czarnej Listy"), TEXT("Na ostrzu są imiona. Twoje jest wykreślone. Na razie."), BladeList, CritDamage, 70.f, CritChance, 8.f, FlagExecute },
		{ TEXT("Pióro Ikara"), TEXT("Instrukcja: trzymać z dala od słońca."), BladeFeather, JumpPower, 6.f, HookCharges, 1.f, FlagDoubleJump | FlagAirDashTwice },
		{ TEXT("Serce Wulkanu"), TEXT("Bulgocze, gdy się denerwujesz."), 22, SpellPower, 28.f, SplashRadius, 30.f, FlagExplodeOnKill },
		{ TEXT("Zamarznięta Łza"), TEXT("Płakała nad nią sama zima."), 23, SpellPower, 24.f, SkillDuration, 30.f, FlagManaOnKill },
		{ TEXT("Szklane Oko"), TEXT("Widzi cel, zanim on zobaczy ciebie."), 24, CritDamage, 90.f, BossDamage, 15.f, FlagHeadshot },
		{ TEXT("Sokół Edward"), TEXT("Pracuje na umowę zlecenie."), 25, CompanionPower, 60.f, RangedDamage, 20.f, FlagMultishot },
		{ TEXT("Dzwon Świtu"), TEXT("Budzi umarłych i sąsiadów."), 26, SpellPower, 18.f, Regen, 3.f, FlagSecondLife },
		{ TEXT("Lewak Pojedynku"), TEXT("Druga ręka też chce się bić. I to jak."), BladeParry, AttackSpeed, 15.f, CritChance, 8.f, FlagComboFinisher },
		{ TEXT("Bęben Armii"), TEXT("Gra tylko marsze. Bardzo głośno."), 28, Stagger, 40.f, RangedDamage, 20.f, FlagShockwave },
		{ TEXT("Księga Bez Dna"), TEXT("Czyta ciebie, gdy śpisz."), 29, SpellPower, 25.f, LifeSteal, 5.f, FlagManaOnKill },
		{ TEXT("Ostrze z Cienia"), TEXT("Im jaśniej świeci, tym mniej widać."), BladeShadow, DotDamage, 60.f, CritChance, 8.f, FlagBackstab },
		{ TEXT("Słoik Piorunów"), TEXT("Nie otwierać w wannie."), 31, SkillHaste, 12.f, SpellPower, 20.f, FlagLightning },
	};

	const FSetDef Sets[SpecCount] = {
		{ TEXT("Mur Północy"), 1, 1, 1, { TEXT("Hełm Muru"), TEXT("Płyta Muru"), TEXT("Buty Muru") }, Armor, 8.f, MaxHealth, 70.f, FlagThorns },
		{ TEXT("Wilcza Furia"), 11, 11, 3, { TEXT("Wilczy Łeb"), TEXT("Pasy Furii"), TEXT("Łapy Wilka") }, LifeSteal, 3.f, MeleeDamage, 35.f, FlagBerserker },
		{ TEXT("Cisza"), 14, 14, 4, { TEXT("Maska Ciszy"), TEXT("Strój Ciszy"), TEXT("Kroki Ciszy") }, CritChance, 7.f, CritDamage, 60.f, FlagBackstab },
		{ TEXT("Cyrk Wiatru"), 4, 3, 3, { TEXT("Czapka Wiatru"), TEXT("Kaftan Wiatru"), TEXT("Trampki Wiatru") }, MoveSpeed, 8.f, AttackSpeed, 18.f, FlagAirDashTwice },
		{ TEXT("Pożoga"), 5, 7, 5, { TEXT("Kapelusz Pożogi"), TEXT("Szata Pożogi"), TEXT("Buty Pożogi") }, SpellPower, 15.f, DotDamage, 60.f, FlagExplodeOnKill },
		{ TEXT("Wieczna Zima"), 12, 12, 1, { TEXT("Korona Zimy"), TEXT("Szata Zimy"), TEXT("Buty Zimy") }, SkillDuration, 20.f, SpellPower, 30.f, 0 },
		{ TEXT("Jeden Strzał"), 3, 5, 3, { TEXT("Kaptur Strzału"), TEXT("Kurta Strzału"), TEXT("Buty Strzału") }, CritDamage, 40.f, RangedDamage, 35.f, FlagHeadshot },
		{ TEXT("Dzika Knieja"), 4, 5, 3, { TEXT("Kaptur Kniei"), TEXT("Kurta Kniei"), TEXT("Buty Kniei") }, AttackSpeed, 10.f, CompanionPower, 50.f, FlagMultishot },
		{ TEXT("Światło Świtu"), 9, 9, 2, { TEXT("Hełm Świtu"), TEXT("Zbroja Świtu"), TEXT("Buty Świtu") }, Regen, 2.f, SpellPower, 30.f, FlagSecondLife },
		{ TEXT("Pojedynek"), 2, 2, 2, { TEXT("Hełm Pojedynku"), TEXT("Kirys Pojedynku"), TEXT("Buty Pojedynku") }, CritChance, 6.f, AttackSpeed, 20.f, FlagComboFinisher },
		{ TEXT("Garnizon"), 6, 6, 4, { TEXT("Hełm Garnizonu"), TEXT("Pancerz Garnizonu"), TEXT("Buty Garnizonu") }, Stagger, 25.f, RangedDamage, 25.f, FlagShockwave },
		{ TEXT("Pakt"), 10, 10, 4, { TEXT("Kaptur Paktu"), TEXT("Szata Paktu"), TEXT("Buty Paktu") }, LifeSteal, 3.f, SpellPower, 35.f, FlagManaOnKill },
		{ TEXT("Nocny Łów"), 14, 5, 4, { TEXT("Maska Łowu"), TEXT("Kurta Łowu"), TEXT("Buty Łowu") }, DotDamage, 35.f, CritChance, 12.f, FlagBackstab },
		{ TEXT("Oko Cyklonu"), 13, 13, 6, { TEXT("Gogle Cyklonu"), TEXT("Płaszcz Cyklonu"), TEXT("Buty Cyklonu") }, SkillHaste, 8.f, SpellPower, 25.f, FlagLightning },
	};
	const TCHAR* SlotIcons24[SlotSymbols] = { TEXT("icon_cheese"), TEXT("icon_potion"), TEXT("icon_grenade"), TEXT("icon_w_sword"), TEXT("icon_cow") };
	const float SlotThree[SlotSymbols] = { 3.f, 5.f, 7.f, 10.f, 25.f };
	const float SlotTwo[SlotSymbols] = { 1.f, 1.f, 1.4f, 1.8f, 3.f };
	const TCHAR* SnailNames[4] = { TEXT("Rakieta"), TEXT("Pan Tadeusz"), TEXT("Kebab"), TEXT("Grażyna") };

	const FNoteDef Notes[NoteCount] = {
		{ TEXT("Dziennik, strona 1"), TEXT("Mam na imię Wit. Wchodzę na wieżę, bo zabrała mi sąsiadów, psa i drabinę. Najbardziej żal drabiny. Teraz muszę iść schodami.") },
		{ TEXT("Dziennik, strona 9"), TEXT("Na każdym poziomie siedzi boss i pilnuje przejścia. Miesiąc temu był tu zwykły szczur. Serce Wieży robi z małych rzeczy duże. Dlatego nie wchodzę w sandałach.") },
		{ TEXT("Dziennik, strona 17"), TEXT("Grzyby powiedziały, że skończę źle. Zapytałem, skąd wiedzą. Odpowiedziały: \"rosliśmy na poprzednim\".") },
		{ TEXT("Dziennik, strona 24"), TEXT("Spotkałem czarownika. Płakał nad wózkiem dziecięcym. Kiedy mnie zauważył, zamienił mi czapkę w żabę. Żaba została ze mną. Nazywa się Czapka.") },
		{ TEXT("Dziennik, strona 31"), TEXT("Mroźny Rycerz pokazał mi zamrożoną wieś. Powiedział, że to dla ich dobra. Policzyłem ludzi. Jednej osoby brakowało: jego córki.") },
		{ TEXT("Dziennik, strona 40"), TEXT("W hucie topią strach. Zostawiłem im swój. Od razu lżej, tylko teraz nie boję się krawędzi i to jest problem.") },
		{ TEXT("Dziennik, strona 52"), TEXT("Sfinks zapytał mnie, co ma cztery nogi i patrzy z góry. Powiedziałem: stół. Nie. KROWA. Zawsze krowa. Dlaczego wszyscy mówią tu o krowie?") },
		{ TEXT("Dziennik, strona 60"), TEXT("W lodzie widziałem siebie na tronie. Podobało mi się. To mnie przestraszyło bardziej niż golem.") },
		{ TEXT("Dziennik, strona 71"), TEXT("Bogdan sprzedał mi mapę wieży. Mapa to kreska do góry. Cena uczciwa.") },
		{ TEXT("Dziennik, strona 83"), TEXT("Mury krwawią, bo wieża jest żywa. Bije jej serce. Stoję cicho i słyszę, że bije w rytm moich kroków.") },
		{ TEXT("Dziennik, strona 90"), TEXT("Morwid i Borzymir byli kiedyś przyjaciółmi. Jeden chciał leczyć, drugi pilnować. Obaj kochali tę samą Hankę. Hanka zmarła w czasie zarazy.") },
		{ TEXT("Dziennik, strona 101"), TEXT("Krowa sołtysa NIE wpadła tu przypadkiem. Weszła sama. Po schodach. Sprawdzałem: są ślady kopyt. Prowadzą tylko w górę.") },
		{ TEXT("Dziennik, strona 114"), TEXT("Czapka nauczyła się mówić. Mówi \"zawróć\". Dobra żaba. Nie zawrócę.") },
		{ TEXT("Dziennik, strona 128"), TEXT("Jestem tuż pod szczytem. Serce pyta mnie, czego chcę. Nie wiem, co odpowiedzieć. Jeśli czytasz tę kartkę, to wymyśl odpowiedź WCZEŚNIEJ ode mnie.") },
		{ TEXT("Dziennik, ostatnia strona"), TEXT("Nie wybrałem. Stałem tam całą noc i nie wybrałem. Teraz chodzę między piętrami w kapturze i zlecam ludziom głupie zadania. Pomaga na nudę. Powodzenia. W.") },
	};
#undef NS
}
