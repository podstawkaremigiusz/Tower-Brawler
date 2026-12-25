// Tower Brawler – symulacja gry na okrągłej wieży (2.5D, jak w Nebulusie).
#include "TBTowerGame.h"

#include "TBGameMode.h"

#include "Engine/World.h"

namespace
{
	int32 StageOfFloor(int32 Floor) { return Floor / 100 + 1; }
	float EnemyHealthScale(int32 Floor) { return 1.6f * FMath::Pow(1.38f, Floor / 75.f); }
	float EnemyDamageScale(int32 Floor) { return 1.55f * FMath::Pow(1.21f, Floor / 75.f); }
	float BossHealthScale(int32 Floor) { return 1.15f * FMath::Pow(1.4f, (Floor - 75) / 75.f); }
	float GoldScale(int32 Floor) { return 0.75f * FMath::Pow(1.16f, Floor / 75.f); }
	float XpScale(int32 Floor) { return FMath::Pow(1.16f, Floor / 75.f); }
	const TBData::FBossDef& BossDefOf(uint8 Type) { return TBData::Bosses[FMath::Min<int32>(Type, TBData::BossCount - 1)]; }
}

ATBTowerGame::ATBTowerGame()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ATBTowerGame::BeginPlay()
{
	Super::BeginPlay();

	Random.Initialize(FMath::Rand());
	TBData::bStoryZones = false;
	CameraHeight = 330.f;  // parter widać przy dolnej krawędzi ekranu
	RecomputeStats();
	Health = GetMaxHealth();
	MistHeight = -600.f;
	EnsureFloorsUpTo(30);
	ResetSeal();
	NewQuest();
	RefreshShopOffers();
	Quip(TBQuip::Start);
}

// ================================================================== wieża

void ATBTowerGame::GenerateFloor(int32 Floor)
{
	FTBLedge Ledge;
	Ledge.Floor = Floor;

	const bool bRoomFloor = (Floor == 12 || Floor % 37 == 0) && Floor > 0 && !IsCheckpointFloor(Floor) && !IsBossFloor(Floor);
	if (bRoomFloor)
	{
		Ledge.bFullRing = true;
		Ledge.CenterAngle = 0.f;
		Ledge.HalfAngle = PI;
		Ledge.Style = 1;
		FTBRoom Room;
		Room.Floor = Floor;
		Room.DoorAngle = FMath::UnwindRadians(LastLedgeCenter + 0.6f);
		Room.CageAngle = FMath::UnwindRadians(Room.DoorAngle + PI);
		Room.Pet = static_cast<uint8>(Random.RandRange(0, TBData::PetCount - 1));
		Rooms.Add(Floor, Room);
	}
	else if (Floor == 0 || IsCheckpointFloor(Floor))
	{
		Ledge.bFullRing = true;
		Ledge.CenterAngle = 0.f;
		Ledge.HalfAngle = PI;
		Ledge.Style = 1;
		if (Floor > 0)
		{
			// Sprzedawca i czarodziej stoją niedaleko miejsca, w którym się wskakuje.
			FTBCheckpoint Checkpoint;
			Checkpoint.Floor = Floor;
			Checkpoint.VendorAngle = FMath::UnwindRadians(LastLedgeCenter + 0.55f);
			Checkpoint.WizardAngle = FMath::UnwindRadians(LastLedgeCenter - 0.55f);
			Checkpoint.GamblerAngle = FMath::UnwindRadians(LastLedgeCenter + 1.2f);
			Checkpoint.MasterAngle = FMath::UnwindRadians(LastLedgeCenter - 1.2f);
			Checkpoint.MasterKind = static_cast<uint8>((Floor / TBData::CheckpointEvery) % 4);
			Checkpoint.WeaponsmithAngle = FMath::UnwindRadians(LastLedgeCenter + 1.85f);
			Checkpoint.ArmorerAngle = FMath::UnwindRadians(LastLedgeCenter - 1.85f);
			Checkpoint.SpellShopAngle = FMath::UnwindRadians(LastLedgeCenter + 2.5f);
			Checkpoint.KeeperAngle = FMath::UnwindRadians(LastLedgeCenter - 2.5f);
			Checkpoint.bBoss = IsBossFloor(Floor);
			// v23: nie każdy ma tu kram. Sprzedawca zawsze, z trzech rzemieślników dwóch, z reszty dwóch; mistrz klas zawsze za bossem
			const int32 Camp = Floor / TBData::CheckpointEvery;
			const int32 Crafts[3] = { 5, 6, 7 };
			const int32 Others[4] = { 2, 3, 4, 8 };
			Checkpoint.PresentMask = 1u << 1;
			Checkpoint.PresentMask |= (1u << Crafts[Camp % 3]) | (1u << Crafts[(Camp + 1) % 3]);
			Checkpoint.PresentMask |= (1u << Others[Camp % 4]) | (1u << Others[(Camp + 2) % 4]);
			if (Checkpoint.bBoss || Camp == 1)
			{
				Checkpoint.PresentMask |= (1u << 4) | (1u << 5);
			}
			Checkpoint.GoneMask = 0x1FEu & ~Checkpoint.PresentMask;
			Checkpoints.Add(Floor, Checkpoint);
		}
	}
	else
	{
		// Z każdym etapem platformy są krótsze (do połowy).
		const float Shrink = FMath::Max(0.5f, 1.f - 0.04f * (StageOfFloor(Floor) - 1));
		const float Length = Random.FRandRange(MinLedgeLength, MaxLedgeLength) * Shrink;
		const float WalkRadius = GetWalkRadius();

		// Następna platforma jest zawsze w zasięgu skoku od poprzedniej.
		const float MaxShift = (LastLedgeLength * 0.5f + Length * 0.5f + 140.f) / WalkRadius;
		Ledge.CenterAngle = FMath::UnwindRadians(LastLedgeCenter + Random.FRandRange(-1.f, 1.f) * MaxShift);
		Ledge.HalfAngle = Length * 0.5f / WalkRadius;
		LastLedgeCenter = Ledge.CenterAngle;
		LastLedgeLength = Length;
	}

	// v14: na niektórych piętrach czeka syrena albo klatka z towarzyszem (wtedy bez wrogów i pułapek),
	// a im wyżej, tym więcej szalonych platform zależnych od strefy.
	const int32 CycleFloor = Floor % TBData::CheckpointEvery;
	const bool bByCheckpoint = CycleFloor <= 2 || CycleFloor >= TBData::CheckpointEvery - 1;
	bool bReserved = false;
	Ledge.BaseAngle = Ledge.CenterAngle;
	if (!Ledge.bFullRing && !bByCheckpoint)
	{
		if (Floor >= NextSirenFloor)
		{
			bReserved = true;
			FTBSiren Siren;
			Siren.Floor = Floor;
			Siren.Angle = Ledge.CenterAngle;
			Sirens.Add(Siren);
			NextSirenFloor = Floor + Random.RandRange(24, 36);
		}
		else if (Floor >= NextFoundFloor)
		{
			bReserved = true;
			FTBFoundCompanion Found;
			Found.Floor = Floor;
			Found.Angle = Ledge.CenterAngle;
			Found.Type = static_cast<uint8>(Random.RandRange(0, TBData::CompanionTypes - 1));
			FoundCompanions.Add(Found);
			NextFoundFloor = Floor + Random.RandRange(38, 55);
		}
		else if (Floor >= NextVillagerFloor)
		{
			bReserved = true;
			FTBVillager Villager;
			Villager.Floor = Floor;
			Villager.Angle = Ledge.CenterAngle;
			MakePuzzle(Villager);
			Villager.Look = Villager.Looks[0];
			Villagers.Add(Villager);
			NextVillagerFloor = Floor + Random.RandRange(17, 27);
		}
		else if (Floor >= 8 && Random.FRand() < FMath::Min(0.55f, 0.12f + Floor * 0.003f))
		{
			TArray<uint8> Kinds = { 1 };
			const int32 Zone = TBData::ZoneOf(Floor);
			const bool bAnything = Floor >= 150 && !bStory;
			if (Zone == TBData::ZoneLava || bAnything)
			{
				Kinds.Add(4);
				Kinds.Add(4);
			}
			if (Zone == TBData::ZoneShroom || Zone == TBData::ZoneSpace || bAnything)
			{
				Kinds.Add(2);
				Kinds.Add(2);
			}
			if (Zone == TBData::ZoneNeon || bAnything)
			{
				Kinds.Add(3);
				Kinds.Add(3);
			}
			Ledge.Kind = Kinds[Random.RandRange(0, Kinds.Num() - 1)];
			Ledge.Phase = Random.FRandRange(0.f, 6.28f);
			bReserved = true;
			if (Ledge.Kind == 1)
			{
				Ledge.MoveAmp = Random.FRandRange(150.f, FMath::Min(420.f, 200.f + Floor * 1.2f)) / GetWalkRadius();
				Ledge.MoveSpeed = Random.FRandRange(0.6f, FMath::Min(1.5f, 0.85f + Floor * 0.003f));
			}
		}
	}
	Ledges.Add(Floor, Ledge);

	// Wrogowie: nie przy parterze i nie przy punktach kontrolnych.
	const int32 InCycle = Floor % TBData::CheckpointEvery;
	const bool bNearCheckpoint = InCycle <= 2 || InCycle >= TBData::CheckpointEvery - 1;
	if (!Ledge.bFullRing && Floor >= 4 && !bNearCheckpoint && !bReserved)
	{
		const float Chance = FMath::Min(0.88f, 0.45f + Floor * 0.004f);
		const int32 Attempts = Floor > 150 ? 4 : (Floor > 25 ? 3 : 2);
		for (int32 Attempt = 0; Attempt < Attempts; ++Attempt)
		{
			if (Random.FRand() > (Attempt == 0 ? Chance : Chance * 0.45f))
			{
				continue;
			}
			int32 TotalWeight = 0;
			for (int32 Type = 0; Type < TBData::EnemyTypeCount; ++Type)
			{
				TotalWeight += Floor >= TBData::Enemies[Type].FirstFloor ? TBData::Enemies[Type].SpawnWeight : 0;
			}
			int32 Pick = Random.RandRange(0, FMath::Max(0, TotalWeight - 1));
			for (int32 Type = 0; Type < TBData::EnemyTypeCount; ++Type)
			{
				const int32 Weight = Floor >= TBData::Enemies[Type].FirstFloor ? TBData::Enemies[Type].SpawnWeight : 0;
				if (Pick < Weight)
				{
					bNaturalSpawn = true;
					SpawnEnemyOnFloor(Ledge, static_cast<uint8>(Type));
					bNaturalSpawn = false;
					break;
				}
				Pick -= Weight;
			}
		}
	}

	// Skrzynia ze skarbem na niektórych spokojnych piętrach.
	bool bHasChest = false;
	if (!Ledge.bFullRing && Floor >= 6 && !bNearCheckpoint && !bReserved && Random.FRand() < 0.07f)
	{
		FTBChest Chest;
		Chest.Floor = Floor;
		Chest.Angle = FMath::UnwindRadians(Ledge.CenterAngle + Random.FRandRange(-0.5f, 0.5f) * Ledge.HalfAngle);
		Chest.bLegendary = Floor >= 10 && Random.FRand() < 0.16f;
		Chests.Add(Chest);
		bHasChest = true;
	}

	// Pułapki: kolce, pękające deski i dysze ognia (im wyżej, tym częściej).
	if (!Ledge.bFullRing && Floor >= 8 && !bNearCheckpoint && !bReserved && !bHasChest && Random.FRand() < FMath::Min(0.42f, 0.18f + Floor * 0.0014f))
	{
		TArray<uint8> Kinds = { 0 };
		if (Floor >= 14)
		{
			Kinds.Add(2);
		}
		if (Floor >= 22)
		{
			Kinds.Add(1);
		}
		// nowe zabawki: 3 piła, 4 but na łańcuchu, 5 wnyki, 6 prasa, 7 skórka od banana
		if (Floor >= 9) { Kinds.Add(7); }
		if (Floor >= 12) { Kinds.Add(5); }
		if (Floor >= 18) { Kinds.Add(3); }
		if (Floor >= 24) { Kinds.Add(4); }
		if (Floor >= 32) { Kinds.Add(6); }
		const uint8 Kind = Kinds[Random.RandRange(0, Kinds.Num() - 1)];
		if (Kind == 2)
		{
			FTBLedge* Stored = Ledges.Find(Floor);
			Stored->bCrumbly = true;
			Stored->Style = 2;
		}
		else
		{
			FTBTrap Trap;
			Trap.Floor = Floor;
			Trap.Type = Kind > 2 ? static_cast<uint8>(Kind - 1) : Kind;
			Trap.Span = Ledge.HalfAngle * Random.FRandRange(0.45f, 0.75f);
			Trap.Angle = FMath::UnwindRadians(Ledge.CenterAngle + Random.FRandRange(-0.45f, 0.45f) * Ledge.HalfAngle);
			Trap.Timer = Trap.Type == TBData::TrapBear || Trap.Type == TBData::TrapBanana ? 0.f : Random.FRandRange(0.f, TrapCycle(Trap.Type));
			Traps.Add(Trap);
		}
	}

	// kartka z dziennika: jedna na poziom, zawsze na tym samym piętrze
	const int32 NoteLevel = Floor / TBData::FloorsPerLevel;
	if (Floor % TBData::FloorsPerLevel == 13 + (NoteLevel * 17) % 45 && NoteLevel < TBData::NoteCount && !(NotesSeen & (1u << NoteLevel)))
	{
		FTBNote Drop;
		Drop.Floor = Floor;
		Drop.Angle = FMath::UnwindRadians(Ledge.CenterAngle + (Ledge.bFullRing ? 0.f : 0.5f * Ledge.HalfAngle));
		Drop.Index = NoteLevel;
		NoteDrops.Add(Drop);
	}

	// Ozdoby na ścianie między tym piętrem a następnym.
	const int32 DecoCount = Random.RandRange(0, 3);
	for (int32 Index = 0; Index < DecoCount; ++Index)
	{
		FTBDecoration Deco;
		Deco.Angle = Random.FRandRange(-PI, PI);
		Deco.Height = Floor * FloorSpacing + FloorSpacing * Random.FRandRange(0.45f, 0.62f);
		const float Roll = Random.FRand();
		Deco.Type = Roll < 0.24f ? 1 : (Roll < 0.44f ? 0 : (Roll < 0.56f ? 2 : static_cast<uint8>(Random.RandRange(3, 8))));
		Deco.Seed = Random.FRandRange(0.f, 100.f);
		Decorations.Add(Deco);
	}
}

void ATBTowerGame::SpawnEnemyOnFloor(const FTBLedge& Ledge, uint8 Type)
{
	const TBData::FEnemyDef& Def = TBData::Enemies[Type];
	FTBEnemy Enemy;
	Enemy.Id = NextEnemyId++;
	Enemy.Type = Type;
	Enemy.HomeFloor = Ledge.Floor;
	Enemy.Angle = FMath::UnwindRadians(Ledge.CenterAngle + Random.FRandRange(-0.6f, 0.6f) * Ledge.HalfAngle);
	Enemy.Height = Ledge.Floor * FloorSpacing;
	Enemy.MaxHealth = Enemy.Health = Def.Health * EnemyHealthScale(Ledge.Floor);
	Enemy.Damage = Def.ContactDamage * EnemyDamageScale(Ledge.Floor);
	Enemy.Direction = Random.FRand() < 0.5f ? -1.f : 1.f;
	Enemy.Timer = Random.FRandRange(0.5f, 2.f);
	Enemy.AnimTime = Random.FRandRange(0.f, 3.f);
	if (Type == TBData::Bat)
	{
		Enemy.Height += 95.f;   // nietoperz wisi w powietrzu nad platformą
	}
	else if (Type == TBData::Imp)
	{
		Enemy.Height += 120.f;  // chochlik lata
	}
	else if (Type == TBData::Pigeon)
	{
		Enemy.Height += 150.f;  // gołąb krąży nad głowami
	}
	else if (Type == TBData::Ghost)
	{
		Enemy.Height += 110.f;  // upiór unosi się nad platformą
	}
	else if (Type == TBData::Spider)
	{
		Enemy.Height += 270.f;  // pająk czeka na nici
		Enemy.bHanging = true;
	}
	// elita: od 30. piętra, rzadko - mocniejsza, większa i z lepszymi łupami
	if (Ledge.Floor >= 14 && Random.FRand() < FMath::Min(0.2f, 0.07f + Ledge.Floor * 0.00025f))
	{
		Enemy.bElite = true;
		Enemy.MaxHealth = Enemy.Health = Enemy.MaxHealth * 2.6f;
		Enemy.Damage *= 1.45f;
		Enemy.SizeScale = 1.2f;
		Enemy.Barrier = Enemy.BarrierMax = Enemy.MaxHealth * 0.55f;
	}
	else if (Ledge.Floor >= 28 && Random.FRand() < FMath::Min(0.3f, 0.08f + Ledge.Floor * 0.0004f))
	{
		// zwykły potwór w pancerzu: na niego też potrzeba umiejętności
		Enemy.Barrier = Enemy.BarrierMax = Enemy.MaxHealth * 0.6f;
	}
	Enemy.HomeAngle = Enemy.Angle;
	Enemy.HomeHeight = Enemy.Height;
	if (bNaturalSpawn && bDarkSide)
	{
		// po przejściu na stronę mroku: część potworów ci służy, a polują na ciebie łowcy światła
		const float Roll = Random.FRand();
		if (Roll < 0.4f)
		{
			Enemy.Type = Roll < 0.25f ? TBData::Biter : TBData::Archer;
			Enemy.Height = Enemy.HomeHeight = Ledge.Floor * FloorSpacing;
			Enemy.bHanging = false;
			Enemy.NpcLook = 20;
			Enemy.MaxHealth = Enemy.Health = 42.f * EnemyHealthScale(Ledge.Floor);
		}
		else if (Roll < 0.75f)
		{
			Enemy.bFriendly = true;
		}
	}
	Enemies.Add(Enemy);
}

void ATBTowerGame::EnsureFloorsUpTo(int32 Floor)
{
	while (NextFloorToGenerate <= Floor)
	{
		GenerateFloor(NextFloorToGenerate++);
	}
}

void ATBTowerGame::RemoveFloorsBelow(int32 Floor)
{
	for (auto It = Ledges.CreateIterator(); It; ++It)
	{
		if (It.Key() < Floor)
		{
			It.RemoveCurrent();
		}
	}
	for (auto It = Checkpoints.CreateIterator(); It; ++It)
	{
		if (It.Key() < Floor)
		{
			It.RemoveCurrent();
		}
	}
	const float MinHeight = Floor * FloorSpacing;
	Decorations.RemoveAllSwap([MinHeight](const FTBDecoration& Deco) { return Deco.Height < MinHeight; });
	Enemies.RemoveAllSwap([MinHeight](const FTBEnemy& Enemy) { return Enemy.Height < MinHeight; });
	Chests.RemoveAllSwap([Floor](const FTBChest& Chest) { return Chest.Floor < Floor; });
	Traps.RemoveAllSwap([Floor](const FTBTrap& Trap) { return Trap.Floor < Floor; });
	Sirens.RemoveAllSwap([Floor](const FTBSiren& Siren) { return Siren.Floor < Floor; });
	Villagers.RemoveAllSwap([Floor](const FTBVillager& Villager) { return Villager.Floor < Floor; });
	FoundCompanions.RemoveAllSwap([Floor](const FTBFoundCompanion& Found) { return Found.Floor < Floor; });
	FallenLedges.RemoveAll([Floor](const FFallenLedge& Fallen) { return Fallen.Ledge.Floor < Floor; });
}

bool ATBTowerGame::IsOnLedge(const FTBLedge& Ledge, float Angle, float Margin) const
{
	if (Ledge.bFullRing)
	{
		return true;
	}
	if (Ledge.bGone)
	{
		return false;
	}
	return FMath::Abs(AngleDelta(Ledge.CenterAngle, Angle)) <= Ledge.HalfAngle + Margin / GetWalkRadius();
}

const FTBLedge* ATBTowerGame::FindLedgeBelow(float Angle, float Height) const
{
	if (bInRoom)
	{
		return Ledges.Find(RoomFloor);   // w komnacie liczy się tylko jej podłoga
	}
	const int32 Top = FMath::FloorToInt(Height / FloorSpacing + 0.001f);
	for (int32 Floor = Top; Floor >= Top - 6 && Floor >= 0; --Floor)
	{
		if (const FTBLedge* Ledge = Ledges.Find(Floor))
		{
			if (IsOnLedge(*Ledge, Angle))
			{
				return Ledge;
			}
		}
	}
	return nullptr;
}

float ATBTowerGame::EnemyCenterOffset(const FTBEnemy& Enemy)
{
	return TBData::IsFlyer(Enemy.Type) ? 0.f : TBData::Enemies[Enemy.Type].Radius * Enemy.SizeScale;
}

FVector2D ATBTowerGame::OffsetTo(float FromAngle, float FromHeight, float ToAngle, float ToHeight) const
{
	// Odległość na powierzchni wieży: po obwodzie (x) i w pionie (y).
	return FVector2D(AngleDelta(FromAngle, ToAngle) * GetWalkRadius(), ToHeight - FromHeight);
}

bool ATBTowerGame::IsResting() const
{
	return bGrounded && LastCheckpointFloor > 0 && GroundFloor == LastCheckpointFloor && !bRebelsNear && !Boss.bAlive;
}

// ================================================================== pętla gry

void ATBTowerGame::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Hazard i losowanie skrzyni idą w czasie rzeczywistym (gra stoi, gdy menu jest otwarte).
	UpdateRoulette();
	UpdateCase();
	UpdateDice();
	UpdateGames();

	// Walka z syreną (QTE) idzie swoim zegarem, reszta świata stoi.
	if (OpenMenu == ETBMenu::Qte)
	{
		UpdateQte(FMath::Min(DeltaSeconds, 0.05f));
		return;
	}

	if (OpenMenu == ETBMenu::Scene)
	{
		UpdateScene(FMath::Min(DeltaSeconds, 0.05f));
		return;
	}

	if (OpenMenu == ETBMenu::Haggle)
	{
		UpdateHaggle(FMath::Min(DeltaSeconds, 0.05f));
		return;
	}

	if (OpenMenu == ETBMenu::Lesson)
	{
		LessonAge += DeltaSeconds;
	}

	if (OpenMenu == ETBMenu::None && bBriefingPending && IsAlive())
	{
		bBriefingPending = false;
		OpenScreen(ETBMenu::Briefing);
	}

	// Otwarte menu zatrzymuje grę.
	if (IsMenuOpen())
	{
		return;
	}

	float Dt = FMath::Min(DeltaSeconds, 0.05f);

	// "Hit stop": krótkie zamrożenie przy mocnym trafieniu (jak w grach bijatykach).
	if (HitStopTime > 0.f)
	{
		HitStopTime -= Dt;
		return;
	}
	// Zwolnione tempo po pokonaniu bossa.
	if (SlowMotionTime > 0.f)
	{
		SlowMotionTime -= Dt;
		Dt *= 0.35f;
	}
	if (bPendingRespawn)
	{
		// w fabule po śmierci wyskakuje okno z wyborem (otwieramy je poza pętlami walki)
		OpenDeathWindow();
		return;
	}
	UpdateDeath(Dt);
	GameTime += Dt;
	UpdateLedges(Dt);

	// Kilka małych kroków fizyki na klatkę: pewne lądowania nawet przy dużej prędkości.
	const int32 Steps = FMath::Max(1, FMath::CeilToInt(Dt / (1.f / 240.f)));
	for (int32 Step = 0; Step < Steps; ++Step)
	{
		StepPlayer(Dt / Steps);
	}
	UpdateHook(Dt);
	UpdateSeal(Dt);

	// Boss startuje także wtedy, gdy ktoś przeskoczy pierścień areny bez lądowania na nim.
	if (!Boss.bAlive && !bInRoom)
	{
		const int32 NearFloor = FMath::FloorToInt(PlayerHeight / FloorSpacing);
		for (int32 Floor = NearFloor; Floor >= NearFloor - 3 && Floor > 0; --Floor)
		{
			const FTBCheckpoint* Arena = Checkpoints.Find(Floor);
			if (Arena && Arena->bBoss && !Arena->bBossDefeated && PlayerHeight >= Floor * FloorSpacing)
			{
				StartBoss(Floor);
				break;
			}
		}
	}

	// atak: klik = zwykły, przytrzymanie = ładowanie mocnego ataku
	AttackCooldown = FMath::Max(0.f, AttackCooldown - Dt);
	AttackAnimTime = FMath::Max(0.f, AttackAnimTime - Dt);
	UpdateCharge(Dt);
	UpdateSpecial(Dt);

	// picie mikstury
	if (DrinkTime > 0.f)
	{
		DrinkTime -= Dt;
		if (DrinkTime <= 0.f && bDrinkHealPending)
		{
			bDrinkHealPending = false;
			const float Heal = HasKey(TBData::KeyVampire) ? 0.f : FMath::Min((40.f + GetMaxHealth() * 0.12f) * (1.f + Stat(TBData::PotionPower) / 100.f), GetMaxHealth() - Health);
			Health += Heal;
			AddFloatText(PlayerAngle, PlayerHeight + 170.f, FMath::RoundToInt(Heal), 3);
			SpawnStars(8, PlayerAngle, PlayerHeight + 100.f);
		}
	}

	InvulnerableTime = FMath::Max(0.f, InvulnerableTime - Dt);
	HurtFlash = FMath::Max(0.f, HurtFlash - Dt);
	DashCooldown = FMath::Max(0.f, DashCooldown - Dt);
	FuryTime = FMath::Max(0.f, FuryTime - Dt);
	if (Stat(TBData::Regen) > 0.f && IsAlive() && !HasKey(TBData::KeyClock))
	{
		Health = FMath::Min(GetMaxHealth(), Health + Stat(TBData::Regen) * Dt);
	}

	// cienie za postacią podczas uniku
	if (DashTime > 0.f)
	{
		GhostTimer -= Dt;
		if (GhostTimer <= 0.f)
		{
			GhostTimer = 0.03f;
			FTBParticle Ghost;
			Ghost.Angle = PlayerAngle;
			Ghost.Height = PlayerHeight;
			Ghost.Radius = GetWalkRadius();
			Ghost.MaxLife = Ghost.Life = 0.25f;
			Ghost.StartSize = Ghost.EndSize = 1.f;
			Ghost.Rotation = bFacingRight ? 1.f : -1.f;
			Ghost.Color = FLinearColor(0.45f, 0.8f, 1.f, 0.6f);
			Ghost.Type = 5;
			Particles.Add(Ghost);
		}
	}

	if (CurrentCombo > 0 && GameTime - LastComboTime > ComboTimeLimit)
	{
		EndCombo();
	}

	UpdateCharacterMood(Dt);
	UpdateClassesAndSpells(Dt);
	UpdateSkills(Dt);
	UpdateCat(Dt);
	UpdateWanderer(Dt);
	UpdateRoom(Dt);
	UpdateEnergy(Dt);
	UpdateCompanions(Dt);
	UpdateEvents(Dt);
	UpdateSirens();
	UpdateVillagers(Dt);
	UpdatePowers(Dt);
	UpdateAlly(Dt);
	UpdateStory(Dt);
	UpdateSlide(Dt);
	if (!bInRoom)
	{
		UpdateNotes();
	UpdateTraps(Dt);
	}
	UpdateEnemies(WarpTime > 0.f ? Dt * 0.5f : Dt);
	UpdateBoss(WarpTime > 0.f ? Dt * 0.5f : Dt);
	UpdateShockwaves(WarpTime > 0.f ? Dt * 0.5f : Dt);
	UpdateHazards(Dt);
	UpdateProjectiles(Dt);
	if (!bInRoom)
	{
		UpdateChests();
	}
	UpdatePickups(Dt);
	UpdateMist(Dt);
	UpdateCamera(Dt);
	UpdateParticles(Dt);

	// Czy gracz stoi przy sprzedawcy albo czarodzieju?
	NearbyNpc = 0;
	if (IsResting())
	{
		if (const FTBCheckpoint* Checkpoint = Checkpoints.Find(LastCheckpointFloor))
		{
			const float Reach = 120.f / GetWalkRadius();
			if (FMath::Abs(AngleDelta(PlayerAngle, Checkpoint->VendorAngle)) < Reach)
			{
				NearbyNpc = 1;
			}
			else if (FMath::Abs(AngleDelta(PlayerAngle, Checkpoint->WizardAngle)) < Reach)
			{
				NearbyNpc = 2;
			}
			else if (FMath::Abs(AngleDelta(PlayerAngle, Checkpoint->GamblerAngle)) < Reach)
			{
				NearbyNpc = 3;
			}
			else if (FMath::Abs(AngleDelta(PlayerAngle, Checkpoint->MasterAngle)) < Reach)
			{
				NearbyNpc = 4;
			}
			else if (FMath::Abs(AngleDelta(PlayerAngle, Checkpoint->WeaponsmithAngle)) < Reach)
			{
				NearbyNpc = 5;
			}
			else if (FMath::Abs(AngleDelta(PlayerAngle, Checkpoint->ArmorerAngle)) < Reach)
			{
				NearbyNpc = 6;
			}
			else if (FMath::Abs(AngleDelta(PlayerAngle, Checkpoint->SpellShopAngle)) < Reach)
			{
				NearbyNpc = 7;
			}
			else if (FMath::Abs(AngleDelta(PlayerAngle, Checkpoint->KeeperAngle)) < Reach)
			{
				NearbyNpc = 11;   // opiekunka schroniska
			}
			const int32 Post = NearbyNpc == 11 ? 8 : NearbyNpc;
			if (Post > 0 && (Checkpoint->GoneMask & (1u << Post)))
			{
				NearbyNpc = 0;    // ta postać się zbuntowała
			}
		}
	}
	if (NearbyNpc == 0 && CanPetCat() && PetTime <= 0.f && FMath::Abs(AngleDelta(PlayerAngle, CatAngle)) < 130.f / GetWalkRadius())
	{
		NearbyNpc = 8;   // kot!
	}
	if (NearbyNpc == 0 && !bInRoom && bGrounded)
	{
		if (const FTBRoom* Room = Rooms.Find(GroundFloor))
		{
			if (!Room->bDone && FMath::Abs(AngleDelta(PlayerAngle, Room->DoorAngle)) < 140.f / GetWalkRadius())
			{
				NearbyNpc = 10;   // drzwi komnaty
			}
		}
	}
	if (NearbyNpc == 0 && WandererFloor >= 0 && !bWandererLeaving && bGrounded && GroundFloor == WandererFloor &&
		FMath::Abs(AngleDelta(PlayerAngle, WandererAngle)) < 130.f / GetWalkRadius())
	{
		NearbyNpc = 9;   // wędrowiec
	}
	if (NearbyNpc == 0 && bGrounded)
	{
		for (const FTBFoundCompanion& Found : FoundCompanions)
		{
			if (!Found.bTaken && Found.Floor == GroundFloor && FMath::Abs(AngleDelta(PlayerAngle, Found.Angle)) < 130.f / GetWalkRadius())
			{
				NearbyNpc = 12;   // klatka z towarzyszem
			}
		}
		for (const FTBVillager& Villager : Villagers)
		{
			if (Villager.State == 0 && Villager.Floor == GroundFloor && FMath::Abs(AngleDelta(PlayerAngle, Villager.Angle)) < 130.f / GetWalkRadius())
			{
				NearbyNpc = 13;   // więzień
			}
		}
	}

	if (bInRoom)
	{
		NearbyNpc = (RoomX < 260.f && !bRoomFight && bGrounded && PetRescueTime <= 0.f) ? 14 : 0;   // drzwi powrotne
	}
	UpdateTutorial(Dt);

	if (!bInRoom)
	{
		EnsureFloorsUpTo(FMath::FloorToInt(PlayerHeight / FloorSpacing) + 25);   // w komnacie wieża nie rośnie
	}
	// Dolna część wieży kruszy się: niżej jest otchłań, a upadek tam kończy run.
	const int32 NewAbyss = FMath::Max(0, MaxFloorReached - AbyssDistance);
	if (NewAbyss > AbyssFloor)
	{
		AbyssFloor = NewAbyss;
		RemoveFloorsBelow(AbyssFloor);
		Pickups.RemoveAllSwap([this](const FTBPickup& Pickup) { return Pickup.Height < AbyssFloor * FloorSpacing - 100.f; });
	}
	if (IsAlive() && AbyssFloor > 0 && PlayerHeight < AbyssFloor * FloorSpacing - 450.f)
	{
		FallIntoAbyss();
	}
}

bool ATBTowerGame::IsAlive() const
{
	const ATBGameMode* GameMode = GetWorld()->GetAuthGameMode<ATBGameMode>();
	return !(GameMode && GameMode->IsGameOver());
}

// ================================================================== gracz

void ATBTowerGame::PressJump()
{
	if (OpenMenu == ETBMenu::Qte)
	{
		QtePress(0);
		return;
	}
	if (OpenMenu == ETBMenu::Briefing || OpenMenu == ETBMenu::Note || OpenMenu == ETBMenu::Lesson)
	{
		CloseMenu();
		return;
	}
	bJumpHeld = true;
	if (IsMenuOpen() || !IsAlive() || SplatTime > 0.f || PetTime > 0.f)
	{
		return;
	}
	if (HookState == 4)
	{
		ReleaseHook();   // skok puszcza linę
		return;
	}
	// skok ze ślizgu: zachowuje rozpęd
	if (SlideTime > 0.f && bGrounded)
	{
		SlideTime = 0.f;
		DoJump(1.f);
		return;
	}
	// Podwójny skok: drugi skok w powietrzu (umiejętność).
	if (!bGrounded && CoyoteTime <= 0.f && HasFlag(TBData::FlagDoubleJump) && !bUsedDoubleJump)
	{
		bUsedDoubleJump = true;
		PlayerVelocityY = BaseJumpVelocity * 0.9f * (1.f + Stat(TBData::JumpPower) / 100.f);
		SpawnStars(5, PlayerAngle, PlayerHeight + 20.f);
		Sfx(TEXT("jump"), 0.8f, 0.1f);
		return;
	}
	if (DrinkTime > 0.f)
	{
		return;
	}
	// Stojąc (albo idąc powoli) ładujesz skok jak w Jump Kingu; w biegu skaczesz od razu.
	if (bGrounded && FMath::Abs(PlayerSpeed) < 220.f && DashTime <= 0.f && !bChargingAttack)
	{
		bChargingJump = true;
		ChargeTime = 0.f;
		return;
	}
	JumpBufferTime = JumpBufferWindow;
}

void ATBTowerGame::ReleaseJump()
{
	bJumpHeld = false;
	if (!bChargingJump)
	{
		// Puszczenie skoku w locie ucina wznoszenie: klik = niski skok, przytrzymanie = wysoki.
		const float Cut = ShortJumpVelocity * (1.f + Stat(TBData::JumpPower) / 100.f);
		if (bJumpCuttable && !bGrounded && PlayerVelocityY > Cut)
		{
			PlayerVelocityY = Cut;
		}
		bJumpCuttable = false;
		return;
	}
	bChargingJump = false;
	if (bGrounded && IsAlive() && SplatTime <= 0.f)
	{
		DoJump(1.f + ChargeJumpBonus * GetChargeRatio());
		// kierunek wybierasz w chwili puszczenia (jak w Jump Kingu)
		if (!FMath::IsNearlyZero(MoveInput))
		{
			PlayerSpeed = FMath::Sign(MoveInput) * GetRunSpeedMax() * 0.8f;
		}
		if (GetChargeRatio() > 0.95f)
		{
			SpawnStars(6, PlayerAngle, PlayerHeight + 10.f);
		}
	}
	ChargeTime = 0.f;
}

void ATBTowerGame::DoJump(float Multiplier)
{
	const float SpeedRatio = FMath::Min(1.f, FMath::Abs(PlayerSpeed) / MaxRunSpeed);
	PlayerVelocityY = (BaseJumpVelocity + SpeedJumpBonus * SpeedRatio) * Multiplier * (1.f + Stat(TBData::JumpPower) / 100.f);
	Sfx(TEXT("jump"), Multiplier > 1.2f ? 1.f : 0.7f);
	bGrounded = false;
	JumpBufferTime = 0.f;
	CoyoteTime = 0.f;
	PeakHeight = PlayerHeight;
	SpawnDust(Multiplier > 1.2f ? 8 : 4, 0.6f * Multiplier);
	// zwykły skok można skrócić, puszczając przycisk (ładowany skok ma już swoją siłę)
	bJumpCuttable = Multiplier <= 1.01f;
	const float Cut = ShortJumpVelocity * (1.f + Stat(TBData::JumpPower) / 100.f);
	if (bJumpCuttable && !bJumpHeld && PlayerVelocityY > Cut)
	{
		PlayerVelocityY = Cut;
	}
}

void ATBTowerGame::Speak(const FString& Text)
{
	Speech = Text;
	SpeechTime = GameTime;
}

void ATBTowerGame::UpdateCharacterMood(float Dt)
{
	SplatTime = FMath::Max(0.f, SplatTime - Dt);
	LandTime = FMath::Max(0.f, LandTime - Dt);
	SkidTime = FMath::Max(0.f, SkidTime - Dt);
	CheerTime = FMath::Max(0.f, CheerTime - Dt);
	if (bChargingJump)
	{
		ChargeTime = FMath::Min(MaxChargeTime * 1.5f, ChargeTime + Dt);
	}

	// stanie w miejscu: po chwili rycerz się rozgląda, potem siada
	const bool bIdle = bGrounded && FMath::Abs(PlayerSpeed) < 15.f && FMath::IsNearlyZero(MoveInput) && !bChargingJump &&
		AttackAnimTime <= 0.f && SplatTime <= 0.f && IsAlive();
	if (bIdle)
	{
		IdleTime += Dt;
		if (IdleTime > 7.f && !bSaidIdleLine)
		{
			bSaidIdleLine = true;
			Quip(TBQuip::Idle);
		}
	}
	else
	{
		IdleTime = 0.f;
		bSaidIdleLine = false;
	}

	// balansowanie na krawędzi platformy
	bNearEdge = false;
	if (bGrounded && FMath::Abs(PlayerSpeed) < 60.f)
	{
		if (const FTBLedge* Ledge = Ledges.Find(GroundFloor))
		{
			if (!Ledge->bFullRing)
			{
				const float FromCenter = FMath::Abs(AngleDelta(Ledge->CenterAngle, PlayerAngle)) * GetWalkRadius();
				bNearEdge = FromCenter > Ledge->HalfAngle * GetWalkRadius() - 24.f;
			}
		}
	}

	// kroki: mały kurz przy każdym kroku
	const int32 StepIndex = FMath::FloorToInt(RunCycle / 3.f);
	if (StepIndex != LastStepIndex && bGrounded && FMath::Abs(PlayerSpeed) > 150.f)
	{
		SpawnDust(1, 0.35f);
	}
	LastStepIndex = StepIndex;

	// mało zdrowia
	const float HealthRatio = Health / FMath::Max(1.f, GetMaxHealth());
	if (HealthRatio < 0.25f && !bSaidLowHealth && IsAlive())
	{
		bSaidLowHealth = true;
		Quip(TBQuip::LowHealth);
	}
	else if (HealthRatio > 0.5f)
	{
		bSaidLowHealth = false;
	}
}

void ATBTowerGame::PressDash()
{
	// Unik jak w Hades: krótki zryw z nietykalnością. W powietrzu raz na skok.
	const int32 MaxAirDashes = HasFlag(TBData::FlagAirDashTwice) ? 2 : 1;
	if (IsMenuOpen() || !IsAlive() || SplatTime > 0.f || DrinkTime > 0.f || PetTime > 0.f || SlideTime > 0.f || DashCooldown > 0.f || DashTime > 0.f || (!bGrounded && AirDashes >= MaxAirDashes))
	{
		return;
	}
	DashDirection = !FMath::IsNearlyZero(MoveInput) ? FMath::Sign(MoveInput) : (bFacingRight ? 1.f : -1.f);
	DashTime = DashDuration;
	DashCooldown = DashCooldownTime * FMath::Max(0.25f, 1.f - Stat(TBData::DashCooldown) / 100.f);
	InvulnerableTime = FMath::Max(InvulnerableTime, DashDuration + 0.06f);
	GhostTimer = 0.f;
	bChargingAttack = false;
	AttackCharge = 0.f;
	if (!bGrounded)
	{
		++AirDashes;
		bAirDashUsed = true;
	}
	SpawnDust(5, 0.8f);
	Sfx(TEXT("dash"));
}

void ATBTowerGame::PressDown()
{
	// Strzałka w dół / S: zeskok przez platformę na niższe piętro.
	if (OpenMenu == ETBMenu::Qte)
	{
		QtePress(2);
		return;
	}
	if (IsMenuOpen() || !IsAlive() || !bGrounded || SplatTime > 0.f || DrinkTime > 0.f || PetTime > 0.f || (bInRoom ? RoomPlatform < 0 : (GroundFloor <= AbyssFloor || GroundFloor == 0)))
	{
		return;
	}
	if (Boss.bAlive && GroundFloor == Boss.Floor)
	{
		return;  // z areny bossa nie da się uciec w dół
	}
	DropFloor = GroundFloor;
	DropTime = 0.3f;
	bGrounded = false;
	bChargingJump = false;
	PlayerVelocityY = -250.f;
	PeakHeight = PlayerHeight;
	CoyoteTime = 0.f;
	SpawnDust(4, 0.5f);
	Sfx(TEXT("swing"), 0.4f, 0.1f);
}

void ATBTowerGame::PressSlide()
{
	// Shift w biegu = ślizg; w miejscu albo w powietrzu działa jak unik.
	const bool bCanSlide = bGrounded && FMath::Abs(PlayerSpeed) > 300.f && SlideTime <= 0.f && SlideCooldown <= 0.f && DashTime <= 0.f &&
		SplatTime <= 0.f && DrinkTime <= 0.f && !bChargingJump && IsAlive() && !IsMenuOpen();
	if (!bCanSlide)
	{
		PressDash();
		return;
	}
	SlideDirection = FMath::Sign(PlayerSpeed);
	SlideTime = SlideDuration * (HasFlag(TBData::FlagSlideMaster) ? 1.5f : 1.f);
	SlideCooldown = SlideTime + 0.35f;
	bChargingAttack = false;
	AttackCharge = 0.f;
	SpawnDust(8, 1.f);
	Sfx(TEXT("slide"));
}

void ATBTowerGame::UpdateSlide(float Dt)
{
	SlideCooldown = FMath::Max(0.f, SlideCooldown - Dt);
	if (SlideTime <= 0.f)
	{
		return;
	}
	SlideTime -= Dt;
	if (!bGrounded || !IsAlive())
	{
		SlideTime = 0.f;  // zjechał z platformy: dalej leci z rozpędem
		return;
	}
	SlideDustTimer -= Dt;
	if (SlideDustTimer <= 0.f)
	{
		SlideDustTimer = 0.04f;
		SpawnDust(2, 0.7f);
	}
	// ślizg podcina wrogów na tym samym piętrze: mniejsi lecą w otchłań
	const bool bMaster = HasFlag(TBData::FlagSlideMaster);
	for (FTBEnemy& Enemy : Enemies)
	{
		if (Enemy.bDead || Enemy.Type == TBData::Bat || FMath::Abs(Enemy.Height - PlayerHeight) > 70.f)
		{
			continue;
		}
		const float Dx = AngleDelta(PlayerAngle, Enemy.Angle) * GetWalkRadius();
		if (FMath::Abs(Dx) > TBData::Enemies[Enemy.Type].Radius * Enemy.SizeScale + 40.f)
		{
			continue;
		}
		const bool bSmall = Enemy.Type == TBData::Biter || Enemy.Type == TBData::Archer || Enemy.SizeScale < 0.9f;
		if (bSmall || bMaster)
		{
			KickEnemy(Enemy, SlideDirection);
		}
		else if (Enemy.HitFlash <= 0.f)
		{
			DamageEnemy(Enemy, WeaponDamage(TBData::Fists) * 1.2f, SlideDirection, 900.f);
		}
	}
	if (Boss.bAlive && Boss.Type != TBData::StormWitch && Boss.HitFlash <= 0.f &&
		FMath::Abs(AngleDelta(PlayerAngle, Boss.Angle)) * GetWalkRadius() < BossRadius() + 30.f && FMath::Abs(Boss.Height - PlayerHeight) < 80.f)
	{
		HitSpot = FVector2D(PlayerAngle, PlayerHeight + 20.f);
		bHitSpotSet = true;
		DamageBoss(WeaponDamage(TBData::Fists) * 1.5f, true);
		bHitSpotSet = false;
		SlideTime = 0.f;
		PlayerSpeed = -SlideDirection * 400.f;
	}
}

void ATBTowerGame::KickEnemy(FTBEnemy& Enemy, float Direction)
{
	const float CenterY = Enemy.Height + EnemyCenterOffset(Enemy);
	Enemy.KnockVelocity = Direction * 1200.f;
	AddFloatText(Enemy.Angle, CenterY + 90.f, 0, 8);
	Sfx(TEXT("hit_heavy"), 0.8f);
	HitStopTime = FMath::Max(HitStopTime, 0.05f);
	// bonusowe złoto za zrzucenie w otchłań
	const int32 Bonus = FMath::Max(1, FMath::RoundToInt(TBData::Enemies[Enemy.Type].Gold * 0.5f * (1.f + Stat(TBData::GoldFind) / 100.f)));
	Gold += Bonus;
	KillEnemy(Enemy);
	// ciało leci daleko od wieży i spada w dół
	if (Particles.Num() > 0)
	{
		for (int32 Index = Particles.Num() - 1; Index >= 0; --Index)
		{
			if (Particles[Index].Type == 6)
			{
				FTBParticle& Body = Particles[Index];
				Body.AngularVelocity = Direction * 900.f / GetWalkRadius();
				Body.VerticalVelocity = 520.f;
				Body.Gravity = 2400.f;
				Body.MaxLife = Body.Life = 1.4f;
				Body.Spin *= 1.6f;
				break;
			}
		}
	}
}

void ATBTowerGame::PressBlock()
{
	if (IsMenuOpen() || !IsAlive() || SplatTime > 0.f || DrinkTime > 0.f || PetTime > 0.f)
	{
		return;
	}
	if (IsTwoHanded())
	{
		ShowMessage(FString::Printf(TEXT("%s jest dwuręczna - nie masz tarczy!"), *GetWeaponName(CurrentWeapon)));
		Sfx(TEXT("error"), 0.4f);
		return;
	}
	bBlocking = true;
	BlockStartTime = GameTime;
	// okno parowania tylko, gdy nie klikasz bloku bez przerwy
	bParryArmed = GameTime - LastBlockPress > 0.45f;
	LastBlockPress = GameTime;
	bChargingAttack = false;
	AttackCharge = 0.f;
	bAttackHeld = false;
	SlideTime = 0.f;
	Sfx(TEXT("block"), 0.35f, 0.1f);
}

void ATBTowerGame::ReleaseBlock()
{
	bBlocking = false;
}

int32 ATBTowerGame::TryBlock(float AttackerSide, FTBEnemy* Attacker, bool bBossAttack)
{
	if (!bBlocking || !IsAlive())
	{
		return 0;
	}
	// tarcza osłania tylko z przodu
	const float Facing = bFacingRight ? 1.f : -1.f;
	if (AttackerSide * Facing < 0.f)
	{
		return 0;
	}
	const bool bPerfect = bParryArmed && GameTime - BlockStartTime <= GetParryWindow();
	if (Attacker && !Attacker->bDead && HasFlag(TBData::FlagBlockThorns))
	{
		DamageEnemy(*Attacker, Attacker->Damage * 2.f + 8.f, AttackerSide, 200.f, false);
	}
	if (bPerfect)
	{
		bParryArmed = false;
		if (HasKey(TBData::KeyParry))
		{
			for (float& Cooldown : SpellCooldowns)
			{
				Cooldown = FMath::Max(0.f, Cooldown - 3.f);
			}
		}
		ParryTime = GameTime;
		Sfx(TEXT("parry"));
		HitStopTime = FMath::Max(HitStopTime, 0.12f);
		SlowMotionTime = FMath::Max(SlowMotionTime, 0.35f);
		ShakeTime = 0.2f;
		ShakeStrength = 6.f;
		InvulnerableTime = FMath::Max(InvulnerableTime, 0.4f);
		SpawnStars(10, PlayerAngle + Facing * 50.f / GetWalkRadius(), PlayerHeight + 90.f);
		AddFloatText(PlayerAngle, PlayerHeight + 190.f, 0, 9);
		if (Attacker)
		{
			Attacker->StunTime = Attacker->bElite ? 1.3f : 1.8f;
			Attacker->WindUp = 0.f;
			Attacker->AttackTime = 0.f;
			Attacker->KnockVelocity = AttackerSide * 450.f;
		}
		if (bBossAttack && Boss.bAlive)
		{
			// boss też się przewraca: golem traci pancerz, szczur obrywa mocniej
			AddGuardDamage(HasKey(TBData::KeyParry) ? 60.f : 34.f);
			Boss.HitFlash = 0.3f;
			if (Boss.bAlive && Boss.Exposed <= 0.f && Boss.Type == TBData::FrostKnight && Boss.State == 2)
			{
				ExposeBoss(4.5f, TEXT("SPAROWANA SZARŻA!"));
			}
		}
		if (Random.FRand() < 0.3f)
		{
			Quip(TBQuip::Parry);
		}
		return 2;
	}
	Sfx(TEXT("block"));
	AddFloatText(PlayerAngle, PlayerHeight + 170.f, 0, 10);
	PlayerSpeed = -AttackerSide * 260.f;
	if (!bBossAttack)
	{
		InvulnerableTime = FMath::Max(InvulnerableTime, 0.45f);
	}
	return 1;
}

void ATBTowerGame::PressHook()
{
	if (OpenMenu == ETBMenu::Scene)
	{
		SceneAdvance();   // spacja przewija scenę
		return;
	}
	if (OpenMenu == ETBMenu::Qte)
	{
		QtePress(4);
		return;
	}
	if (OpenMenu == ETBMenu::Briefing || OpenMenu == ETBMenu::Note || OpenMenu == ETBMenu::Lesson)
	{
		CloseMenu();
		return;
	}
	if (OpenMenu == ETBMenu::Haggle)
	{
		HaggleStrike();
		return;
	}
	if (IsMenuOpen() || !IsAlive() || SplatTime > 0.f || DrinkTime > 0.f || PetTime > 0.f || HookState != 0 || HookCooldown > 0.f)
	{
		return;
	}
	bHookHeld = true;
	if (HookCharges <= 0)
	{
		ShowMessage(TEXT("Lina odpocznie, gdy staniesz na platformie."));
		Sfx(TEXT("error"), 0.4f);
		return;
	}
	const float WalkR = GetWalkRadius();
	const float ChestHeight = PlayerHeight + 82.f;
	float BestT = HookRange;
	HookKind = 0;
	HookEnemyId = -1;

	// wróg na linii - przyciągamy go do siebie
	for (const FTBEnemy& Enemy : Enemies)
	{
		if (Enemy.bDead)
		{
			continue;
		}
		const FVector2D To = OffsetTo(PlayerAngle, ChestHeight, Enemy.Angle, Enemy.Height + EnemyCenterOffset(Enemy));
		const float T = static_cast<float>(FVector2D::DotProduct(To, AimDirection));
		const float Miss = static_cast<float>((To - AimDirection * T).Size());
		if (T > 0.f && T < BestT && Miss < TBData::Enemies[Enemy.Type].Radius * Enemy.SizeScale + 30.f)
		{
			BestT = T;
			HookKind = 2;
			HookEnemyId = Enemy.Id;
			HookTargetAngle = Enemy.Angle;
			HookTargetHeight = Enemy.Height + EnemyCenterOffset(Enemy);
		}
	}
	// tarczę wiedźmy da się ściągnąć liną
	if (Boss.bAlive && Boss.Type == TBData::StormWitch && Boss.Charges > 0)
	{
		const FVector2D To = OffsetTo(PlayerAngle, ChestHeight, Boss.Angle, BossCenterHeight());
		const float T = static_cast<float>(FVector2D::DotProduct(To, AimDirection));
		if (T > 0.f && T < BestT && (To - AimDirection * T).Size() < BossRadius() + 30.f)
		{
			HookKind = 3;
			HookTargetAngle = Boss.Angle;
			HookTargetHeight = BossCenterHeight();
		}
	}
	if (HookKind == 0)
	{
		// zaczep na ścianie wieży: nad tobą, w stronę kursora (za nisko wycelowany i tak leci skosem w górę)
		FVector2D Way = AimDirection;
		if (Way.Y < 0.45f)
		{
			Way = FVector2D((bFacingRight ? 1.f : -1.f) * 0.76f, 0.65f);
		}
		float Length = FMath::Clamp(AimDistance, 300.f, 520.f);
		if (Way.Y * Length > SealLimit() - ChestHeight + 260.f)
		{
			Length = 300.f;
		}
		HookKind = 1;
		HookTargetAngle = FMath::UnwindRadians(PlayerAngle + static_cast<float>(Way.X) * Length / WalkR);
		HookTargetHeight = ChestHeight + static_cast<float>(Way.Y) * Length;
		if (Boss.bAlive)
		{
			HookTargetHeight = FMath::Min(HookTargetHeight, GetBarrierHeight() + 40.f);
		}
	}
	HookState = 1;
	HookTipAngle = PlayerAngle;
	HookTipHeight = ChestHeight;
	bChargingJump = false;
	SlideTime = 0.f;
	Sfx(TEXT("hook"), 0.8f);
}

void ATBTowerGame::UpdateHook(float Dt)
{
	HookCooldown = FMath::Max(0.f, HookCooldown - Dt);
	if (HookState == 0 || HookState == 4)
	{
		return;
	}
	const float WalkR = GetWalkRadius();
	if (HookState == 1)
	{
		const FVector2D To = OffsetTo(HookTipAngle, HookTipHeight, HookTargetAngle, HookTargetHeight);
		const float Distance = To.Size();
		const float Step = FMath::Min(Distance, 3400.f * Dt);
		const FVector2D Dir = To.GetSafeNormal();
		HookTipAngle = FMath::UnwindRadians(HookTipAngle + Dir.X * Step / WalkR);
		HookTipHeight += Dir.Y * Step;
		if (Distance <= Step + 1.f)
		{
			if (HookKind == 1)
			{
				if (!bHookHeld)
				{
					HookState = 3;   // puszczona, zanim złapała
					return;
				}
				HookState = 4;
				--HookCharges;
				RopeTime = 0.f;
				const float Now = static_cast<float>(OffsetTo(PlayerAngle, PlayerHeight + 82.f, HookTipAngle, HookTipHeight).Size());
				RopeLength = FMath::Clamp(Now * 0.86f, 150.f, 520.f);
				if (bGrounded)
				{
					PlayerVelocityY = 420.f;
					bGrounded = false;
				}
				// lina zamienia spadanie na rozpęd w stronę zaczepu
				PlayerSpeed += FMath::Sign(AngleDelta(PlayerAngle, HookTipAngle)) * 260.f;
				bUsedDoubleJump = false;
				bAirDashUsed = false;
				Sfx(TEXT("block"), 0.6f, 0.2f);
				SpawnStars(4, HookTipAngle, HookTipHeight);
			}
			else if (HookKind == 3)
			{
				HitBossWith(-2, WeaponDamage(CurrentWeapon) * 0.5f, HookTipAngle, HookTipHeight);
				--HookCharges;
				HookState = 3;
			}
			else
			{
				if (HookKind == 2)
				{
					for (FTBEnemy& Enemy : Enemies)
					{
						if (Enemy.Id == HookEnemyId && !Enemy.bDead)
						{
							const float Side = AngleDelta(Enemy.Angle, PlayerAngle) >= 0.f ? 1.f : -1.f;
							Enemy.KnockVelocity = Side * 1000.f;
							Enemy.StunTime = FMath::Max(Enemy.StunTime, 0.9f);
							Enemy.WindUp = 0.f;
							Enemy.AttackTime = 0.f;
							Enemy.KnockVelocity = Enemy.Totem > 0 ? 0.f : Side * 1000.f;
							DamageEnemy(Enemy, WeaponDamage(TBData::Fists) * 0.5f, Side, Enemy.Totem > 0 ? 0.f : 1000.f, false);
							Sfx(TEXT("hit_heavy"), 0.6f);
							break;
						}
					}
				}
				HookState = 3;
			}
		}
		return;
	}
	// hak wraca do ręki
	const FVector2D To = OffsetTo(HookTipAngle, HookTipHeight, PlayerAngle, PlayerHeight + 82.f);
	const float Distance = To.Size();
	const float Step = FMath::Min(Distance, 3800.f * Dt);
	const FVector2D Dir = To.GetSafeNormal();
	HookTipAngle = FMath::UnwindRadians(HookTipAngle + Dir.X * Step / WalkR);
	HookTipHeight += Dir.Y * Step;
	if (Distance <= Step + 1.f)
	{
		HookState = 0;
		HookCooldown = 0.5f;
	}
}

void ATBTowerGame::ReleaseHook()
{
	bHookHeld = false;
	if (HookState != 4)
	{
		return;
	}
	// puszczasz linę: cały rozpęd zostaje, do tego mały podrzut
	HookState = 3;
	const float Best = GetRunSpeedMax() * 2.1f;
	PlayerSpeed = FMath::Clamp(PlayerSpeed * 1.12f, -Best, Best);
	PlayerVelocityY = FMath::Max(PlayerVelocityY * 1.08f, -200.f) + 380.f * (1.f + Stat(TBData::JumpPower) / 100.f);
	LaunchTime = 0.7f;
	bJumpCuttable = false;
	PeakHeight = PlayerHeight;
	SpawnStars(4, PlayerAngle, PlayerHeight + 82.f);
	Sfx(TEXT("jump"), 0.7f, 0.15f);
}

bool ATBTowerGame::StepRope(float Dt)
{
	// wahadło: grawitacja, rozpęd z A/D i sztywna lina
	const float WalkR = GetWalkRadius();
	RopeTime += Dt;
	PlayerVelocityY -= Gravity * 0.62f * GravityFactor() * Dt;
	FVector2D Rel = OffsetTo(HookTipAngle, HookTipHeight, PlayerAngle, PlayerHeight + 82.f);
	const float Distance = FMath::Max(1.f, static_cast<float>(Rel.Size()));
	const FVector2D Out = Rel / Distance;
	const FVector2D Tangent(-Out.Y, Out.X);
	if (!FMath::IsNearlyZero(MoveInput))
	{
		const float Side = Tangent.X * MoveInput >= 0.f ? 1.f : -1.f;
		PlayerSpeed += static_cast<float>(Tangent.X) * Side * 1500.f * Dt;
		PlayerVelocityY += static_cast<float>(Tangent.Y) * Side * 1500.f * Dt;
	}
	if (Distance >= RopeLength)
	{
		const float Away = PlayerSpeed * static_cast<float>(Out.X) + PlayerVelocityY * static_cast<float>(Out.Y);
		if (Away > 0.f)
		{
			PlayerSpeed -= Away * static_cast<float>(Out.X);
			PlayerVelocityY -= Away * static_cast<float>(Out.Y);
		}
		// za długą linę ściągamy płynnie, bez szarpnięcia
		const float Pull = FMath::Min(Distance - RopeLength, 1500.f * Dt);
		PlayerAngle = FMath::UnwindRadians(PlayerAngle - static_cast<float>(Out.X) * Pull / WalkR);
		PlayerHeight -= static_cast<float>(Out.Y) * Pull;
	}
	PlayerSpeed = FMath::Clamp(PlayerSpeed, -1500.f, 1500.f);
	PlayerVelocityY = FMath::Clamp(PlayerVelocityY, -1700.f, 1700.f);
	PlayerAngle = FMath::UnwindRadians(PlayerAngle + PlayerSpeed / WalkR * Dt);
	if (bInRoom)
	{
		SyncRoomX();
	}
	if (FMath::Abs(PlayerSpeed) > 60.f)
	{
		bFacingRight = PlayerSpeed > 0.f;
	}
	if (RopeTime > 4.f || !IsAlive())
	{
		ReleaseHook();
	}
	return HookState == 4;
}

uint8 ATBTowerGame::TrapPhase(const FTBTrap& Trap)
{
	if (Trap.Type == 0)
	{
		return Trap.Timer < 1.4f ? 0 : (Trap.Timer < 1.9f ? 1 : 2);
	}
	if (Trap.Type == TBData::TrapCrusher)
	{
		return Trap.Timer < 1.8f ? 0 : (Trap.Timer < 2.5f ? 1 : (Trap.Timer < 3.1f ? 2 : 3));
	}
	return Trap.Timer < 1.8f ? 0 : (Trap.Timer < 2.5f ? 1 : 2);
}

void ATBTowerGame::UpdateTraps(float Dt)
{
	const float WalkR = GetWalkRadius();
	const float Damage = 14.f * FMath::Pow(1.15f, static_cast<float>(MaxFloorReached / 100));
	for (FTBTrap& Trap : Traps)
	{
		if (Trap.Type >= TBData::TrapSaw)
		{
			UpdateNewTrap(Trap, Dt, Damage);
			continue;
		}
		const uint8 OldPhase = TrapPhase(Trap);
		Trap.Timer += Dt;
		if (Trap.Timer >= TrapCycle(Trap.Type))
		{
			Trap.Timer -= TrapCycle(Trap.Type);
			Trap.bHitThisCycle = false;
		}
		const uint8 Phase = TrapPhase(Trap);
		const float Top = Trap.Floor * FloorSpacing;
		const bool bNear = FMath::Abs(PlayerHeight - Top) < 900.f;
		if (Phase == 2 && OldPhase != 2 && bNear)
		{
			Sfx(Trap.Type == 0 ? TEXT("spikes") : TEXT("fireball"), 0.5f, 0.1f);
		}
		if (Phase != 2 || Trap.bHitThisCycle || !IsAlive())
		{
			continue;
		}
		const float Dx = AngleDelta(Trap.Angle, PlayerAngle) * WalkR;
		const bool bHit = Trap.Type == 0
			? (FMath::Abs(Dx) < 60.f && PlayerHeight >= Top - 5.f && PlayerHeight < Top + 40.f)
			: (FMath::Abs(Dx) < 45.f && PlayerHeight >= Top - 20.f && PlayerHeight < Top + 230.f);
		if (bHit && InvulnerableTime <= 0.f)
		{
			Trap.bHitThisCycle = true;
			HurtPlayer(Damage * (Trap.Type == 1 ? 1.2f : 1.f), Dx >= 0.f ? 1.f : -1.f);
			Quip(Trap.Type == 0 ? TBQuip::Spikes : TBQuip::Fire);
		}
	}

	// pękające deski: chwilę po wejściu spadają, po kilku sekundach odrastają
	for (TPair<int32, FTBLedge>& Pair : Ledges)
	{
		FTBLedge& Ledge = Pair.Value;
		if (!Ledge.bCrumbly)
		{
			continue;
		}
		if (Ledge.CrumbleTime < 0.f && bGrounded && GroundFloor == Ledge.Floor)
		{
			Ledge.CrumbleTime = 0.f;
			Sfx(TEXT("crack"));
		}
		if (Ledge.CrumbleTime >= 0.f)
		{
			Ledge.CrumbleTime += Dt;
		}
	}
	for (auto It = Ledges.CreateIterator(); It; ++It)
	{
		FTBLedge& Ledge = It.Value();
		if (Ledge.bCrumbly && Ledge.CrumbleTime >= 0.9f)
		{
			// odłamki
			for (int32 Index = 0; Index < 14; ++Index)
			{
				FTBParticle Piece;
				Piece.Angle = FMath::UnwindRadians(Ledge.CenterAngle + Random.FRandRange(-1.f, 1.f) * Ledge.HalfAngle);
				Piece.Height = Ledge.Floor * FloorSpacing - 10.f;
				Piece.Radius = GetWalkRadius() + Random.FRandRange(-40.f, 40.f);
				Piece.VerticalVelocity = Random.FRandRange(-100.f, 200.f);
				Piece.Gravity = 1800.f;
				Piece.MaxLife = Piece.Life = 1.2f;
				Piece.StartSize = Piece.EndSize = Random.FRandRange(22.f, 40.f);
				Piece.Spin = Random.FRandRange(-400.f, 400.f);
				Piece.Color = FLinearColor(0.55f, 0.36f, 0.22f, 1.f);
				Piece.Type = 9;
				Particles.Add(Piece);
			}
			FFallenLedge Fallen;
			Fallen.Ledge = Ledge;
			Fallen.Ledge.CrumbleTime = -1.f;
			FallenLedges.Add(Fallen);
			Sfx(TEXT("boss_slam"), 0.35f, 0.2f);
			It.RemoveCurrent();
		}
	}
	for (FFallenLedge& Fallen : FallenLedges)
	{
		Fallen.Respawn -= Dt;
		if (Fallen.Respawn <= 0.f && Fallen.Ledge.Floor >= AbyssFloor)
		{
			Ledges.Add(Fallen.Ledge.Floor, Fallen.Ledge);
		}
	}
	FallenLedges.RemoveAll([](const FFallenLedge& Fallen) { return Fallen.Respawn <= 0.f; });
}

void ATBTowerGame::FallIntoAbyss()
{
	if (HasFlag(TBData::FlagSecondLife) && !bSecondLifeUsed)
	{
		// drugie życie: wracasz na ostatnią platformę, na której stałeś
		int32 Floor = SafeFloor;
		while (!Ledges.Contains(Floor) && Floor < NextFloorToGenerate)
		{
			++Floor;
		}
		if (const FTBLedge* Ledge = Ledges.Find(Floor))
		{
			PlayerHeight = Floor * FloorSpacing + 60.f;
			PlayerAngle = Ledge->bFullRing ? SafeAngle : Ledge->CenterAngle;
			PlayerVelocityY = 0.f;
			PlayerSpeed = 0.f;
			PeakHeight = PlayerHeight;
			CameraHeight = PlayerHeight;
			bSecondLifeUsed = true;
			Health = GetMaxHealth() * 0.5f;
			InvulnerableTime = 2.f;
			ShowMessage(TEXT("Drugie życie! Otchłań cię wypluła."));
			Sfx(TEXT("levelup"));
			return;
		}
	}
	if (TryStoryRespawn())
	{
		return;
	}
	Health = 0.f;
	ShowMessage(TEXT("Spadłeś w otchłań..."));
	Sfx(TEXT("hurt"));
	if (ATBGameMode* GameMode = GetWorld()->GetAuthGameMode<ATBGameMode>())
	{
		GameMode->GameOver();
	}
}

void ATBTowerGame::StepPlayer(float Dt)
{
	const bool bAlive = IsAlive();
	const bool bLocked = SplatTime > 0.f || bChargingJump || DrinkTime > 0.f || PetTime > 0.f;   // placek, ładowanie skoku, picie
	const float Input = (bAlive && !bLocked) ? MoveInput : 0.f;
	const float RunMax = GetRunSpeedMax() * (bChargingAttack ? 0.45f : 1.f) * (bBlocking ? 0.35f : 1.f);

	const bool bRope = HookState == 4 && StepRope(Dt);
	const bool bLaunched = LaunchTime > 0.f && !bGrounded;

	// poślizg przy gwałtownej zmianie kierunku
	if (bGrounded && Input * PlayerSpeed < 0.f && FMath::Abs(PlayerSpeed) > 280.f)
	{
		if (SkidTime <= 0.05f)
		{
			SpawnDust(2, 0.5f);
		}
		SkidTime = 0.18f;
	}

	// w lodowej strefie platformy są śliskie
	const FTBLedge* Footing = bGrounded ? Ledges.Find(GroundFloor) : nullptr;
	const bool bIce = Footing && !Footing->bFullRing && TBData::ZoneOf(GroundFloor) == TBData::ZoneIce;
	const float Grip = bIce ? 0.2f : 1.f;

	// ----- ruch w poziomie (po obwodzie wieży)
	if (bRope)
	{
		// lina rządzi ruchem
	}
	else if (bLaunched)
	{
		// rozpęd po puszczeniu liny: ster tylko trochę go zmienia
		PlayerSpeed += Input * AirAcceleration * 0.55f * Dt;
	}
	else if (SlideTime > 0.f)
	{
		const float Total = SlideDuration * (HasFlag(TBData::FlagSlideMaster) ? 1.5f : 1.f);
		const float T = 1.f - SlideTime / FMath::Max(0.01f, Total);
		PlayerSpeed = SlideDirection * FMath::Lerp(SlideSpeed, RunMax * 0.55f, T * T);
	}
	else if (DashTime > 0.f)
	{
		DashTime -= Dt;
		PlayerSpeed = DashDirection * DashSpeed;
		if (DashTime <= 0.f)
		{
			PlayerSpeed = DashDirection * RunMax;  // po uniku od razu normalny bieg
		}
	}
	else if (!FMath::IsNearlyZero(Input))
	{
		const float Accel = bGrounded ? RunAcceleration * (bIce ? 0.55f : 1.f) : AirAcceleration;
		PlayerSpeed += Input * Accel * Dt;
		if (Input * PlayerSpeed < 0.f)
		{
			PlayerSpeed += Input * GroundDeceleration * Dt * (bGrounded ? Grip : 0.5f);  // szybki zwrot
		}
		PlayerSpeed = FMath::Clamp(PlayerSpeed, -RunMax, RunMax);
	}
	else if (bGrounded)
	{
		const float Drop = GroundDeceleration * Dt * (bLocked ? 2.f : 1.f) * Grip;
		PlayerSpeed = FMath::Abs(PlayerSpeed) <= Drop ? 0.f : PlayerSpeed - FMath::Sign(PlayerSpeed) * Drop;
	}
	else
	{
		PlayerSpeed *= FMath::Exp(-1.5f * Dt);  // lekki opór powietrza
	}
	// odrzut może chwilowo przekroczyć limit, ale szybko wraca
	if (!bRope && !bLaunched && DashTime <= 0.f && FMath::Abs(PlayerSpeed) > RunMax)
	{
		PlayerSpeed = FMath::Sign(PlayerSpeed) * FMath::Max(RunMax, FMath::Abs(PlayerSpeed) - GroundDeceleration * Dt);
	}
	if (!bRope)
	{
		PlayerAngle = FMath::UnwindRadians(PlayerAngle + PlayerSpeed / GetWalkRadius() * Dt);
	}
	if (bInRoom && !bRope)
	{
		SyncRoomX();   // komnata jest płaska i ma ściany
	}

	// postać patrzy tam, gdzie celujesz (w uniku i ślizgu: w kierunku ruchu; z tarczą: w stronę kursora)
	if (bBlocking && FMath::Abs(AimDirection.X) > 0.02f)
	{
		bFacingRight = AimDirection.X > 0.f;
	}
	else if (SlideTime > 0.f)
	{
		bFacingRight = SlideDirection > 0.f;
	}
	else if (DashTime > 0.f)
	{
		bFacingRight = DashDirection > 0.f;
	}
	else if (bAlive && FMath::Abs(AimDirection.X) > 0.08f)
	{
		bFacingRight = AimDirection.X > 0.f;
	}

	if (bGrounded)
	{
		RunCycle += Dt * FMath::Abs(PlayerSpeed) / 90.f;  // spokojniejsze kroki
	}

	DropTime = FMath::Max(0.f, DropTime - Dt);

	// ----- skok (bufor i "czas kojota", żeby sterowanie było wybaczające)
	JumpBufferTime = FMath::Max(0.f, JumpBufferTime - Dt);
	CoyoteTime = FMath::Max(0.f, CoyoteTime - Dt);
	if (bAlive && !bLocked && JumpBufferTime > 0.f && (bGrounded || CoyoteTime > 0.f))
	{
		DoJump(1.f);
	}

	// ----- spadanie i lądowanie
	if (bGrounded)
	{
		const FTBLedge* Ledge = Ledges.Find(GroundFloor);
		if (bInRoom ? !StandsInRoom() : (!Ledge || !IsOnLedge(*Ledge, PlayerAngle)))
		{
			bGrounded = false;
			bChargingJump = false;
			bJumpCuttable = false;
			CoyoteTime = CoyoteWindow;
			PlayerVelocityY = 0.f;
			PeakHeight = PlayerHeight;
		}
	}

	if (!bGrounded)
	{
		if (bRope)
		{
			// grawitację policzyła już lina
		}
		else if (DashTime > 0.f)
		{
			PlayerVelocityY = 0.f;  // unik w powietrzu leci poziomo
		}
		else
		{
			const float G = (PlayerVelocityY > 0.f ? Gravity : Gravity * FallGravityMultiplier) * GravityFactor();
			PlayerVelocityY = FMath::Max(PlayerVelocityY - G * Dt, -2600.f);
		}
		float NewHeight = PlayerHeight + PlayerVelocityY * Dt;
		PeakHeight = FMath::Max(PeakHeight, NewHeight);

		NewHeight = FMath::Min(NewHeight, SealLimit() + 1.f);   // pieczęć: dalej tylko z walką
		// magiczna bariera nad areną bossa
		if (Boss.bAlive && NewHeight > GetBarrierHeight())
		{
			NewHeight = GetBarrierHeight();
			PlayerVelocityY = FMath::Min(PlayerVelocityY, 0.f);
		}

		if (bInRoom)
		{
			const float Ceiling = RoomFloor * FloorSpacing + 720.f;
			if (NewHeight > Ceiling)
			{
				NewHeight = Ceiling;
				PlayerVelocityY = FMath::Min(PlayerVelocityY, 0.f);
			}
			int32 Platform = -1;
			float Top = 0.f;
			const FTBLedge* Base = Ledges.Find(RoomFloor);
			if (PlayerVelocityY <= 0.f && Base && CatchInRoom(PlayerHeight, NewHeight, Platform, Top))
			{
				const float Impact = -PlayerVelocityY;
				PlayerHeight = Top;
				RoomPlatform = Platform;
				Land(*Base, Impact);
				PeakHeight = Top;
				return;
			}
		}
		else if (PlayerVelocityY <= 0.f)
		{
			// Platformy przepuszczają od dołu, łapią tylko przy spadaniu.
			const int32 FromFloor = FMath::FloorToInt(PlayerHeight / FloorSpacing + 0.0001f);
			const int32 ToFloor = FMath::FloorToInt(NewHeight / FloorSpacing);
			for (int32 Floor = FromFloor; Floor >= ToFloor && Floor >= 0; --Floor)
			{
				const FTBLedge* Ledge = Ledges.Find(Floor);
				const float Top = Floor * FloorSpacing;
				if (DropTime > 0.f && Floor == DropFloor)
				{
					continue;  // zeskakujemy w dół przez tę platformę
				}
				if (Ledge && Top <= PlayerHeight + 0.01f && Top >= NewHeight && IsOnLedge(*Ledge, PlayerAngle))
				{
					const float Impact = -PlayerVelocityY;
					PlayerHeight = Top;
					Land(*Ledge, Impact);
					return;
				}
			}
		}
		PlayerHeight = NewHeight;
	}
}

void ATBTowerGame::Land(const FTBLedge& Ledge, float ImpactSpeed)
{
	bGrounded = true;
	HookCharges = GetHookChargesMax();
	LaunchTime = 0.f;
	if (HookState == 4)
	{
		HookState = 3;
	}
	if (DiveSpell >= 0)
	{
		GroundFloor = Ledge.Floor;
		LandSlam();
	}
	bUsedDoubleJump = false;
	bAirDashUsed = false;
	AirDashes = 0;
	PlayerVelocityY = 0.f;
	GroundFloor = Ledge.Floor;
	LandSquash = FMath::Clamp(ImpactSpeed / 7000.f, 0.08f, 0.3f);

	// Upadek z dużej wysokości: rycerz leży plackiem (jak w Jump Kingu).
	const float FallDistance = PeakHeight - Ledge.Floor * FloorSpacing;
	PeakHeight = Ledge.Floor * FloorSpacing;
	if (FallDistance > SplatFallDistance && DashTime <= 0.f && IsAlive())
	{
		SplatTime = 0.75f;
		PlayerSpeed = 0.f;
		ShakeTime = 0.3f;
		ShakeStrength = 9.f;
		SpawnDust(14, 1.6f);
		Sfx(TEXT("splat"));
		bChargingAttack = false;
		Quip(TBQuip::Splat);
	}
	else if (ImpactSpeed > 1300.f)
	{
		LandTime = 0.12f;
		Sfx(TEXT("land"), 0.8f);
	}
	else
	{
		Sfx(TEXT("land"), 0.45f);
	}

	const int32 Delta = Ledge.Floor - LastFloor;
	if (Delta >= 2)
	{
		CurrentCombo += Delta;
		++ComboJumps;
		LastComboTime = GameTime;
		SpawnStars(FMath::Min(3 + Delta, 10), PlayerAngle, PlayerHeight + 90.f);
	}
	else
	{
		EndCombo();
	}
	LastFloor = Ledge.Floor;
	const bool bNewFloor = Ledge.Floor > MaxFloorReached;
	MaxFloorReached = FMath::Max(MaxFloorReached, Ledge.Floor);
	TrySpawnWanderer(Ledge.Floor);
	if (bNewFloor && Ledge.Floor >= 16 && Ledge.Floor - LastJunkFloor > 45 && !Ledge.bFullRing && !bInRoom && !Boss.bAlive && IsAlive() && SplatTime <= 0.f && Random.FRand() < 0.035f)
	{
		LastJunkFloor = Ledge.Floor;
		StartQteKind(TBData::QteJunk);
	}
	SafeFloor = Ledge.Floor;
	SafeAngle = Ledge.bFullRing ? PlayerAngle : Ledge.CenterAngle;

	SpawnDust(Delta >= 2 ? 10 : 6, FMath::Clamp(ImpactSpeed / 2200.f, 0.5f, 1.6f));
	if (ImpactSpeed > 2100.f)
	{
		ShakeTime = 0.25f;
		ShakeStrength = FMath::Clamp((ImpactSpeed - 2100.f) / 100.f, 3.f, 12.f);
	}

	if (FTBCheckpoint* Checkpoint = Checkpoints.Find(Ledge.Floor))
	{
		if (Checkpoint->bBoss && !Checkpoint->bBossDefeated)
		{
			if (!Boss.bAlive)
			{
				StartBoss(Ledge.Floor);
			}
		}
		else if (!Checkpoint->bReached)
		{
			ReachCheckpoint(*Checkpoint);
		}
	}

	if (ATBGameMode* GameMode = GetWorld()->GetAuthGameMode<ATBGameMode>())
	{
		GameMode->ReportLanding(Ledge.Floor);
	}
	if (bStory && bNewFloor && Ledge.Floor % 3 == 0 && OpenMenu == ETBMenu::None)
	{
		SaveStory();   // fabuła zapisuje się sama co kilka pięter
	}

	if (Ledge.Kind == 2 && IsAlive() && SplatTime <= 0.f)
	{
		// grzyb-trampolina od razu wybija w górę
		bGrounded = false;
		bChargingJump = false;
		bJumpCuttable = false;
		PlayerVelocityY = 1720.f * FMath::Sqrt(GravityFactor());
		LandSquash = 0.3f;
		Sfx(TEXT("bounce"), 0.9f, 0.1f);
		SpawnStars(6, PlayerAngle, PlayerHeight + 10.f);
	}
}

void ATBTowerGame::ReachCheckpoint(FTBCheckpoint& Checkpoint)
{
	Checkpoint.bReached = true;
	LastCheckpointFloor = Checkpoint.Floor;
	SkillPoints += TBData::SkillPointsPerCheckpoint;
	ResetSeal();
	for (float& Deal : HaggleDeals)
	{
		Deal = 1.f;
	}
	bSecondLifeUsed = false;
	const float Healed = GetMaxHealth() - Health;
	Health = GetMaxHealth();
	if (Healed >= 1.f)
	{
		AddFloatText(PlayerAngle, PlayerHeight + 170.f, FMath::RoundToInt(Healed), 3);
	}
	CheckpointBannerTime = GameTime;
	CheerTime = 1.4f;
	bPhoenixUsed = false;
	Sfx(TEXT("checkpoint"));
	if (!Quest.bActive || Quest.bDone)
	{
		NewQuest();
	}
	RefreshShopOffers();
	Quip(TBQuip::Checkpoint);
	MistHeight = Checkpoint.Floor * FloorSpacing - MistMaxDistance;
	SpawnStars(18, PlayerAngle, PlayerHeight + 80.f);
	// wszystkie pociski wrogów znikają, żeby odpoczynek był bezpieczny
	ClearEnemyShots();
	SpawnRebels(Checkpoint);
	if (bStory && !bStoryDone)
	{
		const int32 Done = Checkpoint.Floor / TBData::FloorsPerLevel;
		if (Checkpoint.Floor % TBData::FloorsPerLevel == 0 && Done < TBData::StoryLevelCount)
		{
			QueueScene(Done, 2.2f);   // koniec poziomu: scena otwierająca następny
		}
		SaveStory();
	}
}

void ATBTowerGame::EndCombo()
{
	// combo liczy się od dwóch skoków o 2+ piętra pod rząd
	if (ComboJumps >= 2)
	{
		if (ATBGameMode* GameMode = GetWorld()->GetAuthGameMode<ATBGameMode>())
		{
			GameMode->AddComboScore(CurrentCombo);
		}
		LastAwardedCombo = CurrentCombo;
		LastAwardTime = GameTime;
		QuestEvent(2, 0, CurrentCombo);
		AddXp(CurrentCombo * 2);
		SpawnStars(14, PlayerAngle, PlayerHeight + 90.f);
	}
	CurrentCombo = 0;
	ComboJumps = 0;
}

float ATBTowerGame::GetComboTimeLeft() const
{
	return CurrentCombo > 0 ? FMath::Max(0.f, ComboTimeLimit - (GameTime - LastComboTime)) : 0.f;
}

float ATBTowerGame::GetMaxHealth() const
{
	return FMath::Max(20.f, (TBData::BaseMaxHealth + 20.f * ItemLevels[TBData::Heart] + Stat(TBData::MaxHealth) + 5.f * (Level - 1) + 20.f * DarkBoosts[1]) * (HasKey(TBData::KeyGlass) ? 0.5f : 1.f) * (HasKey(TBData::KeyTitan) ? 1.6f : 1.f));
}

void ATBTowerGame::HurtPlayer(float Amount, float PushDirection)
{
	if (InvulnerableTime > 0.f || !IsAlive() || IsResting() || PetTime > 0.f || SmokeTime > 0.f || StormTime > 0.f)
	{
		return;
	}
	const float Reduction = FMath::Min(0.75f, 0.06f * ItemLevels[TBData::ArmorUp] + Stat(TBData::Armor) / 100.f);
	for (int32 Slot = 0; Slot < 2; ++Slot)
	{
		if (ActiveCompanions[Slot] == TBData::CompGolem && CompanionTimers[Slot] <= 0.f && Amount > 1.f)
		{
			// golem Kamyk zasłania cię własnym ciałem
			CompanionTimers[Slot] = TBData::Companions[TBData::CompGolem].Cooldown - 1.6f * CompanionLevels[TBData::CompGolem];
			CompanionPulse[Slot] = 0.5f;
			InvulnerableTime = 0.7f;
			Sfx(TEXT("block"));
			AddFloatText(PlayerAngle, PlayerHeight + 170.f, 0, 10);
			ShowMessage(TEXT("Kamyk przyjął cios za ciebie!"));
			return;
		}
	}
	const float Final = Amount * (1.f - Reduction) * (HolyShieldTime > 0.f ? 0.4f : 1.f) * Difficulty().DamageTaken;
	Health -= Final;
	if (HasKey(TBData::KeyMidas))
	{
		Gold -= Gold / 20;
	}
	WandererEvent(1, nullptr);
	Sfx(TEXT("hurt"));
	bChargingAttack = false;
	AttackCharge = 0.f;
	if (HookState == 4)
	{
		HookState = 3;
	}
	DiveSpell = -1;
	InvulnerableTime = 0.9f;
	HurtFlash = 0.25f;
	AddFloatText(PlayerAngle, PlayerHeight + 170.f, FMath::Max(1, FMath::RoundToInt(Final)), 2);
	ShakeTime = 0.2f;
	ShakeStrength = 6.f;
	HitStopTime = 0.04f;
	Quip(TBQuip::Hurt, 0.25f, 7.f);

	// odrzut
	PlayerSpeed = PushDirection * 420.f;
	PlayerVelocityY = 560.f;
	bGrounded = false;
	DashTime = 0.f;

	if (Health > 0.f && Health < GetMaxHealth() * 0.2f && HasFlag(TBData::FlagPhoenix) && !bPhoenixUsed)
	{
		PhoenixBurst();
	}
	if (Health <= 0.f)
	{
		KillOrRevivePlayer();
	}
}

void ATBTowerGame::KillOrRevivePlayer()
{
	if (HasFlag(TBData::FlagSecondLife) && !bSecondLifeUsed)
	{
		bSecondLifeUsed = true;
		Health = GetMaxHealth() * 0.5f;
		InvulnerableTime = 2.f;
		MistHeight = FMath::Min(MistHeight, PlayerHeight - 500.f);
		SpawnStars(20, PlayerAngle, PlayerHeight + 80.f);
		ShowMessage(TEXT("Drugie życie!"));
		Sfx(TEXT("levelup"));
		return;
	}
	if (TryStoryRespawn())
	{
		return;
	}
	Health = 0.f;
	if (ATBGameMode* GameMode = GetWorld()->GetAuthGameMode<ATBGameMode>())
	{
		GameMode->GameOver();
	}
}

// ================================================================== walka gracza

void ATBTowerGame::SetAimDirection(const FVector2D& Direction, float WorldPerPixel)
{
	if (!Direction.IsNearlyZero())
	{
		AimDistance = FMath::Clamp(static_cast<float>(Direction.Size()), 120.f, 1100.f);
		AimReach = static_cast<float>(Direction.Size()) * WorldPerPixel;
		AimDirection = Direction.GetSafeNormal();
	}
}

float ATBTowerGame::DamageMultiplier(bool bMelee) const
{
	float Multiplier = 1.f + 0.15f * ItemLevels[TBData::Sharpen];
	Multiplier *= 1.f + Stat(bMelee ? TBData::MeleeDamage : TBData::RangedDamage) / 100.f;
	if (HasFlag(TBData::FlagBerserker))
	{
		Multiplier *= 1.f + 0.6f * (1.f - Health / FMath::Max(1.f, GetMaxHealth()));
	}
	if (HasFlag(TBData::FlagLastStand) && Health < GetMaxHealth() * 0.3f)
	{
		Multiplier *= 1.4f;
	}
	if (FuryTime > 0.f)
	{
		Multiplier *= 1.5f;
	}
	if (EventTimes[TBData::EventGiant] > 0.f)
	{
		Multiplier *= 2.f;
	}
	Multiplier *= 1.f + 0.08f * DarkBoosts[0];
	Multiplier *= AllDamageFactor() * (1.f + 0.07f * WeaponPlus[GetHeldModel()]);
	if (HasKey(TBData::KeyRhythm) && HitSpell == -1)
	{
		Multiplier *= 0.75f;
	}
	return Multiplier;
}

float ATBTowerGame::GetAttackCooldownRatio() const
{
	return AttackCooldownMax > 0.f ? AttackCooldown / AttackCooldownMax : 0.f;
}

void ATBTowerGame::PerformAttack(float Power)
{
	const TBData::FWeaponDef& Weapon = ActiveDefs[CurrentWeapon];
	AttackCooldownMax = Weapon.Cooldown / (1.f + Stat(TBData::AttackSpeed) / 100.f) * (Power > 0.f ? 1.4f : 1.f) * (IsMissingBlade() ? 1.3f : 1.f);
	AttackCooldown = AttackCooldownMax;
	const uint8 AnimStyle = GetAnimStyle();
	const bool bTwoBlades = Weapon.bMelee && HasSecondBlade();
	// ruch ręki ma być widać: zamach, cios i powrót, ale nigdy dłużej niż do następnego ciosu
	const float WantedAnim = AnimStyle == TBData::AnimHeavy ? (Power > 0.f ? 0.52f : 0.42f) : (AnimStyle == TBData::AnimStab ? 0.24f : (Weapon.bMelee ? 0.3f : 0.22f)) * (Power > 0.f ? 1.35f : 1.f);
	AttackAnimMax = FMath::Clamp(FMath::Min(WantedAnim * (bTwoBlades ? 1.25f : 1.f), AttackCooldownMax * 0.95f), 0.1f, 0.6f);
	AttackAnimTime = AttackAnimMax;
	AttackPower = Power;
	++SwingCount;
	bOffTurn = bTwoBlades && SwingCount % 2 == 0;   // ręce prowadzą na zmianę
	if (AnimStyle == TBData::AnimHeavy)
	{
		// potęga długiej broni: ziemia drży, kurz leci
		ShakeTime = FMath::Max(ShakeTime, Power > 0.f ? 0.35f : 0.18f);
		ShakeStrength = FMath::Max(ShakeStrength, Power > 0.f ? 14.f : 7.f);
		SpawnDust(Power > 0.f ? 16 : 8, 1.5f);
	}

	if (FMath::Abs(AimDirection.X) > 0.05f)
	{
		bFacingRight = AimDirection.X > 0.f;
	}

	// bonusy z gałęzi TECHNIKA: osobno dla szybkich i mocnych ataków
	float Bonus = 1.f + Stat(Power > 0.f ? TBData::HeavyDamage : TBData::QuickDamage) / 100.f;
	bool bFinisher = false;
	if (Power <= 0.f)
	{
		QuickChain = GameTime - LastQuickTime < 1.1f ? QuickChain + 1 : 1;
		LastQuickTime = GameTime;
		if (HasFlag(TBData::FlagComboFinisher) && QuickChain % 3 == 0)
		{
			Bonus *= 2.f;
			bFinisher = true;
		}
	}
	const bool bWave = Power >= 0.95f && HasFlag(TBData::FlagHeavyWave);
	// styl walki klasy bazowej: rycerz szersze cięcia i szarża, łotrzyk podwójne cięcia,
	// mag naprowadzane pociski, strzelec szybsze strzały
	const int32 Family = GetClassFamily();
	const float ArcScale = Family == 1 ? 1.25f : 1.f;

	if (Weapon.bMelee)
	{
		if (Power > 0.f)
		{
			if (Family == 1)
			{
				// szarża rycerza: skok do przodu z tarczą/bronią
				PlayerSpeed = (bFacingRight ? 1.f : -1.f) * (700.f + 500.f * Power);
				InvulnerableTime = FMath::Max(InvulnerableTime, 0.25f);
				SpawnDust(8, 1.f);
			}
			// mocny cios: szerszy, dalszy i dużo silniejszy
			bForceCrit = HasFlag(TBData::FlagHeavyCrit);
			MeleeStrike((1.6f + 1.6f * Power) * Bonus, 1.2f + 0.3f * Power, FMath::Min(360.f, Weapon.ArcDegrees * ArcScale * (1.6f + Power)), 2.f, AimDirection, true);
			bForceCrit = false;
			if (bWave)
			{
				FTBProjectile Wave;
				Wave.Angle = FMath::UnwindRadians(PlayerAngle + AimDirection.X * 60.f / GetWalkRadius());
				Wave.Height = PlayerHeight + 82.f + AimDirection.Y * 60.f;
				Wave.VelocityT = AimDirection.X * 1150.f;
				Wave.VelocityY = AimDirection.Y * 1150.f;
				Wave.Damage = WeaponDamage(CurrentWeapon) * 1.5f * Bonus;
				Wave.Radius = 55.f;
				Wave.Pierce = 99;
				Wave.Life = 0.6f;
				Wave.Type = 7;
				Wave.bFromPlayer = true;
				Wave.bCharged = true;
				Projectiles.Add(Wave);
			}
			ShakeTime = 0.2f;
			ShakeStrength = 7.f;
		}
		else
		{
			bForceCrit = Family == 2 && QuickChain % 3 == 0;
			MeleeStrike(Bonus, bFinisher ? 1.2f : 1.f, Weapon.ArcDegrees * ArcScale, bFinisher ? 2.5f : 1.f, AimDirection, bFinisher);
			bForceCrit = false;
			if (bTwoBlades)
			{
				// cios drugą bronią, z jej własnym dodatkiem
				bOffStrike = true;
				MeleeStrike(Bonus * (Equipped[TBData::OffHand].Look == TBData::BladeShort ? 0.7f : 0.5f), 0.9f, Weapon.ArcDegrees * 0.7f, 0.3f, AimDirection, false);
				bOffStrike = false;
			}
		}
		return;
	}

	// broń dystansowa
	const bool bCharged = Power > 0.f;
	const int32 Count = (HasFlag(TBData::FlagMultishot) ? 3 : 1) + (bWave ? 2 : 0) + (Family == 3 && bCharged ? 2 : 0) +
		(Family == 4 && !bCharged && QuickChain % 3 == 0 ? 1 : 0);
	const float StyleSpeed = Family == 4 ? 1.3f : 1.f;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float Spread = (Index - (Count - 1) * 0.5f) * FMath::DegreesToRadians(11.f);
		const FVector2D Dir(
			AimDirection.X * FMath::Cos(Spread) - AimDirection.Y * FMath::Sin(Spread),
			AimDirection.X * FMath::Sin(Spread) + AimDirection.Y * FMath::Cos(Spread));
		FireProjectile(Dir, (bCharged ? 1.8f + 1.8f * Power : 1.f) * Bonus, bCharged || bFinisher, (bCharged ? 1.3f : 1.f) * StyleSpeed);
		if (Family == 3 && Projectiles.Num() > 0)
		{
			Projectiles.Last().bHoming = true;
		}
	}
	static const TCHAR* ShotSounds[] = { TEXT("shoot_bow"), TEXT("shoot_bolt"), TEXT("fireball") };
	Sfx(ShotSounds[FMath::Min<int32>(Weapon.ProjectileType, 2)], bCharged ? 1.f : 0.75f);
}

FVector2D ATBTowerGame::LiftAim(const FVector2D& Dir, float Speed, float Drop) const
{
	// poprawka na opadanie: strzał wychodzi trochę wyżej, żeby tor przeszedł dokładnie przez kursor
	const float Across = FMath::Abs(static_cast<float>(AimDirection.X)) * AimReach;
	const float Up = static_cast<float>(AimDirection.Y) * AimReach;
	if (Drop <= 0.f || Speed <= 1.f || Across < 40.f)
	{
		return Dir;
	}
	const float Square = Speed * Speed;
	const float Inside = Square * Square - Drop * (Drop * Across * Across + 2.f * Up * Square);
	const float Angle = FMath::Atan2(Square - FMath::Sqrt(FMath::Max(0.f, Inside)), Drop * Across);   // poza zasięgiem: najdalszy możliwy strzał
	const float Straight = FMath::Atan2(Up, Across);
	const float Turn = (Angle - Straight) * (AimDirection.X >= 0.f ? 1.f : -1.f);
	return FVector2D(Dir.X * FMath::Cos(Turn) - Dir.Y * FMath::Sin(Turn), Dir.X * FMath::Sin(Turn) + Dir.Y * FMath::Cos(Turn));
}

void ATBTowerGame::FireProjectile(const FVector2D& Aimed, float DamageScale, bool bCharged, float SpeedScale)
{
	const TBData::FWeaponDef& Weapon = ActiveDefs[CurrentWeapon];
	// w komnacie strzela się przez cały ekran, więc bez tej poprawki strzały lądowały wyraźnie pod celem
	const FVector2D Dir = bInRoom ? LiftAim(Aimed, Weapon.ProjectileSpeed * SpeedScale, Weapon.ProjectileGravity * (bCharged ? 0.5f : 1.f)) : Aimed;
	const float OriginHeight = PlayerHeight + 82.f;
	FTBProjectile Shot;
	Shot.Angle = FMath::UnwindRadians(PlayerAngle + Dir.X * 40.f / GetWalkRadius());
	Shot.Height = OriginHeight + Dir.Y * 40.f;
	Shot.VelocityT = Dir.X * Weapon.ProjectileSpeed * SpeedScale;
	Shot.VelocityY = Dir.Y * Weapon.ProjectileSpeed * SpeedScale;
	Shot.Gravity = Weapon.ProjectileGravity * (bCharged ? 0.5f : 1.f);
	Shot.Damage = Weapon.Damage * DamageMultiplier(false) * DamageScale;
	Shot.Radius = (Weapon.ProjectileType == 2 ? 20.f : 12.f) * (bCharged ? 1.7f : 1.f);
	Shot.SplashRadius = Weapon.SplashRadius * (1.f + Stat(TBData::SplashRadius) / 100.f) * (bCharged ? 1.7f : 1.f);
	Shot.Pierce = FMath::Max(1, Weapon.Pierce) + FMath::RoundToInt(Stat(TBData::Pierce)) + (bCharged ? 3 : 0);
	Shot.Life = 2.2f;
	Shot.Type = Weapon.ProjectileType;
	Shot.bFromPlayer = true;
	Shot.bCharged = bCharged;
	Shot.Spell = HitSpell;
	Shot.Ammo = GetAmmo();
	if (Shot.Ammo == TBData::AmmoBlast)
	{
		Shot.SplashRadius = FMath::Max(Shot.SplashRadius, 95.f) * (1.f + Stat(TBData::SplashRadius) / 100.f);
		Shot.Damage *= 0.85f;
	}
	else if (IsMissingAmmo())
	{
		Shot.Damage *= 0.8f;   // bez kołczanu strzelasz patykami z podłogi
	}
	Projectiles.Add(Shot);
}

void ATBTowerGame::MeleeStrike(float DamageScale, float RangeScale, float ArcDegrees, float PushScale, const FVector2D& Direction, bool bHeavy)
{
	const TBData::FWeaponDef& Weapon = ActiveDefs[CurrentWeapon];
	const float OriginHeight = PlayerHeight + 82.f;
	const float Damage = Weapon.Damage * DamageMultiplier(true) * DamageScale;
	const bool bShock = HasFlag(TBData::FlagShockwave);
	const float Range = Weapon.Range * RangeScale * (bShock ? 1.3f : 1.f);
	const float Push = (bShock ? 620.f : 340.f) * PushScale * (1.f + Stat(TBData::Knockback) / 100.f);
	const float HalfArcCos = FMath::Cos(FMath::DegreesToRadians(FMath::Min(359.f, ArcDegrees) * 0.5f));
	const bool bFullCircle = ArcDegrees >= 359.f;
	bool bHitSomething = false;
	bHeavyHit = bHeavy;

	for (FTBEnemy& Enemy : Enemies)
	{
		if (Enemy.bDead)
		{
			continue;
		}
		const FVector2D ToEnemy = OffsetTo(PlayerAngle, OriginHeight, Enemy.Angle, Enemy.Height + EnemyCenterOffset(Enemy));
		const float Reach = Range + TBData::Enemies[Enemy.Type].Radius * Enemy.SizeScale * 0.6f;
		const float Distance = ToEnemy.Size();
		const bool bInArc = bFullCircle || Distance < 45.f || FVector2D::DotProduct(ToEnemy / FMath::Max(1.f, Distance), Direction) >= HalfArcCos;
		if (Distance <= Reach && bInArc)
		{
			DamageEnemy(Enemy, Damage, FMath::Sign(ToEnemy.X == 0.f ? Direction.X : ToEnemy.X), Push);
			bHitSomething = true;
			if (bOffStrike)
			{
				const int32 Blade = Equipped[TBData::OffHand].Look;
				if (Blade == TBData::BladeViper && !Enemy.bDead)
				{
					Enemy.PoisonTime = FMath::Max(Enemy.PoisonTime, 4.f);
					Enemy.PoisonDps = FMath::Max(Enemy.PoisonDps, Damage * 0.6f);
				}
				else if (Blade == TBData::BladeBlood)
				{
					Health = FMath::Min(GetMaxHealth(), Health + FMath::Min(GetMaxHealth() * 0.02f, Damage * 0.08f));
				}
			}
		}
	}
	if (Boss.bAlive)
	{
		const FVector2D ToBoss = OffsetTo(PlayerAngle, OriginHeight, Boss.Angle, BossCenterHeight());
		const float Distance = ToBoss.Size();
		const bool bInArc = bFullCircle || Distance < BossRadius() || FVector2D::DotProduct(ToBoss / FMath::Max(1.f, Distance), Direction) >= HalfArcCos;
		if (Distance <= Range + BossRadius() * 0.7f && bInArc)
		{
			HitSpot = FVector2D(PlayerAngle, OriginHeight + Direction.Y * 75.f);
			bHitSpotSet = true;
			DamageBoss(Damage, true);
			bHitSpotSet = false;
			bHitSomething = true;
			if (bOffStrike && Boss.bAlive && Equipped[TBData::OffHand].Look == TBData::BladeBreaker)
			{
				AddGuardDamage(2.5f);
			}
		}
	}
	// cios odbija pociski wrogów z powrotem (jak parowanie w Zeldzie)
	for (FTBProjectile& Projectile : Projectiles)
	{
		if (!Projectile.bFromPlayer && !Projectile.bDead)
		{
			const FVector2D ToShot = OffsetTo(PlayerAngle, OriginHeight, Projectile.Angle, Projectile.Height);
			if (ToShot.Size() < Range + 30.f && (bFullCircle || FVector2D::DotProduct(ToShot.GetSafeNormal(), Direction) >= HalfArcCos - 0.15f))
			{
				ReflectProjectile(Projectile);
				bHitSomething = true;
			}
		}
	}
	bHeavyHit = false;
	if (bHitSomething)
	{
		HitStopTime = bHeavy ? 0.09f : 0.05f;
		if (bHeavy)
		{
			Sfx(TEXT("hit_heavy"));
		}
		if (CurrentWeapon == TBData::Fists && HasFlag(TBData::FlagFistHeal))
		{
			Health = FMath::Min(GetMaxHealth(), Health + 1.f);
		}
	}
	Sfx(TEXT("swing"), bHeavy ? 1.f : 0.7f, 0.12f);
}

// ================================================================== wrogowie

void ATBTowerGame::StartWindUp(FTBEnemy& Enemy, float Time)
{
	Enemy.WindUpMax = Enemy.WindUp = Time * (Enemy.bElite ? 0.8f : 1.f);
	if (FMath::Abs(Enemy.Height - PlayerHeight) < 600.f)
	{
		Sfx(TEXT("windup"), 0.45f, 0.15f);
		MobQuip(Enemy);
	}
}

void ATBTowerGame::UpdateEnemies(float Dt)
{
	const float WalkR = GetWalkRadius();
	const bool bAlive = IsAlive();
	const float PlayerChest = PlayerHeight + 80.f;

	for (FTBEnemy& Enemy : Enemies)
	{
		if (Enemy.bDead || FMath::Abs(Enemy.Height - PlayerHeight) > 1500.f)
		{
			continue;
		}
		const TBData::FEnemyDef& Def = TBData::Enemies[Enemy.Type];
		Enemy.HitFlash = FMath::Max(0.f, Enemy.HitFlash - Dt);
		Enemy.AnimTime += Dt;
		Enemy.AttackCooldown = FMath::Max(0.f, Enemy.AttackCooldown - Dt);
		Enemy.bAttacking = false;

		const FTBLedge* Home = Ledges.Find(Enemy.HomeFloor);
		const float HomeTop = Enemy.HomeFloor * FloorSpacing;
		const FVector2D ToPlayer = OffsetTo(Enemy.Angle, Enemy.Height + EnemyCenterOffset(Enemy), PlayerAngle, PlayerChest);
		const bool bPlayerOnMyLedge = bGrounded && GroundFloor == Enemy.HomeFloor;

		if (Enemy.Totem > 0)
		{
			Enemy.KnockVelocity = 0.f;
			Enemy.StunTime = 0.f;
			continue;   // totemy i kopie tylko stoją
		}

		// odrzut po trafieniu
		Enemy.Angle = FMath::UnwindRadians(Enemy.Angle + Enemy.KnockVelocity / WalkR * Dt);
		Enemy.KnockVelocity *= FMath::Exp(-7.f * Dt);

		// zepchnięty z platformy wróg spada i ginie
		if (Enemy.bFalling)
		{
			Enemy.VelocityY -= 2400.f * Dt;
			Enemy.Height += Enemy.VelocityY * Dt;
			if (Enemy.Height < HomeTop - 500.f)
			{
				KillEnemy(Enemy);
			}
			continue;
		}
		if (!TBData::IsFlyer(Enemy.Type) && !Enemy.bHanging && (!Home || !IsOnLedge(*Home, Enemy.Angle, 0.f)) && Enemy.Height <= HomeTop + 1.f)
		{
			Enemy.bFalling = true;
			Enemy.VelocityY = 200.f;
			continue;
		}

		if (Enemy.bFriendly)
		{
			UpdateFriendly(Enemy, Dt);
			continue;
		}

		// trucizna z Zatrutych ostrzy
		if (Enemy.PoisonTime > 0.f)
		{
			Enemy.PoisonTime -= Dt;
			Enemy.Health -= Enemy.PoisonDps * Dt * (1.f + (Stat(TBData::DotDamage) + 15.f * CountRune(TBData::RuneVenom)) / 100.f);
			if (Enemy.Health <= 0.f)
			{
				KillEnemy(Enemy);
				continue;
			}
		}

		// przewrócony po parowaniu albo zamrożony: leży i nic nie robi
		if (Enemy.StunTime <= 0.f)
		{
			Enemy.bFrozen = false;
		}
		if (Enemy.StunTime > 0.f)
		{
			Enemy.StunTime -= Dt;
			Enemy.bHanging = false;
			Enemy.WindUp = 0.f;
			Enemy.AttackTime = 0.f;
			if (TBData::IsFlyer(Enemy.Type) || Enemy.Type == TBData::Spider)
			{
				Enemy.Height = FMath::Max(Enemy.Type == TBData::Spider ? HomeTop : HomeTop + 20.f, Enemy.Height - 400.f * Dt);   // spada na platformę
			}
			continue;
		}

		switch (Enemy.Type)
		{
		case TBData::Skeleton:   // szkielet walczy jak gryzak, ale raz wstaje po śmierci
		case TBData::Biter:
		{
			if (Enemy.AttackTime > 0.f)
			{
				// skok z zębami w stronę gracza
				Enemy.AttackTime -= Dt;
				Enemy.bAttacking = true;
				const float Next = FMath::UnwindRadians(Enemy.Angle + Enemy.Direction * 560.f / WalkR * Dt);
				if (!Home || IsOnLedge(*Home, Next, -10.f))
				{
					Enemy.Angle = Next;
				}
				if (Enemy.AttackTime <= 0.f)
				{
					Enemy.AttackCooldown = Enemy.bElite ? 0.9f : 1.4f;
				}
			}
			else if (Enemy.WindUp > 0.f)
			{
				Enemy.WindUp -= Dt;   // zapowiedź: przysiada, świeci na czerwono, nad głową "!"
				if (Enemy.WindUp <= 0.f)
				{
					Enemy.AttackTime = 0.28f;
					Sfx(TEXT("swing"), 0.5f, 0.2f);
				}
			}
			else
			{
				// patroluje, a gdy gracz wskoczy na jego platformę - goni
				float Speed = 60.f;
				if (bPlayerOnMyLedge && FMath::Abs(ToPlayer.X) < 520.f && bAlive)
				{
					Enemy.Direction = FMath::Sign(ToPlayer.X);
					Speed = 150.f;
					if (FMath::Abs(ToPlayer.X) < 170.f && Enemy.AttackCooldown <= 0.f)
					{
						StartWindUp(Enemy, 0.55f);
						Speed = 0.f;
					}
				}
				const float Next = FMath::UnwindRadians(Enemy.Angle + Enemy.Direction * Speed / WalkR * Dt);
				if (Home && !IsOnLedge(*Home, Next, -30.f))
				{
					Enemy.Direction *= -1.f;
				}
				else
				{
					Enemy.Angle = Next;
				}
			}
			Enemy.bFacingRight = Enemy.Direction > 0.f;
			break;
		}
		case TBData::Imp:
		{
			// chochlik: unosi się nad platformą i ciska kulami ognia
			Enemy.bFacingRight = ToPlayer.X > 0.f;
			Enemy.Timer -= Dt;
			const FVector2D Hover = OffsetTo(Enemy.Angle, Enemy.Height, Enemy.HomeAngle + FMath::Sin(Enemy.AnimTime * 0.7f) * 120.f / WalkR,
				Enemy.HomeHeight + FMath::Sin(Enemy.AnimTime * 2.f) * 30.f);
			Enemy.Angle = FMath::UnwindRadians(Enemy.Angle + Hover.X * 1.5f * Dt / WalkR);
			Enemy.Height += Hover.Y * 1.5f * Dt;
			if (Enemy.WindUp > 0.f)
			{
				Enemy.WindUp -= Dt;
				if (Enemy.WindUp <= 0.f && bAlive)
				{
					FTBProjectile Fire;
					const FVector2D Dir = OffsetTo(Enemy.Angle, Enemy.Height, PlayerAngle, PlayerChest).GetSafeNormal();
					Fire.Angle = Enemy.Angle;
					Fire.Height = Enemy.Height;
					Fire.VelocityT = Dir.X * 420.f;
					Fire.VelocityY = Dir.Y * 420.f;
					Fire.Damage = Enemy.Damage;
					Fire.Radius = 18.f;
					Fire.Life = 3.f;
					Fire.Type = 5;
					Fire.bFromPlayer = false;
					Projectiles.Add(Fire);
					Enemy.Timer = Random.FRandRange(2.6f, 3.6f);
					Enemy.AnimTime = 0.f;
					Sfx(TEXT("fireball"), 0.4f, 0.2f);
				}
			}
			else if (Enemy.Timer <= 0.f && bAlive && ToPlayer.Size() < 750.f && !IsResting())
			{
				StartWindUp(Enemy, 0.7f);
			}
			break;
		}
		case TBData::Mimic:
		{
			// mimik udaje skrzynię; gdy podejdziesz - otwiera paszczę i rzuca się na ciebie
			if (Enemy.AttackTime > 0.f)
			{
				Enemy.AttackTime -= Dt;
				const float Next = FMath::UnwindRadians(Enemy.Angle + Enemy.Direction * 420.f / WalkR * Dt);
				if (!Home || IsOnLedge(*Home, Next, -10.f))
				{
					Enemy.Angle = Next;
				}
				if (Enemy.AttackTime <= 0.f)
				{
					Enemy.AttackCooldown = 1.3f;
				}
			}
			else if (Enemy.WindUp > 0.f)
			{
				Enemy.WindUp -= Dt;
				if (Enemy.WindUp <= 0.f)
				{
					Enemy.AttackTime = 0.35f;
					Sfx(TEXT("chest"), 0.7f, 0.2f);
				}
			}
			else if (bPlayerOnMyLedge && bAlive && FMath::Abs(ToPlayer.X) < 150.f && Enemy.AttackCooldown <= 0.f)
			{
				Enemy.Direction = FMath::Sign(ToPlayer.X);
				Enemy.bFacingRight = Enemy.Direction > 0.f;
				StartWindUp(Enemy, 0.45f);
			}
			break;
		}
		case TBData::Beetle:
		{
			// żuk pancerny: chodzi powoli, potem szarżuje przez całą platformę
			if (Enemy.AttackTime > 0.f)
			{
				Enemy.AttackTime -= Dt;
				const float Next = FMath::UnwindRadians(Enemy.Angle + Enemy.Direction * 650.f / WalkR * Dt);
				if (Home && !IsOnLedge(*Home, Next, -20.f))
				{
					Enemy.AttackTime = 0.f;
					Enemy.StunTime = 1.f;   // wyrżnął w krawędź
					SpawnDust(6, 1.f);
				}
				else
				{
					Enemy.Angle = Next;
				}
				if (Enemy.AttackTime <= 0.f)
				{
					Enemy.AttackCooldown = 2.f;
				}
			}
			else if (Enemy.WindUp > 0.f)
			{
				Enemy.WindUp -= Dt;
				if (Enemy.WindUp <= 0.f)
				{
					Enemy.AttackTime = 0.9f;
				}
			}
			else
			{
				float Speed = 40.f;
				if (bPlayerOnMyLedge && bAlive && FMath::Abs(ToPlayer.X) < 700.f && Enemy.AttackCooldown <= 0.f)
				{
					Enemy.Direction = FMath::Sign(ToPlayer.X);
					StartWindUp(Enemy, 0.7f);
					Speed = 0.f;
				}
				const float Next = FMath::UnwindRadians(Enemy.Angle + Enemy.Direction * Speed / WalkR * Dt);
				if (Home && !IsOnLedge(*Home, Next, -30.f))
				{
					Enemy.Direction *= -1.f;
				}
				else
				{
					Enemy.Angle = Next;
				}
			}
			Enemy.bFacingRight = Enemy.Direction > 0.f;
			break;
		}
		case TBData::Archer:
		{
			// stoi, napina procę (widać linię celowania) i strzela w stronę gracza
			Enemy.bFacingRight = ToPlayer.X > 0.f;
			Enemy.Timer -= Dt;
			if (Enemy.WindUp > 0.f)
			{
				Enemy.WindUp -= Dt;
				Enemy.bAttacking = true;
				if (Enemy.WindUp <= 0.f && bAlive)
				{
					FTBProjectile Rock;
					const float HandHeight = Enemy.Height + 100.f;
					const FVector2D Dir = OffsetTo(Enemy.Angle, HandHeight, PlayerAngle, PlayerChest).GetSafeNormal();
					Rock.Angle = Enemy.Angle;
					Rock.Height = HandHeight;
					Rock.VelocityT = Dir.X * (Enemy.bElite ? 480.f : 360.f);
					Rock.VelocityY = Dir.Y * (Enemy.bElite ? 480.f : 360.f);
					Rock.Damage = Enemy.Damage;
					Rock.Radius = 14.f;
					Rock.Life = 3.5f;
					Rock.Type = 3;
					Rock.bFromPlayer = false;
					Projectiles.Add(Rock);
					Enemy.Timer = Random.FRandRange(2.4f, 3.2f);
					Enemy.AnimTime = 0.f;
				}
			}
			else if (Enemy.Timer <= 0.f && bAlive && FMath::Abs(ToPlayer.X) < 720.f && FMath::Abs(ToPlayer.Y) < 480.f && !IsResting())
			{
				StartWindUp(Enemy, 0.75f);
			}
			break;
		}
		case TBData::Bat:
		{
			if (Enemy.AttackTime > 0.f)
			{
				// nurkuje w miejsce, gdzie był gracz
				Enemy.AttackTime -= Dt;
				Enemy.bAttacking = true;
				Enemy.Angle = FMath::UnwindRadians(Enemy.Angle + Enemy.VelocityT / WalkR * Dt);
				Enemy.Height += Enemy.VelocityY * Dt;
				if (Enemy.AttackTime <= 0.f)
				{
					Enemy.AttackCooldown = Enemy.bElite ? 1.4f : 2.2f;
					Enemy.HomeAngle = Enemy.Angle;
				}
				break;
			}
			if (Enemy.WindUp > 0.f)
			{
				Enemy.WindUp -= Dt;   // zawisa i trzepocze, potem nurkuje
				if (Enemy.WindUp <= 0.f)
				{
					const FVector2D Dir = ToPlayer.GetSafeNormal();
					Enemy.VelocityT = Dir.X * 560.f;
					Enemy.VelocityY = Dir.Y * 560.f;
					Enemy.AttackTime = 0.7f;
				}
				break;
			}
			// lata falami; gdy gracz jest blisko, leci w jego stronę i szykuje nurkowanie
			FVector2D Target = OffsetTo(Enemy.Angle, Enemy.Height, Enemy.HomeAngle, Enemy.HomeHeight + FMath::Sin(Enemy.AnimTime * 2.f) * 40.f);
			float Speed = 70.f;
			if (bAlive && ToPlayer.Size() < 650.f && !IsResting())
			{
				Target = ToPlayer;
				Speed = 100.f;
				if (ToPlayer.Size() < 420.f && Enemy.AttackCooldown <= 0.f)
				{
					StartWindUp(Enemy, 0.6f);
				}
			}
			const FVector2D Move = Target.GetSafeNormal() * Speed * Dt;
			Enemy.Angle = FMath::UnwindRadians(Enemy.Angle + Move.X / WalkR);
			Enemy.Height += Move.Y + FMath::Sin(Enemy.AnimTime * 6.f) * 40.f * Dt;
			Enemy.bFacingRight = Target.X > 0.f;
			break;
		}
		case TBData::Slime:
		{
			// przysiada (zapowiedź), skacze w stronę gracza; w locie rani
			const bool bOnGround = Enemy.Height <= HomeTop + 0.5f && Enemy.VelocityY <= 0.f;
			if (bOnGround)
			{
				Enemy.Height = HomeTop;
				Enemy.VelocityY = 0.f;
				Enemy.VelocityT = 0.f;
				Enemy.AttackTime = 0.f;
				Enemy.Timer -= Dt;
				if (Enemy.WindUp > 0.f)
				{
					Enemy.WindUp -= Dt;
					if (Enemy.WindUp <= 0.f)
					{
						Enemy.VelocityY = 680.f;
						Enemy.VelocityT = Enemy.Direction * 230.f;
						Enemy.Height += 1.f;
						Enemy.AttackTime = 2.f;
						Enemy.Timer = 1.3f;
					}
				}
				else if (Enemy.Timer <= 0.f)
				{
					if (bPlayerOnMyLedge && FMath::Abs(ToPlayer.X) < 600.f && bAlive)
					{
						Enemy.Direction = FMath::Sign(ToPlayer.X);
						StartWindUp(Enemy, 0.45f);
					}
					else
					{
						if (Home && !IsOnLedge(*Home, Enemy.Angle + Enemy.Direction * 120.f / WalkR, -20.f))
						{
							Enemy.Direction *= -1.f;
						}
						Enemy.VelocityY = 520.f;
						Enemy.VelocityT = Enemy.Direction * 140.f;
						Enemy.Height += 1.f;
						Enemy.Timer = 1.3f;
					}
				}
			}
			else
			{
				Enemy.VelocityY -= 2200.f * Dt;
				Enemy.Height = FMath::Max(HomeTop, Enemy.Height + Enemy.VelocityY * Dt);
				const float Next = FMath::UnwindRadians(Enemy.Angle + Enemy.VelocityT / WalkR * Dt);
				if (Home && IsOnLedge(*Home, Next, -20.f))
				{
					Enemy.Angle = Next;
				}
			}
			Enemy.bFacingRight = Enemy.Direction > 0.f;
			break;
		}
		case TBData::Shield:
		{
			// tarczownik: powoli idzie na gracza z tarczą z przodu, potem uderza nią
			if (Enemy.AttackTime > 0.f)
			{
				Enemy.AttackTime -= Dt;
				const float Next = FMath::UnwindRadians(Enemy.Angle + Enemy.Direction * 460.f / WalkR * Dt);
				if (!Home || IsOnLedge(*Home, Next, -10.f))
				{
					Enemy.Angle = Next;
				}
				if (Enemy.AttackTime <= 0.f)
				{
					Enemy.AttackCooldown = 1.6f;
				}
			}
			else if (Enemy.WindUp > 0.f)
			{
				Enemy.WindUp -= Dt;
				if (Enemy.WindUp <= 0.f)
				{
					Enemy.AttackTime = 0.25f;
				}
			}
			else
			{
				float Speed = 45.f;
				if (bPlayerOnMyLedge && FMath::Abs(ToPlayer.X) < 600.f && bAlive)
				{
					Enemy.Direction = FMath::Sign(ToPlayer.X);
					Speed = 95.f;
					if (FMath::Abs(ToPlayer.X) < 160.f && Enemy.AttackCooldown <= 0.f)
					{
						StartWindUp(Enemy, 0.65f);
						Speed = 0.f;
					}
				}
				const float Next = FMath::UnwindRadians(Enemy.Angle + Enemy.Direction * Speed / WalkR * Dt);
				if (Home && !IsOnLedge(*Home, Next, -30.f))
				{
					Enemy.Direction *= -1.f;
				}
				else
				{
					Enemy.Angle = Next;
				}
			}
			Enemy.bFacingRight = Enemy.Direction > 0.f;
			break;
		}
		case TBData::Bomber:
		{
			// bombiarz: zapala lont (bomba nad głową), rzuca łukiem w stronę gracza
			Enemy.bFacingRight = ToPlayer.X > 0.f;
			Enemy.Timer -= Dt;
			if (Enemy.WindUp > 0.f)
			{
				Enemy.WindUp -= Dt;
				Enemy.bAttacking = true;
				if (Enemy.WindUp <= 0.f && bAlive)
				{
					const float Flight = 1.f;
					const float BombGravity = 1300.f;
					const float HandHeight = Enemy.Height + 150.f;
					const FVector2D Target = OffsetTo(Enemy.Angle, HandHeight, PlayerAngle, PlayerHeight + 30.f);
					FTBProjectile Bomb;
					Bomb.Angle = Enemy.Angle;
					Bomb.Height = HandHeight;
					Bomb.Gravity = BombGravity;
					Bomb.VelocityT = Target.X / Flight;
					Bomb.VelocityY = (Target.Y + 0.5f * BombGravity * Flight * Flight) / Flight;
					Bomb.Damage = Enemy.Damage * 1.6f;
					Bomb.Radius = 20.f;
					Bomb.Life = 1.9f;
					Bomb.Type = 10;
					Bomb.bFromPlayer = false;
					Projectiles.Add(Bomb);
					Enemy.Timer = Random.FRandRange(2.8f, 3.6f);
					Enemy.AnimTime = 0.f;
					Sfx(TEXT("swing"), 0.5f, 0.2f);
				}
			}
			else if (Enemy.Timer <= 0.f && bAlive && FMath::Abs(ToPlayer.X) < 700.f && FMath::Abs(ToPlayer.Y) < 450.f && !IsResting())
			{
				StartWindUp(Enemy, 0.85f);
				Sfx(TEXT("fireball"), 0.3f, 0.2f);
			}
			break;
		}
		case TBData::Ghost:
		{
			// upiór: unosi się, znika, pojawia się obok gracza i drapie
			Enemy.Timer -= Dt;
			if (Enemy.AttackTime > 0.f)
			{
				Enemy.AttackTime -= Dt;
				if (Enemy.AttackTime <= 0.f)
				{
					Enemy.AttackCooldown = 1.f;
					Enemy.Timer = Random.FRandRange(2.5f, 3.5f);
				}
			}
			else if (Enemy.WindUp > 0.f)
			{
				Enemy.WindUp -= Dt;
				Enemy.Fade = FMath::Max(0.f, Enemy.Fade - Dt * 4.f);
				if (Enemy.WindUp <= 0.f)
				{
					Enemy.AttackTime = 0.3f;
				}
			}
			else if (Enemy.Timer <= 0.f && bAlive && ToPlayer.Size() < 800.f && !IsResting())
			{
				// znika...
				Enemy.Fade = FMath::Min(1.f, Enemy.Fade + Dt * 2.5f);
				if (Enemy.Fade >= 1.f)
				{
					// ...i pojawia się tuż przy graczu
					const float Side = Random.FRand() < 0.5f ? -1.f : 1.f;
					Enemy.Angle = FMath::UnwindRadians(PlayerAngle + Side * 120.f / WalkR);
					Enemy.Height = PlayerHeight + 90.f;
					Enemy.bFacingRight = Side < 0.f;
					StartWindUp(Enemy, 0.55f);
				}
			}
			else
			{
				Enemy.Fade = FMath::Max(0.f, Enemy.Fade - Dt * 2.f);
				const FVector2D Target = OffsetTo(Enemy.Angle, Enemy.Height, Enemy.HomeAngle, Enemy.HomeHeight + FMath::Sin(Enemy.AnimTime * 1.5f) * 50.f);
				const FVector2D Move = Target.GetSafeNormal() * 60.f * Dt;
				Enemy.Angle = FMath::UnwindRadians(Enemy.Angle + Move.X / WalkR);
				Enemy.Height += Move.Y;
				Enemy.bFacingRight = ToPlayer.X > 0.f;
			}
			break;
		}
		case TBData::Spider:
		{
			if (Enemy.bHanging)
			{
				// wisi na nici; gdy gracz przejdzie pod spodem - drży i spada
				Enemy.Height = HomeTop + 270.f + FMath::Sin(Enemy.AnimTime * 2.f) * 8.f;
				if (Enemy.WindUp > 0.f)
				{
					Enemy.WindUp -= Dt;
					if (Enemy.WindUp <= 0.f)
					{
						Enemy.bHanging = false;
						Enemy.VelocityY = -1300.f;
						Enemy.AttackTime = 0.6f;
					}
				}
				else if (bAlive && FMath::Abs(ToPlayer.X) < 150.f && PlayerHeight > HomeTop - 30.f && PlayerHeight < HomeTop + 200.f)
				{
					StartWindUp(Enemy, 0.4f);
				}
				break;
			}
			if (Enemy.Height > HomeTop + 0.5f)
			{
				// spada na gracza
				Enemy.VelocityY -= 2600.f * Dt;
				Enemy.Height = FMath::Max(HomeTop, Enemy.Height + Enemy.VelocityY * Dt);
				if (Enemy.Height <= HomeTop + 0.5f)
				{
					Enemy.AttackTime = 0.f;
					Enemy.AttackCooldown = 0.8f;
					SpawnStars(3, Enemy.Angle, HomeTop + 10.f);
				}
				break;
			}
			// na ziemi: zachowuje się jak gryzak
			if (Enemy.AttackTime > 0.f)
			{
				Enemy.AttackTime -= Dt;
				const float Next = FMath::UnwindRadians(Enemy.Angle + Enemy.Direction * 520.f / WalkR * Dt);
				if (!Home || IsOnLedge(*Home, Next, -10.f))
				{
					Enemy.Angle = Next;
				}
				if (Enemy.AttackTime <= 0.f)
				{
					Enemy.AttackCooldown = 1.2f;
				}
			}
			else if (Enemy.WindUp > 0.f)
			{
				Enemy.WindUp -= Dt;
				if (Enemy.WindUp <= 0.f)
				{
					Enemy.AttackTime = 0.25f;
				}
			}
			else
			{
				float Speed = 80.f;
				if (bPlayerOnMyLedge && FMath::Abs(ToPlayer.X) < 520.f && bAlive)
				{
					Enemy.Direction = FMath::Sign(ToPlayer.X);
					Speed = 190.f;
					if (FMath::Abs(ToPlayer.X) < 150.f && Enemy.AttackCooldown <= 0.f)
					{
						StartWindUp(Enemy, 0.45f);
						Speed = 0.f;
					}
				}
				const float Next = FMath::UnwindRadians(Enemy.Angle + Enemy.Direction * Speed / WalkR * Dt);
				if (Home && !IsOnLedge(*Home, Next, -30.f))
				{
					Enemy.Direction *= -1.f;
				}
				else
				{
					Enemy.Angle = Next;
				}
			}
			Enemy.bFacingRight = Enemy.Direction > 0.f;
			break;
		}
		default:
			UpdateNewMob(Enemy, Home, ToPlayer, bPlayerOnMyLedge, Dt);
			if (Enemy.bDead)
			{
				continue;
			}
			break;
		}

		// Zderzenie z graczem rani tylko podczas ataku (ugryzienie, nurkowanie, skok szlamu).
		// Ślizg przelatuje pod wrogami. Tarcza blokuje, a idealnie wyczuta przewraca wroga.
		const bool bDangerous = Enemy.AttackTime > 0.f;
		if (bDangerous && bAlive && InvulnerableTime <= 0.f && SlideTime <= 0.f)
		{
			const float R = Def.Radius * Enemy.SizeScale;
			const float CenterY = Enemy.Height + EnemyCenterOffset(Enemy);
			const float Dx = AngleDelta(Enemy.Angle, PlayerAngle) * WalkR;
			const bool bOverlapX = FMath::Abs(Dx) < R * 0.75f + 26.f;
			const bool bOverlapY = CenterY + R * 0.8f > PlayerHeight && CenterY - R * 0.8f < PlayerHeight + GetPlayerHitHeight();
			if (bOverlapX && bOverlapY)
			{
				const float Side = Dx >= 0.f ? 1.f : -1.f;   // gracz jest po tej stronie wroga
				const int32 Block = TryBlock(-Side, &Enemy, false);
				Enemy.AttackTime = Enemy.Type == TBData::Slime ? Enemy.AttackTime : 0.f;
				if (Block != 0)
				{
					continue;   // tarcza przyjęła cios
				}
				HurtPlayer(Enemy.Damage, Side);
				Enemy.bAttacking = true;
				if (Enemy.Type == TBData::Slime)
				{
					Enemy.AttackTime = 0.f;
				}
				if (HasFlag(TBData::FlagThorns))
				{
					DamageEnemy(Enemy, Enemy.Damage * 2.f, -Side, 400.f, false);
				}
			}
		}
	}

	Enemies.RemoveAllSwap([](const FTBEnemy& Enemy) { return Enemy.bDead; });
	Enemies.Append(PendingEnemies);
	PendingEnemies.Reset();
}

void ATBTowerGame::DamageEnemy(FTBEnemy& Enemy, float Amount, float PushDirection, float PushStrength, bool bAllowProcs)
{
	if (Enemy.bDead || Enemy.bFriendly)
	{
		return;
	}
	if (Enemy.Type == TBData::Ghost && Enemy.Fade > 0.5f)
	{
		return;   // upiór jest teraz duchem - przenika przez ciosy
	}
	if (Enemy.Type == TBData::Mole && Enemy.Fade > 0.5f)
	{
		return;   // kret siedzi pod ziemią
	}
	if (Enemy.StunTime <= 0.f && !bHeavyHit && HitSpell == -1 && ((Enemy.Type == TBData::Gargoyle && Enemy.Fade > 0.5f) || (Enemy.Type == TBData::Hedgehog && Enemy.AttackTime > 0.f)))
	{
		Amount *= Enemy.Type == TBData::Gargoyle ? 0.08f : 0.3f;   // kamień i kolce: zwykły cios się ześlizguje
		PushStrength = 0.f;
		Sfx(TEXT("block"), 0.5f, 0.2f);
	}
	Amount /= Difficulty().EnemyHealth;   // poziom trudności: wrogowie wytrzymują mniej albo więcej
	// tarczownik zasłania się z przodu: przebije go tylko mocny atak, cios z tyłu albo parowanie
	if ((Enemy.Type == TBData::Shield || Enemy.Type == TBData::Beetle) && Enemy.StunTime <= 0.f && !bHeavyHit && PushDirection != 0.f)
	{
		const float Front = Enemy.bFacingRight ? 1.f : -1.f;
		if (-PushDirection * Front > 0.f)
		{
			Amount *= Enemy.Type == TBData::Beetle ? 0.4f : 0.15f;
			PushStrength *= 0.3f;
			Sfx(TEXT("block"), 0.5f, 0.15f);
		}
	}
	if (bHeavyHit && Enemy.Type == TBData::Shield && Enemy.StunTime <= 0.f)
	{
		Enemy.StunTime = 1.2f;   // mocny atak rozbija gardę
	}
	if (bAllowProcs && HasFlag(TBData::FlagBackstab) && PushDirection != 0.f && Enemy.StunTime <= 0.f)
	{
		const float Front = Enemy.bFacingRight ? 1.f : -1.f;
		if (PushDirection * Front > 0.f)
		{
			Amount *= 1.6f;   // gracz stoi za plecami wroga
		}
	}
	if (bAllowProcs)
	{
		ApplyWeaponTraits(Enemy, Amount);
		ApplyRunesAndTraits(Enemy, Amount);
		if (Enemy.bDead)
		{
			return;
		}
	}
	const bool bSkill = HitSpell != -1;
	if (Enemy.bElite && !bSkill && !bHeavyHit && !HasKey(TBData::KeyBlade))
	{
		Amount *= 0.6f;   // elity trudno zaklikać
	}
	if (HasKey(TBData::KeyBlade) && bSkill) { Amount *= 0.6f; }
	if (HasKey(TBData::KeyChaos)) { Amount *= Random.FRandRange(0.4f, 2.2f); }
	if (HasKey(TBData::KeyFirst)) { Amount *= Enemy.Health > Enemy.MaxHealth * 0.9f ? 2.f : 0.9f; }
	if (Enemy.bMarked) { Amount *= 1.4f; }
	if (bAmbush && SmokeTime > 0.f && !bInProc)
	{
		Amount *= AmbushPower;   // cios z ukrycia
		bAmbush = false;
		SmokeTime = 0.f;
	}
	if (bAllowProcs && PoisonBladesTime > 0.f)
	{
		Enemy.PoisonTime = 4.f;
		Enemy.PoisonDps = FMath::Max(Enemy.PoisonDps, Amount * 0.3f);
	}
	const bool bCrit = !HasKey(TBData::KeyCalm) && ((bAllowProcs && bForceCrit) || ((bAllowProcs || HitSpell >= 0) && Random.FRand() < GetCritChance()));
	float Final = Amount * (bCrit ? GetCritMultiplier() : 1.f) * (Enemy.StunTime > 0.f ? 1.5f : 1.f) * (Enemy.bFrozen ? 1.3f : 1.f);
	if (Enemy.Barrier > 0.f)
	{
		// pancerz: zwykły cios ledwo go rysuje, mocny bije normalnie, umiejętność kruszy
		const float Bite = bSkill ? 1.6f : (bHeavyHit ? 1.f : (HasKey(TBData::KeyBlade) ? 1.f : 0.25f));
		const float Taken = Final * Bite;
		if (Taken < Enemy.Barrier)
		{
			Enemy.Barrier -= Taken;
			Enemy.HitFlash = 0.1f;
			AddFloatText(Enemy.Angle, Enemy.Height + EnemyCenterOffset(Enemy) + 40.f, FMath::Max(1, FMath::RoundToInt(Taken)), 4);
			Sfx(TEXT("block"), 0.5f, 0.2f);
			return;
		}
		Final = (Taken - Enemy.Barrier) / Bite;
		Enemy.Barrier = 0.f;
		Enemy.StunTime = FMath::Max(Enemy.StunTime, 1.f);
		SpawnStars(10, Enemy.Angle, Enemy.Height + EnemyCenterOffset(Enemy));
		Sfx(TEXT("crack"), 0.7f, 0.15f);
	}
	Enemy.Health -= Final;
	Enemy.WindUp = FMath::Max(0.f, Enemy.WindUp - 0.1f);
	Enemy.HitFlash = 0.15f;
	Enemy.KnockVelocity = Enemy.Totem > 0 ? 0.f : PushDirection * PushStrength;
	AddFloatText(Enemy.Angle, Enemy.Height + EnemyCenterOffset(Enemy) + 40.f, FMath::Max(1, FMath::RoundToInt(Final)), bCrit ? 5 : 0);
	Sfx(bCrit ? TEXT("crit") : TEXT("hit"), bCrit ? 0.9f : 0.7f, 0.12f);
	SpawnImpact(Enemy.Angle, Enemy.Height + EnemyCenterOffset(Enemy), bCrit ? 105.f : (bHeavyHit ? 95.f : 66.f), (PushDirection >= 0.f ? -18.f : 198.f) + Random.FRandRange(-26.f, 26.f), bCrit ? FLinearColor(1.f, 0.42f, 0.08f, 1.f) : FLinearColor(1.f, 0.82f, 0.35f, 1.f), bCrit);
	SpawnShards(Enemy.Angle, Enemy.Height + EnemyCenterOffset(Enemy), Enemy.Type, bCrit ? 6 : 3, PushDirection);
	if (bCrit)
	{
		HitStopTime = FMath::Max(HitStopTime, 0.06f);
		QuestEvent(4, 0, 1);
	}
	if (Stat(TBData::LifeSteal) > 0.f && IsAlive())
	{
		Health = FMath::Min(GetMaxHealth(), Health + FMath::Min(GetMaxHealth() * 0.05f, Final * Stat(TBData::LifeSteal) / 100.f * (HasKey(TBData::KeyVampire) ? 2.f : 1.f)));
	}
	// egzekucja: słabi wrogowie giną od razu
	if (HasFlag(TBData::FlagExecute) && Enemy.Health > 0.f && Enemy.Health < Enemy.MaxHealth * 0.15f)
	{
		Enemy.Health = 0.f;
		AddFloatText(Enemy.Angle, Enemy.Height + EnemyCenterOffset(Enemy) + 90.f, 0, 7);
	}
	const float HitAngle = Enemy.Angle;
	const float HitHeight = Enemy.Height + EnemyCenterOffset(Enemy);
	if (Enemy.Health <= 0.f)
	{
		KillEnemy(Enemy);
	}
	// piorun z umiejętności Burza / Pierścienia Burzy
	if (bAllowProcs && !bInProc && HasFlag(TBData::FlagLightning) && Random.FRand() < 0.15f)
	{
		LightningStrike(HitAngle, HitHeight, Amount * 0.8f);
	}
}

void ATBTowerGame::KillEnemy(FTBEnemy& Enemy)
{
	if (Enemy.bDead)
	{
		return;
	}
	if (Enemy.Totem > 0)
	{
		Enemy.bDead = true;
		SpawnDust(10, 1.4f);
		SpawnStars(12, Enemy.Angle, Enemy.Height + 80.f);
		Sfx(TEXT("crack"));
		OnTotemBroken(Enemy);
		return;
	}
	const bool bFallsApart = Enemy.Type == TBData::Skeleton && !Enemy.bRevived && !bHeavyHit && HitSpell == -1;
	if (!bFallsApart && !Enemy.bFriendly && !bInRoom && !Boss.bAlive)
	{
		SealKill(Enemy.Id);
	}
	if (bFallsApart)
	{
		// szkielet rozsypuje się i po chwili składa z powrotem (mocny atak niszczy go na dobre)
		Enemy.bRevived = true;
		Enemy.Health = Enemy.MaxHealth * 0.6f;
		Enemy.StunTime = 3.f;
		Enemy.WindUp = 0.f;
		Enemy.AttackTime = 0.f;
		SpawnDust(6, 1.f);
		Sfx(TEXT("crack"), 0.6f, 0.2f);
		ShowMessage(TEXT("Szkielet się rozsypał... ale zaraz wstanie! (mocny atak niszczy go na dobre)"));
		return;
	}
	if (HasFlag(TBData::FlagManaOnKill))
	{
		Mana = FMath::Min(GetMaxMana(), Mana + 8.f);
	}
	if (HasFlag(TBData::FlagExplodeOnKill) && ExplodeDepth < 3)
	{
		++ExplodeDepth;
		const float BlastAngle = Enemy.Angle;
		const float BlastHeight = Enemy.Height + EnemyCenterOffset(Enemy);
		const float BlastDamage = Enemy.MaxHealth * 0.5f;
		Enemy.bDead = true;   // żeby wybuch nie trafił samego siebie
		for (FTBEnemy& Other : Enemies)
		{
			if (!Other.bDead && OffsetTo(BlastAngle, BlastHeight, Other.Angle, Other.Height + EnemyCenterOffset(Other)).Size() < 170.f)
			{
				DamageEnemy(Other, BlastDamage, AngleDelta(BlastAngle, Other.Angle) >= 0.f ? 1.f : -1.f, 300.f, false);
			}
		}
		Enemy.bDead = false;
		FTBParticle Boom;
		Boom.Angle = BlastAngle;
		Boom.Height = BlastHeight;
		Boom.Radius = GetWalkRadius() + 8.f;
		Boom.MaxLife = Boom.Life = 0.35f;
		Boom.StartSize = 60.f;
		Boom.EndSize = 320.f;
		Boom.Color = FLinearColor(1.f, 0.4f, 0.8f, 1.f);
		Boom.Type = 4;
		Particles.Add(Boom);
		--ExplodeDepth;
	}
	++KillCount;
	WandererEvent(0, &Enemy);
	OnStreakKill(Enemy);
	if (Enemy.NpcLook > 0)
	{
		OnNpcKilled(Enemy);
	}
	if (bInRoom && Enemy.Id == RoomBossId && PetRescueTime <= 0.f)
	{
		// strażnik pokonany - zwierzak wolny!
		PetRescueTime = RoomRescueTime;
		const FTBRoom* Room = Rooms.Find(RoomFloor);
		const uint8 Pet = Room ? Room->Pet : 0;
		RescuedPets.Add(Pet);
		Sympathy += 1;
		AddGlory(5);
		AddXp(60 + 5 * MaxFloorReached);
		Gold += 30 + MaxFloorReached / 2;
		DropForge(4, 0.7f);
		++AbilityPoints;
		RecomputeStats();
		Sfx(TEXT("levelup"));
		Sfx(TEXT("meow"), 0.5f, 0.3f);
		SpawnStars(30, Enemy.Angle, Enemy.Height + 80.f);
		ShowMessage(FString::Printf(TEXT("Uratowano: %s! +1 sympatii (razem %d: +%d%% złota i doświadczenia)"), TBData::PetNames[Pet], Sympathy, Sympathy * 2));
	}
	Enemy.bDead = true;
	const TBData::FEnemyDef& Def = TBData::Enemies[Enemy.Type];
	const int32 Reward = FMath::Max(1, FMath::RoundToInt(Def.Gold * Enemy.SizeScale * GoldScale(Enemy.HomeFloor) * (1.f + Stat(TBData::GoldFind) / 100.f) * (Enemy.bElite ? 3.f : 1.f)));
	Gold += Reward;
	const float CenterY = Enemy.Height + EnemyCenterOffset(Enemy);
	AddFloatText(Enemy.Angle, CenterY + 70.f, Reward, 1);
	SpawnCoins(FMath::Clamp(Reward, 3, 9), Enemy.Angle, CenterY);
	Sfx(TEXT("enemy_die"), 0.8f, 0.15f);
	Sfx(TEXT("coin"), 0.6f, 0.08f);
	AddXp(FMath::RoundToInt((5.f + Def.Health * 0.32f) * Enemy.SizeScale * XpScale(Enemy.HomeFloor) * (Enemy.bSeal ? 0.5f : 1.f)));
	QuestEvent(0, 0, 1);
	QuestEvent(1, Enemy.Type, 1);
	if (Enemy.bElite)
	{
		AddXp(FMath::RoundToInt(25.f * XpScale(Enemy.HomeFloor)));
		DropForge(1, 0.1f);
		if (Random.FRand() < 0.4f)
		{
			GrantLoot(Enemy.HomeFloor, false);
		}
	}

	// ciało wroga odlatuje i kręci się (jak w grach z kreskówkowym humorem)
	FTBParticle Body;
	Body.Angle = Enemy.Angle;
	Body.Height = CenterY;
	Body.Radius = GetWalkRadius() + 6.f;
	Body.AngularVelocity = (Enemy.KnockVelocity >= 0.f ? 1.f : -1.f) * Random.FRandRange(260.f, 420.f) / GetWalkRadius();
	Body.VerticalVelocity = Random.FRandRange(500.f, 760.f);
	Body.Gravity = 1900.f;
	Body.MaxLife = Body.Life = 0.9f;
	Body.StartSize = Body.EndSize = Enemy.SizeScale;
	Body.Spin = Random.FRandRange(420.f, 720.f) * (Random.FRand() < 0.5f ? -1.f : 1.f);
	Body.Sprite = Enemy.NpcLook > 0 ? static_cast<uint8>(100 + Enemy.NpcLook) : Enemy.Type;
	if (bInRoom && Enemy.Id == RoomBossId)
	{
		const FTBRoom* GuardRoom = Rooms.Find(RoomFloor);
		Body.Sprite = static_cast<uint8>(200 + (GuardRoom ? GuardRoom->Pet : 0));   // odlatuje strażnik komnaty
	}
	Body.bFlip = !Enemy.bFacingRight;
	Body.Type = 6;
	Particles.Add(Body);

	// łupy: serce, mikstura albo puszka energetyka
	if (Random.FRand() < 0.03f)
	{
		FTBPickup Can;
		Can.Angle = Enemy.Angle;
		Can.Height = CenterY + 30.f;
		Can.Type = 4;
		Can.Variant = static_cast<uint8>(Random.RandRange(0, TBData::EnergyTypes - 1));
		Can.Life = 15.f;
		Pickups.Add(Can);
	}
	const float Roll = Random.FRand();
	if (Roll < 0.1f || Roll > 0.975f)
	{
		FTBPickup Drop;
		Drop.Angle = Enemy.Angle;
		Drop.Height = CenterY;
		Drop.Type = Roll < 0.1f ? 0 : 1;
		Drop.Seed = Random.FRandRange(0.f, 10.f);
		Pickups.Add(Drop);
	}

	SpawnShards(Enemy.Angle, CenterY, Enemy.Type, Enemy.bElite ? 34 : 20, Enemy.KnockVelocity >= 0.f ? 0.6f : -0.6f);
	SpawnImpact(Enemy.Angle, CenterY, 130.f, -20.f, FLinearColor(1.f, 0.9f, 0.6f, 1.f), true);

	// poof
	for (int32 Index = 0; Index < 8; ++Index)
	{
		FTBParticle Puff;
		Puff.Angle = Enemy.Angle;
		Puff.Height = CenterY;
		Puff.Radius = GetWalkRadius() + 4.f;
		const float A = Index / 8.f * 2.f * PI;
		Puff.AngularVelocity = FMath::Cos(A) * 160.f / GetWalkRadius();
		Puff.VerticalVelocity = FMath::Sin(A) * 160.f;
		Puff.MaxLife = Puff.Life = 0.45f;
		Puff.StartSize = 30.f * Enemy.SizeScale;
		Puff.EndSize = 70.f * Enemy.SizeScale;
		Puff.Color = FLinearColor(0.9f, 0.85f, 1.f, 0.8f);
		Puff.Type = 0;
		Particles.Add(Puff);
	}

	// duży szlam dzieli się na dwa małe
	if (Enemy.Type == TBData::Slime && Enemy.SizeScale > 0.9f)
	{
		for (int32 Side = -1; Side <= 1; Side += 2)
		{
			FTBEnemy Small = Enemy;
			Small.Id = NextEnemyId++;
			Small.bDead = false;
			Small.SizeScale = 0.6f;
			Small.MaxHealth = Small.Health = Enemy.MaxHealth * 0.35f;
			Small.Damage = Enemy.Damage * 0.6f;
			Small.Direction = static_cast<float>(Side);
			Small.VelocityY = 500.f;
			Small.VelocityT = Side * 220.f;
			Small.Height = Enemy.Height + 2.f;
			Small.Timer = 0.6f;
			Small.HitFlash = 0.f;
			Small.KnockVelocity = 0.f;
			Small.bFalling = false;
			Small.bElite = false;
			Small.WindUp = 0.f;
			Small.AttackTime = 0.f;
			Small.StunTime = 0.f;
			PendingEnemies.Add(Small);
		}
	}
}

// ================================================================== pociski

void ATBTowerGame::UpdateProjectiles(float Dt)
{
	const float WalkR = GetWalkRadius();
	const float FullDt = Dt;
	for (FTBProjectile& Shot : Projectiles)
	{
		if (Shot.bDead)
		{
			continue;
		}
		Dt = WarpTime > 0.f && !Shot.bFromPlayer ? FullDt * 0.5f : FullDt;
		Shot.Life -= Dt;
		HitSpell = Shot.bFromPlayer ? Shot.Spell : -1;

		// kule wiedźmy same skręcają w stronę gracza
		if ((Shot.Type == 5 || Shot.Type == 14) && !Shot.bFromPlayer)
		{
			const FVector2D Desired = OffsetTo(Shot.Angle, Shot.Height, PlayerAngle, PlayerHeight + 80.f).GetSafeNormal() * 200.f;
			const float Blend = FMath::Min(1.f, 2.2f * Dt);
			Shot.VelocityT += (Desired.X - Shot.VelocityT) * Blend;
			Shot.VelocityY += (Desired.Y - Shot.VelocityY) * Blend;
		}

		// iskra sama leci do najbliższego wroga
		if ((Shot.Type == 11 || Shot.bHoming) && Shot.bFromPlayer)
		{
			const FTBEnemy* Target = nullptr;
			float Best = 700.f;
			for (const FTBEnemy& Enemy : Enemies)
			{
				const float Distance = Enemy.bDead ? 99999.f : OffsetTo(Shot.Angle, Shot.Height, Enemy.Angle, Enemy.Height + EnemyCenterOffset(Enemy)).Size();
				if (Distance < Best && !Enemy.bFriendly)
				{
					Best = Distance;
					Target = &Enemy;
				}
			}
			const bool bToBoss = !Target && Boss.bAlive && Boss.Type != TBData::Sphinx;
			if (Target || bToBoss)
			{
				const FVector2D Desired = (bToBoss ? OffsetTo(Shot.Angle, Shot.Height, Boss.Angle, BossCenterHeight())
					: OffsetTo(Shot.Angle, Shot.Height, Target->Angle, Target->Height + EnemyCenterOffset(*Target))).GetSafeNormal() *
					(Shot.Type == 11 ? 950.f : FMath::Max(500.f, static_cast<float>(FVector2D(Shot.VelocityT, Shot.VelocityY).Size())));
				const float Blend = FMath::Min(1.f, (Shot.Type == 11 ? 6.f : 3.f) * Dt);
				Shot.VelocityT += (Desired.X - Shot.VelocityT) * Blend;
				Shot.VelocityY += (Desired.Y - Shot.VelocityY) * Blend;
			}
		}

		const float PrevHeight = Shot.Height;
		if (!Shot.bResting)
		{
			Shot.VelocityY -= Shot.Gravity * Dt;
			Shot.Angle = FMath::UnwindRadians(Shot.Angle + Shot.VelocityT / WalkR * Dt);
			Shot.Height += Shot.VelocityY * Dt;
		}
		// granaty i bomby odbijają się od platform i leżą na nich do wybuchu
		const bool bBouncer = Shot.Type == 8 || Shot.Type == 9 || Shot.Type == 10;
		if (bBouncer && !Shot.bResting && Shot.VelocityY < 0.f)
		{
			const int32 BounceFloor = FMath::FloorToInt(PrevHeight / FloorSpacing);
			const float Top = BounceFloor * FloorSpacing;
			const FTBLedge* Ledge = Ledges.Find(BounceFloor);
			if (Ledge && PrevHeight >= Top && Shot.Height < Top && IsOnLedge(*Ledge, Shot.Angle))
			{
				Shot.Height = Top + 8.f;
				Shot.VelocityY = -Shot.VelocityY * 0.35f;
				Shot.VelocityT *= 0.55f;
				if (Shot.VelocityY < 160.f)
				{
					Shot.VelocityY = 0.f;
					Shot.bResting = true;
				}
				Sfx(TEXT("land"), 0.3f, 0.3f);
			}
		}
		if (Shot.Type == 21 && !Shot.bFromPlayer && Shot.VelocityY < 0.f)
		{
			// jajko rozbija się o platformę
			const float EggTop = FMath::FloorToFloat(PrevHeight / FloorSpacing) * FloorSpacing;
			const FTBLedge* Pan = Ledges.Find(FMath::FloorToInt(PrevHeight / FloorSpacing));
			if (Pan && Shot.Height < EggTop + 6.f && IsOnLedge(*Pan, Shot.Angle))
			{
				Shot.bDead = true;
				SpawnStars(3, Shot.Angle, EggTop + 8.f);
				Sfx(TEXT("splat"), 0.3f, 0.3f);
				continue;
			}
		}
		if (Shot.Type == 12 && Shot.VelocityY < 0.f && Shot.Gravity > 0.f)
		{
			// piłka kozłuje po platformach i toczy się dookoła wieży
			const int32 BallFloor = FMath::FloorToInt((PrevHeight - Shot.Radius) / FloorSpacing + 0.001f);
			const float BallTop = BallFloor * FloorSpacing + Shot.Radius;
			const FTBLedge* Pitch = Ledges.Find(BallFloor);
			if (Pitch && PrevHeight >= BallTop - 0.1f && Shot.Height < BallTop && IsOnLedge(*Pitch, Shot.Angle))
			{
				Shot.Height = BallTop;
				Shot.VelocityY = FMath::Max(-Shot.VelocityY * 0.8f, 300.f);
				Sfx(TEXT("land"), 0.35f, 0.2f);
			}
		}
		if (Shot.bResting)
		{
			const FTBLedge* Under = Ledges.Find(FMath::FloorToInt((Shot.Height - 4.f) / FloorSpacing));
			if (!Under || !IsOnLedge(*Under, Shot.Angle))
			{
				Shot.bResting = false;   // platforma zniknęła - spada dalej
			}
		}
		bForceCrit = false;

		bForceCrit = (Shot.bFromPlayer && Shot.bCharged && HasFlag(TBData::FlagHeavyCrit)) ||
			(Shot.bFromPlayer && HasFlag(TBData::FlagHeadshot) && (2.2f - Shot.Life) * FVector2D(Shot.VelocityT, Shot.VelocityY).Size() > 450.f);
		bHeavyHit = Shot.bFromPlayer && Shot.bCharged;
		if (Shot.bFromPlayer)
		{
			// boss (id -1 = już trafiony tym pociskiem)
			if (Boss.bAlive && !Shot.HitEnemyIds.Contains(-1))
			{
				const FVector2D Offset = OffsetTo(Shot.Angle, Shot.Height, Boss.Angle, BossCenterHeight());
				if (Offset.Size() < BossRadius() + Shot.Radius)
				{
					if (Shot.SplashRadius > 0.f)
					{
						Explode(Shot);
						Shot.bDead = true;
						continue;
					}
					if (Shot.Type == 12)
					{
						ScoreGoal();
					}
					HitSpot = FVector2D(Shot.Angle, Shot.Height);
					bHitSpotSet = true;
					DamageBoss(Shot.Damage, false);
					bHitSpotSet = false;
					if (Shot.bFrost || Shot.Ammo == TBData::AmmoIce)
					{
						Boss.Slow = FMath::Max(Boss.Slow, Shot.bFrost ? 3.f : 0.8f);
					}
					Shot.HitEnemyIds.Add(-1);
					if (--Shot.Pierce <= 0)
					{
						Shot.bDead = true;
						continue;
					}
				}
			}
			for (FTBEnemy& Enemy : Enemies)
			{
				if (Enemy.bDead || Shot.HitEnemyIds.Contains(Enemy.Id))
				{
					continue;
				}
				const FVector2D Offset = OffsetTo(Shot.Angle, Shot.Height, Enemy.Angle, Enemy.Height + EnemyCenterOffset(Enemy));
				if (Offset.Size() < TBData::Enemies[Enemy.Type].Radius * Enemy.SizeScale + Shot.Radius)
				{
					if (Shot.SplashRadius > 0.f)
					{
						Explode(Shot);
						Shot.bDead = true;
						break;
					}
					DamageEnemy(Enemy, Shot.Damage, FMath::Sign(Shot.VelocityT), 260.f * (1.f + Stat(TBData::Knockback) / 100.f));
					Shot.HitEnemyIds.Add(Enemy.Id);
					if (Shot.Ammo > 0)
					{
						ApplyAmmo(Shot, Enemy);
					}
					if (Shot.bFrost && !Enemy.bDead && Enemy.Totem == 0)
					{
						Enemy.StunTime = FMath::Max(Enemy.StunTime, Enemy.bElite ? 0.7f : 1.5f);
						Enemy.bFrozen = true;
						Enemy.WindUp = 0.f;
					}
					if (Shot.Type == 6 && HasFlag(TBData::FlagChain))
					{
						LightningStrike(Enemy.Angle, Enemy.Height + EnemyCenterOffset(Enemy), Shot.Damage * 0.5f);
					}
					if (--Shot.Pierce <= 0)
					{
						Shot.bDead = true;
						break;
					}
				}
			}
		}
		else if (IsAlive())
		{
			const float Dx = AngleDelta(Shot.Angle, PlayerAngle) * WalkR;
			if (FMath::Abs(Dx) < 30.f + Shot.Radius && Shot.Height > PlayerHeight - Shot.Radius && Shot.Height < PlayerHeight + GetPlayerHitHeight() + Shot.Radius)
			{
				if (HolyShieldTime > 0.f && Shot.Type != 10)
				{
					ReflectProjectile(Shot);   // tarcza światła odbija pociski
					continue;
				}
				const int32 Block = TryBlock(Shot.VelocityT >= 0.f ? -1.f : 1.f, nullptr, false);
				if (Shot.Type == 10 && Block != 2)
				{
					ExplodeEnemyBomb(Shot);   // bomba wybucha przy graczu
					Shot.bDead = true;
					continue;
				}
				if (Block == 2)
				{
					ReflectProjectile(Shot);   // idealne parowanie odbija pocisk
					continue;
				}
				if (Block == 0)
				{
					HurtPlayer(Shot.Damage, FMath::Sign(Shot.VelocityT));
				}
				Shot.bDead = true;
			}
		}

		// głaz rozpada się na podłodze areny
		if (!Shot.bDead && Shot.Type == 4 && Boss.bAlive && Shot.Height < Boss.Floor * FloorSpacing && Shot.VelocityY < 0.f)
		{
			Shot.bDead = true;
			SpawnShockwaves(Shot.Angle, Boss.Floor, 310.f, Shot.Damage * 0.6f);
		}

		if (!Shot.bDead && Shot.Life <= 0.f)
		{
			if (Shot.Type == 10 && !Shot.bFromPlayer)
			{
				ExplodeEnemyBomb(Shot);
			}
			else if (Shot.SplashRadius > 0.f)
			{
				Explode(Shot);
			}
			Shot.bDead = true;
		}
	}
	bForceCrit = false;
	bHeavyHit = false;
	HitSpell = -1;
	Projectiles.RemoveAllSwap([](const FTBProjectile& Shot) { return Shot.bDead; });
}

void ATBTowerGame::ReflectProjectile(FTBProjectile& Projectile)
{
	const float Speed = FMath::Max(700.f, static_cast<float>(FVector2D(Projectile.VelocityT, Projectile.VelocityY).Size()) * 1.6f);
	Projectile.bFromPlayer = true;
	if (Projectile.Type == 10)
	{
		Projectile.Type = 8;
		Projectile.SplashRadius = 160.f;
		Projectile.Life = 1.2f;
		Projectile.bResting = false;
	}
	Projectile.VelocityT = AimDirection.X * Speed;
	Projectile.VelocityY = AimDirection.Y * Speed;
	Projectile.Gravity = 0.f;
	Projectile.Damage = FMath::Max(Projectile.Damage * 2.f, 20.f) * DamageMultiplier(true);
	Projectile.Life = 2.f;
	Projectile.Pierce = 2;
	Projectile.HitEnemyIds.Reset();
	Projectile.Spell = -2;
	SpawnStars(5, Projectile.Angle, Projectile.Height);
	Sfx(TEXT("reflect"));
	AddFloatText(Projectile.Angle, Projectile.Height + 30.f, FMath::RoundToInt(Projectile.Damage), 4);
}

void ATBTowerGame::Explode(const FTBProjectile& Shot)
{
	for (FTBEnemy& Enemy : Enemies)
	{
		if (Enemy.bDead)
		{
			continue;
		}
		const FVector2D Offset = OffsetTo(Shot.Angle, Shot.Height, Enemy.Angle, Enemy.Height + EnemyCenterOffset(Enemy));
		const float Distance = Offset.Size();
		if (Distance < Shot.SplashRadius + TBData::Enemies[Enemy.Type].Radius * Enemy.SizeScale)
		{
			const float Falloff = Distance < 50.f ? 1.f : 0.6f;
			DamageEnemy(Enemy, Shot.Damage * Falloff, FMath::Sign(Offset.X == 0.f ? 1.f : Offset.X), Shot.Type == 9 ? 60.f : 380.f);
			if (Shot.Type == 9 && !Enemy.bDead)
			{
				Enemy.StunTime = FMath::Max(Enemy.StunTime, 2.5f);
				Enemy.bFrozen = true;
				Enemy.WindUp = 0.f;
				Enemy.AttackTime = 0.f;
			}
		}
	}
	if (Boss.bAlive && OffsetTo(Shot.Angle, Shot.Height, Boss.Angle, BossCenterHeight()).Size() < Shot.SplashRadius + BossRadius())
	{
		HitSpot = FVector2D(Shot.Angle, Shot.Height);
		bHitSpotSet = true;
		DamageBoss(Shot.Damage, false);
		bHitSpotSet = false;
	}

	FTBParticle Boom;
	Boom.Angle = Shot.Angle;
	Boom.Height = Shot.Height;
	Boom.Radius = GetWalkRadius() + 8.f;
	Boom.MaxLife = Boom.Life = 0.35f;
	Boom.StartSize = Shot.SplashRadius * 0.6f;
	Boom.EndSize = Shot.SplashRadius * 2.4f;
	Boom.Color = Shot.Type == 9 ? FLinearColor(0.5f, 0.85f, 1.f, 1.f) : FLinearColor(1.f, 0.5f, 0.15f, 1.f);
	Boom.Type = 4;
	Particles.Add(Boom);
	if (Shot.Type == 9)
	{
		Sfx(TEXT("freeze"));
	}
	SpawnStars(6, Shot.Angle, Shot.Height);
	ShakeTime = 0.15f;
	ShakeStrength = Shot.bCharged ? 9.f : 4.f;
	Sfx(TEXT("explode"), Shot.bCharged ? 1.f : 0.6f);
}

// ================================================================== sklep, drzewko, bronie

void ATBTowerGame::Interact()
{
	if (OpenMenu == ETBMenu::Scene)
	{
		SceneAdvance();
		return;
	}
	if (OpenMenu == ETBMenu::Haggle)
	{
		HaggleStrike();
		return;
	}
	if (OpenMenu == ETBMenu::Lesson)
	{
		CloseLesson();
		return;
	}
	if (OpenMenu == ETBMenu::Shop || OpenMenu == ETBMenu::Wizard || OpenMenu == ETBMenu::Roulette || OpenMenu == ETBMenu::Inventory ||
		OpenMenu == ETBMenu::Master || OpenMenu == ETBMenu::Classes || OpenMenu == ETBMenu::WeaponShop || OpenMenu == ETBMenu::ArmorShop ||
		OpenMenu == ETBMenu::SpellShop || OpenMenu == ETBMenu::Abilities || OpenMenu == ETBMenu::Villager || OpenMenu == ETBMenu::Wanderer || OpenMenu == ETBMenu::Shelter)
	{
		CloseMenu();
		return;
	}
	if (IsMenuOpen())
	{
		return;
	}
	// jeśli postać ma coś do powiedzenia, najpierw rozmowa, a potem towar
	const int32 TalkId = NearbyNpc == 9 ? 0 : (NearbyNpc == 11 ? 8 : NearbyNpc);
	if (NearbyNpc >= 1 && NearbyNpc <= 7 && HasNewTalk(TalkId) && TryLesson(TBData::LessonTalk))
	{
		return;   // najpierw krótka karta o relacjach, zaraz potem rozmowa
	}
	if (((NearbyNpc >= 1 && NearbyNpc <= 7) || NearbyNpc == 9 || NearbyNpc == 11) && TryStartDialog(TalkId))
	{
		return;
	}
	if ((NearbyNpc >= 1 && NearbyNpc <= 7) || NearbyNpc == 11)
	{
		OpenNpcScreen(TalkId);
	}
	else if (NearbyNpc == 12)
	{
		FreeFoundCompanion();
	}
	else if (NearbyNpc == 13)
	{
		OpenScreen(ETBMenu::Villager);
	}
	else if (NearbyNpc == 8)
	{
		StartPetting();
	}
	else if (NearbyNpc == 9)
	{
		OpenScreen(ETBMenu::Wanderer);
	}
	else if (NearbyNpc == 10)
	{
		EnterRoom();
	}
	else if (NearbyNpc == 14)
	{
		LeaveRoom(false);
	}
}

void ATBTowerGame::SelectWeapon(int32 Slot)
{
	// w rozmowie i przy zagadce klawisze 1-4 wybierają odpowiedź
	if (OpenMenu == ETBMenu::Dialog)
	{
		if (DialogReply >= 0)
		{
			FinishDialog();
		}
		else if (Slot < 3)
		{
			ChooseDialog(Slot);
		}
		return;
	}
	if (OpenMenu == ETBMenu::Scene)
	{
		if (bSceneChoosing && SceneReply < 0 && Slot < 2)
		{
			ChooseScene(Slot);
		}
		return;
	}
	if (OpenMenu == ETBMenu::Villager)
	{
		MarkPrisoner(Slot);
		return;
	}
	if (OpenMenu == ETBMenu::Riddle)
	{
		if (Slot < 4)
		{
			AnswerRiddle(Slot);
		}
		return;
	}
	if (OpenMenu == ETBMenu::Haggle)
	{
		HaggleStrike();
		return;
	}
	if (IsMenuOpen())
	{
		return;
	}
	if (OwnsWeapon(Slot) && Slot != CurrentWeapon)
	{
		CurrentWeapon = Slot;
		AttackCooldown = 0.f;
		bChargingAttack = false;
		AttackCharge = 0.f;
		SpecialTime = 0.f;
		RecomputeStats();
		Sfx(TEXT("ui_click"));
		ShowMessage(FString::Printf(TEXT("Broń: %s"), *GetWeaponName(Slot)));
		NoteOffhand();
	}
}

void ATBTowerGame::CycleWeapon(int32 Step)
{
	for (int32 Offset = 1; Offset < TBData::WeaponCount; ++Offset)
	{
		const int32 Candidate = (CurrentWeapon + Step * Offset + TBData::WeaponCount * 4) % TBData::WeaponCount;
		if (OwnsWeapon(Candidate))
		{
			SelectWeapon(Candidate);
			return;
		}
	}
}

int32 ATBTowerGame::GetItemPrice(int32 Item) const
{
	const int32 Seller = Item >= TBData::VendorItemCount ? 7 : 1;   // im bardziej sprzedawca cię lubi, tym taniej
	return FMath::Max(1, FMath::RoundToInt((TBData::Items[Item].BasePrice + TBData::Items[Item].PriceStep * ItemLevels[Item]) * PriceFactor(Seller)));
}

bool ATBTowerGame::IsItemMaxed(int32 Item) const
{
	return TBData::Items[Item].MaxLevel > 0 && ItemLevels[Item] >= TBData::Items[Item].MaxLevel;
}

bool ATBTowerGame::BuyItem(int32 Item)
{
	if (Item < 0 || Item >= TBData::ItemCount)
	{
		return false;
	}
	if (IsItemMaxed(Item))
	{
		ShowMessage(TEXT("Masz już maksymalny poziom."));
		Sfx(TEXT("error"));
		return false;
	}
	if ((Item == TBData::Grenade && Grenades >= GetMaxGrenades()) || (Item == TBData::IceGrenade && IceGrenades >= GetMaxIceGrenades()))
	{
		ShowMessage(TEXT("Masz już tyle granatów, ile uniesiesz."));
		Sfx(TEXT("error"));
		return false;
	}
	if (Item == TBData::Potion && Potions >= GetMaxPotions())
	{
		ShowMessage(FString::Printf(TEXT("Sakiewka pełna (%d/%d). Wypij miksturę klawiszem Q."), Potions, GetMaxPotions()));
		Sfx(TEXT("error"));
		return false;
	}
	FTBCheckpoint* Camp = Checkpoints.Find(LastCheckpointFloor);
	if (Item == TBData::Potion && Camp && Camp->PotionStock <= 0)
	{
		ShowMessage(TEXT("Mikstury wyprzedane. Bogdan warzy nowe na następny punkt."));
		Sfx(TEXT("error"));
		return false;
	}
	const int32 Price = GetItemPrice(Item);
	if (Gold < Price)
	{
		ShowMessage(TEXT("Za mało złota!"));
		Sfx(TEXT("error"));
		return false;
	}
	Gold -= Price;
	switch (Item)
	{
	case TBData::Potion:
		++Potions;
		if (Camp)
		{
			--Camp->PotionStock;
		}
		break;
	case TBData::Grenade:
		++Grenades;
		break;
	case TBData::IceGrenade:
		++IceGrenades;
		break;
	case TBData::Heart:
		++ItemLevels[TBData::Heart];
		Health = FMath::Min(GetMaxHealth(), Health + 20.f);
		break;
	default:
		++ItemLevels[Item];
		break;
	}
	Sfx(TEXT("buy"));
	ShowMessage(FString::Printf(TEXT("Kupiono: %s"), TBData::Items[Item].Name));
	return true;
}

float ATBTowerGame::GetWorldRealTime() const
{
	return GetWorld()->GetRealTimeSeconds();
}

void ATBTowerGame::ShowMessage(const FString& Text)
{
	Message = Text;
	MessageTime = GetWorld()->GetRealTimeSeconds();  // czas rzeczywisty: działa też przy otwartym menu
}

// ================================================================== kamera

void ATBTowerGame::UpdateCamera(float Dt)
{
	// Wieża obraca się tak, żeby postać stała zawsze dokładnie na środku.
	CameraAngle = PlayerAngle;

	// Kamera spokojnie podąża za postacią w górę i w dół. Nic nie ucieka:
	// presję daje tylko powoli rosnąca mgła.
	float Desired = PlayerHeight + 60.f;
	if (Boss.bAlive)
	{
		Desired = Boss.Floor * FloorSpacing + 230.f;  // cała arena w kadrze
	}
	Desired = FMath::Max(Desired, 330.f);
	CameraHeight += (Desired - CameraHeight) * (1.f - FMath::Exp(-5.f * Dt));

	ShakeTime = FMath::Max(0.f, ShakeTime - Dt);
	if (ShakeTime > 0.f)
	{
		const float Power = ShakeStrength * FMath::Min(1.f, ShakeTime / 0.25f);
		ShakeOffset = FVector2D(Random.FRandRange(-1.f, 1.f), Random.FRandRange(-1.f, 1.f)) * Power;
	}
	else
	{
		ShakeOffset = FVector2D::ZeroVector;
	}
	LandSquash = FMath::Max(0.f, LandSquash - Dt * 1.6f);
}

// ================================================================== mgła i skrzynie

void ATBTowerGame::UpdateMist(float Dt)
{
	// Mgła stoi w miejscu, gdy walczysz, odpoczywasz albo trwa walka z bossem.
	bool bCombat = false;
	for (const FTBEnemy& Enemy : Enemies)
	{
		if (!Enemy.bDead && FMath::Abs(Enemy.Height - PlayerHeight) < 520.f &&
			FMath::Abs(AngleDelta(PlayerAngle, Enemy.Angle)) * GetWalkRadius() < 1000.f)
		{
			bCombat = true;
			break;
		}
	}
	bMistPaused = bCombat || IsResting() || Boss.bAlive || !IsAlive() || bInRoom || PetTime > 0.f;

	if (!bMistPaused)
	{
		const ATBGameMode* GameMode = GetWorld()->GetAuthGameMode<ATBGameMode>();
		const int32 Stage = GameMode ? GameMode->GetStage() : 1;
		MistHeight += MistBaseSpeed * (1.f + 0.12f * (Stage - 1)) * Difficulty().MistSpeed * Dt;
	}
	// mgła nigdy nie zostaje za daleko w tyle
	MistHeight = FMath::Max(MistHeight, PlayerHeight - MistMaxDistance);
	MistHeight = FMath::Max(MistHeight, AbyssFloor * FloorSpacing - 300.f);

	// w mgle traci się zdrowie (bez odrzutu)
	if (IsAlive() && !IsResting() && PlayerHeight + 20.f < MistHeight)
	{
		Health -= MistDamagePerSecond * FMath::Max(0.f, 1.f - Stat(TBData::MistResist) / 100.f) * Dt;
		HurtFlash = FMath::Max(HurtFlash, 0.08f);
		if (Health <= 0.f)
		{
			KillOrRevivePlayer();
		}
	}
}

void ATBTowerGame::UpdateChests()
{
	if (!bGrounded || !IsAlive())
	{
		return;
	}
	for (FTBChest& Chest : Chests)
	{
		if (!Chest.bOpened && Chest.Floor == GroundFloor && FMath::Abs(AngleDelta(PlayerAngle, Chest.Angle)) * GetWalkRadius() < 55.f)
		{
			OpenChest(Chest);
		}
	}
}

void ATBTowerGame::OpenChest(FTBChest& Chest)
{
	Chest.bOpened = true;
	const float Top = Chest.Floor * FloorSpacing;
	SpawnStars(12, Chest.Angle, Top + 50.f);
	Sfx(TEXT("chest"));
	QuestEvent(3, 0, 1);
	if (Chest.bLegendary)
	{
		QteChestFloor = Chest.Floor;
		StartQteKind(TBData::QteLock);   // legendarna skrzynia ma porządny zamek
		return;
	}

	if (Chest.bBossReward)
	{
		const int32 Reward = FMath::RoundToInt(80.f * GoldScale(Chest.Floor));
		Gold += Reward;
		AddFloatText(Chest.Angle, Top + 120.f, Reward, 1);
		SpawnCoins(14, Chest.Angle, Top + 50.f);
		FuryTime = 20.f;
		GrantLoot(Chest.Floor, true);
		return;
	}

	// zwykła skrzynia: często przedmiot do ekwipunku, czasem legendarny
	if (Random.FRand() < 0.55f)
	{
		GrantLoot(Chest.Floor, false);
		return;
	}
	const float Roll = Random.FRand();
	if (Roll < 0.55f)
	{
		const int32 Reward = FMath::RoundToInt(Random.FRandRange(20.f, 45.f) * GoldScale(Chest.Floor) * (1.f + Stat(TBData::GoldFind) / 100.f));
		Gold += Reward;
		AddFloatText(Chest.Angle, Top + 110.f, Reward, 1);
		SpawnCoins(8, Chest.Angle, Top + 50.f);
		ShowMessage(TEXT("Skrzynia: złoto!"));
	}
	else if (Roll < 0.8f)
	{
		if (Potions < GetMaxPotions())
		{
			++Potions;
			ShowMessage(TEXT("Skrzynia: mikstura do sakiewki! (Q - wypij)"));
		}
		else
		{
			const float Healed = FMath::Min(40.f, GetMaxHealth() - Health);
			Health += Healed;
			AddFloatText(PlayerAngle, PlayerHeight + 170.f, FMath::RoundToInt(Healed), 3);
			ShowMessage(TEXT("Skrzynia: mikstura leczenia!"));
		}
	}
	else
	{
		FuryTime = 15.f;
		ShowMessage(TEXT("Skrzynia: FURIA! +50% obrażeń na 15 s"));
		Speak(TEXT("FURIA!"));
	}
}

// ================================================================== boss

float ATBTowerGame::BossCenterHeight() const
{
	return Boss.Height + BossDefOf(Boss.Type).CenterOffset;
}

float ATBTowerGame::BossRadius() const
{
	return BossDefOf(Boss.Type).Radius;
}

void ATBTowerGame::SetBossState(uint8 State, uint8 Attack)
{
	Boss.State = State;
	Boss.Attack = Attack;
}

void ATBTowerGame::StartBoss(int32 Floor)
{
	bFinisherUsed = false;
	if (OpenMenu == ETBMenu::Scene)
	{
		return;   // rozmowa jeszcze trwa
	}
	const bool bFinal = bStory && !bStoryDone && Floor == TBData::StoryFinalFloor;
	if (bFinal && FinalSide < 0)
	{
		OpenScene(TBData::SceneFinale);   // najpierw wybór strony
		return;
	}
	const int32 Index = Floor / TBData::BossEvery - 1;
	uint8 Type = static_cast<uint8>(Random.RandRange(0, TBData::RandomBossCount - 1));
	if (Type == LastBossType)
	{
		Type = static_cast<uint8>((Type + 1 + Random.RandRange(0, TBData::RandomBossCount - 2)) % TBData::RandomBossCount);   // nigdy dwa razy ten sam z rzędu
	}
	if (Index % 3 == 2)
	{
		Type = static_cast<uint8>(TBData::Dragon + (Index / 3) % 4);   // co trzeci poziom czeka wielki boss
	}
	if (bStory && Floor < TBData::StoryFinalFloor)
	{
		Type = TBData::StoryLevels[FMath::Clamp(Index, 0, TBData::StoryLevelCount - 1)].Boss;
	}
	if (bFinal)
	{
		Type = FinalSide == 0 ? TBData::BeastWarlock : TBData::FrostKnight;
		AllyType = FinalSide;
		AllyAngle = FMath::UnwindRadians(PlayerAngle - (bFacingRight ? 1.f : -1.f) * 260.f / GetWalkRadius());
		AllyTimer = 3.5f;
	}
	if (!bFinal)
	{
		if (PendingBossType >= 0)
		{
			Type = static_cast<uint8>(PendingBossType);   // rozmowa skończona, czas na walkę
			PendingBossType = -1;
		}
		else
		{
			const int32 Talk = PickBossScene(Floor, Type);
			if (Talk >= 0)
			{
				PendingBossType = Type;
				PendingBossFloor = Floor;
				BossTaunt = -1;
				PlayerSpeed = 0.f;
				OpenScene(TBData::SceneBossFirst + Talk);
				return;
			}
		}
	}
	LastBossType = Type;
	RiddlesSolved = 0;
	CurrentRiddle = -1;
	RiddleCooldown = 1.5f;
	const TBData::FBossDef& Def = BossDefOf(Type);

	MistHeight = FMath::Min(MistHeight, Floor * FloorSpacing - 500.f);   // na arenie zabija boss, nie mgła
	Boss = FTBBoss();
	Boss.Type = Type;
	Boss.Floor = Floor;
	Boss.Angle = FMath::UnwindRadians(PlayerAngle + (bFacingRight ? 1.f : -1.f) * 700.f / GetWalkRadius());
	Boss.Height = Floor * FloorSpacing + (Type == TBData::StormWitch ? 260.f : (Type == TBData::Dragon ? 170.f : 0.f));
	Boss.MaxHealth = Boss.Health = Def.Health * BossHealthScale(Floor);
	Boss.Damage = Def.ContactDamage * EnemyDamageScale(Floor);
	Boss.Charges = Type == TBData::StormWitch ? 3 : 0;
	Pillars.Reset();
	if (Type == TBData::RatKing || Type == TBData::Bulldozer || Type == TBData::Cow)
	{
		for (int32 PillarIndex = 0; PillarIndex < 4; ++PillarIndex)
		{
			FTBPillar Pillar;
			Pillar.Angle = FMath::UnwindRadians(PlayerAngle + PI * 0.25f + PI * 0.5f * PillarIndex);
			Pillars.Add(Pillar);
		}
	}
	Boss.MaxHealth = Boss.Health = Boss.Health * Difficulty().EnemyHealth;
	if (BossTaunt == 0)
	{
		Boss.Health *= 0.9f;    // trafna odpowiedź przed walką zabolała
	}
	BossTaunt = -1;
	Boss.StateTime = 2.6f;      // chwila na przygotowanie
	Boss.bAlive = true;
	if (Type == TBData::BeastWarlock)
	{
		SpawnTotems(1, 3, Boss.MaxHealth * 0.035f);
	}
	Goals = 0;
	Sfx(Type == TBData::Footballer ? TEXT("whistle") : TEXT("boss_roar"));
	BossName = Def.Name;
	BossStartTime = GameTime;
	static const TCHAR* BossLines[TBData::BossCount] = { TEXT("SER ALBO ŻYCIE!"), TEXT("JA. KAMIEŃ. TY. NIE."), TEXT("Zamienię cię w ropuchę! Ładną!"), TEXT("Zgadnij albo zgiń. Ha, rym nie wyszedł."),
		TEXT("Jestem w formie życia!"), TEXT("Zachowaj zimną krew. Ja zachowałem."), TEXT("Twoja dusza pachnie kanapką!"),
		TEXT("Miałem jeść tylko warzywa..."), TEXT("PROSZĘ ODSUNĄĆ SIĘ OD ŚCIANY!"), TEXT("Spóźniłeś się. O całe życie."), TEXT("MUUUUUUUU!") };
	MobSpeech = BossLines[FMath::Clamp(static_cast<int32>(Type), 0, TBData::BossCount - 1)];
	MobSpeechTime = GameTime;
	MobSpeechId = -1;
	Quip(TBQuip::Boss);
	ShakeTime = 0.6f;
	ShakeStrength = 10.f;
	ClearEnemyShots();
}

void ATBTowerGame::SpawnShockwaves(float Angle, int32 Floor, float Speed, float Damage)
{
	for (int32 Side = -1; Side <= 1; Side += 2)
	{
		FTBShockwave Wave;
		Wave.Angle = Angle;
		Wave.Floor = Floor;
		Wave.Direction = static_cast<float>(Side);
		Wave.Speed = Speed;
		Wave.Life = 2.2f;
		Wave.Damage = Damage;
		Shockwaves.Add(Wave);
	}
	ShakeTime = FMath::Max(ShakeTime, 0.3f);
	ShakeStrength = FMath::Max(ShakeStrength, 9.f);
	Sfx(TEXT("boss_slam"));
}

void ATBTowerGame::UpdateBoss(float Dt)
{
	if (!Boss.bAlive)
	{
		return;
	}
	// Bossowie działają wolniej niż reszta świata (BossTimeScale), żeby była szansa reagować.
	UpdateBossRules(Dt);
	if (!Boss.bAlive)
	{
		return;
	}
	Dt *= BossTimeScale * (Boss.Slow > 0.f ? 0.6f : 1.f);
	const float WalkR = GetWalkRadius();
	const float FloorTop = Boss.Floor * FloorSpacing;
	const bool bPhaseTwo = Boss.Health < Boss.MaxHealth * 0.5f;
	const float Pace = bPhaseTwo ? 1.15f : 1.f;
	const FVector2D ToPlayer = OffsetTo(Boss.Angle, BossCenterHeight(), PlayerAngle, PlayerHeight + 80.f);
	const float TowardPlayer = ToPlayer.X >= 0.f ? 1.f : -1.f;

	Boss.HitFlash = FMath::Max(0.f, Boss.HitFlash - Dt);
	Boss.StateTime -= Dt;

	// odsłonięty boss tylko leży i zbiera
	switch (Boss.Exposed > 0.f ? 255 : static_cast<int32>(Boss.Type))
	{
	case 255:
		break;
	case TBData::Dragon:
		UpdateDragon(Dt, ToPlayer, TowardPlayer, bPhaseTwo, Pace);
		break;
	case TBData::Bulldozer:
		UpdateBulldozer(Dt, ToPlayer, TowardPlayer, bPhaseTwo, Pace);
		break;
	case TBData::Clockmaster:
		UpdateClockmaster(Dt, ToPlayer, TowardPlayer, bPhaseTwo, Pace);
		break;
	case TBData::Cow:
		UpdateCow(Dt, ToPlayer, TowardPlayer, bPhaseTwo, Pace);
		break;
	case TBData::FrostKnight:
		UpdateFrostKnight(Dt, TowardPlayer, bPhaseTwo, Pace);
		break;
	case TBData::BeastWarlock:
		UpdateWarlock(Dt, ToPlayer, TowardPlayer, bPhaseTwo, Pace);
		break;
	case TBData::Footballer:
		UpdateFootballer(Dt, ToPlayer, TowardPlayer, bPhaseTwo, Pace);
		break;
	case TBData::Sphinx:
	{
		// sfinks zadaje zagadki, gdy podejdziesz, a między nimi sypie piaskiem spod nóg
		Boss.bFacingRight = ToPlayer.X > 0.f;
		if (Boss.StateTime <= 0.f)
		{
			Boss.StateTime = bPhaseTwo ? 2.f : 2.8f;
			for (int32 Index = -2; Index <= 2; ++Index)
			{
				AddHazard(PlayerAngle + (Index * 160.f + Random.FRandRange(-40.f, 40.f)) / WalkR, 0.9f + FMath::Abs(Index) * 0.14f, Boss.Damage, 1);
			}
		}
		RiddleCooldown = FMath::Max(0.f, RiddleCooldown - Dt);
		if (RiddleCooldown <= 0.f && !IsMenuOpen() && IsAlive() && FMath::Abs(ToPlayer.X) < 420.f && FMath::Abs(ToPlayer.Y) < 300.f)
		{
			int32 Pick = Random.RandRange(0, TBData::RiddleCount - 1);
			for (int32 Try = 0; Try < TBData::RiddleCount && (UsedRiddles & (1u << Pick)); ++Try)
			{
				Pick = (Pick + 1) % TBData::RiddleCount;
			}
			if (UsedRiddles == (1u << TBData::RiddleCount) - 1)
			{
				UsedRiddles = 0;
			}
			UsedRiddles |= 1u << Pick;
			CurrentRiddle = Pick;
			OpenScreen(ETBMenu::Riddle);
		}
		break;
	}
	case TBData::RatKing:
	{
		if (Boss.State == 0 || Boss.State == 3)
		{
			// odwraca się z opóźnieniem: przeskocz go i masz plecy
			Boss.Turn = Boss.bFacingRight != (ToPlayer.X > 0.f) ? Boss.Turn + Dt : 0.f;
			if (Boss.Turn > (bPhaseTwo ? 0.55f : 0.8f))
			{
				Boss.bFacingRight = !Boss.bFacingRight;
				Boss.Turn = 0.f;
			}
		}
		if (Boss.State == 0)  // podchodzi
		{
			Boss.Angle = FMath::UnwindRadians(Boss.Angle + (Boss.bFacingRight ? 1.f : -1.f) * 120.f * Pace / WalkR * Dt);
			if (Boss.StateTime <= 0.f)
			{
				++Boss.AttackCounter;
				const uint8 Next = Boss.AttackCounter % 3 == 0 ? 2 : (Boss.AttackCounter % 2 == 0 ? 1 : 0);
				SetBossState(1, Next);
				Boss.StateTime = 0.7f / Pace;
			}
		}
		else if (Boss.State == 1 && Boss.StateTime <= 0.f)  // koniec zapowiedzi
		{
			if (Boss.Attack == 0)  // szarża
			{
				Boss.Direction = TowardPlayer;
				Boss.bFacingRight = Boss.Direction > 0.f;
				SetBossState(2, 0);
				Boss.StateTime = 1.5f;
			}
			else if (Boss.Attack == 1)  // skok i fala uderzeniowa
			{
				Boss.VelocityY = 1150.f;
				SetBossState(2, 1);
				Boss.StateTime = 3.f;
			}
			else  // wzywa szczury
			{
				for (int32 Side = -1; Side <= 1; Side += 2)
				{
					FTBEnemy Rat;
					Rat.Id = NextEnemyId++;
					Rat.Type = TBData::Biter;
					Rat.HomeFloor = Boss.Floor;
					Rat.Angle = FMath::UnwindRadians(Boss.Angle + Side * 160.f / WalkR);
					Rat.Height = FloorTop;
					Rat.HomeAngle = Rat.Angle;
					Rat.HomeHeight = Rat.Height;
					Rat.MaxHealth = Rat.Health = TBData::Enemies[TBData::Biter].Health * EnemyHealthScale(Boss.Floor);
					Rat.Damage = TBData::Enemies[TBData::Biter].ContactDamage * EnemyDamageScale(Boss.Floor);
					Rat.Direction = static_cast<float>(Side);
					PendingEnemies.Add(Rat);
				}
				SpawnStars(10, Boss.Angle, BossCenterHeight());
				SetBossState(3, 2);
				Boss.StateTime = 0.8f;
			}
		}
		else if (Boss.State == 2)
		{
			if (Boss.Attack == 0)
			{
				Boss.Angle = FMath::UnwindRadians(Boss.Angle + Boss.Direction * 760.f * Pace / WalkR * Dt);
				if (HitPillar(Boss.Angle + Boss.Direction * 70.f / WalkR, 70.f))
				{
					ExposeBoss(5.f, TEXT("ŁEB W FILAR!"));
				}
				else if (Boss.StateTime <= 0.f)
				{
					SetBossState(3, 0);   // zmęczony po szarży
					Boss.StateTime = 1.1f;
				}
			}
			else
			{
				Boss.VelocityY -= 3200.f * Dt;
				Boss.Height += Boss.VelocityY * Dt;
				Boss.Angle = FMath::UnwindRadians(Boss.Angle + TowardPlayer * 220.f / WalkR * Dt);
				if (Boss.Height <= FloorTop && Boss.VelocityY < 0.f)
				{
					Boss.Height = FloorTop;
					Boss.VelocityY = 0.f;
					SpawnShockwaves(Boss.Angle, Boss.Floor, 430.f * Pace, Boss.Damage * 0.8f);
					SetBossState(3, 1);
					Boss.StateTime = 0.9f;
				}
			}
		}
		else if (Boss.State == 3 && Boss.StateTime <= 0.f)
		{
			SetBossState(0);
			Boss.StateTime = 1.6f / Pace;
		}
		break;
	}
	case TBData::StoneGolem:
	{
		Boss.bFacingRight = ToPlayer.X > 0.f;
		if (Boss.State == 0 && FMath::Abs(static_cast<float>(ToPlayer.X)) < 150.f && PlayerHeight < FloorTop + 60.f)
		{
			Boss.StateTime -= Dt * 1.5f;   // depczesz mu po stopach: szybciej tupnie
		}
		if (Boss.State == 0)
		{
			Boss.Angle = FMath::UnwindRadians(Boss.Angle + TowardPlayer * 55.f * Pace / WalkR * Dt);
			if (Boss.StateTime <= 0.f)
			{
				++Boss.AttackCounter;
				SetBossState(1, Boss.AttackCounter % 2 == 0 ? 1 : 0);
				Boss.StateTime = 0.9f / Pace;
			}
		}
		else if (Boss.State == 1 && Boss.StateTime <= 0.f)
		{
			if (Boss.Attack == 0)  // rzut głazem (jeden albo dwa w drugiej fazie)
			{
				const int32 Count = bPhaseTwo ? 2 : 1;
				for (int32 Index = 0; Index < Count; ++Index)
				{
					const float Flight = 1.1f + Index * 0.35f;
					const float HandHeight = Boss.Height + 270.f;
					const FVector2D Target = OffsetTo(Boss.Angle, HandHeight, PlayerAngle, PlayerHeight + 40.f);
					FTBProjectile Rock;
					Rock.Angle = Boss.Angle;
					Rock.Height = HandHeight;
					Rock.Gravity = 1500.f;
					Rock.VelocityT = Target.X / Flight;
					Rock.VelocityY = (Target.Y + 0.5f * Rock.Gravity * Flight * Flight) / Flight;
					Rock.Damage = Boss.Damage * 1.1f;
					Rock.Radius = 34.f;
					Rock.Life = 4.f;
					Rock.Type = 4;
					Rock.bFromPlayer = false;
					Projectiles.Add(Rock);
				}
				SetBossState(3, 0);
				Boss.StateTime = 0.7f;
			}
			else  // uderzenie w ziemię: fale, potem golem jest ogłuszony
			{
				SpawnShockwaves(Boss.Angle, Boss.Floor, 370.f * Pace, Boss.Damage);
				ShakeTime = 0.5f;
				ShakeStrength = 14.f;
				SetBossState(3, 1);
				Boss.StateTime = 2.2f;
			}
		}
		else if (Boss.State == 3 && Boss.StateTime <= 0.f)
		{
			SetBossState(0);
			Boss.StateTime = 1.4f / Pace;
		}
		break;
	}
	default:  // Wiedźma Burzy: lata nad areną
	{
		Boss.bFacingRight = ToPlayer.X > 0.f;
		const float TargetAngle = PlayerAngle + 300.f / WalkR * FMath::Sin(GameTime * 0.8f);
		Boss.Angle = FMath::UnwindRadians(Boss.Angle + AngleDelta(Boss.Angle, TargetAngle) * FMath::Min(1.f, 1.4f * Dt));
		Boss.Height = FloorTop + 260.f + FMath::Sin(GameTime * 1.6f) * 40.f;

		if (Boss.State == 0 && Boss.StateTime <= 0.f)
		{
			++Boss.AttackCounter;
			const uint8 Next = Boss.AttackCounter % 3 == 0 ? 2 : (Boss.AttackCounter % 2 == 0 ? 1 : 0);
			SetBossState(1, Next);
			Boss.StateTime = 0.6f;
		}
		else if (Boss.State == 1 && Boss.StateTime <= 0.f)
		{
			if (Boss.Attack == 0)  // pioruny w zaznaczone miejsca
			{
				const int32 Count = bPhaseTwo ? 5 : 3;
				for (int32 Index = 0; Index < Count; ++Index)
				{
					FTBHazard Strike;
					Strike.Angle = FMath::UnwindRadians(PlayerAngle + (Index - Count / 2) * 150.f / WalkR);
					Strike.Floor = Boss.Floor;
					Strike.Timer = 1.5f + Index * 0.1f;
					Strike.Damage = Boss.Damage * 1.6f;
					Hazards.Add(Strike);
				}
			}
			else if (Boss.Attack == 1)  // naprowadzane kule (można je odbić ciosem)
			{
				const int32 Count = bPhaseTwo ? 5 : 3;
				for (int32 Index = 0; Index < Count; ++Index)
				{
					const float Spread = (Index - (Count - 1) * 0.5f) * 0.5f;
					const FVector2D Dir = ToPlayer.GetSafeNormal();
					FTBProjectile Orb;
					Orb.Angle = Boss.Angle;
					Orb.Height = BossCenterHeight();
					Orb.VelocityT = (Dir.X * FMath::Cos(Spread) - Dir.Y * FMath::Sin(Spread)) * 200.f;
					Orb.VelocityY = (Dir.X * FMath::Sin(Spread) + Dir.Y * FMath::Cos(Spread)) * 200.f;
					Orb.Damage = Boss.Damage;
					Orb.Radius = 18.f;
					Orb.Life = 6.f;
					Orb.Type = 5;
					Orb.bFromPlayer = false;
					Projectiles.Add(Orb);
				}
			}
			else  // teleport
			{
				SpawnStars(12, Boss.Angle, BossCenterHeight());
				Boss.Angle = FMath::UnwindRadians(PlayerAngle + (Random.FRand() < 0.5f ? -1.f : 1.f) * 650.f / WalkR);
				SpawnStars(12, Boss.Angle, BossCenterHeight());
			}
			SetBossState(3, Boss.Attack);
			Boss.StateTime = 0.9f;
		}
		else if (Boss.State == 3 && Boss.StateTime <= 0.f)
		{
			SetBossState(0);
			Boss.StateTime = 1.9f / Pace;
		}
		break;
	}
	}

	// zderzenie z ciałem bossa (szczur i golem)
	if (Boss.Type != TBData::StormWitch && Boss.Type != TBData::Sphinx && Boss.Exposed <= 0.f && IsAlive() && InvulnerableTime <= 0.f)
	{
		const float Dx = AngleDelta(Boss.Angle, PlayerAngle) * WalkR;
		const float R = BossRadius();
		const float CenterY = BossCenterHeight();
		if (FMath::Abs(Dx) < R * 0.75f + 26.f && CenterY + R > PlayerHeight && CenterY - R < PlayerHeight + PlayerHeightPx)
		{
			const bool bCharging = (Boss.Type == TBData::RatKing && Boss.State == 2 && Boss.Attack == 0) || ((Boss.Type == TBData::Footballer || Boss.Type == TBData::FrostKnight || Boss.Type == TBData::BeastWarlock || Boss.Type >= TBData::Dragon) && Boss.State == 2);
			const int32 Block = TryBlock(Dx >= 0.f ? -1.f : 1.f, nullptr, true);
			if (Block != 2)
			{
				HurtPlayer(Boss.Damage * (bCharging ? 1.3f : 1.f) * (Block == 1 ? 0.4f : 1.f), Dx >= 0.f ? 1.f : -1.f);
			}
		}
	}
}

void ATBTowerGame::ClearEnemyShots()
{
	// tylko oznaczamy: bossa mógł dobić pocisk, a wtedy jesteśmy w środku pętli po tej liście
	for (FTBProjectile& Shot : Projectiles)
	{
		Shot.bDead = Shot.bDead || !Shot.bFromPlayer;
	}
}

void ATBTowerGame::DefeatBoss()
{
	const TBData::FBossDef& Def = BossDefOf(Boss.Type);
	Boss.bAlive = false;
	Boss.Health = 0.f;
	BossVictoryTime = GameTime;
	SlowMotionTime = 1.2f;
	ShakeTime = 0.6f;
	ShakeStrength = 12.f;

	const int32 Reward = FMath::RoundToInt(Def.Gold * GoldScale(Boss.Floor) * (1.f + Stat(TBData::GoldFind) / 100.f));
	Gold += Reward;
	AddFloatText(Boss.Angle, BossCenterHeight() + 140.f, Reward, 1);
	Sfx(TEXT("roulette_win"));
	AddXp(FMath::RoundToInt((TBData::IsGreatBoss(Boss.Type) ? 420.f : 260.f) * XpScale(Boss.Floor)) + 40 * (Boss.Floor / TBData::BossEvery));
	++BossesBeaten;
	Pillars.Reset();
	SpawnCoins(20, Boss.Angle, BossCenterHeight());
	SpawnStars(30, Boss.Angle, BossCenterHeight());
	Shockwaves.Reset();
	Hazards.Reset();
	ClearEnemyShots();
	for (FTBEnemy& Enemy : Enemies)
	{
		if (!Enemy.bDead && Enemy.HomeFloor == Boss.Floor)
		{
			KillEnemy(Enemy);
		}
	}

	// skrzynia z nagrodą w miejscu, gdzie padł boss
	FTBChest Chest;
	Chest.Floor = Boss.Floor;
	Chest.Angle = Boss.Angle;
	Chest.bBossReward = true;
	Chests.Add(Chest);

	if (FTBCheckpoint* Checkpoint = Checkpoints.Find(Boss.Floor))
	{
		Checkpoint->bBossDefeated = true;
		const bool bGreat = TBData::IsGreatBoss(Boss.Type);
		SkillPoints += bGreat ? 3 : 2;  // bonus za bossa
		AbilityPoints += bGreat ? 2 : 1;
		DropForge(bGreat ? 10 : 6, 1.f);
		if (!Checkpoint->bReached && bGrounded && GroundFloor == Boss.Floor)
		{
			ReachCheckpoint(*Checkpoint);
		}
	}
	ShowMessage(FString::Printf(TEXT("Pokonano: %s!  +%d pkt drzewka (T), +%d pkt mocy (J), ruda i runa"), Def.Name, TBData::IsGreatBoss(Boss.Type) ? 3 : 2, TBData::IsGreatBoss(Boss.Type) ? 2 : 1));
	CheerTime = 2.2f;
	Quip(TBQuip::Victory);
	if (bStory && !bStoryDone && (Boss.Type == TBData::FrostKnight || Boss.Type == TBData::BeastWarlock))
	{
		bStoryDone = true;
		QueueScene(FinalSide == 0 ? (Glory >= 0 ? TBData::EndingHero : TBData::EndingRedemption) : (Glory < 0 ? TBData::EndingDark : TBData::EndingTraitor), 3.f);
	}
}

void ATBTowerGame::UpdateShockwaves(float Dt)
{
	const float WalkR = GetWalkRadius();
	for (FTBShockwave& Wave : Shockwaves)
	{
		Wave.Life -= Dt;
		Wave.Angle = FMath::UnwindRadians(Wave.Angle + Wave.Direction * Wave.Speed / WalkR * Dt);
		const float Top = Wave.Floor * FloorSpacing;
		if (!Wave.bHit && IsAlive() && FMath::Abs(AngleDelta(Wave.Angle, PlayerAngle)) * WalkR < 46.f && PlayerHeight < Top + 34.f &&
			PlayerHeight > Top - 60.f)
		{
			HurtPlayer(Wave.Damage, Wave.Direction);
			Wave.bHit = true;
		}
	}
	Shockwaves.RemoveAllSwap([](const FTBShockwave& Wave) { return Wave.Life <= 0.f; });
}

void ATBTowerGame::UpdateHazards(float Dt)
{
	const float WalkR = GetWalkRadius();
	for (FTBHazard& Strike : Hazards)
	{
		if (!Strike.bStruck)
		{
			Strike.Timer -= Dt;
			if (Strike.Timer <= 0.f)
			{
				Strike.bStruck = true;
				Strike.StrikeTime = 0.3f;
				Sfx(Strike.Style == 1 ? TEXT("freeze") : (Strike.Style == 2 ? TEXT("blood") : TEXT("thunder")), Strike.Style == 0 ? 0.8f : 0.5f, 0.1f);
				ShakeTime = FMath::Max(ShakeTime, 0.15f);
				ShakeStrength = FMath::Max(ShakeStrength, 6.f);
				const float Top = Strike.Floor * FloorSpacing;
				if (IsAlive() && FMath::Abs(AngleDelta(Strike.Angle, PlayerAngle)) * WalkR < (Strike.Style == 0 ? 75.f : 62.f) && PlayerHeight < Top + (Strike.Style == 1 ? 120.f : 260.f))
				{
					HurtPlayer(Strike.Damage, AngleDelta(Strike.Angle, PlayerAngle) >= 0.f ? 1.f : -1.f);
				}
			}
		}
		else
		{
			Strike.StrikeTime -= Dt;
		}
	}
	Hazards.RemoveAllSwap([](const FTBHazard& Strike) { return Strike.bStruck && Strike.StrikeTime <= 0.f; });
}

// ================================================================== efekty

void ATBTowerGame::SpawnDust(int32 Count, float Strength)
{
	for (int32 Index = 0; Index < Count; ++Index)
	{
		FTBParticle Dust;
		Dust.Angle = PlayerAngle;
		Dust.Height = PlayerHeight + Random.FRandRange(0.f, 8.f);
		Dust.Radius = GetWalkRadius() + Random.FRandRange(-20.f, 20.f);
		const float Side = (Index % 2 == 0) ? 1.f : -1.f;
		Dust.AngularVelocity = Side * Random.FRandRange(60.f, 220.f) * Strength / GetWalkRadius();
		Dust.VerticalVelocity = Random.FRandRange(20.f, 90.f) * Strength;
		Dust.MaxLife = Dust.Life = Random.FRandRange(0.35f, 0.6f);
		Dust.StartSize = Random.FRandRange(18.f, 28.f);
		Dust.EndSize = Dust.StartSize * 2.4f;
		Dust.Color = FLinearColor(0.85f, 0.78f, 0.68f, 0.7f);
		Dust.Type = 0;
		Particles.Add(Dust);
	}
}

void ATBTowerGame::SpawnImpact(float Angle, float Height, float Size, float Degrees, const FLinearColor& Color, bool bBig)
{
	FTBParticle Star;
	Star.Angle = FMath::UnwindRadians(Angle + Random.FRandRange(-10.f, 10.f) / GetWalkRadius());
	Star.Height = Height + Random.FRandRange(-12.f, 12.f);
	Star.Radius = GetWalkRadius() + 12.f;
	Star.MaxLife = Star.Life = bBig ? 0.3f : 0.2f;
	Star.StartSize = Star.EndSize = Size;
	Star.Rotation = Degrees;
	Star.Color = Color;
	Star.Sprite = bBig ? 1 : 0;
	Star.Type = 11;
	Particles.Add(Star);
}

void ATBTowerGame::SpawnShards(float Angle, float Height, uint8 Kind, int32 Count, float Push)
{
	// kolory potworów, żeby rozpadały się na własne piksele
	static const uint8 Tones[TBData::EnemyTypeCount][3] = { { 214, 90, 70 }, { 110, 170, 80 }, { 130, 90, 170 }, { 90, 220, 110 }, { 150, 160, 190 }, { 230, 130, 60 }, { 180, 210, 250 }, { 90, 70, 120 }, { 230, 224, 200 }, { 220, 70, 70 }, { 170, 110, 60 },
		{ 70, 150, 130 }, { 150, 110, 80 }, { 110, 90, 130 }, { 245, 140, 40 }, { 100, 190, 80 }, { 170, 180, 205 }, { 140, 146, 170 } };
	const uint8* Tone = Tones[FMath::Min<int32>(Kind, TBData::EnemyTypeCount - 1)];
	for (int32 Index = 0; Index < Count; ++Index)
	{
		FTBParticle Bit;
		Bit.Angle = FMath::UnwindRadians(Angle + Random.FRandRange(-26.f, 26.f) / GetWalkRadius());
		Bit.Height = Height + Random.FRandRange(-30.f, 34.f);
		Bit.Radius = GetWalkRadius() + 9.f;
		Bit.AngularVelocity = (Push * Random.FRandRange(60.f, 460.f) + Random.FRandRange(-170.f, 170.f)) / GetWalkRadius();
		Bit.VerticalVelocity = Random.FRandRange(60.f, 560.f);
		Bit.Gravity = 1500.f;
		Bit.MaxLife = Bit.Life = Random.FRandRange(0.35f, 0.8f);
		Bit.StartSize = Bit.EndSize = Random.FRandRange(8.f, 18.f);
		Bit.Spin = Random.FRandRange(-500.f, 500.f);
		const float Dark = Random.FRandRange(0.45f, 1.15f);
		Bit.Color = FLinearColor(FMath::Pow(Tone[0] / 255.f, 2.2f) * Dark, FMath::Pow(Tone[1] / 255.f, 2.2f) * Dark, FMath::Pow(Tone[2] / 255.f, 2.2f) * Dark, 1.f);
		Bit.Type = 12;
		Particles.Add(Bit);
	}
}

void ATBTowerGame::SpawnStars(int32 Count, float Angle, float Height)
{
	for (int32 Index = 0; Index < Count; ++Index)
	{
		FTBParticle Star;
		Star.Angle = Angle;
		Star.Height = Height;
		Star.Radius = GetWalkRadius() + 10.f;
		const float Direction = Random.FRandRange(0.f, 2.f * PI);
		const float Power = Random.FRandRange(200.f, 520.f);
		Star.AngularVelocity = FMath::Cos(Direction) * Power / GetWalkRadius();
		Star.VerticalVelocity = FMath::Sin(Direction) * Power;
		Star.Gravity = 900.f;
		Star.MaxLife = Star.Life = Random.FRandRange(0.5f, 0.9f);
		Star.StartSize = Random.FRandRange(26.f, 40.f);
		Star.EndSize = 4.f;
		Star.Color = Random.FRand() < 0.5f ? FLinearColor(1.f, 0.85f, 0.3f, 1.f) : FLinearColor(1.f, 0.55f, 0.2f, 1.f);
		Star.Type = 1;
		Particles.Add(Star);
	}
}

void ATBTowerGame::SpawnCoins(int32 Count, float Angle, float Height)
{
	for (int32 Index = 0; Index < Count; ++Index)
	{
		FTBParticle Coin;
		Coin.Angle = Angle;
		Coin.Height = Height;
		Coin.Radius = GetWalkRadius() + 12.f;
		Coin.AngularVelocity = Random.FRandRange(-260.f, 260.f) / GetWalkRadius();
		Coin.VerticalVelocity = Random.FRandRange(350.f, 650.f);
		Coin.Gravity = 1600.f;
		Coin.MaxLife = Coin.Life = Random.FRandRange(0.7f, 1.0f);
		Coin.StartSize = 30.f;
		Coin.EndSize = 26.f;
		Coin.Rotation = Random.FRandRange(0.f, 10.f);
		Coin.Type = 2;
		Particles.Add(Coin);
	}
}

void ATBTowerGame::AddFloatText(float Angle, float Height, int32 Value, uint8 Kind)
{
	FTBFloatText Text;
	Text.Angle = Angle;
	Text.Height = Height;
	Text.Value = Value;
	Text.Kind = Kind;
	Text.Life = 0.9f;
	FloatTexts.Add(Text);
}

void ATBTowerGame::UpdateParticles(float Dt)
{
	for (FTBParticle& P : Particles)
	{
		P.Life -= Dt;
		if (P.bAttached)
		{
			P.Angle = PlayerAngle;
			P.Height = PlayerHeight + P.AttachHeight;
		}
		P.Angle = FMath::UnwindRadians(P.Angle + P.AngularVelocity * Dt);
		P.Height += P.VerticalVelocity * Dt;
		P.VerticalVelocity -= P.Gravity * Dt;
		P.AngularVelocity *= FMath::Exp((P.Type == 6 ? -0.5f : -3.f) * Dt);
		P.Rotation += P.Spin * Dt;
	}
	Particles.RemoveAllSwap([](const FTBParticle& P) { return P.Life <= 0.f; });

	for (FTBFloatText& Text : FloatTexts)
	{
		Text.Life -= Dt;
		Text.Height += 70.f * Dt;
	}
	FloatTexts.RemoveAllSwap([](const FTBFloatText& Text) { return Text.Life <= 0.f; });
}
