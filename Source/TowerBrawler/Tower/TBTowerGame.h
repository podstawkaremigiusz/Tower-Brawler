// Tower Brawler – symulacja gry na okrągłej wieży (2.5D, jak w Nebulusie).
// Świat opisują dwie liczby: kąt na obwodzie wieży i wysokość. Postać zostaje
// na środku ekranu, a kamera obraca się razem z nią wokół wieży.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TBData.h"
#include "TBTowerGame.generated.h"

/** Okazje, przy których bohater coś palnie. */
namespace TBQuip
{
	enum EKind : uint8 { Start, Idle, Hurt, LowHealth, Kill, Streak, Splat, Boss, Victory, Checkpoint, Spikes, Fire, Parry, Count };
}

/** Jedna platforma (półka) wystająca z wieży. Na każdym piętrze jest jedna. */
USTRUCT()
struct FTBLedge
{
	GENERATED_BODY()

	int32 Floor = 0;
	float CenterAngle = 0.f;   // radiany
	float HalfAngle = 0.5f;    // połowa szerokości kątowej
	bool bFullRing = false;    // pierścień dookoła całej wieży (parter i punkty kontrolne)
	uint8 Style = 0;           // 0 = drewno, 1 = kamień ze złotą listwą, 2 = pękające deski
	bool bCrumbly = false;     // pułapka: rozpada się chwilę po wejściu
	float CrumbleTime = -1.f;  // >= 0: już się kruszy
	uint8 Kind = 0;            // 0 zwykła, 1 ruchoma, 2 grzyb-trampolina, 3 znikająca, 4 rozżarzona
	float BaseAngle = 0.f;     // środek toru platformy ruchomej
	float MoveAmp = 0.f;       // wychylenie (radiany)
	float MoveSpeed = 1.f;
	float Phase = 0.f;
	bool bGone = false;        // znikająca platforma jest teraz niewidoczna
	bool bWarning = false;     // zaraz zniknie
	float HeatTime = 0.f;      // jak długo gracz stoi na rozżarzonej
};

/** Pułapka na platformie: kolce wysuwane z podłogi albo dysza ognia w ścianie wieży. */
USTRUCT()
struct FTBTrap
{
	GENERATED_BODY()

	int32 Floor = 0;
	float Angle = 0.f;
	uint8 Type = 0;            // TBData::ETrap
	float Span = 0.2f;         // piła: jak daleko jeździ (radiany)
	float Timer = 0.f;         // czas w cyklu
	bool bHitThisCycle = false;
};

/** Punkt kontrolny: sprzedawca i czarodziej czekają na pierścieniu. */
USTRUCT()
struct FTBRoom
{
	GENERATED_BODY()

	int32 Floor = 0;
	float DoorAngle = 0.f;      // drzwi do komnaty
	float CageAngle = 0.f;      // klatka ze zwierzakiem po drugiej stronie
	uint8 Pet = 0;
	bool bDone = false;
};

/** Rzecz stojąca w komnacie za drzwiami (komnata to osobny, płaski i długi świat). */
struct FTBRoomProp
{
	uint8 Kind = 0;             // 0 platforma, 1 przeszkoda, 2 smakołyk, 3 tabliczka
	uint8 Text = 0;             // numer napisu na tabliczce
	float X = 0.f;              // odległość od wejścia (px)
	float Height = 0.f;         // wysokość nad podłogą
	float Half = 0.f;           // połowa szerokości
	bool bTaken = false;
};

/** Syrena na platformie: wabi, a walczy się z nią, wciskając klawisze w rytmie (QTE). */
USTRUCT()
struct FTBSiren
{
	GENERATED_BODY()

	int32 Floor = 0;
	float Angle = 0.f;
	bool bDone = false;
};

/** Więzień wieży: można go uratować (chwała) albo poświęcić (moc). */
USTRUCT()
struct FTBVillager
{
	GENERATED_BODY()

	int32 Floor = 0;
	float Angle = 0.f;
	uint8 Look = 0;
	uint8 State = 0;           // 0 związany, 1 trwa walka ze strażnikami, 2 uratowany, 3 poświęcony
	// v23: w klatkach siedzi kilku więźniów i nie wszyscy są ludźmi. Ludzie mówią prawdę, potwory kłamią.
	uint8 Count = 3;
	uint8 Monsters = 0;        // bity: kto jest potworem
	uint8 Looks[4] = { 0, 1, 2, 3 };
	uint8 Kinds[4] = { 0, 0, 0, 0 };    // rodzaj zdania
	uint8 TargetA[4] = { 0, 0, 0, 0 };
	uint8 TargetB[4] = { 0, 0, 0, 0 };
	uint8 Marks[4] = { 0, 0, 0, 0 };    // twoje typy: 0 nie wiem, 1 człowiek, 2 potwór
	float Timer = 0.f;
};

/** Aktor na scenie cutscenki. */
USTRUCT()
struct FTBSceneActor
{
	GENERATED_BODY()

	bool bVisible = false;
	bool bFacingRight = true;
	bool bFallen = false;
	float X = 0.f;             // 0..1 szerokości ekranu
	float TargetX = 0.f;
	float Spot = -1.f;         // stałe miejsce na scenie, gdy aktor wraca
	float Jump = 0.f;
	float Lunge = 0.f;
	float Hurt = 0.f;
};

/** Porzucona klatka z towarzyszem, którego można uwolnić. */
USTRUCT()
struct FTBFoundCompanion
{
	GENERATED_BODY()

	int32 Floor = 0;
	float Angle = 0.f;
	uint8 Type = 0;
	bool bTaken = false;
};

USTRUCT()
struct FTBCheckpoint
{
	GENERATED_BODY()

	int32 Floor = 0;
	float VendorAngle = 0.f;
	float WizardAngle = 0.f;
	float GamblerAngle = 0.f;
	float MasterAngle = 0.f;
	uint8 MasterKind = 0;      // 0 rycerz, 1 łotr, 2 mag, 3 łowca - każdy mistrz klas w innym stroju
	float WeaponsmithAngle = 0.f;
	float ArmorerAngle = 0.f;
	float SpellShopAngle = 0.f;
	float KeeperAngle = 0.f;     // opiekunka schroniska (towarzysze)
	uint32 TalkedMask = 0;       // z kim już tu rozmawiałeś
	uint32 GoneMask = 0;         // kto się zbuntował i zszedł ze stanowiska
	bool bReached = false;
	uint32 PresentMask = 0;      // kto akurat rozłożył tu kram (bity jak w relacjach)
	uint32 HaggledMask = 0;      // z kim już się targowałeś
	int32 PotionStock = 2;
	int32 ForgeUses = 4;
	int32 GambleUses = 6;
	int32 Rerolls = 1;
	bool bBoss = false;          // na tym pierścieniu czeka boss
	bool bBossDefeated = false;
};

/** Ozdoba na ścianie wieży. */
USTRUCT()
struct FTBDecoration
{
	GENERATED_BODY()

	float Angle = 0.f;
	float Height = 0.f;
	uint8 Type = 0;            // 0 = okno, 1 = pochodnia, 2 = sztandar
	float Seed = 0.f;
};

/** Wróg. Height to stopy (dla nietoperza: środek). */
USTRUCT()
struct FTBEnemy
{
	GENERATED_BODY()

	int32 Id = 0;
	uint8 Type = 0;            // TBData::EEnemy
	int32 HomeFloor = 0;
	float Angle = 0.f;
	float Height = 0.f;
	float HomeAngle = 0.f;
	float HomeHeight = 0.f;
	float Direction = 1.f;
	float Health = 10.f;
	float MaxHealth = 10.f;
	float Damage = 10.f;
	float VelocityT = 0.f;     // prędkość po obwodzie (px/s)
	float VelocityY = 0.f;
	float KnockVelocity = 0.f;
	float Timer = 0.f;
	float HitFlash = 0.f;
	float AnimTime = 0.f;
	float SizeScale = 1.f;     // mały szlam po podziale
	bool bFacingRight = true;
	bool bFalling = false;
	bool bDead = false;
	bool bAttacking = false;
	float WindUp = 0.f;        // > 0: zapowiedź ataku (widać ją na ekranie)
	float WindUpMax = 0.5f;
	float AttackTime = 0.f;    // > 0: atak trwa (tylko wtedy rani)
	float AttackCooldown = 0.f;
	float StunTime = 0.f;      // > 0: przewrócony po parowaniu
	bool bElite = false;       // elitarny: silniejszy, złota aura, lepsze łupy
	bool bRevived = false;     // szkielet już raz wstał
	bool bFrozen = false;      // zamrożony (granat lodowy, Mróz) - leży jak przewrócony, ale niebieski
	float PoisonTime = 0.f;    // > 0: traci zdrowie od trucizny
	float PoisonDps = 0.f;
	float Fade = 0.f;          // upiór: 1 = niewidzialny i nietykalny
	bool bHanging = false;     // pająk wisi na nici nad platformą
	uint8 NpcLook = 0;         // 1-8: zbuntowana postać (jak relacje), 20: łowca światła
	bool bFriendly = false;    // sługa mroku: walczy po stronie gracza
	int32 GuardFloor = -1;     // pilnuje więźnia na tym piętrze
	float Barrier = 0.f;       // pancerz: zwykłe ciosy prawie go nie ruszają, łamią go umiejętności i mocne ataki
	float BarrierMax = 0.f;
	uint8 Totem = 0;           // 1 krąg czarownika, 2 kopia zegarmistrza: stoi w miejscu, nie atakuje
	bool bMarked = false;      // Znak śmierci
	bool bSeal = false;        // strażnik pieczęci
};

/** Grat spadający w QTE. */
USTRUCT()
struct FTBJunk
{
	GENERATED_BODY()

	int32 Lane = 0;
	int32 Kind = 0;            // 0 pianino, 1 beczka, 2 kowadło-but, 3 krowa
	float Fall = 0.f;          // 0 u góry, 1 na głowie
	bool bJudged = false;
};

/** Kartka z dziennika leżąca na platformie. */
USTRUCT()
struct FTBNote
{
	GENERATED_BODY()

	int32 Floor = 0;
	float Angle = 0.f;
	int32 Index = 0;
};

/** Pocisk gracza albo wroga. */
USTRUCT()
struct FTBProjectile
{
	GENERATED_BODY()

	float Angle = 0.f;
	float Height = 0.f;
	float VelocityT = 0.f;
	float VelocityY = 0.f;
	float Gravity = 0.f;
	float Damage = 10.f;
	float Radius = 12.f;
	float SplashRadius = 0.f;
	int32 Pierce = 1;
	float Life = 2.f;
	uint8 Type = 0;            // 0 strzała, 1 bełt, 2 kula ognia, 3 kamień, 4 głaz, 5 kula wiedźmy, 6 bełt burzy, 7 fala, 8 granat, 9 granat lodowy, 10 bomba wroga, 11 iskra, 12 piłka, 13 odłamek lodu, 14 czaszka, 15 miecz światła
	bool bFromPlayer = true;
	bool bCharged = false;     // mocny (naładowany) albo specjalny pocisk - większy
	bool bResting = false;     // granat / bomba leży na platformie
	bool bHoming = false;      // pocisk maga skręca do wrogów
	int32 Spell = -1;          // z której umiejętności (-1: zwykły atak)
	bool bFrost = false;       // zamraża trafionego
	uint8 Ammo = 0;            // TBData::EAmmo: z czego zrobiony jest grot
	bool bDead = false;
	TArray<int32> HitEnemyIds;
};

/** Cząsteczka efektu w świecie wieży. */
USTRUCT()
struct FTBParticle
{
	GENERATED_BODY()

	float Angle = 0.f;
	float Height = 0.f;
	float Radius = 0.f;
	float AngularVelocity = 0.f;
	float VerticalVelocity = 0.f;
	float Gravity = 0.f;
	float Life = 0.f;
	float MaxLife = 1.f;
	float StartSize = 20.f;
	float EndSize = 40.f;
	float Rotation = 0.f;      // stopnie na ekranie (cięcie)
	FLinearColor Color = FLinearColor::White;
	uint8 Type = 0;            // 0 kurz, 1 gwiazdka, 2 moneta, 3 cięcie, 4 wybuch, 5 cień uniku, 6 ciało wroga, 7 piorun, 8 iskra, 9 odłamek
	uint8 Sprite = 0;          // typ wroga dla ciała
	float Spin = 0.f;          // obrót (stopnie na sekundę)
	bool bAttached = false;    // animacja umiejętności trzyma się gracza
	float AttachHeight = 0.f;
	bool bFlip = false;
};

/** Wyskakująca liczba (obrażenia, złoto). */
USTRUCT()
struct FTBFloatText
{
	GENERATED_BODY()

	float Angle = 0.f;
	float Height = 0.f;
	int32 Value = 0;
	uint8 Kind = 0;            // 0 obrażenia wroga, 1 złoto, 2 obrażenia gracza, 3 leczenie, 4 słabe trafienie, 5 krytyk, 6 doświadczenie, 7 egzekucja, 8 zrzucony, 9 parowanie, 10 blok
	float Life = 1.f;
};

/** Boss na pierścieniu co 50 pięter. Height to stopy (wiedźma: środek). */
USTRUCT()
struct FTBBoss
{
	GENERATED_BODY()

	uint8 Type = 0;            // 0 Król Szczurów, 1 Kamienny Golem, 2 Wiedźma Burzy
	int32 Floor = 0;
	float Angle = 0.f;
	float Height = 0.f;
	float Health = 100.f;
	float MaxHealth = 100.f;
	float Damage = 15.f;
	uint8 State = 0;           // 0 chodzi, 1 zapowiedź ataku, 2 atak, 3 odpoczynek/ogłuszenie
	uint8 Attack = 0;          // który atak jest szykowany
	float StateTime = 0.f;
	float Direction = 1.f;
	float VelocityY = 0.f;
	float HitFlash = 0.f;
	int32 AttackCounter = 0;
	bool bFacingRight = false;
	bool bAlive = false;
	// v23: garda i słaby punkt
	float Guard = 0.f;         // 0..100, pełna = boss się odsłania
	float GuardDelay = 0.f;    // chwila po trafieniu, w której garda się nie odbudowuje
	float Exposed = 0.f;       // > 0: odsłonięty, obrywa mocno
	int32 Breaks = 0;          // ile razy już pękła garda (każdy następny raz trudniej)
	int32 Charges = 0;         // tarcza wiedźmy: ile kul jeszcze wytrzyma
	float Burst = 0.f;         // obrażenia z ostatniej sekundy (limit, żeby boss nie padł od dwóch czarów)
	float Slow = 0.f;
	float Mark = 0.f;
	float MarkDamage = 0.f;
	float Turn = 0.f;          // zanim odwróci się w twoją stronę
	float Refused = 0.f;       // napis "odbite" pokazany niedawno
	float Rewind = 0.f;        // zegarmistrz cofa czas
};

/** Umiejętność, która zostaje w świecie: ściana ognia, chmura, sztandar, mina, wieżyczka... */
USTRUCT()
struct FTBZone
{
	GENERATED_BODY()

	uint8 Spell = 0;
	float Angle = 0.f;
	float Height = 0.f;
	float Radius = 150.f;
	float Time = 1.f;
	float MaxTime = 1.f;
	float Tick = 0.f;
	float Power = 10.f;
	float Seed = 0.f;
	bool bDone = false;
};

/** Filar na arenie: szarżujący boss rozbija się o niego. */
USTRUCT()
struct FTBPillar
{
	GENERATED_BODY()

	float Angle = 0.f;
	float Broken = 0.f;        // > 0: rozbity, tyle sekund do odbudowy
};

/** Fala uderzeniowa biegnąca po pierścieniu - trzeba ją przeskoczyć. */
USTRUCT()
struct FTBShockwave
{
	GENERATED_BODY()

	float Angle = 0.f;
	int32 Floor = 0;
	float Direction = 1.f;
	float Speed = 500.f;
	float Life = 2.f;
	float Damage = 15.f;
	bool bHit = false;
};

/** Zaznaczone miejsce, w które za chwilę uderzy piorun. */
USTRUCT()
struct FTBHazard
{
	GENERATED_BODY()

	float Angle = 0.f;
	int32 Floor = 0;
	float Timer = 1.f;         // do uderzenia
	float StrikeTime = 0.f;    // błysk po uderzeniu
	float Damage = 25.f;
	bool bStruck = false;
	uint8 Style = 0;           // 0 piorun, 1 lodowe kolce, 2 krwawy słup
};

/** Skrzynia ze skarbem: otwiera się, gdy w nią wejdziesz. */
USTRUCT()
struct FTBChest
{
	GENERATED_BODY()

	int32 Floor = 0;
	float Angle = 0.f;
	bool bOpened = false;
	bool bBossReward = false;
	bool bLegendary = false;   // skrzynia legendarna: losowanie przedmiotu jak w CS
};

/** Łup leżący w świecie: serce (leczy) albo mikstura do sakiewki. */
USTRUCT()
struct FTBPickup
{
	GENERATED_BODY()

	float Angle = 0.f;
	float Height = 0.f;
	uint8 Type = 0;            // 0 serce, 1 mikstura, 2 moneta, 3 kurczak, 4 puszka energetyka
	uint8 Variant = 0;         // rodzaj puszki
	float FallSpeed = 0.f;     // spada z nieba
	float Life = 12.f;
	float Seed = 0.f;
};

/** Przedmiot ekwipunku (hełm, zbroja, buty, amulet, pierścień). */
USTRUCT()
struct FTBItem
{
	GENERATED_BODY()

	bool bValid = false;
	uint8 Slot = 0;
	uint8 Rarity = 0;
	int32 Legendary = -1;
	FString Name;
	uint8 StatIds[3] = { 255, 255, 255 };
	float StatValues[3] = { 0.f, 0.f, 0.f };
	uint32 Flags = 0;
	int32 Value = 10;          // cena sprzedaży
	uint8 ClassFamily = 0;     // 0 każdy, 1-4: tylko dla klasy bazowej (Rycerz, Łotrzyk, Mag, Strzelec)
	uint8 Look = 1;            // wygląd hełmu / zbroi / butów na postaci
	uint8 ClassReq = 0;        // 0 każdy z rodziny, inaczej konkretna specjalizacja (i jej mistrzostwo)
	int32 SetId = -1;          // komplet specjalizacji
	uint8 Plus = 0;            // ulepszenie w kuźni
};

/** Zlecenie (quest) od sprzedawcy. */
USTRUCT()
struct FTBQuest
{
	GENERATED_BODY()

	bool bActive = false;
	bool bDone = false;
	uint8 Type = 0;            // 0 pokonaj wrogów, 1 pokonaj wrogów danego typu, 2 combo, 3 skrzynie, 4 krytyki, 5 ataki specjalne
	uint8 Param = 0;
	int32 Target = 10;
	int32 Progress = 0;
	int32 RewardGold = 50;
	int32 RewardXp = 50;
};

UENUM()
enum class ETBMenu : uint8
{
	None,
	Shop,
	Wizard,
	Roulette,
	Inventory,
	Classes,
	Master,
	CaseOpen,
	Riddle,
	Qte,
	Dialog,
	Shelter,
	Scene,
	Villager,
	Victory,
	WeaponShop,
	ArmorShop,
	SpellShop,
	Abilities,
	Haggle,
	Briefing,
	Note,
	Lesson,
	Death,
	Wanderer,
	Pause,
	Settings,
	Help,
	Title
};

UCLASS()
class ATBTowerGame : public AActor
{
	GENERATED_BODY()

public:
	ATBTowerGame();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	// ---------- sterowanie (pionek gracza i HUD)
	void SetMoveInput(float Axis) { MoveInput = FMath::Clamp(Axis, -1.f, 1.f); }
	void PressJump();
	void ReleaseJump();
	void PressDash();
	void PressDown();
	void PressSlide();
	void PressHook();
	void CastSpell(int32 Slot);
	void ThrowGrenade(bool bIce);
	void PressBlock();
	void ReleaseBlock();
	void SetAimDirection(const FVector2D& Direction, float WorldPerPixel = 1.f);
	void PressAttack();
	void ReleaseAttack();
	void PressSpecial();
	void DrinkPotion();
	void Interact();
	void CloseMenu();
	void HandleEscape();
	void LeaveTitle();
	void OpenScreen(ETBMenu Menu);
	void ToggleScreen(ETBMenu Menu);
	ETBMenu GetSettingsReturn() const { return SettingsReturn; }
	void SelectWeapon(int32 Slot);
	void CycleWeapon(int32 Step);

	// ---------- sklep i drzewko
	bool BuyItem(int32 Item);
	bool LearnSkill(int32 Skill);           // węzeł drzewka; daleki kupuje całą najkrótszą drogę
	bool FindTreePath(int32 Node, TArray<int32>& OutPath) const;
	bool IsTreeRoot(int32 Node) const;
	bool RefundNode(int32 Node);
	int32 GetRefundCost() const { return 25 + 15 * Level; }
	int32 GetTreeCount() const;
	bool HasKey(uint32 Key) const { return (CachedKeys & Key) != 0; }
	int32 GetItemPrice(int32 Item) const;
	bool IsItemMaxed(int32 Item) const;
	bool CanLearnSkill(int32 Skill) const;
	FString SkillLockReason(int32 Skill) const;

	// ---------- statystyki z umiejętności i ekwipunku
	float Stat(uint8 Id) const { return Id < TBData::StatCount ? CachedStats[Id] : 0.f; }
	bool HasFlag(uint32 Flag) const { return (CachedFlags & Flag) != 0; }
	void RecomputeStats();
	float GetCritChance() const;
	float GetCritMultiplier() const;
	float GetRunSpeedMax() const;

	// ---------- ekwipunek
	const TArray<FTBItem>& GetBag() const { return Bag; }
	const FTBItem& GetEquipped(int32 Slot) const { return Equipped[FMath::Clamp(Slot, 0, TBData::SlotCount - 1)]; }
	const TArray<FTBItem>& GetShopOffers() const { return ShopOffers; }
	bool EquipFromBag(int32 Index);
	bool Unequip(int32 Slot);
	bool SellBagItem(int32 Index);
	bool BuyOffer(int32 Index);
	int32 OfferPrice(const FTBItem& Item) const { return FMath::RoundToInt(Item.Value * 4 * PriceFactor(6)); }
	const FString& GetLootName() const { return LootName; }
	uint8 GetLootRarity() const { return LootRarity; }
	float GetLootTime() const { return LootTime; }

	// ---------- poziomy, zlecenia, mikstury, łupy
	int32 GetLevel() const { return Level; }
	int32 GetXp() const { return Xp; }
	int32 GetXpToNext() const { return 100 + 70 * (Level - 1) + 8 * (Level - 1) * (Level - 1); }
	float GetLevelUpTime() const { return LevelUpTime; }
	const FTBQuest& GetQuest() const { return Quest; }
	FString GetQuestText() const;
	float GetQuestDoneTime() const { return QuestDoneTime; }
	int32 GetPotions() const { return Potions; }
	int32 GetMaxPotions() const { return (HasFlag(TBData::FlagExtraPotion) ? 5 : 3) + ItemLevels[TBData::PotionBelt]; }
	int32 GetMaxGrenades() const { return 5 + 2 * ItemLevels[TBData::GrenadeBelt]; }
	int32 GetMaxIceGrenades() const { return 3 + ItemLevels[TBData::GrenadeBelt]; }
	float GetDrinkTime() const { return DrinkTime; }
	const TArray<FTBPickup>& GetPickups() const { return Pickups; }

	// ---------- mocny atak i atak specjalny
	bool IsChargingAttack() const { return bChargingAttack; }
	float GetAttackCharge() const { return AttackCharge; }
	bool HasSpecial(int32 Weapon) const { return Weapon >= 0 && Weapon < TBData::WeaponCount && Allocated[TBData::WeaponSkill(Weapon, 0)]; }
	float GetSpecialCooldown() const { return SpecialCooldown; }
	float GetSpecialCooldownMax() const;
	int32 GetActiveSpecial() const { return SpecialTime > 0.f ? SpecialWeapon : (WhirlTime > 0.f ? static_cast<int32>(TBData::Axe) : -1); }
	float GetSpinAngle() const { return SpinAngle; }

	// ---------- klasy, mana i czary
	int32 GetClassTier() const;
	int32 GetCurrentClass() const { return ClassPath[GetClassTier()]; }
	int32 GetClassAtTier(int32 Tier) const { return (Tier >= 0 && Tier < 4) ? ClassPath[Tier] : -1; }
	bool CanPromote() const;
	TArray<int32> GetPromotionOptions() const;
	bool Promote(int32 Class);
	bool ResetClass();
	bool RespecSkills();
	int32 GetClassResetCost() const;
	int32 GetRespecCost() const;
	int32 GetSpellInSlot(int32 Slot) const;
	float GetSpellCooldown(int32 Spell) const { return (Spell >= 0 && Spell < TBData::SpellCount) ? SpellCooldowns[Spell] : 0.f; }
	float GetMana() const { return Mana; }
	float GetMaxMana() const { return 80.f + Stat(TBData::MaxMana) + 15.f * ItemLevels[TBData::ManaCrystal]; }

	// ---------- v10: zbrojmistrz, płatnerz, mistrz czarów
	int32 GetClassFamily() const { return ClassPath[1] >= 0 ? ClassPath[1] : 0; }

	// ---------- v11: animacje broni, licznik zabitych, wędrowiec
	uint8 GetAnimStyle() const { return TBData::ModelAnim[ActiveModel[CurrentWeapon] >= 0 ? ActiveModel[CurrentWeapon] : TBData::DefaultModel[CurrentWeapon]]; }
	float GetAttackAnimMax() const { return AttackAnimMax; }
	int32 GetKillCount() const { return KillCount; }
	bool IsSkillLearned(int32 Skill) const { return Skill >= 0 && Skill < TBData::TreeNodeCount && Allocated[Skill]; }
	bool HasWanderer() const { return WandererFloor >= 0; }
	int32 GetWandererFloor() const { return WandererFloor; }
	float GetWandererAngle() const { return WandererAngle; }
	float GetWandererFade() const { return FMath::Clamp(WandererFade, 0.f, 1.f); }
	bool IsWanderQuestActive() const { return bWQActive; }
	int32 GetWQProgress() const { return WQProgress; }
	int32 GetWQTarget() const { return WQTarget; }
	uint8 GetWQType() const { return WQType; }
	float GetWQTimer() const { return WQTimer; }
	FString GetWandererLine() const;
	FString GetWandererQuestText() const;
	FString GetWandererRewardText() const;
	void AcceptWandererQuest();
	void DeclineWandererQuest();

	// ---------- v15: fabuła, sceny, chwała i mrok, moce
	bool IsStory() const { return bStory; }
	void BeginRun();
	bool SerializeRun(FArchive& Ar);
	int32 GetStoryLevel() const { return FMath::Clamp(FMath::FloorToInt(PlayerHeight / FloorSpacing + 0.01f) / TBData::FloorsPerLevel, 0, TBData::StoryLevelCount - 1); }
	int32 GetStoryDeaths() const { return StoryDeaths; }
	bool IsStoryDone() const { return bStoryDone; }
	int32 GetSceneId() const { return SceneId; }
	int32 GetSceneIndex() const { return SceneIndex; }
	int32 GetSceneReply() const { return SceneReply; }
	bool IsSceneChoosing() const { return bSceneChoosing; }
	float GetSceneAge() const { return SceneAge; }
	float GetSceneShake() const { return SceneShake; }
	int32 GetSceneAnim() const { return SceneAnim; }
	int32 GetSceneAnimActor() const { return SceneAnimActor; }
	float GetSceneAnimAge() const { return SceneAnimAge; }
	const FTBSceneActor& GetActorState(int32 Who) const { return SceneActors[FMath::Clamp(Who, 0, TBData::ActorCount - 1)]; }
	FString GetSceneText(int32& OutWho) const;
	static constexpr float SceneTextSpeed = 42.f;
	void SceneAdvance();
	void ChooseScene(int32 Choice);
	void SkipScene();
	void ContinueAfterStory();
	int32 GetGlory() const { return Glory; }
	int32 GetSouls() const { return Souls; }
	bool IsDarkSide() const { return bDarkSide; }
	float GetGloryAge() const { return GameTime - GloryTime; }
	int32 GetGloryDelta() const { return GloryDelta; }
	int32 GetSavedCount() const { return SavedCount; }
	int32 GetSacrificedCount() const { return SacrificedCount; }
	const TArray<FTBVillager>& GetVillagers() const { return Villagers; }
	void ChooseVillager(int32 Choice);
	bool AreRebelsNear() const { return bRebelsNear; }
	bool IsPowerUnlocked(int32 Power) const;
	int32 GetSelectedPower() const { return SelectedPower; }
	float GetPowerCooldown(int32 Power) const { return PowerCooldowns[Power]; }
	float GetBeastTime() const { return BeastTime; }
	const TArray<FVector2D>& GetDrainTargets() const { return DrainTargets; }
	void UsePower();
	void CyclePower();
	int32 GetAllyType() const { return Boss.bAlive ? AllyType : -1; }
	float GetAllyAngle() const { return AllyAngle; }
	float GetAllyPulse() const { return AllyPulse; }

	// ---------- v14: strefy, trudność, energetyki, towarzysze, zdarzenia, syreny, dialogi
	const TBData::FDifficultyDef& Difficulty() const;
	int32 GetZone() const { return TBData::ZoneOf(FMath::FloorToInt(PlayerHeight / FloorSpacing)); }
	float GravityFactor() const;
	int32 GetCans(int32 Type) const { return EnergyCans[Type]; }
	float GetEnergyTime(int32 Type) const { return EnergyTimes[Type]; }
	int32 GetSelectedEnergy() const { return SelectedEnergy; }
	int32 GetEnergyPrice(int32 Type) const;
	bool IsOverdosed() const { return ActiveEnergies() >= 3; }
	int32 ActiveEnergies() const;
	bool BuyEnergy(int32 Type);
	void DrinkEnergy();
	void CycleEnergy();
	int32 GetCompanionLevel(int32 Type) const { return CompanionLevels[Type]; }
	int32 GetActiveCompanion(int32 Slot) const { return ActiveCompanions[Slot]; }
	int32 GetCompanionSlots() const { return Sympathy >= 2 ? 2 : 1; }
	bool IsCompanionActive(int32 Type) const { return ActiveCompanions[0] == Type || ActiveCompanions[1] == Type; }
	int32 GetCompanionPrice(int32 Type) const;
	float GetCompanionAngle(int32 Slot) const { return CompanionAngles[Slot]; }
	float GetCompanionHeight(int32 Slot) const { return CompanionHeights[Slot]; }
	float GetCompanionPulse(int32 Slot) const { return CompanionPulse[Slot]; }
	bool BuyCompanion(int32 Type);
	void ToggleCompanion(int32 Type);
	const TArray<FTBFoundCompanion>& GetFoundCompanions() const { return FoundCompanions; }
	float GetEventTime(int32 Event) const { return EventTimes[Event]; }
	float GetEventAge() const { return GameTime - LastEventStart; }
	int32 GetLastEvent() const { return LastEvent; }
	int32 GetKillStreak() const { return KillStreak; }
	float GetStreakAge() const { return GameTime - LastKillTime; }
	const TArray<FTBSiren>& GetSirens() const { return Sirens; }
	const TArray<uint8>& GetQteKeys() const { return QteKeys; }
	int32 GetQteIndex() const { return QteIndex; }
	int32 GetQteState() const { return QteState; }        // 0 zapowiedź, 1 gra, 2 wynik
	float GetQteRatio() const { return FMath::Clamp(QteTimer / FMath::Max(0.1f, QteTimeMax), 0.f, 1.f); }
	int32 GetQteMisses() const { return QteMisses; }
	bool IsQteWon() const { return bQteWon; }
	float GetQteFlash() const { return QteFlash; }        // > 0 trafiony klawisz, < 0 pomyłka
	void QteAxis(float Axis);
	void QtePress(uint8 Key);
	int32 GetRelation(int32 Npc) const { return Relations[FMath::Clamp(Npc, 0, TBData::RelationCount - 1)]; }
	float PriceFactor(int32 Npc) const { return FMath::Clamp(1.f - 0.0015f * GetRelation(Npc) - 0.0008f * Glory, 0.75f, 1.5f) * HaggleDeals[FMath::Clamp(Npc, 0, TBData::RelationCount - 1)]; }
	bool HasNewTalk(int32 Npc) const;
	int32 GetCurrentDialog() const { return CurrentDialog; }
	int32 GetDialogReply() const { return DialogReply; }
	int32 GetDialogDelta() const { return DialogDelta; }
	bool CanChoose(int32 Choice) const;
	void ChooseDialog(int32 Choice);
	void FinishDialog();
	float GetGoalTime() const { return GoalTime; }
	int32 GetGoals() const { return Goals; }

	// ---------- v25: samouczek i okno śmierci
	bool HasTutorial() const;
	void SetTutorial(bool bOn, bool bFromStart);
	void CloseLesson();
	int32 GetCurrentLesson() const { return CurrentLesson; }
	int32 GetTutorStep() const;                          // -1: kroki skończone albo wyłączone
	float GetTutorDoneTime() const { return TutorDoneTime; }
	float GetLevelToastTime() const { return LevelToastTime; }
	bool CanReturnFromDeath() const;
	int32 GetReturnFloor() const;
	void ReturnFromDeath();
	int32 GetDeathGold() const { return DeathGold; }
	int32 GetDeathXp() const { return DeathXp; }
	int32 GetDeathBag() const { return DeathBag; }
	int32 GetDeathSlot() const { return DeathSlot; }

	// ---------- v13: komnaty ze zwierzakami, sfinks, sympatia
	bool IsInRoom() const { return bInRoom; }
	int32 GetRoomFloor() const { return RoomFloor; }
	const TMap<int32, FTBRoom>& GetRooms() const { return Rooms; }
	float GetPetRescueTime() const { return PetRescueTime; }
	int32 GetRoomBossId() const { return RoomBossId; }
	static constexpr float RoomSection = 2600.f;     // długość jednej części komnaty
	static constexpr int32 RoomSections = 4;         // trzy części z falami wrogów i arena strażnika
	static constexpr float RoomLength = RoomSection * RoomSections;
	static constexpr float RoomCageX = RoomSection * 3.f + 2250.f;
	static constexpr float RoomRescueTime = 6.f;
	float GetRoomX() const { return RoomX; }
	int32 GetRoomWave() const { return RoomWave; }
	bool IsRoomFight() const { return bRoomFight; }
	bool IsRoomGateOpen(int32 Gate) const { return bRoomFight ? (Gate != RoomWave && Gate != RoomWave - 1 && Gate < RoomWave) : Gate <= RoomWave; }
	float GetRoomFade() const { return RoomFade; }
	int32 GetRoomTreats() const { return RoomTreats; }
	bool IsRoomFoe(const FTBEnemy& Enemy) const { return !Enemy.bDead && !Enemy.bFriendly && Enemy.HomeFloor == RoomFloor; }
	bool IsStoryRun() const { return bStory; }
	void SaveBeforeExit() { SaveStory(); }
	float GetSceneThrowAge() const { return SceneThrowAge; }
	int32 GetSceneThrowFrom() const { return SceneThrowFrom; }
	int32 GetSceneThrowTo() const { return SceneThrowTo; }
	int32 GetSceneThrowArt() const { return SceneThrowArt; }
	const TArray<FTBRoomProp>& GetRoomProps() const { return RoomProps; }
	int32 GetSympathy() const { return Sympathy; }
	const TArray<uint8>& GetRescuedPets() const { return RescuedPets; }
	int32 GetCurrentRiddle() const { return CurrentRiddle; }
	int32 GetRiddlesSolved() const { return RiddlesSolved; }
	void AnswerRiddle(int32 Answer);
	const FTBBoss& GetBossState() const { return Boss; }
	int32 GetItemLevelOf(int32 Item) const { return ItemLevels[Item]; }

	// ---------- kot przy handlarzach
	static constexpr float PetDuration = 4.2f;
	bool HasCat() const { return CatFloor >= 0; }
	int32 GetCatFloor() const { return CatFloor; }
	float GetCatAngle() const { return CatAngle; }
	float GetCatHop() const { return CatHop; }
	uint8 GetCatState() const { return CatState; }   // 0 spacer, 1 siad, 2 kicanie, 3 głaskanie
	bool IsCatFacingRight() const { return CatDir > 0.f; }
	float GetCatAnim() const { return CatAnim; }
	float GetPetTime() const { return PetTime; }
	int32 GetCatPets() const { return CatPets; }
	bool OwnsModel(int32 Model) const { return Model >= 0 && Model < TBData::WeaponModelCount && OwnedModels[Model]; }
	int32 GetActiveModel(int32 Weapon) const { return (Weapon >= 0 && Weapon < TBData::WeaponCount) ? ActiveModel[Weapon] : -1; }
	const TBData::FWeaponModel& GetModelDef(int32 Weapon) const;
	const TBData::FWeaponDef& GetActiveDef(int32 Weapon) const { return ActiveDefs[FMath::Clamp(Weapon, 0, TBData::WeaponCount - 1)]; }
	FString GetWeaponName(int32 Weapon) const;
	uint32 GetWeaponTraits() const { return GetModelDef(CurrentWeapon).Traits; }
	uint8 GetOffhandKind() const;
	float GetParryWindow() const { return ParryWindow * (HasSecondBlade() && Equipped[TBData::OffHand].Look == TBData::BladeParry ? 1.5f : 1.f); }
	bool IsOffhandStowed() const;       // druga broń za pasem, bo główna zajmuje obie ręce
	bool HasSecondBlade() const;
	bool IsMissingBlade() const;
	uint8 GetAmmo() const;              // TBData::EAmmo albo 0
	bool IsMissingAmmo() const;
	bool IsOffTurn() const { return bOffTurn; }   // ostatni cios zadała lewa ręka
	int32 GetSwingCount() const { return SwingCount; }
	float GetAttackPower() const { return AttackPower; }
	uint8 GetQteKind() const { return QteKind; }
	float GetQteValue() const { return QteValue; }
	float GetQtePhase() const { return QtePhase; }
	float GetQteZone() const { return QteZone; }
	float GetQteWidth() const { return QteWidth; }
	int32 GetQteHits() const { return QteHits; }
	int32 GetQteNeed() const { return QteNeed; }
	int32 GetQteLane() const { return QteLane; }
	float GetQteTimer() const { return QteTimer; }
	uint8 GetQteLastKey() const { return QteLastKey; }
	const TArray<FTBJunk>& GetJunk() const { return Junk; }
	bool IsGameRunning() const { return CupState == 1 || CupState == 2 || bSlotsSpinning || bSnailRace; }
	bool PlayCups();
	void PickCup(int32 Cup);
	bool SpinSlots();
	bool RaceSnails(int32 Snail);
	int32 GetGameNet() const { return GameNet; }
	int32 GetCupState() const { return CupState; }
	int32 GetCupBall() const { return CupBall; }
	int32 GetCupPick() const { return CupPick; }
	const TArray<uint8>& GetCupSwaps() const { return CupSwaps; }
	double GetCupStart() const { return CupStart; }
	bool IsSlotsSpinning() const { return bSlotsSpinning; }
	int32 GetSlotResult(int32 Reel) const { return SlotResult[Reel]; }
	double GetSlotStart() const { return SlotStart; }
	bool IsSnailRace() const { return bSnailRace; }
	int32 GetSnailBet() const { return SnailBet; }
	int32 GetSnailWinner() const { return SnailWinner; }
	double GetSnailStart() const { return SnailStart; }
	float SnailProgress(int32 Snail, float Age) const;
	static constexpr float CupShow = 1.1f;
	static constexpr float CupSwapTime = 0.34f;
	static constexpr float SlotTime = 2.7f;
	int32 GetOpenNote() const { return OpenNote; }
	const TArray<FTBNote>& GetNoteDrops() const { return NoteDrops; }
	int32 CountNotes() const;
	FString GetGoalText() const;
	bool IsTwoHanded() const { return (GetWeaponTraits() & TBData::TraitTwoHanded) != 0; }
	int32 GetModelPrice(int32 Model) const;
	FString ModelLockReason(int32 Model) const;
	bool BuyOrSelectModel(int32 Model);
	bool IsSpellKnown(int32 Spell) const;

	// ---------- v23: ścieżki umiejętności, 6 miejsc na pasku (1-4, R, T)
	int32 GetSkillInSlot(int32 Slot) const { return (Slot >= 0 && Slot < TBData::ActionSlots) ? SlotSpell[Slot] : -1; }
	int32 GetAbilityPoints() const { return AbilityPoints; }
	int32 PathLevel(int32 Spell) const;                 // od którego poziomu (0 = nie ma na twojej ścieżce)
	FString AbilityLockReason(int32 Spell) const;
	bool LearnAbility(int32 Spell);                     // pierwszy raz: nauka, potem kolejne rangi
	void PutInSlot(int32 Slot, int32 Spell);
	void PressSlot(int32 Slot);                         // klawisze 1-4
	const TArray<FTBZone>& GetZones() const { return Zones; }
	float GetWhirlTime() const { return WhirlTime; }
	float GetSmokeTime() const { return SmokeTime; }
	float GetStormTime() const { return StormTime; }
	float GetBeamTime() const { return BeamTime; }
	float GetWarpTime() const { return WarpTime; }
	float GetFalconTime() const { return FalconTime; }
	float GetFalconAngle() const { return FalconAngle; }
	float GetFalconHeight() const { return FalconHeight; }
	int32 GetRhythm() const { return RhythmTime > 0.f ? Rhythm : 0; }
	float GetCooldownMax(int32 Spell) const;
	float GetSkillCost(int32 Spell) const;

	// ---------- v23: bossowie z gardą i słabym punktem
	const TArray<FTBPillar>& GetPillars() const { return Pillars; }
	FVector2D GetWeakSpot() const;                      // x: przesunięcie od środka (px), y: wysokość
	bool IsBossGuarded() const { return Boss.bAlive && Boss.Exposed <= 0.f; }
	FString GetBossTip() const;
	int32 GetBossesBeaten() const { return BossesBeaten; }
	float GetGuardMax() const { return 100.f * FMath::Min(2.f, 1.f + 0.15f * Boss.Breaks); }

	// ---------- v23: kuźnia
	int32 GetOre() const { return Ore; }
	int32 GetWeaponPlus(int32 Model) const { return (Model >= 0 && Model < TBData::WeaponModelCount) ? WeaponPlus[Model] : 0; }
	uint8 GetWeaponRune(int32 Model, int32 Slot) const { return WeaponRunes[Model][Slot]; }
	int32 GetRuneSlots(int32 Model) const { return 1 + (WeaponPlus[Model] >= 5 ? 1 : 0) + (WeaponPlus[Model] >= 10 ? 1 : 0); }
	int32 GetRuneCount(int32 Rune) const { return RuneBag[Rune]; }
	int32 GetHeldModel() const { return ActiveModel[CurrentWeapon] >= 0 ? ActiveModel[CurrentWeapon] : TBData::DefaultModel[CurrentWeapon]; }
	void GetForgeCost(int32 Plus, int32& OutGold, int32& OutOre) const;
	bool ForgeWeapon();
	bool ForgeItem(int32 Slot);
	bool InsertRune(int32 Rune);
	bool MeltJunk();
	float GetForgeFlash() const { return GetWorldRealTime() - ForgeTime; }
	bool IsForgeSuccess() const { return bForgeOk; }
	int32 CountRune(uint8 Rune) const;
	int32 GetSetPieces(int32 SetId) const;
	const FTBCheckpoint* GetCamp() const { return Checkpoints.Find(LastCheckpointFloor); }

	// ---------- v23: targowanie
	void StartHaggle(int32 Npc);
	void HaggleStrike();
	bool CanHaggle(int32 Npc) const;
	float GetHaggleNeedle() const { return HaggleNeedle; }
	float GetHaggleZone() const { return HaggleZone; }
	float GetHaggleWidth() const { return HaggleWidth; }
	int32 GetHaggleRound() const { return HaggleRound; }
	int32 GetHaggleHits() const { return HaggleHits; }
	int32 GetHaggleNpc() const { return HaggleNpc; }
	float GetHaggleDeal(int32 Npc) const { return HaggleDeals[FMath::Clamp(Npc, 0, TBData::RelationCount - 1)]; }
	static float HaggleResult(int32 Hits) { return Hits >= 3 ? 0.75f : (Hits == 2 ? 0.88f : (Hits == 1 ? 1.f : 1.12f)); }
	bool IsHaggleOver() const { return HaggleRound >= 3; }
	float GetHaggleFlash() const { return HaggleFlash; }

	// ---------- v23: pieczęć przed punktem kontrolnym i zagadki o więźniach
	int32 GetSealFloor() const { return SealFloor; }
	int32 GetKeeperId() const { return KeeperId; }
	int32 GetSealLeft() const { return FMath::Max(0, SealNeed - SealKills); }
	float GetSealFlash() const { return GameTime - SealTime; }
	const FTBVillager* GetCageHere() const;
	FString GetPrisonerLine(const FTBVillager& Cage, int32 Who) const;
	void MarkPrisoner(int32 Who);
	void OpenCages();

	// ---------- v23: lina
	int32 GetHookCharges() const { return HookCharges; }
	int32 GetHookChargesMax() const { return 2 + FMath::RoundToInt(Stat(TBData::HookCharges)); }
	void ReleaseHook();
	int32 GetSpellRank(int32 Spell) const { return (Spell >= 0 && Spell < TBData::SpellCount) ? SpellRanks[Spell] : 0; }
	int32 GetSpellBuyPrice(int32 Spell) const;
	int32 GetSpellUpgradePrice(int32 Spell) const;
	bool BuySpell(int32 Spell);
	bool UpgradeSpell(int32 Spell);
	void SetSecondSpell(int32 Spell);
	bool IsItemUsable(const FTBItem& Item) const;
	bool RerollOffers();
	int32 GetRerollCost() const;
	float GetHolyShieldTime() const { return HolyShieldTime; }
	float GetPoisonBladesTime() const { return PoisonBladesTime; }
	int32 GetGrenades() const { return Grenades; }
	int32 GetNearbyMasterKind() const { return (FMath::Max(0, GroundFloor) / TBData::CheckpointEvery) % 4; }
	int32 GetIceGrenades() const { return IceGrenades; }

	// ---------- skrzynia legendarna (losowanie jak w CS)
	const TArray<FTBItem>& GetCaseItems() const { return CaseItems; }
	int32 GetCaseWinIndex() const { return CaseWinIndex; }
	double GetCaseStart() const { return CaseStart; }
	float GetCaseJitter() const { return CaseJitter; }
	bool IsCaseSpinning() const { return bCaseSpinning; }
	void ClaimCase();
	static constexpr float CaseSpinTime = 6.f;

	// ---------- blackjack i kości
	const TArray<int32>& GetBJPlayer() const { return BJPlayer; }
	const TArray<int32>& GetBJDealer() const { return BJDealer; }
	const TArray<double>& GetBJPlayerTimes() const { return BJPlayerTimes; }
	const TArray<double>& GetBJDealerTimes() const { return BJDealerTimes; }
	uint8 GetBJState() const { return BJState; }          // 0 zakład, 1 twój ruch, 2 krupier, 3 wynik
	int32 GetBJStake() const { return BJStake; }
	int32 GetBJNet() const { return BJNet; }
	static int32 HandValue(const TArray<int32>& Hand, int32 Count = 99);
	bool BJDeal();
	void BJHit();
	void BJStand();
	void BJDouble();
	bool RollDice(int32 Bet);
	bool IsDiceRolling() const { return bDiceRolling; }
	double GetDiceStart() const { return DiceStart; }
	int32 GetDie(int32 Index) const { return Dice[FMath::Clamp(Index, 0, 1)]; }
	int32 GetDiceBet() const { return DiceBet; }
	int32 GetDiceNet() const { return DiceNet; }
	static constexpr float DiceRollTime = 1.6f;

	// ---------- ruletka
	bool PlaceRouletteBet(int32 Bet);
	void SetRouletteStake(int32 Stake);
	int32 GetRouletteStake() const { return RouletteStake; }
	bool IsRouletteSpinning() const { return bRouletteSpinning; }
	int32 GetRouletteResult() const { return RouletteResult; }
	int32 GetRouletteBet() const { return RouletteBet; }
	double GetRouletteSpinStart() const { return RouletteSpinStart; }
	const TArray<int32>& GetRouletteHistory() const { return RouletteHistory; }
	int32 GetRouletteLastWin() const { return RouletteLastWin; }
	static constexpr float RouletteSpinTime = 5.f;

	// ---------- wygląd wieży (wartości w pikselach ekranu 1920x1080)
	UPROPERTY(EditAnywhere, Category = "Tower|Wieza")
	float TowerRadius = 780.f;

	UPROPERTY(EditAnywhere, Category = "Tower|Wieza")
	float LedgeDepth = 160.f;

	UPROPERTY(EditAnywhere, Category = "Tower|Wieza")
	float LedgeThickness = 30.f;

	UPROPERTY(EditAnywhere, Category = "Tower|Wieza")
	float ViewTilt = 0.14f;

	UPROPERTY(EditAnywhere, Category = "Tower|Wieza")
	float FloorSpacing = 160.f;

	UPROPERTY(EditAnywhere, Category = "Tower|Wieza")
	float MinLedgeLength = 420.f;

	UPROPERTY(EditAnywhere, Category = "Tower|Wieza")
	float MaxLedgeLength = 760.f;

	// ---------- ruch postaci (spokojny bieg, ale "twarde" sterowanie bez ślizgania)
	UPROPERTY(EditAnywhere, Category = "Tower|Ruch")
	float MaxRunSpeed = 600.f;

	UPROPERTY(EditAnywhere, Category = "Tower|Ruch")
	float RunAcceleration = 2600.f;

	UPROPERTY(EditAnywhere, Category = "Tower|Ruch")
	float GroundDeceleration = 3600.f;

	UPROPERTY(EditAnywhere, Category = "Tower|Ruch")
	float AirAcceleration = 1800.f;

	UPROPERTY(EditAnywhere, Category = "Tower|Ruch")
	float Gravity = 3600.f;

	UPROPERTY(EditAnywhere, Category = "Tower|Ruch")
	float BaseJumpVelocity = 1230.f;

	UPROPERTY(EditAnywhere, Category = "Tower|Ruch")
	float SpeedJumpBonus = 820.f;

	// ---------- combo i przewijanie
	UPROPERTY(EditAnywhere, Category = "Tower|Combo")
	float ComboTimeLimit = 3.f;

	/** Spadanie szybsze niż wznoszenie: skok jest konkretny, bez "pływania". */
	UPROPERTY(EditAnywhere, Category = "Tower|Ruch")
	float FallGravityMultiplier = 1.4f;

	UPROPERTY(EditAnywhere, Category = "Tower|Ruch")
	float DashSpeed = 1500.f;

	UPROPERTY(EditAnywhere, Category = "Tower|Ruch")
	float DashDuration = 0.18f;

	UPROPERTY(EditAnywhere, Category = "Tower|Ruch")
	float DashCooldownTime = 0.7f;

	/** Mgła podnosi się od dołu, ale stoi w miejscu podczas walki. */
	UPROPERTY(EditAnywhere, Category = "Tower|Mgla")
	float MistBaseSpeed = 22.f;

	/** Skok ładowany jak w Jump Kingu: stój, przytrzymaj skok, puść. */
	UPROPERTY(EditAnywhere, Category = "Tower|Ruch")
	float MaxChargeTime = 0.6f;

	/** O ile mocniejszy jest w pełni naładowany skok (0.85 = +85%). */
	UPROPERTY(EditAnywhere, Category = "Tower|Ruch")
	float ChargeJumpBonus = 0.85f;

	/** Upadek z takiej wysokości kończy się "plackiem" (jak w Jump Kingu). */
	UPROPERTY(EditAnywhere, Category = "Tower|Ruch")
	float SplatFallDistance = 900.f;

	UPROPERTY(EditAnywhere, Category = "Tower|Mgla")
	float MistDamagePerSecond = 18.f;

	UPROPERTY(EditAnywhere, Category = "Tower|Mgla")
	float MistMaxDistance = 1300.f;

	int32 ScrollStartFloor = 5;   // zgodność z GameMode (tylko podpowiedź na starcie)

	/** Ile pięter pod najwyższym osiągniętym piętrem wieża się kruszy (niżej jest otchłań = śmierć). */
	UPROPERTY(EditAnywhere, Category = "Tower|Wieza")
	int32 AbyssDistance = 15;

	/** Krótkie puknięcie skoku: tyle prędkości zostaje po puszczeniu przycisku (ok. jedno piętro). */
	UPROPERTY(EditAnywhere, Category = "Tower|Ruch")
	float ShortJumpVelocity = 1150.f;

	UPROPERTY(EditAnywhere, Category = "Tower|Ruch")
	float SlideDuration = 0.5f;

	/** Zasięg haka z liną (spacja). */
	UPROPERTY(EditAnywhere, Category = "Tower|Ruch")
	float HookRange = 600.f;

	/** Ile sekund po wciśnięciu bloku trwa okno idealnego parowania. */
	UPROPERTY(EditAnywhere, Category = "Tower|Walka")
	float ParryWindow = 0.22f;

	UPROPERTY(EditAnywhere, Category = "Tower|Ruch")
	float SlideSpeed = 1100.f;

	/** Bossowie działają w zwolnionym tempie (1 = jak reszta świata). */
	UPROPERTY(EditAnywhere, Category = "Tower|Boss")
	float BossTimeScale = 0.72f;

	/** Czas ładowania mocnego ataku (przytrzymany LPM). */
	UPROPERTY(EditAnywhere, Category = "Tower|Walka")
	float ChargeAttackTime = 0.8f;

	static constexpr float ViewHalfHeight = 540.f;
	static constexpr float PlayerHeightPx = 150.f;   // wysokość postaci do trafień

	// ---------- stan do rysowania (czyta HUD)
	float GetWalkRadius() const { return TowerRadius + LedgeDepth * 0.55f; }
	float GetPlayerAngle() const { return PlayerAngle; }
	float GetPlayerHeight() const { return PlayerHeight; }
	float GetPlayerSpeed() const { return PlayerSpeed; }
	float GetPlayerVerticalVelocity() const { return PlayerVelocityY; }
	bool IsPlayerGrounded() const { return bGrounded; }
	bool IsFacingRight() const { return bFacingRight; }
	float GetLandSquash() const { return LandSquash; }
	float GetRunCycle() const { return RunCycle; }
	float GetCameraAngle() const { return CameraAngle; }
	float GetCameraHeight() const { return CameraHeight; }
	FVector2D GetShakeOffset() const { return ShakeOffset; }
	float GetGameTime() const { return GameTime; }
	FVector2D GetAimDirection() const { return AimDirection; }
	float GetAttackAnimTime() const { return AttackAnimTime; }
	float GetAttackCooldownRatio() const;
	float GetInvulnerableTime() const { return InvulnerableTime; }
	float GetHurtFlash() const { return HurtFlash; }
	bool IsDashing() const { return DashTime > 0.f; }
	bool IsSliding() const { return SlideTime > 0.f; }
	bool IsBlocking() const { return bBlocking; }
	float GetParryTime() const { return ParryTime; }
	float GetBlockStartTime() const { return BlockStartTime; }
	uint8 GetHookState() const { return HookState; }     // 0 brak, 1 leci, 2 ciągnie gracza, 3 wraca
	float GetHookTipAngle() const { return HookTipAngle; }
	float GetHookTipHeight() const { return HookTipHeight; }
	float GetHookCooldown() const { return HookCooldown; }
	const TArray<FTBTrap>& GetTraps() const { return Traps; }
	/** 0 = schowana, 1 = ostrzeżenie, 2 = rani. */
	static uint8 TrapPhase(const FTBTrap& Trap);
	static float TrapCycle(uint8 Type) { return Type == TBData::TrapSpikes ? 2.6f : (Type == TBData::TrapSaw ? 6.2831853f : (Type == TBData::TrapBoot ? 6.2831853f : (Type == TBData::TrapCrusher ? 3.8f : 3.4f))); }
	static float SawAngle(const FTBTrap& Trap) { return FMath::UnwindRadians(Trap.Angle + FMath::Sin(Trap.Timer) * Trap.Span); }
	static float BootSwing(const FTBTrap& Trap) { return FMath::Sin(Trap.Timer) * 68.f; }       // stopnie od pionu
	static constexpr float BootChain = 215.f;
	static float CrusherLift(const FTBTrap& Trap);                                              // 1 u góry, 0 na podłodze
	float GetPlayerHitHeight() const { return SlideTime > 0.f ? PlayerHeightPx * 0.45f : PlayerHeightPx; }
	bool IsChargingJump() const { return bChargingJump; }
	float GetChargeRatio() const { return FMath::Clamp(ChargeTime / FMath::Max(0.01f, MaxChargeTime), 0.f, 1.f); }
	float GetSplatTime() const { return SplatTime; }
	float GetLandTime() const { return LandTime; }
	float GetSkidTime() const { return SkidTime; }
	float GetIdleTime() const { return IdleTime; }
	bool IsNearEdge() const { return bNearEdge; }
	float GetCheerTime() const { return CheerTime; }
	const FString& GetSpeech() const { return Speech; }
	float GetSpeechAge() const { return GameTime - SpeechTime; }
	const FString& GetMobSpeech() const { return MobSpeech; }
	float GetMobSpeechAge() const { return GameTime - MobSpeechTime; }
	int32 GetMobSpeechId() const { return MobSpeechId; }                   // -1: mówi boss
	float GetTowerTime() const { return TowerTime; }                       // < 0: wieża jeszcze pod ziemią
	static float TowerRiseAt(float Seconds);                              // 0..1, sześcioma szarpnięciami
	float GetScenePan() const { return ScenePan; }
	float GetDashCooldownRatio() const { return DashCooldown / FMath::Max(0.01f, DashCooldownTime); }
	float GetFuryTime() const { return FuryTime; }
	float GetMistHeight() const { return MistHeight; }
	bool IsMistPaused() const { return bMistPaused; }
	int32 GetAbyssFloor() const { return AbyssFloor; }
	float GetAbyssHeight() const { return AbyssFloor * FloorSpacing; }
	bool IsBossActive() const { return Boss.bAlive; }
	const FTBBoss& GetBoss() const { return Boss; }
	float GetBarrierHeight() const { return Boss.Floor * FloorSpacing + 3.3f * FloorSpacing; }
	float GetBossStartTime() const { return BossStartTime; }
	float GetBossVictoryTime() const { return BossVictoryTime; }
	const FString& GetBossName() const { return BossName; }
	const TArray<FTBShockwave>& GetShockwaves() const { return Shockwaves; }
	const TArray<FTBHazard>& GetHazards() const { return Hazards; }
	const TArray<FTBChest>& GetChests() const { return Chests; }
	static bool IsBossFloor(int32 Floor) { return Floor > 0 && Floor % TBData::BossEvery == 0; }

	float GetHealth() const { return Health; }
	float GetMaxHealth() const;
	int32 GetGold() const { return Gold; }
	int32 GetSkillPoints() const { return SkillPoints; }
	int32 GetCurrentWeapon() const { return CurrentWeapon; }
	bool OwnsWeapon(int32 Weapon) const { return Weapon >= 0 && Weapon < TBData::WeaponCount && OwnedWeapons[Weapon]; }
	int32 GetItemLevel(int32 Item) const { return ItemLevels[Item]; }
	bool HasSkill(int32 Skill) const { return Allocated[Skill]; }

	ETBMenu GetOpenMenu() const { return OpenMenu; }
	bool IsMenuOpen() const { return OpenMenu != ETBMenu::None; }
	int32 GetNearbyNpc() const { return NearbyNpc; }        // 0 brak, 1 sprzedawca, 2 czarodziej, 3 hazardzista, 4 mistrz klas
	bool IsResting() const;
	float GetCheckpointBannerTime() const { return CheckpointBannerTime; }
	const FString& GetMessage() const { return Message; }
	float GetMessageTime() const { return MessageTime; }   // czas rzeczywisty świata

	const TMap<int32, FTBLedge>& GetLedges() const { return Ledges; }
	const TMap<int32, FTBCheckpoint>& GetCheckpoints() const { return Checkpoints; }
	const TArray<FTBDecoration>& GetDecorations() const { return Decorations; }
	const TArray<FTBParticle>& GetParticles() const { return Particles; }
	const TArray<FTBEnemy>& GetEnemies() const { return Enemies; }
	const TArray<FTBProjectile>& GetProjectiles() const { return Projectiles; }
	const TArray<FTBFloatText>& GetFloatTexts() const { return FloatTexts; }

	const FTBLedge* FindLedgeBelow(float Angle, float Height) const;
	static bool IsCheckpointFloor(int32 Floor) { return Floor > 0 && Floor % TBData::CheckpointEvery == 0; }
	static float EnemyCenterOffset(const FTBEnemy& Enemy);

	int32 GetCurrentCombo() const { return CurrentCombo; }
	int32 GetComboJumps() const { return ComboJumps; }
	float GetComboTimeLeft() const;
	int32 GetLastAwardedCombo() const { return LastAwardedCombo; }
	float GetLastAwardTime() const { return LastAwardTime; }

	static float AngleDelta(float From, float To) { return FMath::UnwindRadians(To - From); }

private:
	// wieża
	void GenerateFloor(int32 Floor);
	void EnsureFloorsUpTo(int32 Floor);
	void RemoveFloorsBelow(int32 Floor);
	bool IsOnLedge(const FTBLedge& Ledge, float Angle, float Margin = 14.f) const;
	void SpawnEnemyOnFloor(const FTBLedge& Ledge, uint8 Type);

	// gracz
	void StepPlayer(float Dt);
	void Land(const FTBLedge& Ledge, float ImpactSpeed);
	void ReachCheckpoint(FTBCheckpoint& Checkpoint);
	void EndCombo();
	void PerformAttack(float Power = 0.f);
	void MeleeStrike(float DamageScale, float RangeScale, float ArcDegrees, float PushScale, const FVector2D& Direction, bool bHeavy);
	void FireProjectile(const FVector2D& Direction, float DamageScale, bool bCharged, float SpeedScale = 1.f);
	void UpdateCharge(float Dt);
	void UpdateSpecial(float Dt);
	void UpdatePickups(float Dt);
	void UpdateRoulette();
	void AddXp(int32 Amount);
	void QuestEvent(uint8 Type, uint8 Param, int32 Amount);
	void NewQuest();
	void GrantLoot(int32 Floor, bool bBoss);
	FTBItem RollItem(int32 Floor, uint8 Rarity, int32 ForceLegendary = -1);
	bool HasLegendary(int32 Legendary) const;
	void RefreshShopOffers();
	void RefreshWeaponDefs();
	void UpdateCat(float Dt);
	void UpdateWanderer(float Dt);
	void EnterRoom();
	void UpdateRoom(float Dt);
	void LeaveRoom(bool bRescued);
	void StartRoomWave();
	void SyncRoomX();
	void UpdateGuard(float Dt);
	bool CatchInRoom(float FromHeight, float ToHeight, int32& OutPlatform, float& OutTop) const;
	bool StandsInRoom() const;
	bool CanPetCat() const { return bGrounded && CatFloor >= 0 && GroundFloor == CatFloor && !bInRoom && (CatFloor == 0 || IsResting()); }
	void UpdateLedges(float Dt);
	void RebuildTowerFrom(int32 Floor);
	void SaveStory();
	int32 ResumeFloor() const;
	bool IsLessonNew(int32 Id) const;
	bool TryLesson(int32 Id);
	void UpdateTutorial(float Dt);
	void OpenDeathWindow();
	void UpdateDeath(float Dt);
	int32 PickBossScene(int32 Floor, uint8 Type);
	bool TryStoryRespawn();
	void UpdateStory(float Dt);
	void OpenScene(int32 Id);
	void QueueScene(int32 Id, float Delay);
	void ApplySceneLine();
	void EndScene();
	void UpdateScene(float Dt);
	void StartFinalBoss();
	void AddGlory(int32 Amount);
	void OnNpcKilled(const FTBEnemy& Enemy);
	void SpawnRebels(FTBCheckpoint& Checkpoint);
	void UpdateVillagers(float Dt);
	void UpdateFriendly(FTBEnemy& Enemy, float Dt);
	void UpdatePowers(float Dt);
	void SpawnAnim(int32 Anim, float Angle, float Height, float Size, float Duration, bool bFollow, float RotationDegrees = 0.f);
	void FireHoming(uint8 Type, int32 Count, float Damage, float Speed);
	void UpdateFrostKnight(float Dt, float TowardPlayer, bool bPhaseTwo, float Pace);
	void UpdateWarlock(float Dt, const FVector2D& ToPlayer, float TowardPlayer, bool bPhaseTwo, float Pace);
	void UpdateAlly(float Dt);
	void UpdateEnergy(float Dt);
	void UpdateCompanions(float Dt);
	void UpdateEvents(float Dt);
	void StartEvent(int32 Event);
	void UpdateSirens();
	void StartQte(int32 SirenIndex);
	void UpdateQte(float Dt);
	void NextQteKey();
	bool TryStartDialog(int32 Npc);
	void OpenNpcScreen(int32 Npc);
	void FreeFoundCompanion();
	void GainCompanion(int32 Type);
	void OnStreakKill(const FTBEnemy& Enemy);
	void UpdateFootballer(float Dt, const FVector2D& ToPlayer, float TowardPlayer, bool bPhaseTwo, float Pace);
	void KickBall(float SpeedT, float SpeedY, float BallGravity);
	void ScoreGoal();
	bool FindTarget(float Range, float& OutAngle, float& OutHeight) const;
	void TrySpawnWanderer(int32 LandedFloor);
	void RollWandererQuest();
	void WandererEvent(uint8 Kind, const FTBEnemy* Enemy);
	void StartPetting();
	void ApplyWeaponTraits(FTBEnemy& Enemy, float Amount);
	void AssignLook(FTBItem& Item, int32 Family);
	void LightningStrike(float Angle, float Height, float Damage);
	void PhoenixBurst();
	void UpdateClassesAndSpells(float Dt);
	void UpdateCase();
	void UpdateDice();
	void StartCase();
	void BJResolve();
	int32 BJDraw();
	float SpellScale() const;
	void ExplodeEnemyBomb(const FTBProjectile& Bomb);
	void Sfx(const TCHAR* Name, float Volume = 1.f, float Jitter = 0.05f) const;
	float WeaponDamage(int32 Weapon) const;
	float DamageMultiplier(bool bMelee) const;
	void HurtPlayer(float Amount, float PushDirection);
	void KillOrRevivePlayer();
	void DoJump(float Multiplier);
	void Speak(const FString& Text);
	void Quip(uint8 Kind, float Chance = 1.f, float Cooldown = 0.f);     // losowa odzywka bohatera (TBTowerGameBanter.cpp)
	void MobQuip(const FTBEnemy& Enemy);                                  // potwór gada przed ciosem
	void UpdateTowerRise(float Dt, int32 Who);
	void UpdateCharacterMood(float Dt);
	void ReflectProjectile(FTBProjectile& Projectile);
	void UpdateMist(float Dt);
	void UpdateChests();
	void OpenChest(FTBChest& Chest);

	// boss
	void StartBoss(int32 Floor);
	void UpdateBoss(float Dt);
	void DamageBoss(float Amount, bool bMelee, bool bAllowProcs = true);
	void DefeatBoss();
	void ClearEnemyShots();
	void SpawnShockwaves(float Angle, int32 Floor, float Speed, float Damage);
	void UpdateShockwaves(float Dt);
	void UpdateHazards(float Dt);
	float BossCenterHeight() const;
	float BossRadius() const;
	void SetBossState(uint8 State, uint8 Attack = 0);
	bool IsAlive() const;

	// wrogowie i pociski
	void UpdateEnemies(float Dt);
	void DamageEnemy(FTBEnemy& Enemy, float Amount, float PushDirection, float PushStrength, bool bAllowProcs = true);
	void KillEnemy(FTBEnemy& Enemy);
	void UpdateProjectiles(float Dt);
	void Explode(const FTBProjectile& Projectile);
	FVector2D OffsetTo(float FromAngle, float FromHeight, float ToAngle, float ToHeight) const;

	// kamera i efekty
	void UpdateCamera(float Dt);
	void UpdateParticles(float Dt);
	void SpawnDust(int32 Count, float Strength);
	void SpawnStars(int32 Count, float Angle, float Height);
	void SpawnCoins(int32 Count, float Angle, float Height);
	void AddFloatText(float Angle, float Height, int32 Value, uint8 Kind);
	void ShowMessage(const FString& Text);
	float GetWorldRealTime() const;

	TMap<int32, FTBLedge> Ledges;
	TMap<int32, FTBCheckpoint> Checkpoints;
	TArray<FTBDecoration> Decorations;
	TArray<FTBParticle> Particles;
	TArray<FTBEnemy> Enemies;
	TArray<FTBEnemy> PendingEnemies;
	TArray<FTBProjectile> Projectiles;
	TArray<FTBFloatText> FloatTexts;
	TArray<FTBShockwave> Shockwaves;
	TArray<FTBHazard> Hazards;
	TArray<FTBChest> Chests;
	FTBBoss Boss;
	FString BossName;
	float BossStartTime = -100.f;
	float BossVictoryTime = -100.f;
	FRandomStream Random;
	int32 NextFloorToGenerate = 0;
	int32 NextEnemyId = 1;
	float LastLedgeCenter = 0.f;
	float LastLedgeLength = 600.f;

	// postać
	float PlayerAngle = 0.f;
	float PlayerHeight = 0.f;
	float PlayerSpeed = 0.f;
	float PlayerVelocityY = 0.f;
	bool bGrounded = true;
	bool bFacingRight = true;
	bool bUsedDoubleJump = false;
	int32 GroundFloor = 0;
	float MoveInput = 0.f;
	float JumpBufferTime = 0.f;
	float CoyoteTime = 0.f;
	float LandSquash = 0.f;
	float RunCycle = 0.f;
	static constexpr float JumpBufferWindow = 0.12f;
	static constexpr float CoyoteWindow = 0.09f;

	// walka
	FVector2D AimDirection = FVector2D(1.f, 0.f);
	bool bAttackHeld = false;
	float AttackCooldown = 0.f;
	float AttackCooldownMax = 0.3f;
	float AttackAnimTime = 0.f;
	float InvulnerableTime = 0.f;
	float HurtFlash = 0.f;
	float DashTime = 0.f;
	float DashCooldown = 0.f;
	float DashDirection = 1.f;
	bool bAirDashUsed = false;
	float FuryTime = 0.f;
	float HitStopTime = 0.f;
	float SlowMotionTime = 0.f;
	float GhostTimer = 0.f;
	float MistHeight = -500.f;
	bool bChargingJump = false;
	float ChargeTime = 0.f;
	float PeakHeight = 0.f;
	float SplatTime = 0.f;
	float LandTime = 0.f;
	float SkidTime = 0.f;
	float IdleTime = 0.f;
	float CheerTime = 0.f;
	bool bNearEdge = false;
	bool bSaidIdleLine = false;
	bool bSaidLowHealth = false;
	int32 LastStepIndex = 0;
	FString Speech;
	float SpeechTime = -100.f;
	bool bMistPaused = false;
	int32 AirDashes = 0;
	bool bChargingAttack = false;
	float AttackHoldTime = 0.f;
	float AttackCharge = 0.f;
	bool bChargeReadyPlayed = false;
	float DrinkTime = 0.f;
	bool bDrinkHealPending = false;
	int32 SpecialWeapon = -1;
	float SpecialTime = 0.f;
	float SpecialTick = 0.f;
	int32 SpecialCount = 0;
	float SpecialCooldown = 0.f;
	float SpinAngle = 0.f;
	FVector2D SpecialTarget = FVector2D::ZeroVector;   // przesunięcie celu od gracza (px po wieży)
	float AimDistance = 400.f;
	bool bInProc = false;
	bool bPhoenixUsed = false;
	int32 MaxFloorReached = 0;
	int32 AbyssFloor = 0;
	int32 DropFloor = -1;
	float DropTime = 0.f;
	int32 SafeFloor = 0;
	float SafeAngle = 0.f;
	void FallIntoAbyss();
	void UpdateSlide(float Dt);
	void UpdateTraps(float Dt);
	void KickEnemy(FTBEnemy& Enemy, float Direction);
	int32 TryBlock(float AttackerSide, FTBEnemy* Attacker, bool bBossAttack);
	void UpdateHook(float Dt);
	bool StepRope(float Dt);
	void CastNewSkill(int32 Spell, float Power);
	void UpdateSkills(float Dt);
	void UpdateZones(float Dt);
	void HitArea(int32 Spell, float Angle, float Height, float Radius, float Damage, float Push, float Stun = 0.f, bool bFreeze = false);
	void HitBossWith(int32 Spell, float Damage, float Angle, float Height);
	void LandSlam();
	float AllDamageFactor() const;
	static float SkillGuard(int32 Spell);
	float BossGuardFactor(bool bMelee, uint8& OutTag);
	void AddGuardDamage(float Amount);
	void ExposeBoss(float Seconds, const FString& Text);
	void UpdateBossRules(float Dt);
	bool HitPillar(float Angle, float Reach);
	void UpdateDragon(float Dt, const FVector2D& ToPlayer, float TowardPlayer, bool bPhaseTwo, float Pace);
	void UpdateBulldozer(float Dt, const FVector2D& ToPlayer, float TowardPlayer, bool bPhaseTwo, float Pace);
	void UpdateClockmaster(float Dt, const FVector2D& ToPlayer, float TowardPlayer, bool bPhaseTwo, float Pace);
	void UpdateCow(float Dt, const FVector2D& ToPlayer, float TowardPlayer, bool bPhaseTwo, float Pace);
	void SpawnTotems(uint8 Kind, int32 Count, float Life);
	void AddHazard(float Angle, float Timer, float Damage, uint8 Style);
	void BossShot(uint8 Type, const FVector2D& Dir, float Speed, float Damage, float Radius, float HeightOffset = 0.f, float ShotGravity = 0.f);
	void OnTotemBroken(const FTBEnemy& Enemy);
	void FinishItem(FTBItem& Item, int32 Floor);
	FTBItem MakeRelic(int32 Spec, int32 Floor);
	FTBItem MakeSetPiece(int32 Spec, int32 Slot, int32 Floor);
	int32 GetSpecClass() const { return ClassPath[2]; }
	void DropForge(int32 OreCount, float RuneChance);
	void ApplyRunesAndTraits(FTBEnemy& Enemy, float Amount);
	void UpdateHaggle(float Dt);
	bool UseGamble();
	float SealLimit() const;
	void ResetSeal();
	void SealKill(int32 EnemyId);
	void SpawnKeeper();
	void UpdateSeal(float Dt);
	void MakePuzzle(FTBVillager& Cage);
	bool IsStatementTrue(const FTBVillager& Cage, int32 Who, uint8 Mask) const;
	void GiveStarterSkills();
	void StartWindUp(FTBEnemy& Enemy, float Time);
	bool bBlocking = false;
	bool bParryArmed = false;
	float BlockStartTime = -100.f;
	float LastBlockPress = -100.f;
	float ParryTime = -100.f;
	uint8 HookState = 0;
	uint8 HookKind = 0;          // 0 pudło, 1 platforma, 2 wróg
	int32 HookEnemyId = -1;
	float HookTipAngle = 0.f;
	float HookTipHeight = 0.f;
	float HookTargetAngle = 0.f;
	float HookTargetHeight = 0.f;
	float HookCooldown = 0.f;
	bool bJumpHeld = false;
	bool bJumpCuttable = false;
	float SlideTime = 0.f;
	float SlideCooldown = 0.f;
	float SlideDirection = 1.f;
	float SlideDustTimer = 0.f;
	TArray<FTBTrap> Traps;
	struct FFallenLedge
	{
		FTBLedge Ledge;
		float Respawn = 6.f;
	};
	TArray<FFallenLedge> FallenLedges;
	int32 QuickChain = 0;
	int32 SwingCount = 0;       // kolejne ciosy: raz z góry, raz z dołu
	bool bOffTurn = false;
	bool bOffhandStowed = false;
	bool bOffStrike = false;    // teraz bije druga broń
	float AttackPower = 0.f;
	void GiveStarterOffhand();
	void ConvertOldOffhand(FTBItem& Item) const;
	void NoteOffhand();
	void ApplyAmmo(FTBProjectile& Shot, FTBEnemy& Enemy);
	FVector2D LiftAim(const FVector2D& Dir, float Speed, float Drop) const;
	float AimReach = 300.f;      // odległość do kursora w jednostkach świata
	void PlaceInStory(int32 StartFloor);
	void StoryRespawn();
	void SpawnImpact(float Angle, float Height, float Size, float Degrees, const FLinearColor& Color, bool bBig);
	void SpawnShards(float Angle, float Height, uint8 Kind, int32 Count, float Push);
	void UpdateNewMob(FTBEnemy& Enemy, const FTBLedge* Home, const FVector2D& ToPlayer, bool bPlayerHere, float Dt);
	void WalkMob(FTBEnemy& Enemy, const FTBLedge* Home, float Speed, float Dt);
	void UpdateNewTrap(FTBTrap& Trap, float Dt, float Damage);
	// ---------- v24: rodzaje QTE
	void StartQteKind(uint8 Kind);
	void PlayQteKind(uint8 Key);
	void UpdateQteKind(float Dt);
	void EndQteKind();
	void FinishQte(bool bWon);
	uint8 QteKind = 0;
	float QteValue = 0.f;        // wyrywanie z wnyków, wytrych 0..1, pierścień 1..0
	float QtePhase = 0.f;
	float QteZone = 0.5f;
	float QteWidth = 0.2f;
	int32 QteHits = 0;
	int32 QteNeed = 3;
	int32 QteLane = 1;
	int32 QteChestFloor = 0;
	uint8 QteLastKey = 9;
	int32 LastJunkFloor = 0;
	bool bFinisherUsed = false;
	TArray<FTBJunk> Junk;
	// ---------- v24: minigry
	bool TakeStake();
	void PayGame(float Multiplier, const TCHAR* What);
	void UpdateGames();
	int32 GameStake = 0;
	int32 GameNet = 0;
	int32 CupState = 0;          // 0 nic, 1 mieszanie, 2 wybieraj, 3 odkryte
	int32 CupBall = 0;
	int32 CupPick = -1;
	TArray<uint8> CupSwaps;
	double CupStart = 0.0;
	bool bSlotsSpinning = false;
	int32 SlotResult[3] = { 0, 1, 2 };
	double SlotStart = 0.0;
	bool bSnailRace = false;
	int32 SnailBet = 0;
	int32 SnailWinner = -1;
	float SnailTimes[4] = { 5.f, 5.f, 5.f, 5.f };
	double SnailStart = 0.0;
	// ---------- v24: wstęp i kartki
	bool bBriefingPending = false;
	// ---------- v25: samouczek i okno śmierci
	int32 CurrentLesson = 0;
	float LessonAge = 0.f;
	int32 TutorStep = 0;
	float TutorRun = 0.f;
	float TutorDoneTime = -100.f;
	float LevelToastTime = -100.f;
	float DeathDelay = 0.f;
	int32 DeathGold = 0;
	int32 DeathXp = 0;
	int32 DeathBag = 0;
	int32 DeathSlot = -1;
	uint32 NotesSeen = 0;        // bity 0-14 kartki, 16-19 sceny w połowie poziomu
	int32 OpenNote = -1;
	TArray<FTBNote> NoteDrops;
	void UpdateNotes();
	float LastQuickTime = -100.f;
	bool bForceCrit = false;

	// postęp runu
	float Health = TBData::BaseMaxHealth;
	int32 Gold = 0;
	int32 SkillPoints = 0;
	int32 CurrentWeapon = TBData::Fists;
	bool OwnedWeapons[TBData::WeaponCount] = { true, false, false, false, false };
	bool OwnedModels[TBData::WeaponModelCount] = { true };
	int32 ActiveModel[TBData::WeaponCount] = { 0, -1, -1, -1, -1 };
	TBData::FWeaponDef ActiveDefs[TBData::WeaponCount];
	uint32 BoughtSpells = 0;   // tylko do odczytu starych zapisów
	int32 SpellRanks[TBData::SpellCount] = {};
	int32 SecondSpell = -1;
	int32 CatFloor = -1;
	float CatAngle = 0.f;
	float CatHome = 0.f;
	float CatDir = 1.f;
	float CatTimer = 0.f;
	float CatAnim = 0.f;
	float CatHop = 0.f;
	uint8 CatState = 1;
	float PetTime = 0.f;
	float PetStrokeTimer = 0.f;
	int32 CatPets = 0;
	float AttackAnimMax = 0.18f;
	int32 KillCount = 0;
	TMap<int32, FTBRoom> Rooms;
	bool bInRoom = false;
	int32 RoomFloor = -1;
	int32 RoomBossId = -1;
	float PetRescueTime = 0.f;
	TArray<FTBRoomProp> RoomProps;
	TArray<FTBEnemy> StashedEnemies;     // wrogowie z wieży czekają, aż wrócisz z komnaty
	TArray<FTBPickup> StashedPickups;
	float RoomX = 0.f;
	float RoomLastAngle = 0.f;
	int32 RoomPlatform = -1;             // na której platformie stoisz (-1 = podłoga)
	int32 RoomWave = -1;                 // ostatnia zaczęta część
	bool bRoomFight = false;
	float RoomFade = 0.f;                // czarne przejście przy wchodzeniu i wychodzeniu
	float GuardTimer = 0.f;
	int32 RoomTreats = 0;
	int32 Sympathy = 0;
	TArray<uint8> RescuedPets;
	int32 CurrentRiddle = -1;
	int32 RiddlesSolved = 0;
	float RiddleCooldown = 0.f;
	uint32 UsedRiddles = 0;
	bool bRiddleHit = false;
	int32 LastBossType = -1;
	bool bStory = false;
	bool bStoryDone = false;
	bool bPendingRespawn = false;
	int32 StoryDeaths = 0;
	uint32 ScenesSeen = 0;
	uint32 BossScenesSeen = 0;           // rozmowy z bossami i strażnikami w tej sesji (po śmierci się nie powtarzają)
	int32 PendingBossType = -1;          // boss czeka, aż skończy się rozmowa
	int32 PendingBossFloor = 0;
	int32 BossTaunt = -1;                // odpowiedź wybrana przed walką
	float SceneThrowAge = -1.f;          // przedmiot lecący między aktorami
	int32 SceneThrowFrom = 0;
	int32 SceneThrowTo = 0;
	int32 SceneThrowArt = 0;
	int32 PendingScene = -1;
	float PendingSceneTimer = 0.f;
	int32 SceneId = -1;
	int32 SceneIndex = 0;
	int32 SceneReply = -1;
	bool bSceneChoosing = false;
	float SceneAge = 0.f;
	float SceneShake = 0.f;
	float TowerTime = -1.f;
	float ScenePan = 0.f;
	FString MobSpeech;
	float MobSpeechTime = -100.f;
	int32 MobSpeechId = -1;
	float LastQuipTime = -100.f;
	int32 LastQuipLine = -1;
	int32 SceneAnim = -1;
	int32 SceneAnimActor = 0;
	float SceneAnimAge = 0.f;
	float SceneBlip = 0.f;
	int32 SceneLeft = 0;
	int32 SceneRight = 0;
	FTBSceneActor SceneActors[TBData::ActorCount];
	int32 FinalSide = -1;        // 0 dobro (z rycerzem), 1 zło (z czarownikiem)
	int32 AllyType = -1;
	float AllyAngle = 0.f;
	float AllyTimer = 3.f;
	float AllyPulse = 0.f;
	int32 Glory = 0;             // -100 potwór .. 100 bohater
	int32 GloryDelta = 0;
	float GloryTime = -100.f;
	int32 Souls = 0;
	bool bDarkSide = false;
	int32 DarkBoosts[4] = {};
	int32 SavedCount = 0;
	int32 SacrificedCount = 0;
	TArray<FTBVillager> Villagers;
	int32 NextVillagerFloor = 9;
	bool bRebelsNear = false;
	bool bNaturalSpawn = false;
	int32 SelectedPower = 0;
	float PowerCooldowns[TBData::PowerCount] = {};
	float BeastTime = 0.f;
	float DrainTime = 0.f;
	float DrainTick = 0.f;
	TArray<FVector2D> DrainTargets;
	int32 EnergyCans[TBData::EnergyTypes] = { 1, 0, 0, 0, 0 };
	float EnergyTimes[TBData::EnergyTypes] = {};
	int32 SelectedEnergy = 0;
	float EnergyCrash = 0.f;
	float OverdoseBeat = 0.f;
	int32 CompanionLevels[TBData::CompanionTypes] = {};
	int32 ActiveCompanions[2] = { -1, -1 };
	float CompanionAngles[2] = {};
	float CompanionHeights[2] = {};
	float CompanionTimers[2] = { 2.f, 3.f };
	float CompanionPulse[2] = {};
	TArray<FTBFoundCompanion> FoundCompanions;
	int32 NextFoundFloor = 17;
	float EventTimes[TBData::EventCount] = {};
	float NextEventIn = 20.f;
	float LastEventStart = -100.f;
	int32 LastEvent = -1;
	float EventSpawnTimer = 0.f;
	int32 KillStreak = 0;
	float LastKillTime = -100.f;
	TArray<FTBSiren> Sirens;
	int32 NextSirenFloor = 21;
	TArray<uint8> QteKeys;
	int32 QteIndex = 0;
	int32 QteState = 0;
	int32 QteMisses = 0;
	int32 QteSiren = -1;
	float QteTimer = 0.f;
	float QteTimeMax = 1.f;
	float QteFlash = 0.f;
	float LastQteAxis = 0.f;
	bool bQteWon = false;
	int32 Relations[TBData::RelationCount] = {};
	uint32 UsedDialogs = 0;
	int32 CurrentDialog = -1;
	int32 DialogReply = -1;
	int32 DialogDelta = 0;
	bool bWandererTalked = false;
	float GoalTime = -100.f;
	int32 Goals = 0;
	int32 ExplodeDepth = 0;
	int32 WandererFloor = -1;
	float WandererAngle = 0.f;
	float WandererFade = 0.f;
	bool bWandererLeaving = false;
	int32 WandererLine = 0;
	int32 NextWandererFloor = 10;
	bool bWQActive = false;
	uint8 WQType = 0;
	uint8 WQEnemy = 0;
	uint8 WQReward = 0;
	int32 WQRewardAmount = 0;
	int32 WQTarget = 0;
	int32 WQProgress = 0;
	int32 WQStartFloor = 0;
	int32 WQGoldLast = 0;
	float WQTimer = 0.f;
	int32 ItemLevels[TBData::ItemCount] = { 0, 0, 0, 0 };
	bool Allocated[TBData::TreeNodeCount] = {};
	uint32 CachedKeys = 0;
	bool bSecondLifeUsed = false;
	float CachedStats[TBData::StatCount] = {};
	uint32 CachedFlags = 0;
	int32 Level = 1;
	int32 Xp = 0;
	float LevelUpTime = -100.f;
	int32 Potions = 1;
	TArray<FTBPickup> Pickups;
	TArray<FTBItem> Bag;
	FTBItem Equipped[TBData::SlotCount];
	TArray<FTBItem> ShopOffers;
	FString LootName;
	uint8 LootRarity = 0;
	float LootTime = -100.f;
	FTBQuest Quest;
	float QuestDoneTime = -100.f;
	int32 RouletteStake = 20;
	int32 RouletteBet = -1;
	int32 RouletteResult = -1;
	double RouletteSpinStart = -100.0;
	bool bRouletteSpinning = false;
	TArray<int32> RouletteHistory;
	int32 RouletteLastWin = 0;
	int32 RoulettePlaced = 0;
	int32 ClassPath[4] = { 0, -1, -1, -1 };
	float Mana = 100.f;
	float SpellCooldowns[TBData::SpellCount] = {};
	float HolyShieldTime = 0.f;
	float PoisonBladesTime = 0.f;
	int32 Grenades = 2;
	int32 IceGrenades = 1;
	TArray<FTBItem> CaseItems;
	int32 CaseWinIndex = 0;
	double CaseStart = -100.0;
	float CaseJitter = 0.f;
	bool bCaseSpinning = false;
	bool bCaseClaimed = true;
	TArray<int32> BJDeck;
	TArray<int32> BJPlayer;
	TArray<int32> BJDealer;
	TArray<double> BJPlayerTimes;
	TArray<double> BJDealerTimes;
	uint8 BJState = 0;
	int32 BJStake = 0;
	int32 BJNet = 0;
	bool bDiceRolling = false;
	double DiceStart = -100.0;
	int32 Dice[2] = { 1, 1 };
	int32 DiceBet = 0;
	int32 DicePlaced = 0;

	// ---------- v23
	int32 SlotSpell[TBData::ActionSlots] = { TBData::Spark, -1, -1, -1, -1, -1 };
	bool LearnedSpell[TBData::SpellCount] = { true };
	int32 AbilityPoints = 1;
	TArray<FTBZone> Zones;
	int32 HitSpell = -1;                 // umiejętność, która właśnie rani (-1: zwykły cios)
	FVector2D HitSpot = FVector2D::ZeroVector;   // skąd przyszło trafienie bossa (kąt, wysokość)
	bool bHitSpotSet = false;
	float WhirlTime = 0.f;
	float WhirlTick = 0.f;
	float SmokeTime = 0.f;
	bool bAmbush = false;                // następny cios z ukrycia
	float AmbushPower = 1.f;
	float HeldPower = 0.f;               // siła umiejętności, która dopiero uderzy
	float StormTime = 0.f;
	float StormTick = 0.f;
	float BeamTime = 0.f;
	float BeamTick = 0.f;
	float WarpTime = 0.f;
	float FalconTime = 0.f;
	float FalconTick = 0.f;
	float FalconAngle = 0.f;
	float FalconHeight = 0.f;
	int32 DiveSpell = -1;                // spadasz: Skok z łomotem albo Bomba z góry
	float DiveFrom = 0.f;
	int32 Rhythm = 0;
	float RhythmTime = 0.f;
	TArray<FTBPillar> Pillars;
	int32 BossesBeaten = 0;
	float RewindHealth = 0.f;
	int32 Ore = 0;
	uint8 WeaponPlus[TBData::WeaponModelCount] = {};
	uint8 WeaponRunes[TBData::WeaponModelCount][3] = {};
	int32 RuneBag[TBData::RuneTypes] = {};
	float ForgeTime = -100.f;
	bool bForgeOk = false;
	int32 HaggleNpc = -1;
	float HaggleDeals[TBData::RelationCount] = { 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f };
	float HaggleClock = 0.f;
	float HaggleFlash = 0.f;
	float HaggleNeedle = 0.f;
	float HaggleZone = 0.5f;
	float HaggleWidth = 0.2f;
	int32 HaggleRound = 0;
	int32 HaggleHits = 0;
	int32 SealFloor = 0;
	int32 SealNeed = 0;
	int32 SealKills = 0;
	float SealTime = -100.f;
	float SealSpawn = 0.f;
	int32 KeeperId = 0;                                 // klucznik: ostatni strażnik pieczęci
	int32 HookCharges = 2;
	float LaunchTime = 0.f;              // rozpęd ze skoku umiejętności albo z liny: ster nie hamuje
	float RopeLength = 0.f;
	float RopeTime = 0.f;
	bool bHookHeld = false;
	int32 DiceNet = 0;
	bool bHeavyHit = false;
	ETBMenu SettingsReturn = ETBMenu::Pause;
	int32 LastCheckpointFloor = 0;

	// interfejs
	ETBMenu OpenMenu = ETBMenu::None;
	int32 NearbyNpc = 0;
	float CheckpointBannerTime = -100.f;
	FString Message;
	float MessageTime = -100.f;

	// combo
	int32 LastFloor = 0;
	int32 CurrentCombo = 0;
	int32 ComboJumps = 0;
	float LastComboTime = -100.f;
	int32 LastAwardedCombo = 0;
	float LastAwardTime = -100.f;

	// kamera
	float CameraAngle = 0.f;
	float CameraHeight = 330.f;
	float ShakeTime = 0.f;
	float ShakeStrength = 0.f;
	FVector2D ShakeOffset = FVector2D::ZeroVector;
	float GameTime = 0.f;
};
