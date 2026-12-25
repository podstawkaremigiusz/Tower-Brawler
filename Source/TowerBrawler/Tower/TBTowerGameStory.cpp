// Tower Brawler – v15: tryb fabularny (poziomy, sceny, zapis, finał), chwała i mrok,
// więźniowie, zbuntowane postacie, zakazane moce oraz Mroźny Rycerz i Bestialski Czarownik.
#include "TBTowerGame.h"

#include "TBAudio.h"
#include "TBGameMode.h"

#include "Engine/World.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

namespace
{
	constexpr int32 StorySaveVersion = 4;

	float StoryHealthScale(int32 Floor) { return 1.6f * FMath::Pow(1.38f, Floor / 75.f); }

	void SerializeItem(FArchive& Ar, FTBItem& Item, int32 Version)
	{
		Ar << Item.bValid;
		Ar << Item.Slot;
		Ar << Item.Rarity;
		Ar << Item.Legendary;
		Ar << Item.Name;
		for (int32 Index = 0; Index < 3; ++Index)
		{
			Ar << Item.StatIds[Index];
			Ar << Item.StatValues[Index];
		}
		Ar << Item.Flags;
		Ar << Item.Value;
		Ar << Item.ClassFamily;
		Ar << Item.Look;
		if (Version >= 2)
		{
			Ar << Item.ClassReq;
			Ar << Item.SetId;
			Ar << Item.Plus;
		}
	}

	/** Tablica z zapisaną długością: dodanie nowych broni czy węzłów nie psuje zapisu. */
	template<typename T, int32 Size>
	void SerializeList(FArchive& Ar, T (&List)[Size], int32 OldSize, int32 Version)
	{
		int32 Count = Version >= 2 ? Size : OldSize;
		if (Version >= 2)
		{
			Ar << Count;
		}
		for (int32 Index = 0; Index < Count; ++Index)
		{
			T Spare = T();
			Ar << (Index < Size ? List[Index] : Spare);
		}
	}
}

// ================================================================== start, zapis i powrót do punktu kontrolnego

void ATBTowerGame::BeginRun()
{
	ATBGameMode* GameMode = GetWorld()->GetAuthGameMode<ATBGameMode>();
	bStory = GameMode && GameMode->GetSettings().RunMode == 1;
	TBData::bStoryZones = bStory;
	if (!bStory)
	{
		return;
	}
	int32 StartFloor = 0;
	if (GameMode->HasStorySave())
	{
		TArray<uint8> Data = GameMode->GetStoryData();
		FMemoryReader Reader(Data, true);
		if (SerializeRun(Reader) && !Reader.IsError())
		{
			StartFloor = FMath::Max(0, GameMode->GetStoryFloor());
		}
		else
		{
			GameMode->ClearStory();   // stary albo uszkodzony zapis: zaczynamy od nowa
		}
	}
	PlaceInStory(StartFloor);
	RefreshShopOffers();
	RecomputeStats();
	Health = GetMaxHealth();
	OpenMenu = ETBMenu::None;
	bBriefingPending = StartFloor == 0;
	if (StartFloor == 0 && !(ScenesSeen & 1u))
	{
		OpenScene(TBData::SceneIntro);
	}
	else if (StartFloor == 0 && CanPromote())
	{
		OpenMenu = ETBMenu::Classes;
	}
	else
	{
		const int32 Done = StartFloor / TBData::FloorsPerLevel;
		if (StartFloor % TBData::FloorsPerLevel == 0 && Done < TBData::StoryLevelCount && !bStoryDone)
		{
			QueueScene(Done, 0.8f);   // zapis był tuż przed sceną
		}
		ShowMessage(FString::Printf(TEXT("Wracasz do fabuły: %s, piętro %d."), TBData::StoryLevels[FMath::Clamp(Done, 0, TBData::StoryLevelCount - 1)].Name, StartFloor));
	}
}

void ATBTowerGame::PlaceInStory(int32 StartFloor)
{
	ATBGameMode* GameMode = GetWorld()->GetAuthGameMode<ATBGameMode>();
	// zapis z dowolnego piętra: wieża odrasta trochę niżej, a ty stoisz dokładnie tam, gdzie skończyłeś
	const int32 Camp = StartFloor / TBData::CheckpointEvery * TBData::CheckpointEvery;
	RebuildTowerFrom(FMath::Max(Camp, StartFloor - 8));
	LastCheckpointFloor = Camp;
	ResetSeal();
	if (StartFloor > Camp)
	{
		SealKills = SealNeed / 2;   // część roboty masz już za sobą
		if (FTBLedge* Spot = Ledges.Find(StartFloor))
		{
			Spot->Kind = 0;
			Spot->bCrumbly = false;
			Spot->bGone = false;
			PlayerAngle = SafeAngle = Spot->bFullRing ? 0.f : Spot->CenterAngle;
			PlayerHeight = PeakHeight = StartFloor * FloorSpacing;
			GroundFloor = LastFloor = SafeFloor = MaxFloorReached = StartFloor;
			MistHeight = PlayerHeight - MistMaxDistance;
			CameraHeight = FMath::Max(330.f, PlayerHeight + 60.f);
			if (GameMode)
			{
				GameMode->ReportLanding(StartFloor);
			}
			Enemies.RemoveAllSwap([StartFloor](const FTBEnemy& Enemy) { return FMath::Abs(Enemy.HomeFloor - StartFloor) <= 1; });
			InvulnerableTime = 2.5f;
		}
	}
}

void ATBTowerGame::StoryRespawn()
{
	// powrót do bezpiecznego punktu w obu trybach. Kara: złoto, doświadczenie i przedmioty (te zabiera ReturnFromDeath)
	bPendingRespawn = false;
	const int32 LostGold = DeathGold;
	const int32 LostXp = DeathXp;
	Gold -= LostGold;
	Xp -= LostXp;
	++StoryDeaths;

	const int32 StartFloor = GetReturnFloor();
	const int32 OldCamp = LastCheckpointFloor;
	const int32 OldKills = SealKills;
	// to, co już zabrane, nie odrasta: inaczej opłacałoby się umierać przy skrzyni
	TArray<int32> FullChests;
	TArray<FTBChest> BossChests;
	for (const FTBChest& Chest : Chests)
	{
		if (!Chest.bOpened)
		{
			FullChests.Add(Chest.Floor);
			if (Chest.bBossReward)
			{
				BossChests.Add(Chest);   // nieotwarta nagroda za bossa czeka dalej
			}
		}
	}
	TArray<int32> DoneRooms;
	for (const auto& Pair : Rooms)
	{
		if (Pair.Value.bDone)
		{
			DoneRooms.Add(Pair.Key);
		}
	}
	const int32 Known = NextFloorToGenerate;
	PlaceInStory(StartFloor);
	Chests.RemoveAllSwap([&FullChests, Known](const FTBChest& Chest) { return Chest.Floor < Known && !FullChests.Contains(Chest.Floor); });
	for (const FTBChest& Chest : BossChests)
	{
		if (Ledges.Contains(Chest.Floor))
		{
			Chests.Add(Chest);
		}
	}
	for (auto& Pair : Rooms)
	{
		Pair.Value.bDone |= DoneRooms.Contains(Pair.Key);
	}
	if (LastCheckpointFloor == OldCamp)
	{
		SealKills = OldKills;   // pokonani wrogowie dalej liczą się do pieczęci
	}

	Health = GetMaxHealth();
	InvulnerableTime = 2.5f;
	FinalSide = -1;
	AllyType = -1;
	Sfx(TEXT("levelup"));
	SpawnAnim(TBData::AnimBless, PlayerAngle, PlayerHeight + 90.f, 420.f, 0.8f, true);
	ShowMessage(FString::Printf(TEXT("Wieża cię wypluła na piętro %d. Lżejszego o parę rzeczy."), StartFloor));
}

void ATBTowerGame::RebuildTowerFrom(int32 Floor)
{
	Ledges.Empty();
	Checkpoints.Empty();
	Rooms.Empty();
	Decorations.Reset();
	NoteDrops.Reset();
	Enemies.Reset();
	PendingEnemies.Reset();
	Projectiles.Reset();
	Particles.Reset();
	Traps.Reset();
	FallenLedges.Reset();
	Chests.Reset();
	Pickups.Reset();
	Shockwaves.Reset();
	Hazards.Reset();
	Sirens.Reset();
	FoundCompanions.Reset();
	Villagers.Reset();
	DrainTargets.Reset();
	Boss = FTBBoss();
	NextFloorToGenerate = Floor;
	LastLedgeCenter = 0.f;
	LastLedgeLength = 600.f;
	NextSirenFloor = Floor + 21;
	NextFoundFloor = Floor + 17;
	NextVillagerFloor = Floor + 9;
	NextWandererFloor = Floor + 10;
	WandererFloor = -1;
	bRebelsNear = false;
	EnsureFloorsUpTo(Floor + 30);
	Zones.Reset();
	Pillars.Reset();
	WhirlTime = StormTime = BeamTime = SmokeTime = WarpTime = FalconTime = LaunchTime = 0.f;
	DiveSpell = -1;
	HookCharges = 2;
	if (FTBCheckpoint* Checkpoint = Checkpoints.Find(Floor))
	{
		Checkpoint->bReached = true;
		Checkpoint->bBossDefeated = true;
	}
	MaxFloorReached = Floor;
	AbyssFloor = Floor;
	LastCheckpointFloor = Floor;
	ResetSeal();
	LastFloor = Floor;
	GroundFloor = Floor;
	SafeFloor = Floor;
	SafeAngle = 0.f;
	DropFloor = -1;
	PlayerAngle = 0.f;
	PlayerHeight = Floor * FloorSpacing;
	PeakHeight = PlayerHeight;
	PlayerSpeed = 0.f;
	PlayerVelocityY = 0.f;
	bGrounded = true;
	bChargingJump = false;
	HookState = 0;
	SplatTime = 0.f;
	DashTime = 0.f;
	SlideTime = 0.f;
	DrinkTime = 0.f;
	SpecialTime = 0.f;
	bInRoom = false;
	PendingBossType = -1;
	RoomFade = 0.f;
	RoomPlatform = -1;
	StashedEnemies.Reset();
	StashedPickups.Reset();
	CurrentCombo = 0;
	ComboJumps = 0;
	for (float& Left : EventTimes)
	{
		Left = 0.f;
	}
	MistHeight = PlayerHeight - MistMaxDistance;
	CameraHeight = FMath::Max(330.f, PlayerHeight + 60.f);
	RecomputeStats();
	if (ATBGameMode* GameMode = GetWorld()->GetAuthGameMode<ATBGameMode>())
	{
		GameMode->ReportLanding(Floor);
	}
}

bool ATBTowerGame::SerializeRun(FArchive& Ar)
{
	int32 Version = StorySaveVersion;
	Ar << Version;
	if (Version < 1 || Version > StorySaveVersion)
	{
		return false;
	}
	Ar << Gold;
	Ar << Level;
	Ar << Xp;
	Ar << SkillPoints;
	Ar << CurrentWeapon;
	Ar << Potions;
	Ar << Grenades;
	Ar << IceGrenades;
	Ar << BoughtSpells;
	Ar << SecondSpell;
	Ar << Sympathy;
	Ar << UsedDialogs;
	Ar << KillCount;
	Ar << CatPets;
	Ar << Glory;
	Ar << Souls;
	Ar << bDarkSide;
	Ar << SavedCount;
	Ar << SacrificedCount;
	Ar << SelectedPower;
	Ar << SelectedEnergy;
	Ar << ScenesSeen;
	Ar << StoryDeaths;
	Ar << bStoryDone;
	bool OldSkills[TBData::SkillCount] = {};
	if (Version >= 2)
	{
		SerializeList(Ar, Allocated, 0, Version);
	}
	else
	{
		SerializeList(Ar, OldSkills, 100, Version);
	}
	for (bool& Value : OwnedWeapons) { Ar << Value; }
	SerializeList(Ar, OwnedModels, 28, Version);
	for (int32& Value : ClassPath) { Ar << Value; }
	for (int32& Value : ActiveModel) { Ar << Value; }
	SerializeList(Ar, ItemLevels, 11, Version);
	SerializeList(Ar, SpellRanks, 14, Version);
	for (int32& Value : EnergyCans) { Ar << Value; }
	for (int32& Value : CompanionLevels) { Ar << Value; }
	for (int32& Value : ActiveCompanions) { Ar << Value; }
	for (int32& Value : Relations) { Ar << Value; }
	for (int32& Value : DarkBoosts) { Ar << Value; }
	Ar << RescuedPets;
	for (FTBItem& Item : Equipped)
	{
		SerializeItem(Ar, Item, Version);
	}
	int32 BagCount = Bag.Num();
	Ar << BagCount;
	if (Ar.IsLoading())
	{
		Bag.SetNum(FMath::Clamp(BagCount, 0, static_cast<int32>(TBData::BagSize)));
	}
	for (FTBItem& Item : Bag)
	{
		SerializeItem(Ar, Item, Version);
	}
	if (Version >= 2)
	{
		SerializeList(Ar, SlotSpell, 0, Version);
		if (Ar.IsLoading() && Version < 4)
		{
			Swap(SlotSpell[4], SlotSpell[5]);   // T otwiera teraz drzewko: R zostaje na R, a dawne T przechodzi na 5
		}
		SerializeList(Ar, LearnedSpell, 0, Version);
		SerializeList(Ar, WeaponPlus, 0, Version);
		SerializeList(Ar, RuneBag, 0, Version);
		int32 RuneRows = Version >= 3 ? TBData::WeaponModelCount : 52;   // wersja 24 dodała dwie bronie
		if (Version >= 3)
		{
			Ar << RuneRows;
		}
		RuneRows = FMath::Clamp(RuneRows, 0, 1000);
		for (int32 Model = 0; Model < RuneRows; ++Model)
		{
			uint8 Spare[3] = {};
			if (Model < TBData::WeaponModelCount)
			{
				SerializeList(Ar, WeaponRunes[Model], 0, Version);
			}
			else
			{
				SerializeList(Ar, Spare, 0, Version);
			}
		}
		Ar << AbilityPoints;
		Ar << BossesBeaten;
		Ar << Ore;
	}
	else
	{
		// zapis sprzed wielkiego drzewka: oddajemy wszystkie punkty, a umiejętności przechodzą na pasek
		int32 Refund = 0;
		for (int32 Skill = 0; Skill < TBData::SkillCount; ++Skill)
		{
			Refund += OldSkills[Skill] ? TBData::Skills[Skill].Cost : 0;
		}
		SkillPoints += Refund;
		for (int32 Spell = 0; Spell < 14; ++Spell)
		{
			SpellRanks[Spell] = 0;
			LearnedSpell[Spell] = LearnedSpell[Spell] || (BoughtSpells & (1u << Spell)) != 0;
		}
		GiveStarterSkills();
		AbilityPoints = Level;
		BossesBeaten = GetClassTier() >= 3 ? 6 : (GetClassTier() == 2 ? 2 : 0);
		if (const ATBGameMode* Records = GetWorld()->GetAuthGameMode<ATBGameMode>())
		{
			BossesBeaten = FMath::Max(BossesBeaten, Records->GetStoryFloor() / TBData::BossEvery);
		}
	}
	if (Version < 3)
	{
		for (FTBItem& Item : Equipped) { ConvertOldOffhand(Item); }
		for (FTBItem& Item : Bag) { ConvertOldOffhand(Item); }
		GiveStarterOffhand();
	}
	if (Version >= 3)
	{
		Ar << NotesSeen;
	}
	bOffhandStowed = IsOffhandStowed();
	return true;
}

void ATBTowerGame::SaveStory()
{
	ATBGameMode* GameMode = GetWorld()->GetAuthGameMode<ATBGameMode>();
	if (!GameMode || !bStory || bPendingRespawn || OpenMenu == ETBMenu::Title)
	{
		return;
	}
	TArray<uint8> Data;
	FMemoryWriter Writer(Data, true);
	SerializeRun(Writer);
	GameMode->StoreStory(Data, ResumeFloor());
}

int32 ATBTowerGame::ResumeFloor() const
{
	// punkt kontrolny co piętro: liczy się najwyższe, na którym się stało (w komnacie: piętro z jej drzwiami)
	int32 Floor = FMath::Max(bInRoom ? RoomFloor : MaxFloorReached, LastCheckpointFloor);
	if (Boss.bAlive)
	{
		Floor = Boss.Floor;
	}
	const FTBCheckpoint* Arena = Checkpoints.Find(Floor);
	if (Arena && Arena->bBoss && !Arena->bBossDefeated)
	{
		--Floor;   // niepokonany boss: wracasz tuż pod arenę
	}
	return Floor;
}

int32 ATBTowerGame::PickBossScene(int32 Floor, uint8 Type)
{
	if (bStory && Floor < TBData::StoryFinalFloor)
	{
		// w fabule każdy poziom ma własną rozmowę; po przegranej już się nie powtarza
		const int32 Talk = FMath::Clamp(Floor / TBData::BossEvery - 1, 0, TBData::StoryLevelCount - 2);
		if (BossScenesSeen & (1u << Talk))
		{
			return -1;
		}
		BossScenesSeen |= 1u << Talk;
		return Talk;
	}
	static const int32 Talks[TBData::RandomBossCount][3] = { { 0, 0, 0 }, { 1, 7, 12 }, { 4, 9, 13 }, { 6, 6, 6 }, { 3, 10, 3 } };
	if (TBData::IsGreatBoss(Type))
	{
		// wielcy bossowie zawsze mają swoją rozmowę
		const int32 Own = 2 + 3 * (Type - TBData::Dragon);
		if (BossScenesSeen & (1u << Own))
		{
			return -1;
		}
		BossScenesSeen |= 1u << Own;
		return Own;
	}
	if (Type >= TBData::RandomBossCount)
	{
		return -1;
	}
	for (int32 Pass = 0; Pass < 2; ++Pass)
	{
		for (const int32 Talk : Talks[Type])
		{
			if (!(BossScenesSeen & (1u << Talk)))
			{
				BossScenesSeen |= 1u << Talk;
				return Talk;
			}
		}
		for (const int32 Talk : Talks[Type])
		{
			BossScenesSeen &= ~(1u << Talk);   // wszystkie już były: od początku
		}
	}
	return -1;
}

bool ATBTowerGame::TryStoryRespawn()
{
	if (!bStory)
	{
		return false;
	}
	bPendingRespawn = true;
	Health = 1.f;
	InvulnerableTime = 5.f;
	return true;
}

// ================================================================== sceny

void ATBTowerGame::QueueScene(int32 Id, float Delay)
{
	if (Id < 0 || Id >= TBData::SceneCount || (ScenesSeen & (1u << Id)))
	{
		return;
	}
	PendingScene = Id;
	PendingSceneTimer = Delay;
}

void ATBTowerGame::UpdateStory(float Dt)
{
	if (PendingScene < 0)
	{
		return;
	}
	PendingSceneTimer -= Dt;
	if (PendingSceneTimer <= 0.f && bGrounded && SplatTime <= 0.f && IsAlive() && !(Boss.bAlive && PendingScene < TBData::SceneFinale))
	{
		const int32 Id = PendingScene;
		PendingScene = -1;
		OpenScene(Id);
	}
}

void ATBTowerGame::OpenScene(int32 Id)
{
	SceneId = Id;
	SceneIndex = 0;
	while (SceneIndex < TBData::SceneLineCount && TBData::SceneLines[SceneIndex].Scene != Id)
	{
		++SceneIndex;
	}
	SceneReply = -1;
	bSceneChoosing = false;
	TowerTime = -1.f;
	ScenePan = 0.f;
	SceneAnim = -1;
	SceneShake = 0.f;
	SceneLeft = 0;
	SceneRight = 0;
	for (FTBSceneActor& Stage : SceneActors)
	{
		Stage = FTBSceneActor();
	}
	SceneThrowAge = -1.f;
	if (Id != TBData::SceneFinale && Id < TBData::SceneBossFirst)
	{
		ScenesSeen |= 1u << Id;   // finał można powtórzyć po przegranej
	}
	OpenScreen(ETBMenu::Scene);
	ApplySceneLine();
}

void ATBTowerGame::ApplySceneLine()
{
	SceneAge = 0.f;
	if (SceneIndex >= TBData::SceneLineCount)
	{
		return;
	}
	const TBData::FSceneLine& Line = TBData::SceneLines[SceneIndex];
	FTBSceneActor& Speaker = SceneActors[Line.Who];
	const int32 Subject = Line.Subject > 0 ? Line.Subject : Line.Who;
	switch (Line.Act)
	{
	case TBData::ActEnterLeft:
	case TBData::ActEnterRight:
	{
		static const float LeftSpots[3] = { 0.2f, 0.36f, 0.08f };
		static const float RightSpots[3] = { 0.8f, 0.64f, 0.92f };
		const bool bLeft = Line.Act == TBData::ActEnterLeft;
		int32& Taken = bLeft ? SceneLeft : SceneRight;
		Speaker.bVisible = true;
		Speaker.bFallen = false;
		Speaker.bFacingRight = bLeft;
		Speaker.X = bLeft ? -0.15f : 1.15f;
		if (Speaker.Spot < 0.f || (Speaker.Spot < 0.5f) != bLeft)
		{
			Speaker.Spot = bLeft ? LeftSpots[Taken % 3] : RightSpots[Taken % 3];
			++Taken;
		}
		Speaker.TargetX = Speaker.Spot;
		if (SceneId >= TBData::SceneBossFirst && Line.Who != TBData::ActorHero)
		{
			SceneShake = 0.6f;
			Sfx(Line.Who == TBData::ActorFootballer ? TEXT("whistle") : TEXT("boss_roar"), 0.6f);
		}
		break;
	}
	case TBData::ActThrow:
		SceneThrowAge = 0.f;
		SceneThrowFrom = Line.Who;
		SceneThrowTo = Subject;
		SceneThrowArt = Line.Anim;
		Speaker.Lunge = 0.6f;
		Sfx(TEXT("swing"), 0.8f);
		break;
	case TBData::ActLeave:
		Speaker.TargetX = Speaker.X < 0.5f ? -0.25f : 1.25f;
		Speaker.bFacingRight = Speaker.X >= 0.5f;
		break;
	case TBData::ActJump:
		Speaker.Jump = 1.f;
		break;
	case TBData::ActLunge:
		Speaker.Lunge = 1.f;
		SceneActors[Subject].Hurt = 1.f;
		SceneShake = 0.5f;
		Sfx(TEXT("hit_heavy"));
		break;
	case TBData::ActFall:
		SceneActors[Subject].bFallen = true;
		Sfx(TEXT("splat"), 0.7f);
		break;
	case TBData::ActRise:
		SceneActors[Subject].bFallen = false;
		break;
	case TBData::ActShake:
		SceneShake = 1.f;
		Sfx(TEXT("boss_slam"), 0.7f);
		if (SceneId == TBData::SceneIntro && TowerTime < 0.f)
		{
			TowerTime = 0.f;   // wieża zaczyna wyrastać
		}
		break;
	default:
		break;
	}
	if (Line.Anim >= 0 && Line.Act != TBData::ActThrow)
	{
		SceneAnim = Line.Anim;
		SceneAnimActor = Subject;
		SceneAnimAge = 0.f;
		if (Subject != Line.Who && Line.Anim != TBData::AnimBless && Subject > 0)
		{
			SceneActors[Subject].Hurt = 1.f;
		}
		static const TCHAR* Sounds[TBData::AnimCount] = { TEXT("reflect"), TEXT("fireball"), TEXT("freeze"), TEXT("holy"), TEXT("parry"), TEXT("potion"), TEXT("shades"), TEXT("shoot_bow"), TEXT("thunder"),
			TEXT("boss_roar"), TEXT("boss_slam"), TEXT("blood"), TEXT("explode"), TEXT("shoot_bolt"), TEXT("hit_heavy"), TEXT("swing"), TEXT("shoot_bow"), TEXT("shades"), TEXT("thunder"), TEXT("blood"),
			TEXT("blood"), TEXT("shades"), TEXT("morph"), TEXT("holy"), TEXT("holy"), TEXT("ritual"), TEXT("holy"), TEXT("morph") };
		Sfx(Sounds[FMath::Clamp(Line.Anim, 0, TBData::AnimCount - 1)], 0.8f);
	}
}

FString ATBTowerGame::GetSceneText(int32& OutWho) const
{
	OutWho = 0;
	if (SceneReply >= 0)
	{
		int32 Seen = 0;
		for (const TBData::FSceneChoice& Choice : TBData::SceneChoices)
		{
			if (Choice.Scene == SceneId && Seen++ == SceneReply)
			{
				OutWho = Choice.Who;
				return Choice.Reply;
			}
		}
	}
	const int32 Index = FMath::Clamp(SceneIndex, 0, TBData::SceneLineCount - 1);
	OutWho = TBData::SceneLines[Index].Who;
	return TBData::SceneLines[Index].Text;
}

void ATBTowerGame::SceneAdvance()
{
	if (OpenMenu != ETBMenu::Scene)
	{
		return;
	}
	int32 Who = 0;
	const FString Text = GetSceneText(Who);
	if (SceneAge * SceneTextSpeed < Text.Len())
	{
		SceneAge = 100.f;   // pierwszy klawisz dopisuje tekst do końca
		return;
	}
	if (SceneReply >= 0)
	{
		EndScene();
		return;
	}
	if (bSceneChoosing)
	{
		return;             // trzeba wybrać odpowiedź
	}
	Sfx(TEXT("ui_click"), 0.6f);
	if (SceneIndex + 1 < TBData::SceneLineCount && TBData::SceneLines[SceneIndex + 1].Scene == SceneId)
	{
		++SceneIndex;
		ApplySceneLine();
		return;
	}
	for (const TBData::FSceneChoice& Choice : TBData::SceneChoices)
	{
		if (Choice.Scene == SceneId)
		{
			bSceneChoosing = true;
			return;
		}
	}
	EndScene();
}

void ATBTowerGame::SkipScene()
{
	// Esc przeskakuje scenę, ale nigdy nie wybiera za gracza
	if (SceneReply >= 0)
	{
		EndScene();
		return;
	}
	while (SceneIndex + 1 < TBData::SceneLineCount && TBData::SceneLines[SceneIndex + 1].Scene == SceneId)
	{
		++SceneIndex;
		ApplySceneLine();
	}
	SceneAge = 100.f;
	if (!bSceneChoosing)
	{
		SceneAdvance();
	}
}

void ATBTowerGame::ChooseScene(int32 Pick)
{
	if (!bSceneChoosing || SceneReply >= 0)
	{
		return;
	}
	int32 Seen = 0;
	for (const TBData::FSceneChoice& Choice : TBData::SceneChoices)
	{
		if (Choice.Scene != SceneId || Seen++ != Pick)
		{
			continue;
		}
		if (SceneId == TBData::SceneFinale)
		{
			FinalSide = Pick;
			AddGlory(Choice.Glory);
			OpenScene(Pick == 0 ? TBData::SceneGoodFight : TBData::SceneEvilFight);
			return;
		}
		AddGlory(Choice.Glory);
		Souls += Choice.Souls;
		if (SceneId >= TBData::SceneBossFirst)
		{
			BossTaunt = Pick;
			Gold += Pick == 1 ? 40 + MaxFloorReached / 2 : 0;
			Sfx(Pick == 1 ? TEXT("coin") : TEXT("crit"), 0.8f);
		}
		if (SceneId == 4 && Pick == 0)
		{
			Gold = FMath::Max(0, Gold - 30);
		}
		if (SceneId == 8)
		{
			Relations[1] = Pick == 0 ? 100 : -80;
		}
		if (SceneId == 10)
		{
			Relations[5] = FMath::Clamp(Relations[5] + (Pick == 0 ? 50 : -60), -100, 100);
		}
		SceneReply = Pick;
		SceneAge = 0.f;
		SceneAnim = Pick == 0 ? TBData::AnimBless : TBData::AnimRitual;
		SceneAnimActor = TBData::ActorHero;
		SceneAnimAge = 0.f;
		Sfx(Pick == 0 ? TEXT("holy") : TEXT("ritual"));
		return;
	}
}

void ATBTowerGame::EndScene()
{
	const int32 Id = SceneId;
	SceneId = -1;
	bSceneChoosing = false;
	SceneReply = -1;
	OpenMenu = ETBMenu::None;
	bAttackHeld = false;
	MoveInput = 0.f;
	if (Id == TBData::SceneIntro)
	{
		OpenMenu = CanPromote() ? ETBMenu::Classes : ETBMenu::None;
	}
	else if (Id >= TBData::SceneBossFirst && Id < TBData::SceneGuardFirst)
	{
		if (PendingBossType >= 0 && !Boss.bAlive)
		{
			StartBoss(PendingBossFloor);
		}
	}
	else if (Id == TBData::SceneGoodFight || Id == TBData::SceneEvilFight)
	{
		StartFinalBoss();
	}
	else if (Id >= TBData::EndingHero && Id <= TBData::EndingTraitor)
	{
		if (ATBGameMode* GameMode = GetWorld()->GetAuthGameMode<ATBGameMode>())
		{
			GameMode->MarkEnding(Id - TBData::EndingHero);
		}
		SaveStory();
		SceneId = Id;            // ekran zwycięstwa pokazuje, które to zakończenie
		OpenScreen(ETBMenu::Victory);
	}
	else if (bStory)
	{
		SaveStory();             // wybór ze sceny też zostaje w zapisie
	}
}

void ATBTowerGame::UpdateScene(float Dt)
{
	SceneAge += Dt;
	SceneAnimAge += Dt;
	SceneShake = FMath::Max(0.f, SceneShake - Dt * 1.6f);
	if (SceneThrowAge >= 0.f)
	{
		const float Before = SceneThrowAge;
		SceneThrowAge += Dt;
		if (Before < 0.5f && SceneThrowAge >= 0.5f)
		{
			SceneActors[SceneThrowTo].Hurt = 1.f;   // prosto w nos
			SceneActors[SceneThrowTo].Jump = 0.5f;
			SceneShake = 0.4f;
			Sfx(TEXT("splat"));
		}
	}
	for (FTBSceneActor& Stage : SceneActors)
	{
		const float Gap = Stage.TargetX - Stage.X;
		const float Step = 0.55f * Dt;
		Stage.X += FMath::Abs(Gap) <= Step ? Gap : FMath::Sign(Gap) * Step;
		Stage.Jump = FMath::Max(0.f, Stage.Jump - Dt * 2.f);
		Stage.Lunge = FMath::Max(0.f, Stage.Lunge - Dt * 2.2f);
		Stage.Hurt = FMath::Max(0.f, Stage.Hurt - Dt * 1.6f);
	}
	// głos: krótkie piknięcia, gdy pisze się tekst
	int32 Who = 0;
	const FString Text = GetSceneText(Who);
	UpdateTowerRise(Dt, Who);
	SceneBlip -= Dt;
	if (SceneBlip <= 0.f && Who > 0 && SceneAge * SceneTextSpeed < Text.Len())
	{
		SceneBlip = 0.075f;
		Sfx(TEXT("talk"), 1.f, 0.25f);
	}
}

void ATBTowerGame::StartFinalBoss()
{
	if (!Boss.bAlive)
	{
		StartBoss(TBData::StoryFinalFloor);
	}
}

void ATBTowerGame::ContinueAfterStory()
{
	OpenMenu = ETBMenu::None;
	SceneId = -1;
	ShowMessage(TEXT("Wieża rośnie dalej. Ciekawe, jak wysoko..."));
}

// ================================================================== chwała i mrok

void ATBTowerGame::AddGlory(int32 Amount)
{
	if (Amount == 0)
	{
		return;
	}
	const int32 Before = Glory;
	Glory = FMath::Clamp(Glory + Amount, -100, 100);
	GloryDelta = Glory - Before;
	GloryTime = GameTime;
	Sfx(Amount > 0 ? TEXT("glory") : TEXT("shame"), 0.8f);
	if (!bDarkSide && Glory <= -80)
	{
		bDarkSide = true;
		QueueScene(TBData::SceneTurned, 0.8f);
		ShowMessage(TEXT("ZMIENIŁEŚ STRONĘ. Część potworów będzie ci służyć, a łowcy światła zaczną polowanie."));
	}
	else if (bDarkSide && Glory >= -40)
	{
		bDarkSide = false;
		QueueScene(TBData::SceneReturned, 0.8f);
		ShowMessage(TEXT("Wracasz na stronę światła. Potwory znów są twoimi wrogami."));
		for (FTBEnemy& Enemy : Enemies)
		{
			Enemy.bFriendly = false;
		}
	}
}

void ATBTowerGame::SpawnRebels(FTBCheckpoint& Checkpoint)
{
	if (Glory > -45)
	{
		return;
	}
	const FTBLedge* Ledge = Ledges.Find(Checkpoint.Floor);
	if (!Ledge)
	{
		return;
	}
	const float Posts[9] = { 0.f, Checkpoint.VendorAngle, Checkpoint.WizardAngle, Checkpoint.GamblerAngle, Checkpoint.MasterAngle, Checkpoint.WeaponsmithAngle, Checkpoint.ArmorerAngle, Checkpoint.SpellShopAngle,
		Checkpoint.KeeperAngle };
	const int32 Count = Glory <= -75 ? 3 : (Glory <= -60 ? 2 : 1);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const int32 Npc = Random.RandRange(1, 8);
		if (Checkpoint.GoneMask & (1u << Npc))
		{
			continue;
		}
		Checkpoint.GoneMask |= 1u << Npc;
		const bool bCaster = Npc == 2 || Npc == 7 || Npc == 1 || Npc == 8;
		SpawnEnemyOnFloor(*Ledge, bCaster ? TBData::Archer : TBData::Biter);
		FTBEnemy& Rebel = Enemies.Last();
		Rebel.Angle = Rebel.HomeAngle = Posts[Npc];
		Rebel.NpcLook = static_cast<uint8>(Npc);
		Rebel.bElite = false;
		Rebel.SizeScale = 1.2f;
		Rebel.MaxHealth = Rebel.Health = 95.f * StoryHealthScale(Checkpoint.Floor);
		Rebel.Damage *= 1.3f;
	}
	bRebelsNear = true;
	ShowMessage(TEXT("\"To ten potwór! Brać go!\" Mieszkańcy rzucają się na ciebie. Sklepy zamknięte, dopóki trwa walka."));
	Sfx(TEXT("boss_roar"), 0.4f, 0.3f);
}

void ATBTowerGame::OnNpcKilled(const FTBEnemy& Enemy)
{
	if (Enemy.NpcLook == 20)
	{
		AddGlory(-2);   // łowca światła
		return;
	}
	const int32 Npc = FMath::Clamp<int32>(Enemy.NpcLook, 1, 8);
	Relations[Npc] = FMath::Max(-100, Relations[Npc] - 40);
	Souls += 1;
	Gold += 50 + MaxFloorReached / 2;
	SpawnAnim(TBData::AnimRitual, Enemy.Angle, Enemy.Height + 100.f, 420.f, 0.9f, false);
	Sfx(TEXT("ritual"), 0.8f);
	AddGlory(-10);
	if (PendingScene < 0)
	{
		ShowMessage(FString::Printf(TEXT("Nie żyje: %s. Zabierasz duszę i złoto. Coś w tobie ciemnieje..."), TBData::RelationNames[Npc]));
	}
}

void ATBTowerGame::UpdateFriendly(FTBEnemy& Enemy, float Dt)
{
	// sługa mroku: krąży po platformie i gryzie najbliższego wroga gracza
	const float WalkR = GetWalkRadius();
	const FTBLedge* Home = Ledges.Find(Enemy.HomeFloor);
	FTBEnemy* Prey = nullptr;
	float Best = 360.f;
	for (FTBEnemy& Other : Enemies)
	{
		if (Other.bDead || Other.bFriendly)
		{
			continue;
		}
		const float Distance = static_cast<float>(OffsetTo(Enemy.Angle, Enemy.Height, Other.Angle, Other.Height).Size());
		if (Distance < Best)
		{
			Best = Distance;
			Prey = &Other;
		}
	}
	if (Prey)
	{
		Enemy.Direction = AngleDelta(Enemy.Angle, Prey->Angle) >= 0.f ? 1.f : -1.f;
	}
	const float Next = FMath::UnwindRadians(Enemy.Angle + Enemy.Direction * (Prey ? 170.f : 60.f) / WalkR * Dt);
	if (Home && !IsOnLedge(*Home, Next, -30.f))
	{
		Enemy.Direction *= -1.f;
	}
	else if (!Prey || Best > 70.f)
	{
		Enemy.Angle = Next;
	}
	Enemy.bFacingRight = Enemy.Direction > 0.f;
	Enemy.bAttacking = Prey && Best < 130.f;
	if (Prey && Best < 130.f && Enemy.AttackCooldown <= 0.f)
	{
		Enemy.AttackCooldown = 0.9f;
		DamageEnemy(*Prey, Enemy.Damage * 1.5f, Enemy.Direction, 180.f, false);
	}
}

// ================================================================== więźniowie

void ATBTowerGame::ChooseVillager(int32 Choice)
{
	if (Choice == 0)
	{
		OpenCages();   // zagadka: kto jest człowiekiem, a kto potworem
		return;
	}
	OpenMenu = ETBMenu::None;
	bAttackHeld = false;
	MoveInput = 0.f;
	for (FTBVillager& Villager : Villagers)
	{
		if (Villager.Floor != GroundFloor || Villager.State != 0)
		{
			continue;
		}
		if (Choice == 1)
		{
			Villager.State = 3;
			Villager.Timer = 1.1f;
			SacrificedCount += 1;
			Souls += 1;
			const int32 Boost = Random.RandRange(0, 3);
			DarkBoosts[Boost] += 1;
			static const TCHAR* BoostNames[4] = { TEXT("+8% obrażeń na stałe"), TEXT("+20 maks. HP na stałe"), TEXT("+3% wysysania życia na stałe"), TEXT("+6% szybkości ataku na stałe") };
			SpawnAnim(TBData::AnimRitual, Villager.Angle, Villager.Floor * FloorSpacing + 110.f, 480.f, 1.1f, false);
			SpawnAnim(TBData::Drain, PlayerAngle, PlayerHeight + 90.f, 380.f, 1.f, true);
			Sfx(TEXT("ritual"));
			ShakeTime = 0.6f;
			ShakeStrength = 9.f;
			for (int32& Relation : Relations)
			{
				Relation = FMath::Max(-100, Relation - 6);   // wieści szybko się rozchodzą
			}
			AddGlory(-14);
			RecomputeStats();
			Health = FMath::Min(GetMaxHealth(), Health + GetMaxHealth() * 0.4f);
			if (!bDarkSide || PendingScene < 0)
			{
				ShowMessage(FString::Printf(TEXT("Dusza pochłonięta (%d). %s."), Souls, BoostNames[Boost]));
			}
			for (int32 Power = 0; Power < TBData::PowerCount; ++Power)
			{
				if (TBData::Powers[Power].Souls == Souls)
				{
					SelectedPower = Power;
					ShowMessage(FString::Printf(TEXT("ZAKAZANA MOC: %s! (B - użyj, N - zmień)"), TBData::Powers[Power].Name));
				}
			}
		}
		return;
	}
}

void ATBTowerGame::UpdateVillagers(float Dt)
{
	for (FTBVillager& Villager : Villagers)
	{
		Villager.Timer = FMath::Max(0.f, Villager.Timer - Dt);
		if (Villager.State != 1)
		{
			continue;
		}
		const int32 Floor = Villager.Floor;
		if (Enemies.ContainsByPredicate([Floor](const FTBEnemy& Enemy) { return !Enemy.bDead && Enemy.GuardFloor == Floor; }))
		{
			continue;
		}
		Villager.State = 2;
		Villager.Timer = 3.5f;
		const int32 Reward = FMath::RoundToInt((12.f + MaxFloorReached * 0.25f) * (1.f + Stat(TBData::GoldFind) / 100.f));
		Gold += Reward;
		AddXp(25 + 2 * MaxFloorReached);
		SpawnAnim(TBData::AnimBless, Villager.Angle, Villager.Floor * FloorSpacing + 110.f, 460.f, 1.f, false);
		Sfx(TEXT("holy"));
		ShowMessage(FString::Printf(TEXT("Potwory ubite, reszta wolna. +%d zł. Następnym razem pomyśl dłużej."), Reward));
	}
	// zbuntowani mieszkańcy zamykają sklepy, dopóki żyją
	const int32 Here = LastCheckpointFloor;
	bRebelsNear = Here > 0 && Enemies.ContainsByPredicate([Here](const FTBEnemy& Enemy) { return !Enemy.bDead && Enemy.NpcLook > 0 && Enemy.NpcLook < 20 && Enemy.HomeFloor == Here; });
}

// ================================================================== zakazane moce i łaski

void ATBTowerGame::SpawnAnim(int32 Anim, float Angle, float Height, float Size, float Duration, bool bFollow, float RotationDegrees)
{
	FTBParticle Effect;
	Effect.Angle = FMath::UnwindRadians(Angle);
	Effect.Height = Height;
	Effect.Radius = GetWalkRadius() + 20.f;
	Effect.MaxLife = Effect.Life = Duration;
	Effect.StartSize = Effect.EndSize = Size;
	Effect.Rotation = RotationDegrees;
	Effect.Type = 10;
	Effect.Sprite = static_cast<uint8>(Anim);
	Effect.bAttached = bFollow;
	Effect.AttachHeight = Height - PlayerHeight;
	Particles.Add(Effect);
}

bool ATBTowerGame::IsPowerUnlocked(int32 Power) const
{
	if (Power < 0 || Power >= TBData::PowerCount)
	{
		return false;
	}
	const TBData::FPowerDef& Def = TBData::Powers[Power];
	return Def.Souls > 0 ? Souls >= Def.Souls : Glory >= Def.Glory;
}

void ATBTowerGame::CyclePower()
{
	if (IsMenuOpen() || !IsAlive())
	{
		return;
	}
	for (int32 Step = 1; Step <= TBData::PowerCount; ++Step)
	{
		const int32 Power = (SelectedPower + Step) % TBData::PowerCount;
		if (IsPowerUnlocked(Power))
		{
			SelectedPower = Power;
			ShowMessage(FString::Printf(TEXT("%s: %s"), TBData::Powers[Power].Name, TBData::Powers[Power].Description));
			Sfx(TEXT("ui_click"));
			return;
		}
	}
	ShowMessage(TEXT("Nie masz jeszcze mocy. Ratuj więźniów (chwała) albo poświęcaj ich (dusze)."));
}

void ATBTowerGame::FireHoming(uint8 Type, int32 Count, float Damage, float Speed)
{
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float Around = 2.f * PI * Index / Count + 0.5f;
		FTBProjectile Shot;
		Shot.Angle = PlayerAngle;
		Shot.Height = PlayerHeight + 95.f;
		Shot.VelocityT = FMath::Cos(Around) * Speed;
		Shot.VelocityY = FMath::Sin(Around) * Speed;
		Shot.Damage = Damage;
		Shot.Radius = 20.f;
		Shot.Life = 3.f;
		Shot.Type = Type;
		Shot.bHoming = true;
		Projectiles.Add(Shot);
	}
}

void ATBTowerGame::UsePower()
{
	if (IsMenuOpen() || !IsAlive() || SplatTime > 0.f || DrinkTime > 0.f || PetTime > 0.f)
	{
		return;
	}
	if (!IsPowerUnlocked(SelectedPower))
	{
		CyclePower();
		return;
	}
	const TBData::FPowerDef& Def = TBData::Powers[SelectedPower];
	if (PowerCooldowns[SelectedPower] > 0.f)
	{
		ShowMessage(FString::Printf(TEXT("%s odnawia się: %.1f s"), Def.Name, PowerCooldowns[SelectedPower]));
		Sfx(TEXT("error"), 0.4f);
		return;
	}
	PowerCooldowns[SelectedPower] = Def.Cooldown;
	Health = FMath::Max(1.f, Health - GetMaxHealth() * Def.HealthCost);
	const float Power = SpellScale() * (1.f + 0.05f * (Def.Souls > 0 ? FMath::Min(Souls, 20) : Glory / 10));
	const float Chest = PlayerHeight + 82.f;
	switch (SelectedPower)
	{
	case 0:
		DrainTime = 1.8f;
		DrainTick = 0.f;
		SpawnAnim(TBData::Drain, PlayerAngle, Chest, 420.f, 1.8f, true);
		Sfx(TEXT("blood"));
		break;
	case 1:
		for (FTBEnemy& Enemy : Enemies)
		{
			if (!Enemy.bDead && OffsetTo(PlayerAngle, Chest, Enemy.Angle, Enemy.Height + EnemyCenterOffset(Enemy)).Size() < 400.f)
			{
				DamageEnemy(Enemy, Power * 4.f, AngleDelta(PlayerAngle, Enemy.Angle) >= 0.f ? 1.f : -1.f, 700.f, false);
			}
		}
		if (Boss.bAlive && OffsetTo(PlayerAngle, Chest, Boss.Angle, BossCenterHeight()).Size() < 400.f + BossRadius())
		{
			DamageBoss(Power * 4.f, false, false);
		}
		SpawnAnim(Def.Anim, PlayerAngle, Chest, 860.f, 0.6f, false);
		ShakeTime = 0.45f;
		ShakeStrength = 14.f;
		Sfx(TEXT("blood"));
		Sfx(TEXT("explode"), 0.7f);
		break;
	case 2:
		FireHoming(14, 6, Power * 1.7f, 520.f);
		SpawnAnim(Def.Anim, PlayerAngle, Chest, 460.f, 0.7f, true);
		Sfx(TEXT("shades"));
		break;
	case 3:
		BeastTime = 12.f;
		RecomputeStats();
		SpawnAnim(TBData::AnimMorph, PlayerAngle, Chest, 480.f, 0.6f, true);
		SpawnAnim(Def.Anim, PlayerAngle, Chest + 40.f, 520.f, 0.9f, true);
		Speak(TEXT("GRRRAAA!"));
		Sfx(TEXT("morph"));
		Sfx(TEXT("boss_roar"), 0.7f);
		break;
	case 4:
		FireHoming(15, 5, Power * 1.8f, 620.f);
		SpawnAnim(Def.Anim, PlayerAngle, Chest + 30.f, 460.f, 0.7f, true);
		Sfx(TEXT("holy"));
		break;
	default:
		Health = FMath::Min(GetMaxHealth(), Health + GetMaxHealth() * 0.35f);
		HolyShieldTime = 4.f;
		PlayerVelocityY = 1500.f;
		bGrounded = false;
		PeakHeight = PlayerHeight;
		SpawnAnim(Def.Anim, PlayerAngle, Chest + 40.f, 560.f, 1.3f, true);
		Sfx(TEXT("holy"));
		break;
	}
}

void ATBTowerGame::UpdatePowers(float Dt)
{
	for (float& Cooldown : PowerCooldowns)
	{
		Cooldown = FMath::Max(0.f, Cooldown - Dt);
	}
	if (BeastTime > 0.f)
	{
		BeastTime -= Dt;
		if (BeastTime <= 0.f)
		{
			BeastTime = 0.f;
			RecomputeStats();
			SpawnAnim(TBData::AnimMorph, PlayerAngle, PlayerHeight + 82.f, 420.f, 0.5f, true);
			Sfx(TEXT("morph"), 0.5f);
		}
	}
	DrainTargets.Reset();
	if (DrainTime <= 0.f || !IsAlive())
	{
		return;
	}
	DrainTime -= Dt;
	DrainTick -= Dt;
	const bool bBite = DrainTick <= 0.f;
	if (bBite)
	{
		DrainTick = 0.2f;
	}
	const float Damage = SpellScale() * 0.75f;
	int32 Links = 0;
	for (FTBEnemy& Enemy : Enemies)
	{
		const float Center = Enemy.Height + EnemyCenterOffset(Enemy);
		if (Links >= 3 || Enemy.bDead || Enemy.bFriendly || OffsetTo(PlayerAngle, PlayerHeight + 82.f, Enemy.Angle, Center).Size() > 520.f)
		{
			continue;
		}
		++Links;
		DrainTargets.Add(FVector2D(Enemy.Angle, Center));
		if (bBite)
		{
			DamageEnemy(Enemy, Damage, 0.f, 0.f, false);
			Health = FMath::Min(GetMaxHealth(), Health + Damage * 0.35f);
		}
	}
	if (Links < 3 && Boss.bAlive && Boss.Type != TBData::Sphinx && OffsetTo(PlayerAngle, PlayerHeight + 82.f, Boss.Angle, BossCenterHeight()).Size() < 620.f)
	{
		DrainTargets.Add(FVector2D(Boss.Angle, BossCenterHeight()));
		if (bBite)
		{
			DamageBoss(Damage, false, false);
			Health = FMath::Min(GetMaxHealth(), Health + Damage * 0.35f);
		}
	}
}

// ================================================================== finał: dwaj strażnicy wieży

void ATBTowerGame::UpdateFrostKnight(float Dt, float TowardPlayer, bool bPhaseTwo, float Pace)
{
	const float WalkR = GetWalkRadius();
	if (Boss.State != 2)
	{
		Boss.bFacingRight = TowardPlayer > 0.f;
	}
	if (Boss.State == 0)
	{
		Boss.Angle = FMath::UnwindRadians(Boss.Angle + TowardPlayer * 110.f * Pace / WalkR * Dt);
		if (Boss.StateTime <= 0.f)
		{
			++Boss.AttackCounter;
			SetBossState(1, static_cast<uint8>(bPhaseTwo && Boss.AttackCounter % 4 == 0 ? 3 : Boss.AttackCounter % 3));
			Boss.StateTime = 0.75f / Pace;
		}
	}
	else if (Boss.State == 1 && Boss.StateTime <= 0.f)
	{
		if (Boss.Attack == 0)          // szarża z mieczem
		{
			Boss.Direction = TowardPlayer;
			SetBossState(2, 0);
			Boss.StateTime = 0.75f;
			Sfx(TEXT("swing"));
			return;
		}
		if (Boss.Attack == 1)          // kolce lodu biegną po arenie
		{
			for (int32 Index = 1; Index <= (bPhaseTwo ? 9 : 6); ++Index)
			{
				for (int32 Side = -1; Side <= 1; Side += 2)
				{
					FTBHazard Spike;
					Spike.Angle = FMath::UnwindRadians(Boss.Angle + Side * Index * 135.f / WalkR);
					Spike.Floor = Boss.Floor;
					Spike.Timer = 0.45f + Index * 0.16f;
					Spike.Damage = Boss.Damage;
					Spike.Style = 1;
					Hazards.Add(Spike);
				}
			}
			Sfx(TEXT("boss_slam"), 0.7f);
		}
		else if (Boss.Attack == 2)     // wachlarz odłamków lodu
		{
			const FVector2D Dir = OffsetTo(Boss.Angle, BossCenterHeight(), PlayerAngle, PlayerHeight + 70.f).GetSafeNormal();
			const int32 Count = bPhaseTwo ? 7 : 5;
			for (int32 Index = 0; Index < Count; ++Index)
			{
				const float Spread = (Index - (Count - 1) * 0.5f) * 0.2f;
				FTBProjectile Shard;
				Shard.Angle = Boss.Angle;
				Shard.Height = BossCenterHeight();
				Shard.VelocityT = (Dir.X * FMath::Cos(Spread) - Dir.Y * FMath::Sin(Spread)) * 560.f;
				Shard.VelocityY = (Dir.X * FMath::Sin(Spread) + Dir.Y * FMath::Cos(Spread)) * 560.f;
				Shard.Damage = Boss.Damage * 0.8f;
				Shard.Radius = 18.f;
				Shard.Life = 3.f;
				Shard.Type = 13;
				Shard.bFromPlayer = false;
				Projectiles.Add(Shard);
			}
			Sfx(TEXT("freeze"));
		}
		else                           // nova: dwie fale mrozu
		{
			SpawnShockwaves(Boss.Angle, Boss.Floor, 420.f, Boss.Damage);
			SpawnShockwaves(Boss.Angle, Boss.Floor, 270.f, Boss.Damage);
			SpawnAnim(TBData::FrostNova, Boss.Angle, BossCenterHeight(), 800.f, 0.8f, false);
			Sfx(TEXT("freeze"));
		}
		SetBossState(3, Boss.Attack == 1 ? 9 : 0);
		Boss.StateTime = Boss.Attack == 9 ? 1.5f : 0.8f;
	}
	else if (Boss.State == 2)
	{
		Boss.Angle = FMath::UnwindRadians(Boss.Angle + Boss.Direction * 880.f * Pace / WalkR * Dt);
		if (Boss.StateTime <= 0.f)
		{
			SetBossState(3, 0);
			Boss.StateTime = 0.9f;
		}
	}
	else if (Boss.State == 3 && Boss.StateTime <= 0.f)
	{
		SetBossState(0);
		Boss.StateTime = 1.1f / Pace;
	}
}

void ATBTowerGame::UpdateWarlock(float Dt, const FVector2D& ToPlayer, float TowardPlayer, bool bPhaseTwo, float Pace)
{
	const float WalkR = GetWalkRadius();
	if (Boss.State != 2)
	{
		Boss.bFacingRight = TowardPlayer > 0.f;
	}
	if (Boss.State == 0)
	{
		// człowiek trzyma dystans, bestia goni
		const float Gap = FMath::Abs(static_cast<float>(ToPlayer.X));
		const float Move = bPhaseTwo ? 1.f : (Gap < 420.f ? -0.7f : (Gap > 700.f ? 1.f : 0.f));
		Boss.Angle = FMath::UnwindRadians(Boss.Angle + TowardPlayer * Move * (bPhaseTwo ? 210.f : 130.f) / WalkR * Dt);
		if (Boss.StateTime <= 0.f)
		{
			++Boss.AttackCounter;
			SetBossState(1, static_cast<uint8>(bPhaseTwo && Boss.AttackCounter % 2 == 0 ? 3 : Boss.AttackCounter % 3));
			Boss.StateTime = 0.7f / Pace;
		}
	}
	else if (Boss.State == 1 && Boss.StateTime <= 0.f)
	{
		if (Boss.Attack == 3)          // szarża bestii
		{
			Boss.Direction = TowardPlayer;
			SetBossState(2, 3);
			Boss.StateTime = 0.8f;
			Sfx(TEXT("boss_roar"), 0.7f);
			return;
		}
		if (Boss.Attack == 0)          // naprowadzane czaszki (można odbić)
		{
			for (int32 Index = 0; Index < (bPhaseTwo ? 5 : 4); ++Index)
			{
				const float Around = PI * (0.15f + 0.2f * Index);
				FTBProjectile Skull;
				Skull.Angle = Boss.Angle;
				Skull.Height = BossCenterHeight() + 40.f;
				Skull.VelocityT = FMath::Cos(Around) * 260.f;
				Skull.VelocityY = FMath::Sin(Around) * 260.f;
				Skull.Damage = Boss.Damage * 0.8f;
				Skull.Radius = 20.f;
				Skull.Life = 6.f;
				Skull.Type = 14;
				Skull.bFromPlayer = false;
				Projectiles.Add(Skull);
			}
			Sfx(TEXT("shades"));
		}
		else if (Boss.Attack == 1)     // krwawe słupy pod nogami gracza
		{
			for (int32 Index = 0; Index < (bPhaseTwo ? 7 : 5); ++Index)
			{
				FTBHazard Pillar;
				Pillar.Angle = FMath::UnwindRadians(PlayerAngle + (Index - 2) * TowardPlayer * 125.f / WalkR);
				Pillar.Floor = Boss.Floor;
				Pillar.Timer = 0.9f + Index * 0.18f;
				Pillar.Damage = Boss.Damage * 1.2f;
				Pillar.Style = 2;
				Hazards.Add(Pillar);
			}
			SpawnAnim(TBData::AnimRitual, Boss.Angle, BossCenterHeight(), 460.f, 0.9f, false);
			Sfx(TEXT("ritual"), 0.7f);
		}
		else                           // wzywa sługi i sam się leczy
		{
			for (int32 Side = -1; Side <= 1; Side += 2)
			{
				FTBEnemy Minion;
				Minion.Id = NextEnemyId++;
				Minion.Type = Side < 0 ? TBData::Skeleton : TBData::Biter;
				Minion.HomeFloor = Boss.Floor;
				Minion.Angle = Minion.HomeAngle = FMath::UnwindRadians(Boss.Angle + Side * 190.f / WalkR);
				Minion.Height = Minion.HomeHeight = Boss.Floor * FloorSpacing;
				Minion.MaxHealth = Minion.Health = 26.f * StoryHealthScale(Boss.Floor);
				Minion.Damage = Boss.Damage * 0.6f;
				Minion.Direction = static_cast<float>(Side);
				Minion.bRevived = true;
				PendingEnemies.Add(Minion);
			}
			Boss.Health = FMath::Min(Boss.MaxHealth, Boss.Health + Boss.MaxHealth * 0.03f);
			SpawnAnim(TBData::Drain, Boss.Angle, BossCenterHeight(), 480.f, 0.8f, false);
			Sfx(TEXT("blood"), 0.8f);
		}
		SetBossState(3, 0);
		Boss.StateTime = 0.9f;
	}
	else if (Boss.State == 2)
	{
		Boss.Angle = FMath::UnwindRadians(Boss.Angle + Boss.Direction * 920.f / WalkR * Dt);
		if (Boss.StateTime <= 0.f)
		{
			SpawnShockwaves(Boss.Angle, Boss.Floor, 380.f, Boss.Damage * 0.8f);
			SetBossState(3, 1);
			Boss.StateTime = 1.3f;
		}
	}
	else if (Boss.State == 3 && Boss.StateTime <= 0.f)
	{
		SetBossState(0);
		Boss.StateTime = 1.2f / Pace;
	}
}

void ATBTowerGame::UpdateAlly(float Dt)
{
	AllyPulse = FMath::Max(0.f, AllyPulse - Dt);
	if (AllyType < 0 || !Boss.bAlive)
	{
		return;
	}
	const float WalkR = GetWalkRadius();
	const float Gap = AngleDelta(AllyAngle, Boss.Angle) * WalkR;
	if (FMath::Abs(Gap) > 430.f)
	{
		AllyAngle = FMath::UnwindRadians(AllyAngle + FMath::Sign(Gap) * 230.f / WalkR * Dt);
	}
	AllyTimer -= Dt;
	if (AllyTimer > 0.f)
	{
		return;
	}
	// im wierniej szedłeś wybraną drogą, tym mocniej pomaga sojusznik
	const float Faith = 1.f + 0.01f * FMath::Clamp(AllyType == 0 ? Glory : -Glory, -40, 100);
	AllyTimer = 2.6f;
	AllyPulse = 0.5f;
	const float Height = Boss.Floor * FloorSpacing + 130.f;
	const FVector2D Dir = OffsetTo(AllyAngle, Height, Boss.Angle, BossCenterHeight()).GetSafeNormal();
	for (int32 Index = 0; Index < 3; ++Index)
	{
		const float Spread = (Index - 1) * 0.25f;
		FTBProjectile Shot;
		Shot.Angle = AllyAngle;
		Shot.Height = Height;
		Shot.VelocityT = (Dir.X * FMath::Cos(Spread) - Dir.Y * FMath::Sin(Spread)) * 620.f;
		Shot.VelocityY = (Dir.X * FMath::Sin(Spread) + Dir.Y * FMath::Cos(Spread)) * 620.f;
		Shot.Damage = Boss.MaxHealth * 0.006f * Faith;
		Shot.Radius = 20.f;
		Shot.Life = 2.5f;
		Shot.Type = AllyType == 0 ? 13 : 14;
		Shot.bHoming = true;
		Shot.Spell = -3;
		Projectiles.Add(Shot);
	}
	Sfx(AllyType == 0 ? TEXT("freeze") : TEXT("shades"), 0.5f, 0.1f);
	if (Random.FRand() < 0.35f)
	{
		if (AllyType == 0)
		{
			HolyShieldTime = FMath::Max(HolyShieldTime, 2.f);   // rycerz osłania cię lodem
			SpawnAnim(TBData::HolyShield, PlayerAngle, PlayerHeight + 82.f, 340.f, 0.8f, true);
		}
		else
		{
			Health = FMath::Min(GetMaxHealth(), Health + GetMaxHealth() * 0.08f);   // czarownik oddaje ci skradzione życie
			SpawnAnim(TBData::Drain, PlayerAngle, PlayerHeight + 82.f, 340.f, 0.8f, true);
		}
	}
}
