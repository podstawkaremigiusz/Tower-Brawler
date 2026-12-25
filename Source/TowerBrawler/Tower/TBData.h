// Tower Brawler – dane gry: bronie, przedmioty, statystyki, drzewko umiejętności, ekwipunek, wrogowie.
// Zmieniając liczby tutaj, balansujesz grę bez ruszania reszty kodu.
#pragma once

#include "CoreMinimal.h"

namespace TBData
{
	// ---------- bronie
	enum EWeapon : uint8 { Fists, Axe, Bow, Wand, Crossbow, WeaponCount };

	struct FWeaponDef
	{
		const TCHAR* Name;
		const TCHAR* Icon;
		const TCHAR* Description;
		int32 Price;
		bool bMelee;
		float Damage;
		float Cooldown;          // sekundy między atakami
		float Range;             // zasięg ciosu wręcz (px)
		float ArcDegrees;        // szerokość łuku ciosu wręcz
		float ProjectileSpeed;   // px/s
		float ProjectileGravity; // px/s^2
		int32 Pierce;            // ilu wrogów przebije pocisk
		float SplashRadius;      // promień wybuchu (0 = brak)
		uint8 ProjectileType;    // 0 strzała, 1 bełt, 2 kula ognia
	};
	extern const FWeaponDef Weapons[WeaponCount];
	extern const TCHAR* WeaponHowTo[WeaponCount];

	// ---------- statystyki (umiejętności i ekwipunek dodają do nich wartości)
	enum EStat : uint8
	{
		MaxHealth, Armor, MeleeDamage, RangedDamage, CritChance, CritDamage, AttackSpeed, MoveSpeed,
		JumpPower, DashCooldown, Regen, LifeSteal, GoldFind, XpGain, PotionPower, ChargeSpeed,
		SplashRadius, Pierce, Knockback, MistResist, SpecialCooldown, PickupRange, QuickDamage, HeavyDamage, MaxMana, ManaRegen, SpellPower,
		SkillHaste, Stagger, DotDamage, BossDamage, HookCharges, CompanionPower, SkillDuration,
		StatCount, NoStat = 255
	};

	struct FStatDef
	{
		const TCHAR* Name;
		const TCHAR* Suffix;     // dopisek po liczbie, np. "% obrażeń wręcz"
		float ItemBase;          // typowa wartość na przedmiocie (przed skalowaniem)
	};
	extern const FStatDef Stats[StatCount];

	/** Specjalne efekty (bity). */
	enum EFlag : uint32
	{
		FlagDoubleJump = 1u << 0,
		FlagMultishot = 1u << 1,
		FlagSecondLife = 1u << 2,
		FlagLightning = 1u << 3,      // trafienia czasem przywołują piorun
		FlagPhoenix = 1u << 4,        // przy niskim HP wybuch ognia i leczenie
		FlagExtraPotion = 1u << 5,    // +2 miejsca w sakiewce
		FlagAirDashTwice = 1u << 6,
		FlagThorns = 1u << 7,         // wrogowie, którzy cię dotkną, obrywają
		FlagFistHeal = 1u << 8,
		FlagExecute = 1u << 9,        // wrogowie poniżej 15% HP giną od razu
		FlagShockwave = 1u << 10,     // dalszy zasięg i odrzut ciosów wręcz
		FlagBerserker = 1u << 11,
		FlagLucky = 1u << 12,         // ruletka wypłaca +25%
		FlagChain = 1u << 13,         // Bełt burzy przeskakuje na kolejnych wrogów
		FlagSpecialPlus = 1u << 14,   // ulepszony atak specjalny (ustawiane przez gałąź broni)
		FlagComboFinisher = 1u << 15, // co trzeci szybki atak z rzędu jest podwójny
		FlagSlideMaster = 1u << 16,   // ślizg dłuższy, rani i zrzuca także dużych wrogów
		FlagHeavyCrit = 1u << 17,     // mocne ataki zawsze trafiają krytycznie
		FlagHeavyWave = 1u << 18,     // w pełni naładowany atak wypuszcza falę mocy
		FlagBackstab = 1u << 19,      // cios w plecy wroga: +60% obrażeń
		FlagBlockThorns = 1u << 20,   // zablokowany cios rani napastnika
		FlagManaOnKill = 1u << 21,    // zabicie wroga oddaje manę
		FlagHeadshot = 1u << 22,      // pociski z daleka zawsze trafiają krytycznie
		FlagExplodeOnKill = 1u << 23, // pokonany wróg wybucha i rani sąsiadów
		FlagLastStand = 1u << 24,     // poniżej 30% życia +40% obrażeń
	};
	constexpr int32 FlagCount = 25;
	extern const TCHAR* FlagNames[FlagCount];

	// ---------- przedmioty u sprzedawcy (zużywalne i ulepszenia)
	enum EItem : uint8 { Potion, Heart, Sharpen, ArmorUp, Grenade, IceGrenade, GrenadeBelt, PotionBelt, ManaCrystal, SpellTome, RuneStone, ItemCount };
	constexpr int32 VendorItemCount = 8;      // u sprzedawcy; reszta (kryształ, księga, kamień) u mistrza czarów

	struct FItemDef
	{
		const TCHAR* Name;
		const TCHAR* Icon;
		const TCHAR* Description;
		int32 BasePrice;
		int32 PriceStep;         // o ile drożeje po każdym zakupie
		int32 MaxLevel;          // 0 = bez limitu
	};
	extern const FItemDef Items[ItemCount];
	extern const TCHAR* ItemHowTo[ItemCount];

	// ---------- drzewko umiejętności
	// Gałęzie 0-3 to ogólne drzewka (po 8 umiejętności z rozwidleniami),
	// gałęzie 4-8 należą do broni (po 4 umiejętności, pierwsza daje atak specjalny).
	constexpr int32 GeneralBranches = 4;
	constexpr int32 TechniqueBranch = GeneralBranches + WeaponCount;   // 9: szybki i mocny atak, ślizg
	constexpr int32 ClassBranchFirst = TechniqueBranch + 1;               // 10-13: Rycerz, Łotrzyk, Mag, Strzelec
	constexpr int32 MasteryBranchFirst = ClassBranchFirst + 4;           // 14-17: Przetrwanie, Furia, Fortuna, Arkana
	constexpr int32 BranchCount = MasteryBranchFirst + 4;

	struct FSkillDef
	{
		const TCHAR* Name;
		const TCHAR* Icon;
		const TCHAR* Description;  // co daje
		const TCHAR* HowTo;        // jak tego używać
		int32 Cost;
		int32 Requires;            // wymagana umiejętność (-1 = brak)
		int32 RequiresAlt;         // albo ta (-1 = brak)
		int32 Branch;
		int32 Column;              // 0, 1, 2 w gałęzi ogólnej (dla broni zawsze 1)
		int32 Tier;                // 0 = dół drzewka
		uint8 Stat1;
		float Value1;
		uint8 Stat2;
		float Value2;
		uint32 Flags;
	};
	constexpr int32 SkillCount = 100;
	constexpr int32 ClassSkillFirst = 60;     // po 5 umiejętności na klasę bazową
	inline int32 SkillFamily(int32 Skill) { return (Skill >= ClassSkillFirst && Skill < ClassSkillFirst + 20) ? (Skill - ClassSkillFirst) / 5 + 1 : 0; }
	extern const FSkillDef Skills[SkillCount];
	extern const TCHAR* BranchNames[BranchCount];

	/** Pierwsza umiejętność gałęzi broni (atak specjalny). */
	inline int32 WeaponSkill(int32 Weapon, int32 Tier) { return 32 + Weapon * 4 + Tier; }
	inline int32 SkillWeapon(int32 Skill) { return (Skill >= 32 && Skill < 52) ? (Skill - 32) / 4 : -1; }

	// ---------- v23: wielkie drzewko: 100 umiejętności wyżej to pierwsze węzły, reszta to małe punkty, koła i kamienie węgielne
	enum EKeystone : uint32
	{
		KeyGlass = 1u << 0, KeyBlood = 1u << 1, KeyCalm = 1u << 2, KeyChaos = 1u << 3, KeyFirst = 1u << 4, KeyMonk = 1u << 5, KeyPack = 1u << 6, KeySky = 1u << 7,
		KeyParry = 1u << 8, KeyTitan = 1u << 9, KeyEcho = 1u << 10, KeyBlade = 1u << 11, KeyClock = 1u << 12, KeyVampire = 1u << 13, KeyMidas = 1u << 14, KeyRhythm = 1u << 15
	};
	struct FTreeNode
	{
		const TCHAR* Name;         // pusty: węzeł to jedna ze 100 umiejętności z tablicy Skills
		const TCHAR* Icon;
		const TCHAR* Description;
		uint8 Kind;                // 0 mały, 1 ważny, 2 kamień węgielny, 3 początek drogi
		float X;
		float Y;
		uint8 Stat1;
		float Value1;
		uint8 Stat2;
		float Value2;
		uint32 Key;
	};
	constexpr int32 TreeNodeCount = 450;
	constexpr int32 TreeEdgeCount = 505;
	constexpr int32 TreeHub = 100;             // środek; zaraz za nim początki dróg czterech klas
	extern const FTreeNode TreeNodes[TreeNodeCount];
	extern const uint16 TreeEdges[TreeEdgeCount][2];

	// ---------- ataki specjalne (klawisz F)
	struct FSpecialDef
	{
		const TCHAR* Name;
		const TCHAR* HowTo;
		float Cooldown;
	};
	extern const FSpecialDef Specials[WeaponCount];

	// ---------- ekwipunek
	enum ESlot : uint8 { Helmet, Chest, Boots, Amulet, Ring, OffHand, SlotCount };
	enum ERarity : uint8 { Common, Rare, Epic, Legendary, RarityCount };
	extern const TCHAR* SlotNames[SlotCount];

	// ---------- v25: samouczek
	enum ELessonId : uint8 { LessonLevel, LessonCamp, LessonTalk, LessonPrison, LessonPet, LessonSeal, LessonBoss, LessonLoot, LessonClass, LessonCount };
	constexpr int32 LessonSteps = 20;          // bit kroków na starcie (karty zajmują bity 0-8)
	constexpr int32 TutorStepCount = 6;
	struct FLesson { const TCHAR* Head; const TCHAR* Text; const TCHAR* Icon; const TCHAR* Key; const TCHAR* KeyText; };
	struct FTutorStep { const TCHAR* Key; const TCHAR* Key2; const TCHAR* Text; };
	extern const FLesson Lessons[LessonCount];
	extern const FTutorStep TutorSteps[TutorStepCount];
	extern const TCHAR* SlotIcons[SlotCount];
	extern const TCHAR* RarityNames[RarityCount];
	extern const TCHAR* SlotBaseNames[SlotCount][4];
	extern const uint8 SlotStatPool[SlotCount][4];
	extern const TCHAR* StatSuffix[StatCount];

	struct FLegendaryDef
	{
		const TCHAR* Name;
		const TCHAR* Story;
		uint8 Slot;
		uint8 Stat1;
		float Value1;
		uint8 Stat2;
		float Value2;
		uint8 Stat3;
		float Value3;
		uint32 Flags;
	};
	constexpr int32 LegendaryCount = 10;
	extern const FLegendaryDef Legendaries[LegendaryCount];

	// ---------- wrogowie
	enum EEnemy : uint8 { Biter, Archer, Bat, Slime, Shield, Bomber, Ghost, Spider, Skeleton, Imp, Mimic, Beetle, Hedgehog, Mole, Pumpkin, Shaman, Pigeon, Gargoyle, EnemyTypeCount };
	inline bool IsFlyer(uint8 Type) { return Type == Bat || Type == Ghost || Type == Imp || Type == Pigeon; }

	struct FEnemyDef
	{
		const TCHAR* Name;
		float Health;
		float ContactDamage;
		float Radius;            // promień trafienia (px)
		int32 Gold;
		int32 FirstFloor;        // od którego piętra się pojawia
		int32 SpawnWeight;
	};
	extern const FEnemyDef Enemies[EnemyTypeCount];

	// ---------- bossowie (co 75 pięter, kolejno w kółko, coraz silniejsi)
	enum EBoss : uint8 { RatKing, StoneGolem, StormWitch, Sphinx, Footballer, FrostKnight, BeastWarlock, Dragon, Bulldozer, Clockmaster, Cow, BossCount };
	constexpr int32 RandomBossCount = 5;   // potem dwaj z finału fabuły i czterej wielcy bossowie
	inline bool IsGreatBoss(int32 Type) { return Type >= Dragon && Type <= Cow; }

	struct FBossDef
	{
		const TCHAR* Name;
		const TCHAR* Title;
		float Health;
		float ContactDamage;
		float Radius;            // promień trafienia
		float CenterOffset;      // środek ciała nad stopami
		int32 Gold;
	};
	extern const FBossDef Bosses[BossCount];

	// ---------- ruletka
	constexpr int32 RoulettePockets = 37;
	extern const int32 RouletteOrder[RoulettePockets];
	bool IsRed(int32 Number);
	enum ERouletteBet : uint8 { BetRed, BetBlack, BetZero, BetEven, BetOdd, BetLow, BetHigh, BetDozen1, BetDozen2, BetDozen3, BetCount };
	extern const TCHAR* RouletteBetNames[BetCount];
	extern const int32 RouletteBetPayout[BetCount];
	bool RouletteBetWins(int32 Bet, int32 Number);

	// ---------- czary (R: czar obecnej klasy, T: czar poprzedniej klasy)
	enum ESpell : uint8
	{
		Spark, Fireball, FrostNova, Heal, HolyShield, PoisonBlades, Blink, Volley, ChainLightning, WarCry, Quake, Drain, MeteorRain, SniperShot,
		ShieldBash, LeapSlam, Whirl, StoneSpikes, WarBanner, Judgement,          // rycerz
		ShadowStep, KnifeFan, SmokeBomb, PoisonCloud, DeathMark, BladeStorm,     // łotrzyk
		IceSpears, FireWall, ArcaneOrb, BlackHole, TimeWarp, DoomBeam,           // mag
		ArrowRain, ExplosiveTrap, FrostArrow, Falcon, BackShot, Turret,          // strzelec
		SkyDive, SecondWind,                                                     // wspólne
		SpellCount
	};
	struct FSpellDef
	{
		const TCHAR* Name;
		const TCHAR* Icon;
		const TCHAR* Description;
		float ManaCost;
		float Cooldown;
		float Stagger;             // jak mocno łamie gardę bossa (pasek pod jego zdrowiem ma 100)
	};
	extern const FSpellDef Spells[SpellCount];

	// ---------- v23: ścieżki umiejętności (J): rząd 0 wspólny, 1-4 klasy bazowe
	constexpr int32 PathLength = 9;
	struct FPathStep { int32 Spell; int32 Level; };
	extern const FPathStep SkillPaths[5][PathLength];
	constexpr int32 ActionSlots = 6;           // 1, 2, 3, 4, 5, R
	extern const TCHAR* ActionKeys[ActionSlots];

	// ---------- klasy (drzewo jak w diep.io: Nowicjusz -> 4 klasy -> 14 specjalizacji z hybrydami -> 14 mistrzostw)
	enum EClass : uint8
	{
		Novice,
		Knight, Rogue, Mage, Ranger,
		Guardian, Berserk, Assassin, Acrobat, Pyromancer, Cryomancer, Sniper, Hunter,
		Paladin, Swordmaster, Warden, Warlock, Shadowhunter, Stormcaller,
		Fortress, Butcher, Shade, Windwalker, Archmage, FrostLord, EagleEye, MasterHunter,
		Crusader, Bladelord, TowerGuard, Lich, Phantom, StormLord,
		ClassCount
	};
	struct FClassDef
	{
		const TCHAR* Name;
		const TCHAR* Description;
		const TCHAR* Icon;
		int32 Tier;
		int32 Parent;              // klasa, z której się wychodzi
		int32 Parent2;             // hybryda: druga klasa-rodzic (-1 = brak)
		uint8 R, G, B;             // kolor klasy (peleryna, drzewo)
		uint8 Stat1;
		float Value1;
		uint8 Stat2;
		float Value2;
		uint8 Stat3;
		float Value3;
		uint32 Flags;
		uint8 Spell;
	};
	extern const FClassDef Classes[ClassCount];
	extern const int32 ClassStarterModel[5];   // broń, którą klasa bazowa dostaje na start
	extern const TCHAR* ClassStyles[5];        // jak walczy klasa bazowa
	extern const int32 ClassLevel[4];         // od którego poziomu można wybrać klasę danego poziomu drzewa
	extern const int32 RingOrder[14];         // kolejność klas 2. i 3. poziomu na kole (jak w diep.io)
	extern const TCHAR* MasterNames[4];       // mistrzowie klas na punktach kontrolnych (różne stroje)
	extern const TCHAR* MasterArt[4];

	// ---------- tempo gry
	constexpr int32 CheckpointEvery = 25;     // co ile pięter punkt kontrolny ze sprzedawcą, czarodziejem i hazardzistą
	constexpr int32 BossEvery = 75;           // co ile pięter boss (na punkcie kontrolnym)
	constexpr int32 SkillPointsPerCheckpoint = 1;
	constexpr float BaseMaxHealth = 100.f;
	constexpr int32 BagSize = 30;

	// ---------- v10: warianty broni u zbrojmistrza
	enum EWeaponTrait : uint32
	{
		TraitTwoHanded = 1u << 0,   // dwuręczna: bez tarczy (bez bloku), za to mocniejsza
		TraitBleed = 1u << 1,       // trafienia powodują krwawienie
		TraitStun = 1u << 2,        // 20% szans na ogłuszenie
		TraitVampire = 1u << 3,     // trafienia leczą
		TraitFire = 1u << 4,        // podpala
		TraitFrost = 1u << 5,       // czasem zamraża
		TraitShock = 1u << 6,       // czasem razi piorunem
		TraitBreaker = 1u << 7,     // mocniej łamie gardę
	};
	constexpr int32 TraitCount = 8;
	extern const TCHAR* TraitNames[TraitCount];

	struct FWeaponModel
	{
		const TCHAR* Name;
		const TCHAR* Icon;
		const TCHAR* Arm;            // grafika ramienia (bez _0/_1)
		const TCHAR* Description;
		uint8 Base;                  // grupa: 0 lekka, 1 ciężka, 2 łuk, 3 różdżka, 4 kusza
		int32 Price;
		int32 MinFloor;
		int32 Family;                // 0 każdy, 1 Rycerz, 2 Łotrzyk, 3 Mag, 4 Strzelec
		float DamageMul;
		float CooldownMul;
		float RangeMul;
		float CritBonus;             // punkty procentowe
		float CritDamageBonus;       // %
		int32 PierceBonus;
		float SplashMul;
		uint32 Traits;
	};
	constexpr int32 WeaponModelCount = 54;
	constexpr int32 HandCrossbowModel = 22;
	constexpr int32 ClawsModel = 29;
	extern const FWeaponModel WeaponModels[WeaponModelCount];
	extern const int32 DefaultModel[WeaponCount];
	enum EAnimStyle : uint8 { AnimRanged, AnimStab, AnimSwing, AnimHeavy, AnimCrossbow };
	extern const uint8 ModelAnim[WeaponModelCount];
	extern const TCHAR* WeaponGroupNames[WeaponCount];

	// ---------- v10: mistrz czarów
	extern const int32 SpellFamily[SpellCount];   // 0 każdy, 1-4 klasa bazowa
	extern const int32 SpellPrice[SpellCount];
	constexpr int32 MaxSpellRank = 5;

	// ---------- v23: kuźnia
	constexpr int32 MaxWeaponPlus = 15;
	constexpr int32 MaxGearPlus = 10;
	enum ERune : uint8 { RuneNone, RuneFire, RuneIce, RuneStorm, RuneVenom, RuneBlood, RuneHammer, RuneEye, RuneWind, RuneTypes };
	struct FRuneDef { const TCHAR* Name; const TCHAR* Description; uint8 R, G, B; };
	extern const FRuneDef Runes[RuneTypes];
	int32 ForgeChance(int32 Plus);             // szansa ulepszenia broni na poziom Plus + 1 (%)

	// ---------- v23: przedmioty klas: druga ręka, relikty specjalizacji i komplety
	struct FOffhandDef { const TCHAR* Name; int32 Look; uint8 Stat1; float Value1; uint8 Stat2; float Value2; };
	constexpr int32 OffhandCount = 7;
	extern const FOffhandDef Offhands[4][OffhandCount];   // rycerz: tarcze, łotrzyk: druga broń, mag: kule i księgi, strzelec: strzały i bełty
	constexpr int32 SpecCount = 14;            // specjalizacje: klasy Guardian .. Stormcaller
	struct FRelicDef { const TCHAR* Name; const TCHAR* Story; int32 Look; uint8 Stat1; float Value1; uint8 Stat2; float Value2; uint32 Flags; };
	extern const FRelicDef Relics[SpecCount];
	struct FSetDef { const TCHAR* Name; int32 HelmetLook; int32 ChestLook; int32 BootLook; const TCHAR* Pieces[3]; uint8 Stat2; float Value2; uint8 Stat3; float Value3; uint32 Flags3; };
	extern const FSetDef Sets[SpecCount];

	// ---------- v10: przedmioty klas u płatnerza
	extern const TCHAR* ClassGearNames[4][SlotCount];

	// ---------- v12: wyglądy zbroi (0 = brak części)
	constexpr int32 HelmetLooks = 14;
	constexpr int32 ChestLooks = 14;
	constexpr int32 BootLooks = 6;
	constexpr int32 ShieldLooks = 45;
	// co leży w drugiej ręce: osłona albo drobiazg, druga broń łotrzyka, strzały i bełty strzelca
	enum EOffhandKind : uint8 { OffhandCharm, OffhandBlade, OffhandAmmo };
	enum EAmmo : uint8 { AmmoPlain = 15, AmmoGold = 16, AmmoFire = 32, AmmoIce, AmmoBlast, AmmoVenom, AmmoBounce };
	enum EBlade : uint8 { BladeDagger = 37, BladeViper, BladeParry, BladeBlood, BladeBreaker, BladeShort, BladeList, BladeFeather, BladeShadow };
	uint8 OffhandKind(int32 Look);
	const TCHAR* OffhandNote(int32 Look);      // jedno zdanie: co robi ta strzała albo ostrze
	const TCHAR* OffhandArm(int32 Look);       // grafika drugiej broni w dłoni
	extern const TCHAR* HelmetLookNames[HelmetLooks + 1];
	extern const TCHAR* ChestLookNames[ChestLooks + 1];
	extern const TCHAR* BootLookNames[BootLooks + 1];
	extern const TCHAR* ShieldLookNames[ShieldLooks + 1];
	int32 LookCount(uint8 Slot);
	const TCHAR* LookName(uint8 Slot, int32 Look);

	// ---------- v13: zagadki sfinksa i zwierzaki do uratowania
	struct FRiddle
	{
		const TCHAR* Question;
		const TCHAR* Answers[4];
		int32 Correct;
	};
	constexpr int32 RiddleCount = 16;
	extern const FRiddle Riddles[RiddleCount];
	constexpr int32 PetCount = 4;
	extern const TCHAR* PetNames[PetCount];
	extern const TCHAR* PetArt[PetCount];

	// ---------- v14: strefy wieży (co 25 pięter wieża wygląda i działa inaczej)
	enum EZone : uint8 { ZoneStone, ZoneLava, ZoneIce, ZoneShroom, ZoneNeon, ZoneSpace, ZoneCount };
	struct FZoneDef
	{
		const TCHAR* Name;
		const TCHAR* Hint;
		uint8 SkyTop[3];
		uint8 SkyBottom[3];
		uint8 Glow[3];           // kolor drobinek i akcentów
	};
	extern const FZoneDef Zones[ZoneCount];
	enum EQteKind : uint8 { QteSong, QteMash, QteFinisher, QteLock, QteJunk };
	constexpr int32 SlotSymbols = 5;
	extern const TCHAR* SlotIcons24[SlotSymbols];
	extern const float SlotThree[SlotSymbols];
	extern const float SlotTwo[SlotSymbols];
	extern const TCHAR* SnailNames[4];
	constexpr int32 NoteCount = 15;
	struct FNoteDef { const TCHAR* Title; const TCHAR* Text; };
	extern const FNoteDef Notes[NoteCount];     // kartki z dziennika poprzednika, jedna na poziom
	enum ETrap : uint8 { TrapSpikes, TrapFire, TrapSaw, TrapBoot, TrapBear, TrapCrusher, TrapBanana };
	constexpr int32 FloorsPerZone = 25;
	// fabuła: 15 poziomów po 75 pięter, każdy z własną strefą i bossem na końcu
	struct FStoryLevel
	{
		const TCHAR* Name;
		const TCHAR* Goal;
		uint8 Zone;
		uint8 Boss;
	};
	constexpr int32 StoryLevelCount = 15;
	constexpr int32 FloorsPerLevel = 75;
	constexpr int32 StoryFinalFloor = StoryLevelCount * FloorsPerLevel;
	extern const FStoryLevel StoryLevels[StoryLevelCount];
	extern bool bStoryZones;     // true w trybie fabularnym: strefa zależy od poziomu
	inline int32 ZoneOf(int32 Floor)
	{
		if (bStoryZones && Floor < StoryFinalFloor)
		{
			return StoryLevels[FMath::Clamp(Floor / FloorsPerLevel, 0, StoryLevelCount - 1)].Zone;
		}
		const int32 Index = FMath::Max(0, Floor) / FloorsPerZone;
		return Index < ZoneCount ? Index : 1 + (Index - 1) % (ZoneCount - 1);   // od 150. piętra strefy lecą w kółko (bez zwykłej)
	}

	// ---------- energetyki (X pije, Z zmienia puszkę)
	constexpr int32 EnergyTypes = 5;
	struct FEnergyDef
	{
		const TCHAR* Name;
		const TCHAR* Icon;
		const TCHAR* Description;
		int32 Price;
		float Duration;
		uint8 Stat1; float Value1;
		uint8 Stat2; float Value2;
		uint8 Stat3; float Value3;
		uint8 R, G, B;
	};
	extern const FEnergyDef Energies[EnergyTypes];
	constexpr int32 MaxCansPerType = 4;

	// ---------- towarzysze
	constexpr int32 CompanionTypes = 6;
	constexpr int32 CompanionMaxLevel = 5;
	enum ECompanion : uint8 { CompFairy, CompPigeon, CompGolem, CompGhost, CompDragon, CompRobot };
	struct FCompanionDef
	{
		const TCHAR* Name;
		const TCHAR* Description;
		int32 Price;
		float Cooldown;
		uint8 R, G, B;
	};
	extern const FCompanionDef Companions[CompanionTypes];

	// ---------- poziomy trudności
	constexpr int32 DifficultyCount = 4;
	struct FDifficultyDef
	{
		const TCHAR* Name;
		const TCHAR* Description;
		float DamageTaken;
		float EnemyHealth;
		float MistSpeed;
		float Reward;            // złoto i doświadczenie
		float Score;
		float EventRate;         // jak często dzieją się szalone zdarzenia
		uint8 R, G, B;
	};
	extern const FDifficultyDef Difficulties[DifficultyCount];

	// ---------- szalone zdarzenia
	enum EEvent : uint8 { EventMeteors, EventLowGravity, EventGoldRain, EventDisco, EventChicken, EventGiant, EventInvasion, EventCount };
	struct FEventDef
	{
		const TCHAR* Name;
		const TCHAR* Hint;
		float Duration;
		int32 FirstFloor;
		uint8 R, G, B;
	};
	extern const FEventDef Events[EventCount];

	// ---------- dialogi z wyborami; relacje: 0 wędrowiec, 1-7 postacie przy sklepach (jak NearbyNpc), 8 opiekunka schroniska
	constexpr int32 RelationCount = 9;
	extern const TCHAR* RelationNames[RelationCount];
	enum EDialogEffect : uint8 { FxNone, FxGold, FxHeal, FxHurt, FxXp, FxPotion, FxEnergy, FxSkillPoint, FxItem, FxSympathy };
	struct FDialogChoice
	{
		const TCHAR* Text;
		const TCHAR* Reply;
		int32 Relation;
		uint8 Effect;
		int32 Amount;
		int32 OtherNpc;          // ktoś jeszcze się o tym dowie (-1 = nikt)
		int32 OtherRelation;
	};
	struct FDialog
	{
		int32 Npc;
		int32 MinRelation;       // rozmowa zależy od tego, jak postać cię lubi
		int32 MaxRelation;
		const TCHAR* Line;
		FDialogChoice Choices[3];
	};
	constexpr int32 DialogCount = 29;
	extern const FDialog Dialogs[DialogCount];

	// ---------- v15: sceny fabularne. Aktorzy: 0 narrator, 1 ty, 2 rycerz, 3 czarownik, 4 Marysia, 5 Bogdan, 6 wieśniak, 7 wędrowiec, 8 bestia, 9 piłkarz, 10-14 bossowie, 15 Helga, 16 Zenon
	enum EActor : uint8 { ActorNarrator, ActorHero, ActorFrost, ActorWarlock, ActorKeeper, ActorVendor, ActorVillager, ActorWanderer, ActorBeast, ActorFootballer, ActorSiren, ActorRat, ActorGolem, ActorWitch,
		ActorSphinx, ActorHelga, ActorZenon, ActorCatcher, ActorMagician, ActorFurrier, ActorChef, ActorDragon, ActorBulldozer, ActorClock, ActorCow, ActorCount };
	enum EAct : uint8 { ActNone, ActEnterLeft, ActEnterRight, ActLeave, ActJump, ActLunge, ActFall, ActRise, ActShake, ActThrow };
	enum EScene : uint8 { SceneIntro = 0, SceneFinale = 15, SceneGoodFight, SceneEvilFight, EndingHero, EndingRedemption, EndingDark, EndingTraitor, SceneTurned, SceneReturned,
		SceneBossFirst = 24, SceneGuardFirst = 38, SceneMidFirst = 42, SceneCount = 46 };   // 24-37 rozmowy przed bossami, 38-41 przed strażnikami komnat
	struct FSceneLine
	{
		uint8 Scene;
		uint8 Who;
		const TCHAR* Text;
		uint8 Act;
		uint8 Subject;
		int32 Anim;
	};
	constexpr int32 SceneLineCount = 313;
	extern const FSceneLine SceneLines[SceneLineCount];
	extern const uint8 SceneBackgrounds[SceneCount];
	struct FSceneChoice
	{
		uint8 Scene;
		const TCHAR* Text;
		const TCHAR* Reply;
		uint8 Who;
		int32 Glory;
		int32 Souls;
	};
	constexpr int32 SceneChoiceCount = 28;
	extern const FSceneChoice SceneChoices[SceneChoiceCount];
	extern const TCHAR* ActorNames[ActorCount];

	// ---------- zakazane moce (za dusze) i łaski (za chwałę): B używa, N zmienia
	struct FPowerDef
	{
		const TCHAR* Name;
		const TCHAR* Description;
		int32 Souls;
		int32 Glory;
		float Cooldown;
		float HealthCost;        // część maksymalnego zdrowia
		int32 Anim;
	};
	constexpr int32 PowerCount = 6;
	extern const FPowerDef Powers[PowerCount];
	constexpr int32 AnimCount = 28;
	enum EAnim : int32 { AnimSpecialFirst = 14, AnimRitual = 25, AnimBless = 26, AnimMorph = 27 };
	extern const uint8 ClassGearStats[4][2];
}
