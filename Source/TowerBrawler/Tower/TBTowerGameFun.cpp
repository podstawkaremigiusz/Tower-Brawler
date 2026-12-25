// Tower Brawler – v14: ruchome i szalone platformy, energetyki, towarzysze, zdarzenia, syreny (QTE),
// boss piłkarz oraz rozmowy, po których postacie inaczej cię traktują.
#include "TBTowerGame.h"

#include "TBAudio.h"
#include "TBGameMode.h"

#include "Engine/World.h"

const TBData::FDifficultyDef& ATBTowerGame::Difficulty() const
{
	const UWorld* InWorld = GetWorld();
	const ATBGameMode* GameMode = InWorld ? InWorld->GetAuthGameMode<ATBGameMode>() : nullptr;
	return TBData::Difficulties[GameMode ? FMath::Clamp(GameMode->GetSettings().Difficulty, 0, TBData::DifficultyCount - 1) : 1];
}

float ATBTowerGame::GravityFactor() const
{
	float Factor = GetZone() == TBData::ZoneSpace ? 0.72f : 1.f;
	if (EventTimes[TBData::EventLowGravity] > 0.f)
	{
		Factor *= 0.5f;
	}
	return Factor;
}

// ================================================================== platformy

void ATBTowerGame::UpdateLedges(float Dt)
{
	for (TPair<int32, FTBLedge>& Pair : Ledges)
	{
		FTBLedge& Ledge = Pair.Value;
		const bool bStanding = bGrounded && GroundFloor == Ledge.Floor;
		if (Ledge.Kind == 1)
		{
			const float NewCenter = FMath::UnwindRadians(Ledge.BaseAngle + Ledge.MoveAmp * FMath::Sin(GameTime * Ledge.MoveSpeed + Ledge.Phase));
			const float Shift = AngleDelta(Ledge.CenterAngle, NewCenter);
			Ledge.CenterAngle = NewCenter;
			if (bStanding)
			{
				PlayerAngle = FMath::UnwindRadians(PlayerAngle + Shift);   // platforma wiezie gracza
			}
			if (HookKind == 1 && (HookState == 1 || HookState == 2) && FMath::IsNearlyEqual(HookTargetHeight, Ledge.Floor * FloorSpacing, 1.f))
			{
				HookTargetAngle = FMath::UnwindRadians(HookTargetAngle + Shift);
			}
		}
		else if (Ledge.Kind == 3)
		{
			// 2,6 s jest (ostatnie 0,8 s miga), 1,1 s jej nie ma
			const float Cycle = FMath::Fmod(GameTime + Ledge.Phase, 3.7f);
			Ledge.bGone = Cycle > 2.6f;
			Ledge.bWarning = Cycle > 1.8f && Cycle <= 2.6f;
		}
		else if (Ledge.Kind == 4)
		{
			Ledge.HeatTime = bStanding ? Ledge.HeatTime + Dt : FMath::Max(0.f, Ledge.HeatTime - Dt * 2.f);
			if (Ledge.HeatTime > 0.9f)
			{
				Ledge.HeatTime = 0.f;
				HurtPlayer(9.f * FMath::Pow(1.15f, static_cast<float>(MaxFloorReached / 100)), bFacingRight ? 1.f : -1.f);
				Sfx(TEXT("fireball"), 0.5f, 0.1f);
				Speak(TEXT("Parzy! Parzy!"));
			}
		}
	}
}

// ================================================================== energetyki

int32 ATBTowerGame::ActiveEnergies() const
{
	int32 Count = 0;
	for (const float Left : EnergyTimes)
	{
		Count += Left > 0.f ? 1 : 0;
	}
	return Count;
}

int32 ATBTowerGame::GetEnergyPrice(int32 Type) const
{
	return FMath::RoundToInt(TBData::Energies[Type].Price * (1.f + 0.25f * (MaxFloorReached / 100)) * PriceFactor(1));
}

bool ATBTowerGame::BuyEnergy(int32 Type)
{
	if (Type < 0 || Type >= TBData::EnergyTypes)
	{
		return false;
	}
	if (EnergyCans[Type] >= TBData::MaxCansPerType)
	{
		ShowMessage(TEXT("Więcej takich puszek nie uniesiesz."));
		Sfx(TEXT("error"));
		return false;
	}
	const int32 Price = GetEnergyPrice(Type);
	if (Gold < Price)
	{
		ShowMessage(TEXT("Za mało złota!"));
		Sfx(TEXT("error"));
		return false;
	}
	Gold -= Price;
	++EnergyCans[Type];
	SelectedEnergy = Type;
	Sfx(TEXT("buy"));
	ShowMessage(FString::Printf(TEXT("Kupiono: %s (X - wypij)"), TBData::Energies[Type].Name));
	return true;
}

void ATBTowerGame::CycleEnergy()
{
	if (IsMenuOpen() || !IsAlive())
	{
		return;
	}
	for (int32 Step = 1; Step <= TBData::EnergyTypes; ++Step)
	{
		const int32 Type = (SelectedEnergy + Step) % TBData::EnergyTypes;
		if (EnergyCans[Type] > 0)
		{
			SelectedEnergy = Type;
			ShowMessage(FString::Printf(TEXT("%s: %s"), TBData::Energies[Type].Name, TBData::Energies[Type].Description));
			Sfx(TEXT("ui_click"));
			return;
		}
	}
	ShowMessage(TEXT("Nie masz energetyków. Kupisz je u sprzedawcy."));
}

void ATBTowerGame::DrinkEnergy()
{
	if (IsMenuOpen() || !IsAlive())
	{
		return;
	}
	if (EnergyCans[SelectedEnergy] <= 0)
	{
		for (int32 Type = 0; Type < TBData::EnergyTypes; ++Type)
		{
			if (EnergyCans[Type] > 0)
			{
				SelectedEnergy = Type;
				break;
			}
		}
	}
	if (EnergyCans[SelectedEnergy] <= 0)
	{
		ShowMessage(TEXT("Nie masz energetyków. Kupisz je u sprzedawcy."));
		Sfx(TEXT("error"));
		return;
	}
	const TBData::FEnergyDef& Def = TBData::Energies[SelectedEnergy];
	--EnergyCans[SelectedEnergy];
	EnergyTimes[SelectedEnergy] = Def.Duration;
	RecomputeStats();
	Sfx(TEXT("can_open"));
	SpawnStars(12, PlayerAngle, PlayerHeight + 100.f);
	ShakeTime = FMath::Max(ShakeTime, 0.2f);
	ShakeStrength = FMath::Max(ShakeStrength, 5.f);
	static const TCHAR* Lines[] = { TEXT("GAZU!"), TEXT("Widzę dźwięki!"), TEXT("Kto zwolnił czas?!"), TEXT("AAAAA! Dobre."), TEXT("Czuję się jak dwóch mnie!") };
	Speak(Lines[Random.RandRange(0, 4)]);
	ShowMessage(IsOverdosed() ? FString(TEXT("Trzy energetyki naraz?! Serce wali - tracisz zdrowie, aż któryś przestanie działać."))
		: FString::Printf(TEXT("%s! %s"), Def.Name, Def.Description));
}

void ATBTowerGame::UpdateEnergy(float Dt)
{
	bool bChanged = false;
	for (int32 Type = 0; Type < TBData::EnergyTypes; ++Type)
	{
		if (EnergyTimes[Type] <= 0.f)
		{
			continue;
		}
		EnergyTimes[Type] -= Dt;
		if (EnergyTimes[Type] <= 0.f)
		{
			EnergyTimes[Type] = 0.f;
			bChanged = true;
			if (Type == TBData::EnergyTypes - 1)
			{
				EnergyCrash = 5.f;
				Speak(TEXT("Uff... zjazd."));
				ShowMessage(TEXT("Czarna Dziura puściła. Przez 5 s biegniesz wolniej."));
			}
		}
	}
	if (EnergyCrash > 0.f)
	{
		EnergyCrash -= Dt;
		bChanged |= EnergyCrash <= 0.f;
	}
	if (bChanged)
	{
		RecomputeStats();
	}
	if (IsOverdosed() && IsAlive() && !IsResting())
	{
		Health = FMath::Max(1.f, Health - 2.5f * Dt);   // przedawkowanie nie zabija, ale boli
		OverdoseBeat -= Dt;
		if (OverdoseBeat <= 0.f)
		{
			OverdoseBeat = 0.55f;
			HurtFlash = FMath::Max(HurtFlash, 0.12f);
		}
	}
}

// ================================================================== towarzysze

int32 ATBTowerGame::GetCompanionPrice(int32 Type) const
{
	const int32 Level0 = CompanionLevels[Type];
	const float Base = TBData::Companions[Type].Price * (Level0 == 0 ? 1.f : 0.55f + 0.35f * Level0);
	return FMath::RoundToInt(Base * PriceFactor(8));
}

void ATBTowerGame::GainCompanion(int32 Type)
{
	if (CompanionLevels[Type] >= TBData::CompanionMaxLevel)
	{
		Gold += 120;
		ShowMessage(TEXT("Ten towarzysz ma już najwyższy poziom. Dostajesz 120 złota."));
		return;
	}
	++CompanionLevels[Type];
	if (!IsCompanionActive(Type))
	{
		for (int32 Slot = 0; Slot < GetCompanionSlots(); ++Slot)
		{
			if (ActiveCompanions[Slot] < 0)
			{
				ActiveCompanions[Slot] = Type;
				CompanionAngles[Slot] = PlayerAngle;
				CompanionHeights[Slot] = PlayerHeight + 200.f;
				break;
			}
		}
	}
	RecomputeStats();
	SpawnStars(20, PlayerAngle, PlayerHeight + 120.f);
	Sfx(TEXT("levelup"), 0.8f);
}

bool ATBTowerGame::BuyCompanion(int32 Type)
{
	if (Type < 0 || Type >= TBData::CompanionTypes)
	{
		return false;
	}
	if (CompanionLevels[Type] >= TBData::CompanionMaxLevel)
	{
		ShowMessage(TEXT("To już najwyższy poziom."));
		Sfx(TEXT("error"));
		return false;
	}
	const int32 Price = GetCompanionPrice(Type);
	if (Gold < Price)
	{
		ShowMessage(TEXT("Za mało złota!"));
		Sfx(TEXT("error"));
		return false;
	}
	Gold -= Price;
	GainCompanion(Type);
	ShowMessage(FString::Printf(TEXT("%s: poziom %d!"), TBData::Companions[Type].Name, CompanionLevels[Type]));
	return true;
}

void ATBTowerGame::ToggleCompanion(int32 Type)
{
	if (Type < 0 || Type >= TBData::CompanionTypes || CompanionLevels[Type] <= 0)
	{
		return;
	}
	for (int32& Active : ActiveCompanions)
	{
		if (Active == Type)
		{
			Active = -1;
			RecomputeStats();
			return;
		}
	}
	int32 Slot = 0;
	if (GetCompanionSlots() > 1 && ActiveCompanions[0] >= 0)
	{
		Slot = 1;
	}
	ActiveCompanions[Slot] = Type;
	CompanionAngles[Slot] = PlayerAngle;
	CompanionHeights[Slot] = PlayerHeight + 200.f;
	CompanionTimers[Slot] = 2.f;
	RecomputeStats();
}

void ATBTowerGame::FreeFoundCompanion()
{
	for (FTBFoundCompanion& Found : FoundCompanions)
	{
		if (!Found.bTaken && Found.Floor == GroundFloor)
		{
			Found.bTaken = true;
			const bool bNew = CompanionLevels[Found.Type] == 0;
			GainCompanion(Found.Type);
			CheerTime = 1.2f;
			Speak(bNew ? TEXT("Chodź ze mną, mały!") : TEXT("O, rodzina!"));
			ShowMessage(bNew ? FString::Printf(TEXT("Nowy towarzysz: %s! Zmienisz go u opiekunki schroniska."), TBData::Companions[Found.Type].Name)
				: FString::Printf(TEXT("%s dostaje wyższy poziom!"), TBData::Companions[Found.Type].Name));
			return;
		}
	}
}

bool ATBTowerGame::FindTarget(float Range, float& OutAngle, float& OutHeight) const
{
	float Best = Range;
	bool bFound = false;
	for (const FTBEnemy& Enemy : Enemies)
	{
		if (Enemy.bDead || Enemy.bFriendly || Enemy.Fade > 0.5f)
		{
			continue;
		}
		const float Center = Enemy.Height + EnemyCenterOffset(Enemy);
		const float Distance = static_cast<float>(OffsetTo(PlayerAngle, PlayerHeight + 80.f, Enemy.Angle, Center).Size());
		if (Distance < Best)
		{
			Best = Distance;
			OutAngle = Enemy.Angle;
			OutHeight = Center;
			bFound = true;
		}
	}
	if (Boss.bAlive && Boss.Type != TBData::Sphinx)
	{
		const float Distance = static_cast<float>(OffsetTo(PlayerAngle, PlayerHeight + 80.f, Boss.Angle, BossCenterHeight()).Size());
		if (Distance < Best)
		{
			OutAngle = Boss.Angle;
			OutHeight = BossCenterHeight();
			bFound = true;
		}
	}
	return bFound;
}

void ATBTowerGame::UpdateCompanions(float Dt)
{
	const float WalkR = GetWalkRadius();
	const float Power = 1.f + MaxFloorReached * 0.008f;
	for (int32 Slot = 0; Slot < 2; ++Slot)
	{
		const int32 Type = ActiveCompanions[Slot];
		CompanionPulse[Slot] = FMath::Max(0.f, CompanionPulse[Slot] - Dt);
		if (Type < 0)
		{
			continue;
		}
		// leci za graczem z lekkim opóźnieniem
		const float Side = (Slot == 0 ? -1.f : 1.f) * (bFacingRight ? 1.f : -1.f);
		const float WantAngle = PlayerAngle + Side * 105.f / WalkR;
		const float WantHeight = PlayerHeight + 165.f + 14.f * FMath::Sin(GameTime * 2.6f + Slot * 2.f);
		const float Follow = 1.f - FMath::Exp(-6.f * Dt);
		CompanionAngles[Slot] = FMath::UnwindRadians(CompanionAngles[Slot] + AngleDelta(CompanionAngles[Slot], WantAngle) * Follow);
		CompanionHeights[Slot] += (WantHeight - CompanionHeights[Slot]) * Follow;
		CompanionTimers[Slot] -= Dt;
		if (CompanionTimers[Slot] > 0.f || !IsAlive())
		{
			continue;
		}
		const int32 Rank = CompanionLevels[Type];
		float TargetAngle = 0.f;
		float TargetHeight = 0.f;
		bool bUsed = false;
		switch (Type)
		{
		case TBData::CompFairy:
			if (Health < GetMaxHealth() - 1.f)
			{
				const float Heal = FMath::Min(2.f + 2.f * Rank, GetMaxHealth() - Health);
				Health += Heal;
				AddFloatText(PlayerAngle, PlayerHeight + 190.f, FMath::RoundToInt(Heal), 3);
				bUsed = true;
			}
			break;
		case TBData::CompPigeon:
			if (FindTarget(650.f, TargetAngle, TargetHeight))
			{
				const FVector2D To = OffsetTo(CompanionAngles[Slot], CompanionHeights[Slot], TargetAngle, TargetHeight);
				FTBProjectile Bomb;
				Bomb.Angle = CompanionAngles[Slot];
				Bomb.Height = CompanionHeights[Slot];
				Bomb.Gravity = 1200.f;
				Bomb.VelocityT = To.X / 0.8f;
				Bomb.VelocityY = (To.Y + 0.5f * 1200.f * 0.64f) / 0.8f;
				Bomb.Damage = (12.f + 8.f * Rank) * Power;
				Bomb.SplashRadius = 130.f;
				Bomb.Radius = 14.f;
				Bomb.Life = 1.1f;
				Bomb.Type = 8;
				Projectiles.Add(Bomb);
				Sfx(TEXT("swing"), 0.4f, 0.2f);
				bUsed = true;
			}
			break;
		case TBData::CompDragon:
			if (FindTarget(720.f, TargetAngle, TargetHeight))
			{
				const FVector2D Dir = OffsetTo(CompanionAngles[Slot], CompanionHeights[Slot], TargetAngle, TargetHeight).GetSafeNormal();
				FTBProjectile Fire;
				Fire.Angle = CompanionAngles[Slot];
				Fire.Height = CompanionHeights[Slot];
				Fire.VelocityT = Dir.X * 720.f;
				Fire.VelocityY = Dir.Y * 720.f;
				Fire.Damage = (7.f + 5.f * Rank) * Power;
				Fire.Radius = 16.f;
				Fire.Life = 1.6f;
				Fire.Type = 2;
				Fire.bHoming = true;
				Projectiles.Add(Fire);
				Sfx(TEXT("fireball"), 0.35f, 0.2f);
				bUsed = true;
			}
			break;
		case TBData::CompRobot:
			if (FindTarget(560.f, TargetAngle, TargetHeight))
			{
				LightningStrike(TargetAngle, TargetHeight, (9.f + 6.f * Rank) * Power);
				Mana = FMath::Min(GetMaxMana(), Mana + 3.f + 2.f * Rank);
				bUsed = true;
			}
			break;
		default:
			break;   // golem i duszek działają same z siebie
		}
		if (bUsed)
		{
			CompanionTimers[Slot] = TBData::Companions[Type].Cooldown * (1.f - 0.07f * (Rank - 1));
			CompanionPulse[Slot] = 0.35f;
		}
	}
}

// ================================================================== szalone zdarzenia i serie zabójstw

void ATBTowerGame::StartEvent(int32 Event)
{
	const TBData::FEventDef& Def = TBData::Events[Event];
	EventTimes[Event] = Def.Duration;
	LastEvent = Event;
	LastEventStart = GameTime;
	EventSpawnTimer = 1.f;
	Sfx(TEXT("event"));
	ShakeTime = FMath::Max(ShakeTime, 0.4f);
	ShakeStrength = FMath::Max(ShakeStrength, 8.f);
	RecomputeStats();
	if (Event == TBData::EventInvasion)
	{
		const int32 Here = FMath::FloorToInt(PlayerHeight / FloorSpacing);
		int32 Spawned = 0;
		for (int32 Floor = Here; Floor <= Here + 6 && Spawned < 6; ++Floor)
		{
			const FTBLedge* Ledge = Ledges.Find(Floor);
			if (Ledge && !Ledge->bFullRing)
			{
				SpawnEnemyOnFloor(*Ledge, Floor % 2 == 0 ? TBData::Bat : TBData::Imp);
				++Spawned;
			}
		}
	}
}

void ATBTowerGame::UpdateEvents(float Dt)
{
	bool bEnded = false;
	for (float& Left : EventTimes)
	{
		if (Left > 0.f)
		{
			Left -= Dt;
			bEnded |= Left <= 0.f;
		}
	}
	if (bEnded)
	{
		RecomputeStats();
	}
	const bool bCalm = IsResting() || Boss.bAlive || bInRoom || !IsAlive();
	if (!bCalm && MaxFloorReached >= 5)
	{
		NextEventIn -= Dt;
		if (NextEventIn <= 0.f)
		{
			// im wyżej, tym częściej - wysoko zdarzenia zaczynają się nakładać
			const float Height01 = FMath::Clamp(MaxFloorReached / 180.f, 0.f, 1.f);
			NextEventIn = FMath::Lerp(46.f, 13.f, Height01) * Random.FRandRange(0.8f, 1.2f) / Difficulty().EventRate;
			TArray<int32> Options;
			for (int32 Event = 0; Event < TBData::EventCount; ++Event)
			{
				if (MaxFloorReached >= TBData::Events[Event].FirstFloor && Event != LastEvent && EventTimes[Event] <= 0.f)
				{
					Options.Add(Event);
				}
			}
			if (Options.Num() > 0)
			{
				StartEvent(Options[Random.RandRange(0, Options.Num() - 1)]);
			}
		}
	}
	if (bCalm)
	{
		return;
	}
	const bool bMeteors = EventTimes[TBData::EventMeteors] > 0.f;
	const bool bGold = EventTimes[TBData::EventGoldRain] > 0.f;
	const bool bChicken = EventTimes[TBData::EventChicken] > 0.f;
	if (!bMeteors && !bGold && !bChicken)
	{
		return;
	}
	EventSpawnTimer -= Dt;
	if (EventSpawnTimer > 0.f)
	{
		return;
	}
	EventSpawnTimer = 0.24f;
	const float WalkR = GetWalkRadius();
	if (bMeteors && Random.FRand() < 0.6f)
	{
		FTBProjectile Meteor;
		Meteor.Angle = FMath::UnwindRadians(PlayerAngle + Random.FRandRange(-650.f, 650.f) / WalkR);
		Meteor.Height = PlayerHeight + 760.f;
		Meteor.VelocityT = Random.FRandRange(-160.f, 160.f);
		Meteor.VelocityY = -Random.FRandRange(420.f, 620.f);
		Meteor.Damage = 9.f * FMath::Pow(1.15f, static_cast<float>(MaxFloorReached / 100));
		Meteor.Radius = 20.f;
		Meteor.Life = 3.f;
		Meteor.Type = 2;
		Meteor.bCharged = true;
		Meteor.bFromPlayer = false;
		Projectiles.Add(Meteor);
	}
	for (int32 Index = 0; Index < 2; ++Index)
	{
		if ((Index == 0 && !bGold) || (Index == 1 && (!bChicken || Random.FRand() < 0.5f)))
		{
			continue;
		}
		FTBPickup Drop;
		Drop.Angle = FMath::UnwindRadians(PlayerAngle + Random.FRandRange(-600.f, 600.f) / WalkR);
		Drop.Height = PlayerHeight + 700.f;
		Drop.Type = Index == 0 ? 2 : 3;
		Drop.FallSpeed = Random.FRandRange(260.f, 420.f);
		Drop.Life = 4.5f;
		Drop.Seed = Random.FRandRange(0.f, 10.f);
		Pickups.Add(Drop);
	}
}

void ATBTowerGame::OnStreakKill(const FTBEnemy& Enemy)
{
	KillStreak = GameTime - LastKillTime < 4.f ? KillStreak + 1 : 1;
	LastKillTime = GameTime;
	Quip(TBQuip::Kill, 0.14f, 9.f);
	if (EventTimes[TBData::EventInvasion] > 0.f)
	{
		AddXp(FMath::RoundToInt(6.f + TBData::Enemies[Enemy.Type].Health * 0.4f));
	}
	if (KillStreak >= 2)
	{
		// seria: premia i trochę zdrowia
		AddXp(4 * KillStreak);
		Gold += KillStreak;
		Health = FMath::Min(GetMaxHealth(), Health + 1.f);
		Sfx(TEXT("streak"), 0.6f, 0.05f);
		ShakeTime = FMath::Max(ShakeTime, 0.15f);
		ShakeStrength = FMath::Max(ShakeStrength, 3.f + KillStreak);
		if (KillStreak == 5)
		{
			FuryTime = FMath::Max(FuryTime, 6.f);
			Quip(TBQuip::Streak);
		}
	}
}

// ================================================================== syreny i QTE

void ATBTowerGame::UpdateSirens()
{
	if (!IsAlive() || bInRoom || Boss.bAlive || !bGrounded || SplatTime > 0.f)
	{
		return;
	}
	for (int32 Index = 0; Index < Sirens.Num(); ++Index)
	{
		const FTBSiren& Siren = Sirens[Index];
		if (Siren.bDone)
		{
			continue;
		}
		const FVector2D To = OffsetTo(PlayerAngle, PlayerHeight, Siren.Angle, Siren.Floor * FloorSpacing);
		if (FMath::Abs(To.X) < 460.f && FMath::Abs(To.Y) < 200.f)
		{
			StartQte(Index);
			return;
		}
	}
}

void ATBTowerGame::StartQte(int32 SirenIndex)
{
	const float HeldAxis = FMath::Sign(MoveInput);
	QteKind = TBData::QteSong;
	QteSiren = SirenIndex;
	QteKeys.Reset();
	const int32 Count = FMath::Min(10, 4 + MaxFloorReached / 35);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		QteKeys.Add(static_cast<uint8>(Random.RandRange(0, 3)));   // 0 W, 1 A, 2 S, 3 D
	}
	QteIndex = 0;
	QteMisses = 0;
	QteState = 0;
	QteTimer = 1.6f;
	QteTimeMax = 1.6f;
	QteFlash = 0.f;
	bQteWon = false;
	PlayerSpeed = 0.f;
	OpenScreen(ETBMenu::Qte);
	LastQteAxis = HeldAxis;   // trzymany klawisz biegu nie liczy się jako pierwszy ruch
	Sfx(TEXT("siren_song"));
}

void ATBTowerGame::NextQteKey()
{
	if (QteIndex >= QteKeys.Num() || QteMisses >= 3)
	{
		bQteWon = QteMisses < 3;
		QteState = 2;
		QteTimer = 1.7f;
		QteTimeMax = 1.7f;
		Sfx(bQteWon ? TEXT("crit") : TEXT("siren_song"));
		return;
	}
	const float Base = FMath::Lerp(1.5f, 0.75f, FMath::Clamp(MaxFloorReached / 200.f, 0.f, 1.f));
	QteTimeMax = FMath::Max(0.55f, Base / FMath::Sqrt(Difficulty().DamageTaken));
	QteTimer = QteTimeMax;
}

void ATBTowerGame::QteAxis(float Axis)
{
	const float Direction = FMath::Abs(Axis) < 0.4f ? 0.f : FMath::Sign(Axis);
	if (OpenMenu == ETBMenu::Qte && Direction != 0.f && Direction != LastQteAxis)
	{
		QtePress(Direction < 0.f ? 1 : 3);
	}
	LastQteAxis = Direction;
}

void ATBTowerGame::QtePress(uint8 Key)
{
	if (OpenMenu == ETBMenu::Qte && QteKind != TBData::QteSong)
	{
		PlayQteKind(Key);
		return;
	}
	if (OpenMenu != ETBMenu::Qte || QteState != 1 || Key > 3 || QteIndex >= QteKeys.Num())
	{
		return;
	}
	if (QteKeys[QteIndex] == Key)
	{
		QteFlash = 0.3f;
		Sfx(TEXT("qte_ok"), 0.8f, 0.03f);
	}
	else
	{
		QteFlash = -0.3f;
		++QteMisses;
		Sfx(TEXT("qte_bad"));
	}
	++QteIndex;
	NextQteKey();
}

void ATBTowerGame::UpdateQte(float Dt)
{
	QteFlash = QteFlash > 0.f ? FMath::Max(0.f, QteFlash - Dt) : FMath::Min(0.f, QteFlash + Dt);
	QteTimer -= Dt;
	if (QteKind != TBData::QteSong)
	{
		UpdateQteKind(Dt);
		return;
	}
	if (QteTimer > 0.f)
	{
		return;
	}
	if (QteState == 0)
	{
		QteState = 1;
		NextQteKey();
		return;
	}
	if (QteState == 1)
	{
		// za wolno
		QteFlash = -0.3f;
		++QteMisses;
		++QteIndex;
		Sfx(TEXT("qte_bad"));
		NextQteKey();
		return;
	}

	// koniec walki z syreną
	OpenMenu = ETBMenu::None;
	bAttackHeld = false;
	MoveInput = 0.f;
	float SirenAngle = PlayerAngle;
	float SirenHeight = PlayerHeight;
	if (Sirens.IsValidIndex(QteSiren))
	{
		Sirens[QteSiren].bDone = true;
		SirenAngle = Sirens[QteSiren].Angle;
		SirenHeight = Sirens[QteSiren].Floor * FloorSpacing;
	}
	if (bQteWon)
	{
		const bool bPerfect = QteMisses == 0;
		const int32 Reward = FMath::RoundToInt((35.f + MaxFloorReached) * (bPerfect ? 1.6f : 1.f) * (1.f + Stat(TBData::GoldFind) / 100.f));
		Gold += Reward;
		AddXp(50 + 6 * MaxFloorReached);
		AddFloatText(SirenAngle, SirenHeight + 160.f, Reward, 1);
		SpawnCoins(14, SirenAngle, SirenHeight + 80.f);
		SpawnStars(24, SirenAngle, SirenHeight + 90.f);
		if (bPerfect)
		{
			const int32 Can = Random.RandRange(0, TBData::EnergyTypes - 1);
			EnergyCans[Can] = FMath::Min(TBData::MaxCansPerType, EnergyCans[Can] + 1);
			SelectedEnergy = Can;
			ShowMessage(FString::Printf(TEXT("BEZBŁĘDNIE! Syrena zostawia puszkę: %s"), TBData::Energies[Can].Name));
		}
		else
		{
			ShowMessage(TEXT("Syrena ucieka z płaczem do morza. Skąd tu morze?"));
		}
		InvulnerableTime = FMath::Max(InvulnerableTime, 1.f);
		Speak(TEXT("Fałszowała."));
	}
	else
	{
		InvulnerableTime = 0.f;
		HurtPlayer(GetMaxHealth() * 0.2f, SirenAngle >= PlayerAngle ? -1.f : 1.f);
		if (IsAlive())
		{
			// oszołomiony spadasz przez platformę
			DropFloor = GroundFloor;
			DropTime = GroundFloor > AbyssFloor ? 0.5f : 0.f;
			PlayerVelocityY = -150.f;
			ShowMessage(TEXT("Zahipnotyzowała cię i zrzuciła z platformy!"));
		}
	}
}

// ================================================================== boss: Król Strzelców

void ATBTowerGame::KickBall(float SpeedT, float SpeedY, float BallGravity)
{
	int32 Balls = 0;
	for (const FTBProjectile& Shot : Projectiles)
	{
		Balls += Shot.Type == 12 ? 1 : 0;
	}
	if (Balls >= 6)
	{
		return;
	}
	FTBProjectile Ball;
	Ball.Angle = FMath::UnwindRadians(Boss.Angle + FMath::Sign(SpeedT) * 70.f / GetWalkRadius());
	Ball.Height = Boss.Floor * FloorSpacing + 60.f;
	Ball.VelocityT = SpeedT;
	Ball.VelocityY = SpeedY;
	Ball.Gravity = BallGravity;
	Ball.Damage = Boss.Damage;
	Ball.Radius = 26.f;
	Ball.Life = 6.5f;       // wystarczy, żeby obiec całą wieżę i wrócić zza pleców
	Ball.Type = 12;
	Ball.bFromPlayer = false;
	Projectiles.Add(Ball);
	Sfx(TEXT("kick"), 1.f, 0.08f);
}

void ATBTowerGame::ScoreGoal()
{
	if (!Boss.bAlive || Boss.Type != TBData::Footballer)
	{
		return;
	}
	++Goals;
	GoalTime = GameTime;
	ExposeBoss(5.f, TEXT("GOOOL!"));
	SlowMotionTime = FMath::Max(SlowMotionTime, 0.5f);
	ShakeTime = 0.5f;
	ShakeStrength = 12.f;
	SpawnStars(24, Boss.Angle, BossCenterHeight() + 60.f);
	Sfx(TEXT("goal"));
	Speak(TEXT("GOOOL!"));
}

void ATBTowerGame::UpdateFootballer(float Dt, const FVector2D& ToPlayer, float TowardPlayer, bool bPhaseTwo, float Pace)
{
	const float WalkR = GetWalkRadius();
	const float Gap = FMath::Abs(static_cast<float>(ToPlayer.X));
	if (Boss.State != 2 && !(Boss.State == 3 && Boss.Attack == 1))
	{
		Boss.bFacingRight = TowardPlayer > 0.f;
	}
	if (Boss.State == 0)
	{
		// trzyma dystans strzelecki
		const float Move = Gap > 620.f ? 1.f : (Gap < 380.f ? -1.f : 0.f);
		Boss.Angle = FMath::UnwindRadians(Boss.Angle + TowardPlayer * Move * 190.f * Pace / WalkR * Dt);
		if (Boss.StateTime <= 0.f)
		{
			++Boss.AttackCounter;
			uint8 Next = static_cast<uint8>(Boss.AttackCounter % 3);   // 1 lob, 2 wślizg, 0 strzał po ziemi
			if (bPhaseTwo && Boss.AttackCounter % 4 == 0)
			{
				Next = 3;   // hat-trick
			}
			SetBossState(1, Next);
			Boss.StateTime = Next == 3 ? 0.95f : 0.65f;
			if (Next == 3)
			{
				Sfx(TEXT("whistle"), 0.8f);
				ShowMessage(TEXT("Szykuje HAT-TRICK!"));
			}
		}
	}
	else if (Boss.State == 1 && Boss.StateTime <= 0.f)
	{
		if (Boss.Attack == 2)
		{
			Boss.Direction = TowardPlayer;
			SetBossState(2, 2);
			Boss.StateTime = 0.85f;
			Sfx(TEXT("slide"));
			return;
		}
		if (Boss.Attack == 1)
		{
			const float Flight = 1.15f;
			const float BallGravity = 1500.f;
			KickBall(static_cast<float>(ToPlayer.X) / Flight, 0.5f * BallGravity * Flight, BallGravity);
		}
		else if (Boss.Attack == 3)
		{
			KickBall(TowardPlayer * 560.f, 420.f, 1300.f);
			KickBall(TowardPlayer * 820.f, 160.f, 1300.f);
			KickBall(TowardPlayer * 1050.f, 640.f, 1300.f);
		}
		else
		{
			KickBall(TowardPlayer * 860.f * Pace, 180.f, 1300.f);
		}
		SetBossState(3, 0);
		Boss.StateTime = 0.7f;
	}
	else if (Boss.State == 2)
	{
		Boss.Angle = FMath::UnwindRadians(Boss.Angle + Boss.Direction * 820.f * Pace / WalkR * Dt);
		if (Boss.StateTime <= 0.f)
		{
			SetBossState(3, 0);
			Boss.StateTime = 0.9f;
		}
	}
	else if (Boss.State == 3 && Boss.StateTime <= 0.f)
	{
		SetBossState(0);
		Boss.StateTime = 1.2f / Pace;
	}
}

// ================================================================== rozmowy i relacje

bool ATBTowerGame::HasNewTalk(int32 Npc) const
{
	if (Npc == 0)
	{
		return !bWandererTalked;
	}
	const FTBCheckpoint* Checkpoint = Checkpoints.Find(LastCheckpointFloor);
	return Checkpoint && !(Checkpoint->TalkedMask & (1u << Npc));
}

bool ATBTowerGame::TryStartDialog(int32 Npc)
{
	if (!HasNewTalk(Npc))
	{
		return false;
	}
	if (Glory <= -30 && Npc != 0)
	{
		static const TCHAR* Insults[] = { TEXT("Kup i idź. Widziałem, co zrobiłeś."), TEXT("Nie mam o czym z tobą gadać, potworze."), TEXT("Ręce ci się nie domyły. Od krwi.") };
		ShowMessage(Insults[Random.RandRange(0, 2)]);
		return false;
	}
	if (Npc == 0)
	{
		bWandererTalked = true;
	}
	else if (FTBCheckpoint* Checkpoint = Checkpoints.Find(LastCheckpointFloor))
	{
		Checkpoint->TalkedMask |= 1u << Npc;
	}
	for (int32 Pass = 0; Pass < 2; ++Pass)
	{
		TArray<int32> Options;
		for (int32 Index = 0; Index < TBData::DialogCount; ++Index)
		{
			const TBData::FDialog& Dialog = TBData::Dialogs[Index];
			if (Dialog.Npc == Npc && Relations[Npc] >= Dialog.MinRelation && Relations[Npc] <= Dialog.MaxRelation && !(UsedDialogs & (1u << Index)))
			{
				Options.Add(Index);
				if (Dialog.MinRelation > -100 || Dialog.MaxRelation < 100)
				{
					Options.Add(Index);   // rozmowy zależne od relacji trafiają się częściej
					Options.Add(Index);
				}
			}
		}
		if (Options.Num() > 0)
		{
			CurrentDialog = Options[Random.RandRange(0, Options.Num() - 1)];
			UsedDialogs |= 1u << CurrentDialog;
			DialogReply = -1;
			DialogDelta = 0;
			OpenScreen(ETBMenu::Dialog);
			return true;
		}
		// wszystko już obgadane - tematy wracają
		for (int32 Index = 0; Index < TBData::DialogCount; ++Index)
		{
			if (TBData::Dialogs[Index].Npc == Npc)
			{
				UsedDialogs &= ~(1u << Index);
			}
		}
	}
	return false;
}

bool ATBTowerGame::CanChoose(int32 Choice) const
{
	if (CurrentDialog < 0 || Choice < 0 || Choice > 2)
	{
		return false;
	}
	const TBData::FDialogChoice& Pick = TBData::Dialogs[CurrentDialog].Choices[Choice];
	return !(Pick.Effect == TBData::FxGold && Pick.Amount < 0 && Gold < -Pick.Amount);
}

void ATBTowerGame::ChooseDialog(int32 Choice)
{
	if (DialogReply >= 0)
	{
		return;
	}
	if (!CanChoose(Choice))
	{
		Sfx(TEXT("error"));
		return;
	}
	const TBData::FDialog& Dialog = TBData::Dialogs[CurrentDialog];
	const TBData::FDialogChoice& Pick = Dialog.Choices[Choice];
	DialogReply = Choice;
	DialogDelta = Pick.Relation;
	Relations[Dialog.Npc] = FMath::Clamp(Relations[Dialog.Npc] + Pick.Relation, -100, 100);
	if (Pick.OtherNpc >= 0)
	{
		Relations[Pick.OtherNpc] = FMath::Clamp(Relations[Pick.OtherNpc] + Pick.OtherRelation, -100, 100);
	}
	Sfx(Pick.Relation >= 0 ? TEXT("qte_ok") : TEXT("qte_bad"));
	switch (Pick.Effect)
	{
	case TBData::FxGold:
		Gold = FMath::Max(0, Gold + Pick.Amount);
		WQGoldLast = Gold;
		Sfx(TEXT("coin"));
		break;
	case TBData::FxHeal:
		Health = FMath::Min(GetMaxHealth(), Health + Pick.Amount);
		break;
	case TBData::FxHurt:
		Health = FMath::Max(1.f, Health - Pick.Amount);
		HurtFlash = 0.25f;
		Sfx(TEXT("hurt"));
		break;
	case TBData::FxXp:
		AddXp(Pick.Amount + 2 * MaxFloorReached);
		break;
	case TBData::FxPotion:
		Potions = FMath::Min(GetMaxPotions(), Potions + Pick.Amount);
		break;
	case TBData::FxEnergy:
		EnergyCans[Pick.Amount] = FMath::Min(TBData::MaxCansPerType, EnergyCans[Pick.Amount] + 1);
		SelectedEnergy = Pick.Amount;
		break;
	case TBData::FxSkillPoint:
		SkillPoints += Pick.Amount;
		break;
	case TBData::FxItem:
		GrantLoot(FMath::Max(1, MaxFloorReached), false);
		break;
	case TBData::FxSympathy:
		Sympathy += Pick.Amount;
		break;
	default:
		break;
	}
	RecomputeStats();
}

void ATBTowerGame::FinishDialog()
{
	const int32 Npc = CurrentDialog >= 0 ? TBData::Dialogs[CurrentDialog].Npc : -1;
	CurrentDialog = -1;
	DialogReply = -1;
	OpenMenu = ETBMenu::None;
	OpenNpcScreen(Npc);
}

void ATBTowerGame::OpenNpcScreen(int32 Npc)
{
	static const ETBMenu Screens[TBData::RelationCount] = { ETBMenu::Wanderer, ETBMenu::Shop, ETBMenu::Wizard, ETBMenu::Roulette, ETBMenu::Master,
		ETBMenu::WeaponShop, ETBMenu::ArmorShop, ETBMenu::SpellShop, ETBMenu::Shelter };
	if (Npc >= 0 && Npc < TBData::RelationCount)
	{
		OpenScreen(Screens[Npc]);
	}
}
