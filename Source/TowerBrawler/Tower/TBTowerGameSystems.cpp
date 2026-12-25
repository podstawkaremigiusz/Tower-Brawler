// Tower Brawler – systemy RPG: mocny atak, ataki specjalne, statystyki, ekwipunek i łupy,
// poziomy, zlecenia, mikstury, ruletka i menu.
#include "TBTowerGame.h"

#include "TBAudio.h"
#include "TBGameMode.h"

#include "Engine/World.h"

namespace
{
	int32 SysStageOf(int32 Floor) { return Floor / 100 + 1; }
	float SysGoldScale(int32 Floor) { return 0.9f * FMath::Pow(1.16f, Floor / 75.f); }
}

// ================================================================== dźwięk

void ATBTowerGame::Sfx(const TCHAR* Name, float Volume, float Jitter) const
{
	if (UTBAudio* Audio = UTBAudio::Get(this))
	{
		Audio->Play(FName(Name), Volume, Jitter);
	}
}

// ================================================================== menu

void ATBTowerGame::OpenScreen(ETBMenu Menu)
{
	if (Menu == ETBMenu::Settings || Menu == ETBMenu::Help)
	{
		if (OpenMenu == ETBMenu::Title || OpenMenu == ETBMenu::Pause)
		{
			SettingsReturn = OpenMenu;
		}
		else if (OpenMenu == ETBMenu::None)
		{
			SettingsReturn = ETBMenu::Pause;
		}
	}
	OpenMenu = Menu;
	bAttackHeld = false;
	bBlocking = false;
	bChargingAttack = false;
	AttackCharge = 0.f;
	bChargingJump = false;
	MoveInput = 0.f;
}

void ATBTowerGame::ToggleScreen(ETBMenu Menu)
{
	if (OpenMenu == Menu)
	{
		CloseMenu();
	}
	else if (OpenMenu == ETBMenu::None || OpenMenu == ETBMenu::Inventory || OpenMenu == ETBMenu::Wizard || OpenMenu == ETBMenu::Classes || OpenMenu == ETBMenu::Abilities || OpenMenu == ETBMenu::Lesson)
	{
		OpenScreen(Menu);
	}
}

void ATBTowerGame::CloseMenu()
{
	if (OpenMenu == ETBMenu::Death)
	{
		return;   // z tego okna wychodzi się tylko wyborem
	}
	if (OpenMenu == ETBMenu::Lesson)
	{
		CloseLesson();
		return;
	}
	if (OpenMenu == ETBMenu::CaseOpen)
	{
		ClaimCase();   // zamknięcie okna odbiera przedmiot (ale nie w trakcie losowania)
		return;
	}
	if (OpenMenu == ETBMenu::Title || (OpenMenu == ETBMenu::Roulette && (bRouletteSpinning || bDiceRolling || IsGameRunning() || BJState == 1 || BJState == 2)))
	{
		return;
	}
	if (OpenMenu == ETBMenu::Riddle)
	{
		RiddleCooldown = 4.f;   // sfinks daje chwilę oddechu, zanim zapyta znowu
	}
	OpenMenu = ETBMenu::None;
	bAttackHeld = false;
	MoveInput = 0.f;
}

void ATBTowerGame::LeaveTitle()
{
	RecomputeStats();   // wybrany poziom trudności zmienia nagrody
	BeginRun();
	bBriefingPending = bStory ? bBriefingPending : MaxFloorReached == 0;
	if (IsMenuOpen() && OpenMenu != ETBMenu::Title)
	{
		return;   // fabuła zaczęła się od sceny
	}
	// na start od razu wybierasz pierwszą klasę (jak w diep.io)
	OpenMenu = CanPromote() ? ETBMenu::Classes : ETBMenu::None;
}

void ATBTowerGame::HandleEscape()
{
	switch (OpenMenu)
	{
	case ETBMenu::Settings:
	case ETBMenu::Help:
		OpenMenu = SettingsReturn;
		break;
	case ETBMenu::Title:
	case ETBMenu::Qte:
	case ETBMenu::Victory:
		break;
	case ETBMenu::Scene:
		SkipScene();
		break;
	case ETBMenu::Pause:
		CloseMenu();
		break;
	case ETBMenu::None:
		OpenScreen(ETBMenu::Pause);
		break;
	default:
		CloseMenu();
		break;
	}
}

// ================================================================== statystyki

void ATBTowerGame::RecomputeStats()
{
	FMemory::Memzero(CachedStats, sizeof(CachedStats));
	CachedFlags = 0;
	RefreshWeaponDefs();
	auto AddStat = [this](uint8 Id, float Value)
	{
		if (Id < TBData::StatCount)
		{
			CachedStats[Id] += Value;
		}
	};
	CachedKeys = 0;
	for (int32 Skill = 0; Skill < TBData::TreeNodeCount; ++Skill)
	{
		if (!Allocated[Skill])
		{
			continue;
		}
		if (Skill >= TBData::SkillCount)
		{
			// małe węzły, koła i kamienie węgielne
			const TBData::FTreeNode& Node = TBData::TreeNodes[Skill];
			AddStat(Node.Stat1, Node.Value1);
			AddStat(Node.Stat2, Node.Value2);
			CachedKeys |= Node.Key;
			continue;
		}
		// umiejętności z gałęzi broni działają tylko, gdy ta broń jest w ręku
		const int32 Weapon = TBData::SkillWeapon(Skill);
		if (Weapon >= 0 && Weapon != CurrentWeapon)
		{
			continue;
		}
		// umiejętności klasy działają tylko w jej drodze
		const int32 Family = TBData::SkillFamily(Skill);
		if (Family > 0 && Family != GetClassFamily())
		{
			continue;
		}
		const TBData::FSkillDef& Def = TBData::Skills[Skill];
		AddStat(Def.Stat1, Def.Value1);
		AddStat(Def.Stat2, Def.Value2);
		CachedFlags |= Def.Flags;
	}
	// sympatia uratowanych zwierzaków
	AddStat(TBData::GoldFind, 2.f * Sympathy);
	AddStat(TBData::XpGain, 2.f * Sympathy);
	// poziom trudności, energetyki, disco, duszek i dobre relacje
	const float ExtraReward = (Difficulty().Reward - 1.f) * 100.f;
	AddStat(TBData::GoldFind, ExtraReward + 0.15f * FMath::Max(0, Relations[3]));
	AddStat(TBData::XpGain, ExtraReward + 0.15f * FMath::Max(0, Relations[2]));
	AddStat(TBData::CritChance, 0.08f * FMath::Max(0, Relations[4]));
	AddStat(TBData::JumpPower, 0.06f * FMath::Max(0, Relations[0]));
	for (int32 Type = 0; Type < TBData::EnergyTypes; ++Type)
	{
		if (EnergyTimes[Type] > 0.f)
		{
			const TBData::FEnergyDef& Def = TBData::Energies[Type];
			AddStat(Def.Stat1, Def.Value1);
			AddStat(Def.Stat2, Def.Value2);
			AddStat(Def.Stat3, Def.Value3);
		}
	}
	AddStat(TBData::LifeSteal, 3.f * DarkBoosts[2]);
	AddStat(TBData::AttackSpeed, 6.f * DarkBoosts[3]);
	if (BeastTime > 0.f)
	{
		AddStat(TBData::MeleeDamage, 90.f);
		AddStat(TBData::RangedDamage, 90.f);
		AddStat(TBData::MoveSpeed, 30.f);
		AddStat(TBData::LifeSteal, 8.f);
	}
	if (EnergyCrash > 0.f)
	{
		AddStat(TBData::MoveSpeed, -25.f);
	}
	if (EventTimes[TBData::EventDisco] > 0.f)
	{
		AddStat(TBData::MoveSpeed, 25.f);
		AddStat(TBData::AttackSpeed, 35.f);
	}
	if (IsCompanionActive(TBData::CompGhost))
	{
		AddStat(TBData::GoldFind, 10.f + 8.f * CompanionLevels[TBData::CompGhost]);
		AddStat(TBData::PickupRange, 60.f + 30.f * CompanionLevels[TBData::CompGhost]);
	}
	// klasy z całej drogi (Nowicjusz -> klasa -> specjalizacja -> mistrzostwo) sumują się
	for (int32 Tier = 0; Tier < 4; ++Tier)
	{
		if (ClassPath[Tier] >= 0)
		{
			const TBData::FClassDef& Def = TBData::Classes[ClassPath[Tier]];
			AddStat(Def.Stat1, Def.Value1);
			AddStat(Def.Stat2, Def.Value2);
			AddStat(Def.Stat3, Def.Value3);
			CachedFlags |= Def.Flags;
		}
	}
	for (const FTBItem& Item : Equipped)
	{
		if (!Item.bValid || !IsItemUsable(Item) || (Item.Slot == TBData::OffHand && IsOffhandStowed()))
		{
			continue;   // przedmiot innej klasy i broń schowana za pasem nic nie dają
		}
		for (int32 Index = 0; Index < 3; ++Index)
		{
			AddStat(Item.StatIds[Index], Item.StatValues[Index] * (Item.StatValues[Index] > 0.f ? 1.f + 0.08f * Item.Plus : 1.f));
		}
		CachedFlags |= Item.Flags;
	}
	// komplety specjalizacji: dwie części, trzy części
	const int32 Spec = GetSpecClass() - TBData::Guardian;
	if (Spec >= 0 && Spec < TBData::SpecCount)
	{
		const int32 Pieces = GetSetPieces(Spec);
		const TBData::FSetDef& Set = TBData::Sets[Spec];
		if (Pieces >= 2)
		{
			AddStat(Set.Stat2, Set.Value2);
		}
		if (Pieces >= 3)
		{
			AddStat(Set.Stat3, Set.Value3);
			CachedFlags |= Set.Flags3;
		}
	}
	// runy w broni, którą trzymasz
	AddStat(TBData::LifeSteal, 2.f * CountRune(TBData::RuneBlood));
	AddStat(TBData::CritChance, 6.f * CountRune(TBData::RuneEye));
	AddStat(TBData::CritDamage, 15.f * CountRune(TBData::RuneEye));
	AddStat(TBData::AttackSpeed, 8.f * CountRune(TBData::RuneWind));
	AddStat(TBData::SkillHaste, 3.f * CountRune(TBData::RuneWind));
	if (HasKey(TBData::KeyTitan))
	{
		AddStat(TBData::Armor, 10.f);
		AddStat(TBData::MoveSpeed, -15.f);
	}
	Potions = FMath::Min(Potions, GetMaxPotions());
	Health = FMath::Min(Health, GetMaxHealth());
}

float ATBTowerGame::GetCritChance() const
{
	return HasKey(TBData::KeyCalm) ? 0.f : FMath::Clamp(0.05f + (Stat(TBData::CritChance) + GetModelDef(CurrentWeapon).CritBonus) / 100.f, 0.f, 0.8f);
}

float ATBTowerGame::GetCritMultiplier() const
{
	return 2.f + (Stat(TBData::CritDamage) + GetModelDef(CurrentWeapon).CritDamageBonus) / 100.f;
}

float ATBTowerGame::GetRunSpeedMax() const
{
	// combo rozpędza: im dłuższe, tym szybciej biegniesz (do +25%)
	return MaxRunSpeed * (1.f + Stat(TBData::MoveSpeed) / 100.f) * (1.f + FMath::Min(0.25f, 0.012f * CurrentCombo));
}

float ATBTowerGame::WeaponDamage(int32 Weapon) const
{
	return ActiveDefs[Weapon].Damage * DamageMultiplier(ActiveDefs[Weapon].bMelee);
}

// ================================================================== mocny atak

void ATBTowerGame::PressAttack()
{
	if (IsMenuOpen() || !IsAlive())
	{
		return;
	}
	// Atak rusza dopiero po puszczeniu: klik = szybki atak, przytrzymanie = ładowanie mocnego.
	if (bBlocking)
	{
		return;
	}
	bAttackHeld = true;
	AttackHoldTime = 0.f;
}

void ATBTowerGame::ReleaseAttack()
{
	if (!bAttackHeld)
	{
		return;
	}
	bAttackHeld = false;
	const float Power = bChargingAttack ? AttackCharge : 0.f;
	bChargingAttack = false;
	AttackCharge = 0.f;
	const bool bBusy = !IsAlive() || IsMenuOpen() || DashTime > 0.f || SplatTime > 0.f || DrinkTime > 0.f || SpecialTime > 0.f || SlideTime > 0.f;
	if (bBusy)
	{
		return;
	}
	if (Power >= 0.25f)
	{
		PerformAttack(Power);
	}
	else if (AttackCooldown <= 0.f)
	{
		PerformAttack(0.f);
	}
}

void ATBTowerGame::UpdateCharge(float Dt)
{
	if (!bAttackHeld)
	{
		return;
	}
	AttackHoldTime += Dt;
	const bool bBusy = !IsAlive() || DashTime > 0.f || SplatTime > 0.f || DrinkTime > 0.f || SpecialTime > 0.f || SlideTime > 0.f;
	if (bBusy)
	{
		bChargingAttack = false;
		AttackCharge = 0.f;
		return;
	}
	if (!bChargingAttack && AttackHoldTime > 0.22f)
	{
		bChargingAttack = true;
		AttackCharge = 0.f;
		bChargeReadyPlayed = false;
		Sfx(TEXT("charge"), 0.6f, 0.f);
	}
	if (!bChargingAttack)
	{
		return;
	}
	const float Speed = (1.f + Stat(TBData::ChargeSpeed) / 100.f) / FMath::Max(0.1f, ChargeAttackTime);
	AttackCharge = FMath::Min(1.f, AttackCharge + Dt * Speed);
	if (AttackCharge >= 1.f && !bChargeReadyPlayed)
	{
		bChargeReadyPlayed = true;
		Sfx(TEXT("charge_ready"));
		SpawnStars(6, PlayerAngle, PlayerHeight + 110.f);
	}
	if (FMath::Abs(AimDirection.X) > 0.05f)
	{
		bFacingRight = AimDirection.X > 0.f;
	}
	// iskry zbierające się wokół broni
	if (Random.FRand() < Dt * 40.f)
	{
		FTBParticle Spark;
		const float A = Random.FRandRange(0.f, 2.f * PI);
		const float R = Random.FRandRange(60.f, 110.f);
		Spark.Angle = FMath::UnwindRadians(PlayerAngle + FMath::Cos(A) * R / GetWalkRadius());
		Spark.Height = PlayerHeight + 90.f + FMath::Sin(A) * R;
		Spark.Radius = GetWalkRadius() + 12.f;
		Spark.AngularVelocity = -FMath::Cos(A) * R * 3.f / GetWalkRadius();
		Spark.VerticalVelocity = -FMath::Sin(A) * R * 3.f;
		Spark.MaxLife = Spark.Life = 0.3f;
		Spark.StartSize = 16.f + 14.f * AttackCharge;
		Spark.EndSize = 4.f;
		Spark.Color = AttackCharge >= 1.f ? FLinearColor(1.f, 0.85f, 0.3f, 1.f) : FLinearColor(0.5f, 0.8f, 1.f, 1.f);
		Spark.Type = 8;
		Particles.Add(Spark);
	}
}

// ================================================================== ataki specjalne

float ATBTowerGame::GetSpecialCooldownMax() const
{
	return TBData::Specials[CurrentWeapon].Cooldown * FMath::Max(0.3f, 1.f - Stat(TBData::SpecialCooldown) / 100.f);
}

void ATBTowerGame::PressSpecial()
{
	if (IsMenuOpen() || !IsAlive() || SplatTime > 0.f || DrinkTime > 0.f || SpecialTime > 0.f)
	{
		return;
	}
	if (!HasSpecial(CurrentWeapon))
	{
		ShowMessage(FString::Printf(TEXT("%s nie ma jeszcze ataku specjalnego. Naucz się \"%s\" w drzewku (T)."),
			TBData::Weapons[CurrentWeapon].Name, TBData::Skills[TBData::WeaponSkill(CurrentWeapon, 0)].Name));
		Sfx(TEXT("error"));
		return;
	}
	if (SpecialCooldown > 0.f)
	{
		ShowMessage(FString::Printf(TEXT("Atak specjalny odnawia się: %.1f s"), SpecialCooldown));
		Sfx(TEXT("error"), 0.5f);
		return;
	}
	const bool bPlus = HasFlag(TBData::FlagSpecialPlus);
	SpecialWeapon = CurrentWeapon;
	SpecialCount = 0;
	SpecialTick = 0.f;
	SpinAngle = 0.f;
	bChargingAttack = false;
	AttackCharge = 0.f;
	SpecialTarget = AimDirection * AimDistance;
	SpecialCooldown = GetSpecialCooldownMax();
	switch (SpecialWeapon)
	{
	case TBData::Fists:
		SpecialTime = bPlus ? 1.f : 0.6f;
		Speak(TEXT("Ora ora ora!"));
		break;
	case TBData::Axe:
		SpecialTime = bPlus ? 2.f : 1.3f;
		Speak(TEXT("Wiiir!"));
		break;
	case TBData::Bow:
		SpecialTime = 0.9f;
		Sfx(TEXT("shoot_bow"));
		break;
	case TBData::Wand:
		SpecialTime = bPlus ? 1.f : 0.35f;
		Speak(TEXT("Meteor!"));
		break;
	default:
		SpecialTime = 0.3f;
		break;
	}
	QuestEvent(5, 0, 1);
	// każdy atak specjalny ma własną animację
	const bool bAtTarget = SpecialWeapon == TBData::Bow || SpecialWeapon == TBData::Wand;
	const float AimRotation = FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(-AimDirection.Y), static_cast<float>(AimDirection.X)));
	if (bAtTarget)
	{
		SpawnAnim(TBData::AnimSpecialFirst + SpecialWeapon, PlayerAngle + static_cast<float>(SpecialTarget.X) / GetWalkRadius(), PlayerHeight + 82.f + static_cast<float>(SpecialTarget.Y), 420.f, 1.f, false);
	}
	else
	{
		SpawnAnim(TBData::AnimSpecialFirst + SpecialWeapon, PlayerAngle, PlayerHeight + 82.f, SpecialWeapon == TBData::Axe ? 460.f : 380.f, FMath::Max(0.45f, SpecialTime), true,
			SpecialWeapon == TBData::Axe ? 0.f : AimRotation);
	}
}

void ATBTowerGame::UpdateSpecial(float Dt)
{
	SpecialCooldown = FMath::Max(0.f, SpecialCooldown - Dt);
	if (SpecialTime <= 0.f)
	{
		return;
	}
	const int32 ShotsBefore = Projectiles.Num();
	HitSpell = -3;   // atak F też łamie gardę, choć słabiej niż umiejętności
	SpecialTime -= Dt;
	SpecialTick -= Dt;
	const bool bPlus = HasFlag(TBData::FlagSpecialPlus);
	const float WalkR = GetWalkRadius();
	const float ChestHeight = PlayerHeight + 82.f;

	switch (SpecialWeapon)
	{
	case TBData::Fists:
	{
		const int32 Total = bPlus ? 10 : 6;
		if (SpecialTick <= 0.f && SpecialCount < Total)
		{
			SpecialTick = (bPlus ? 1.f : 0.6f) / Total;
			++SpecialCount;
			const bool bLast = SpecialCount == Total;
			const float Wobble = Random.FRandRange(-0.25f, 0.25f);
			const FVector2D Dir(AimDirection.X * FMath::Cos(Wobble) - AimDirection.Y * FMath::Sin(Wobble),
				AimDirection.X * FMath::Sin(Wobble) + AimDirection.Y * FMath::Cos(Wobble));
			MeleeStrike(bLast ? 1.6f : 0.75f, bPlus ? 1.35f : 1.15f, 110.f, bLast ? 3.f : 0.5f, Dir, bLast);
			AttackAnimTime = 0.09f;
		}
		break;
	}
	case TBData::Axe:
	{
		SpinAngle += Dt * (bPlus ? 1100.f : 900.f);
		if (SpecialTick <= 0.f)
		{
			SpecialTick = bPlus ? 0.16f : 0.22f;
			const float Rad = FMath::DegreesToRadians(SpinAngle);
			MeleeStrike(0.9f, 1.25f, 360.f, 0.8f, FVector2D(FMath::Cos(Rad), FMath::Sin(Rad)), false);
		}
		break;
	}
	case TBData::Bow:
	{
		const int32 Total = bPlus ? 18 : 10;
		if (SpecialTick <= 0.f && SpecialCount < Total)
		{
			SpecialTick = 0.7f / Total;
			++SpecialCount;
			FTBProjectile Arrow;
			Arrow.Angle = FMath::UnwindRadians(PlayerAngle + (SpecialTarget.X + Random.FRandRange(-180.f, 180.f)) / WalkR);
			Arrow.Height = ChestHeight + SpecialTarget.Y + 760.f;
			Arrow.VelocityT = Random.FRandRange(-60.f, 60.f);
			Arrow.VelocityY = -1500.f;
			Arrow.Gravity = 600.f;
			Arrow.Damage = WeaponDamage(TBData::Bow) * 1.1f;
			Arrow.Radius = 14.f;
			Arrow.Pierce = 1 + FMath::RoundToInt(Stat(TBData::Pierce));
			Arrow.Life = 1.4f;
			Arrow.Type = 0;
			Arrow.bFromPlayer = true;
			Projectiles.Add(Arrow);
			if (SpecialCount % 3 == 1)
			{
				Sfx(TEXT("shoot_bow"), 0.5f, 0.2f);
			}
		}
		break;
	}
	case TBData::Wand:
	{
		const int32 Total = bPlus ? 3 : 1;
		if (SpecialTick <= 0.f && SpecialCount < Total)
		{
			SpecialTick = 0.3f;
			const float Offset = (SpecialCount - (Total - 1) * 0.5f) * 240.f;
			++SpecialCount;
			FTBProjectile Meteor;
			Meteor.Angle = FMath::UnwindRadians(PlayerAngle + (SpecialTarget.X + Offset - 220.f) / WalkR);
			Meteor.Height = ChestHeight + SpecialTarget.Y + 900.f;
			Meteor.VelocityT = 300.f;
			Meteor.VelocityY = -1250.f;
			Meteor.Damage = WeaponDamage(TBData::Wand) * 3.4f;
			Meteor.Radius = 42.f;
			Meteor.SplashRadius = 230.f * (1.f + Stat(TBData::SplashRadius) / 100.f);
			Meteor.Life = 1.2f;
			Meteor.Type = 2;
			Meteor.bFromPlayer = true;
			Meteor.bCharged = true;
			Projectiles.Add(Meteor);
			Sfx(TEXT("fireball"));
		}
		break;
	}
	default:  // kusza: bełt burzy
	{
		if (SpecialCount == 0)
		{
			++SpecialCount;
			FTBProjectile Bolt;
			Bolt.Angle = FMath::UnwindRadians(PlayerAngle + AimDirection.X * 40.f / WalkR);
			Bolt.Height = ChestHeight + AimDirection.Y * 40.f;
			Bolt.VelocityT = AimDirection.X * 3200.f;
			Bolt.VelocityY = AimDirection.Y * 3200.f;
			Bolt.Damage = WeaponDamage(TBData::Crossbow) * 4.f;
			Bolt.Radius = 26.f;
			Bolt.Pierce = 99;
			Bolt.Life = 0.7f;
			Bolt.Type = 6;
			Bolt.bFromPlayer = true;
			Bolt.bCharged = true;
			Projectiles.Add(Bolt);
			Sfx(TEXT("thunder"), 0.7f);
			Sfx(TEXT("shoot_bolt"));
			ShakeTime = 0.2f;
			ShakeStrength = 6.f;
		}
		break;
	}
	}
	for (int32 Index = ShotsBefore; Index < Projectiles.Num(); ++Index)
	{
		Projectiles[Index].Spell = -3;
	}
	HitSpell = -1;
	if (SpecialTime <= 0.f)
	{
		SpinAngle = 0.f;
	}
}

// ================================================================== mikstury i łupy

void ATBTowerGame::DrinkPotion()
{
	if (IsMenuOpen() || !IsAlive() || DrinkTime > 0.f)
	{
		return;
	}
	if (Potions <= 0)
	{
		ShowMessage(TEXT("Brak mikstur! Kupisz je u sprzedawcy."));
		Sfx(TEXT("error"));
		return;
	}
	if (Health >= GetMaxHealth() - 0.5f)
	{
		ShowMessage(TEXT("Masz pełne zdrowie."));
		return;
	}
	--Potions;
	DrinkTime = 0.7f;
	bDrinkHealPending = true;
	bChargingAttack = false;
	AttackCharge = 0.f;
	Sfx(TEXT("potion"));
}

void ATBTowerGame::UpdatePickups(float Dt)
{
	const float Range = 70.f * (1.f + Stat(TBData::PickupRange) / 100.f);
	for (FTBPickup& Pickup : Pickups)
	{
		Pickup.Life -= Dt;
		Pickup.Height -= Pickup.FallSpeed * Dt;
		const FVector2D ToPlayer = OffsetTo(Pickup.Angle, Pickup.Height, PlayerAngle, PlayerHeight + 70.f);
		const float Distance = ToPlayer.Size();
		if (Distance < Range * 2.2f && IsAlive())
		{
			// przyciąganie do gracza
			const FVector2D Step = ToPlayer.GetSafeNormal() * FMath::Min(Distance, 600.f * Dt);
			Pickup.Angle = FMath::UnwindRadians(Pickup.Angle + Step.X / GetWalkRadius());
			Pickup.Height += Step.Y;
		}
		if (Distance < Range && IsAlive())
		{
			Pickup.Life = -1.f;
			if (Pickup.Type == 2)
			{
				const int32 Coins = FMath::Max(1, FMath::RoundToInt((2.f + MaxFloorReached * 0.04f) * (1.f + Stat(TBData::GoldFind) / 100.f)));
				Gold += Coins;
				AddFloatText(PlayerAngle, PlayerHeight + 170.f, Coins, 1);
				Sfx(TEXT("coin"), 0.6f, 0.12f);
			}
			else if (Pickup.Type == 4)
			{
				const int32 Can = FMath::Min<int32>(Pickup.Variant, TBData::EnergyTypes - 1);
				if (EnergyCans[Can] < TBData::MaxCansPerType)
				{
					++EnergyCans[Can];
					SelectedEnergy = Can;
				}
				ShowMessage(FString::Printf(TEXT("Energetyk: %s! (X - wypij, Z - zmień puszkę)"), TBData::Energies[Can].Name));
				Sfx(TEXT("buy"));
			}
			else if (Pickup.Type == 1 && Potions < GetMaxPotions())
			{
				++Potions;
				ShowMessage(TEXT("Mikstura do sakiewki! (Q - wypij)"));
				Sfx(TEXT("buy"));
			}
			else
			{
				const float Heal = FMath::Min(Pickup.Type == 1 ? 25.f : (Pickup.Type == 3 ? 8.f : 15.f), GetMaxHealth() - Health);
				Health += Heal;
				if (Heal >= 1.f)
				{
					AddFloatText(PlayerAngle, PlayerHeight + 170.f, FMath::RoundToInt(Heal), 3);
				}
				Sfx(TEXT("coin"), 0.6f);
			}
		}
	}
	Pickups.RemoveAllSwap([this](const FTBPickup& Pickup) { return Pickup.Life <= 0.f || Pickup.Height < MistHeight - 200.f; });
}

void ATBTowerGame::LightningStrike(float Angle, float Height, float Damage)
{
	bInProc = true;
	for (FTBEnemy& Enemy : Enemies)
	{
		if (!Enemy.bDead && OffsetTo(Angle, Height, Enemy.Angle, Enemy.Height + EnemyCenterOffset(Enemy)).Size() < 140.f)
		{
			DamageEnemy(Enemy, Damage, AngleDelta(Angle, Enemy.Angle) >= 0.f ? 1.f : -1.f, 180.f, false);
		}
	}
	if (Boss.bAlive && OffsetTo(Angle, Height, Boss.Angle, BossCenterHeight()).Size() < 140.f + BossRadius())
	{
		DamageBoss(Damage, false, false);
	}
	bInProc = false;

	FTBParticle Bolt;
	Bolt.Angle = Angle;
	Bolt.Height = Height;
	Bolt.Radius = GetWalkRadius() + 14.f;
	Bolt.MaxLife = Bolt.Life = 0.25f;
	Bolt.StartSize = Bolt.EndSize = 1.f;
	Bolt.Rotation = Random.FRandRange(0.f, 100.f);
	Bolt.Color = FLinearColor(0.6f, 0.85f, 1.f, 1.f);
	Bolt.Type = 7;
	Particles.Add(Bolt);
	SpawnStars(4, Angle, Height);
	Sfx(TEXT("thunder"), 0.45f, 0.15f);
}

void ATBTowerGame::PhoenixBurst()
{
	bPhoenixUsed = true;
	const float Heal = GetMaxHealth() * 0.4f;
	Health = FMath::Min(GetMaxHealth(), Health + Heal);
	AddFloatText(PlayerAngle, PlayerHeight + 190.f, FMath::RoundToInt(Heal), 3);
	InvulnerableTime = FMath::Max(InvulnerableTime, 1.5f);
	bInProc = true;
	for (FTBEnemy& Enemy : Enemies)
	{
		if (!Enemy.bDead && OffsetTo(PlayerAngle, PlayerHeight + 80.f, Enemy.Angle, Enemy.Height + EnemyCenterOffset(Enemy)).Size() < 340.f)
		{
			DamageEnemy(Enemy, 60.f * SysGoldScale(GroundFloor), AngleDelta(PlayerAngle, Enemy.Angle) >= 0.f ? 1.f : -1.f, 700.f, false);
		}
	}
	if (Boss.bAlive && OffsetTo(PlayerAngle, PlayerHeight + 80.f, Boss.Angle, BossCenterHeight()).Size() < 340.f + BossRadius())
	{
		DamageBoss(80.f, false, false);
	}
	bInProc = false;
	FTBParticle Boom;
	Boom.Angle = PlayerAngle;
	Boom.Height = PlayerHeight + 80.f;
	Boom.Radius = GetWalkRadius() + 10.f;
	Boom.MaxLife = Boom.Life = 0.6f;
	Boom.StartSize = 80.f;
	Boom.EndSize = 720.f;
	Boom.Color = FLinearColor(1.f, 0.55f, 0.15f, 1.f);
	Boom.Type = 4;
	Particles.Add(Boom);
	SpawnStars(24, PlayerAngle, PlayerHeight + 90.f);
	ShakeTime = 0.5f;
	ShakeStrength = 12.f;
	Sfx(TEXT("explode"));
	Speak(TEXT("Powstaję z popiołów!"));
	ShowMessage(TEXT("FENIKS! Wybuch ognia i leczenie."));
}

// ================================================================== doświadczenie

void ATBTowerGame::AddXp(int32 Amount)
{
	if (Amount <= 0 || !IsAlive())
	{
		return;
	}
	Xp += FMath::Max(1, FMath::RoundToInt(Amount * (1.f + Stat(TBData::XpGain) / 100.f)));
	while (Xp >= GetXpToNext())
	{
		Xp -= GetXpToNext();
		++Level;
		++SkillPoints;
		++AbilityPoints;
		Health = FMath::Min(GetMaxHealth(), Health + 5.f + GetMaxHealth() * 0.25f);
		LevelUpTime = GameTime;
		CheerTime = FMath::Max(CheerTime, 1.f);
		SpawnStars(20, PlayerAngle, PlayerHeight + 100.f);
		Sfx(TEXT("levelup"));
		Speak(TEXT("Czuję się silniejszy!"));
		LevelToastTime = GameTime;   // tabliczka "Awansowałeś!" z klawiszem T
	}
	if (CanPromote() && GetClassTier() > 0)
	{
		ShowMessage(TEXT("Możesz wybrać nową klasę! Wciśnij C."));
	}
}

// ================================================================== zlecenia

void ATBTowerGame::NewQuest()
{
	const int32 Floor = FMath::Max(GroundFloor, LastCheckpointFloor);
	const int32 Stage = SysStageOf(Floor);
	Quest = FTBQuest();
	Quest.bActive = true;

	bool bHasSpecial = false;
	for (int32 Weapon = 0; Weapon < TBData::WeaponCount; ++Weapon)
	{
		bHasSpecial |= HasSpecial(Weapon);
	}
	Quest.Type = static_cast<uint8>(Random.RandRange(0, bHasSpecial ? 5 : 4));
	switch (Quest.Type)
	{
	case 0:
		Quest.Target = 8 + 2 * Stage + Random.RandRange(0, 4);
		break;
	case 1:
	{
		TArray<uint8> Types;
		for (int32 Type = 0; Type < TBData::EnemyTypeCount; ++Type)
		{
			if (Type != TBData::Mimic && TBData::Enemies[Type].FirstFloor <= Floor + 15)
			{
				Types.Add(static_cast<uint8>(Type));
			}
		}
		Quest.Param = Types.Num() > 0 ? Types[Random.RandRange(0, Types.Num() - 1)] : 0;
		Quest.Target = 3 + Random.RandRange(0, 3);
		break;
	}
	case 2:
		Quest.Target = 6 + 2 * Stage;
		break;
	case 3:
		Quest.Target = 1;
		break;
	case 4:
		Quest.Target = 5 + 2 * Stage;
		break;
	default:
		Quest.Target = 3;
		break;
	}
	Quest.RewardGold = FMath::RoundToInt((45.f + 10.f * Quest.Type) * SysGoldScale(Floor));
	Quest.RewardXp = 40 + 25 * Stage;
}

void ATBTowerGame::QuestEvent(uint8 Type, uint8 Param, int32 Amount)
{
	if (!Quest.bActive || Quest.bDone || Quest.Type != Type || (Type == 1 && Param != Quest.Param))
	{
		return;
	}
	Quest.Progress = Type == 2 ? FMath::Max(Quest.Progress, Amount) : Quest.Progress + Amount;
	if (Quest.Progress >= Quest.Target)
	{
		Quest.Progress = Quest.Target;
		Quest.bDone = true;
		Gold += Quest.RewardGold;
		QuestDoneTime = GameTime;
		Sfx(TEXT("quest"));
		ShowMessage(FString::Printf(TEXT("Zlecenie wykonane! +%d zł, +%d doświadczenia"), Quest.RewardGold, Quest.RewardXp));
		AddXp(Quest.RewardXp);
	}
}

FString ATBTowerGame::GetQuestText() const
{
	if (!Quest.bActive)
	{
		return FString();
	}
	if (Quest.bDone)
	{
		return TEXT("Wykonane! Nowe zlecenie na punkcie kontrolnym.");
	}
	switch (Quest.Type)
	{
	case 0: return FString::Printf(TEXT("Pokonaj wrogów: %d/%d"), Quest.Progress, Quest.Target);
	case 1: return FString::Printf(TEXT("Pokonaj (%s): %d/%d"), TBData::Enemies[Quest.Param].Name, Quest.Progress, Quest.Target);
	case 2: return FString::Printf(TEXT("Zrób combo na %d pięter (najlepsze: %d)"), Quest.Target, Quest.Progress);
	case 3: return FString::Printf(TEXT("Znajdź i otwórz skrzynię: %d/%d"), Quest.Progress, Quest.Target);
	case 4: return FString::Printf(TEXT("Trafienia krytyczne: %d/%d"), Quest.Progress, Quest.Target);
	default: return FString::Printf(TEXT("Użyj ataku specjalnego (F): %d/%d"), Quest.Progress, Quest.Target);
	}
}

// ================================================================== ekwipunek

bool ATBTowerGame::HasLegendary(int32 Legendary) const
{
	for (const FTBItem& Item : Bag)
	{
		if (Item.Legendary == Legendary)
		{
			return true;
		}
	}
	for (const FTBItem& Item : Equipped)
	{
		if (Item.bValid && Item.Legendary == Legendary)
		{
			return true;
		}
	}
	for (const FTBItem& Item : ShopOffers)
	{
		if (Item.Legendary == Legendary)
		{
			return true;
		}
	}
	return false;
}

FTBItem ATBTowerGame::RollItem(int32 Floor, uint8 Rarity, int32 ForceLegendary)
{
	FTBItem Item;
	Item.bValid = true;
	const int32 Stage = SysStageOf(Floor);
	const float Scale = 1.f + 0.25f * (Stage - 1) + Floor * 0.002f;

	if (Rarity == TBData::Legendary)
	{
		int32 Pick = ForceLegendary;
		if (Pick < 0)
		{
			TArray<int32> Free;
			for (int32 Index = 0; Index < TBData::LegendaryCount; ++Index)
			{
				if (!HasLegendary(Index))
				{
					Free.Add(Index);
				}
			}
			Pick = Free.Num() > 0 ? Free[Random.RandRange(0, Free.Num() - 1)] : -1;
		}
		if (Pick >= 0)
		{
			const TBData::FLegendaryDef& Def = TBData::Legendaries[Pick];
			Item.Slot = Def.Slot;
			Item.Rarity = TBData::Legendary;
			Item.Legendary = Pick;
			Item.Name = Def.Name;
			const uint8 Ids[3] = { Def.Stat1, Def.Stat2, Def.Stat3 };
			const float Values[3] = { Def.Value1, Def.Value2, Def.Value3 };
			for (int32 Index = 0; Index < 3; ++Index)
			{
				Item.StatIds[Index] = Ids[Index];
				Item.StatValues[Index] = Values[Index] > 0.f ? Values[Index] * (1.f + 0.15f * (Stage - 1)) : Values[Index];
			}
			Item.Flags = Def.Flags;
			Item.Value = 160 * Stage;
			AssignLook(Item, 0);
			if (Item.Slot == TBData::OffHand)
			{
				Item.Look = 7;
			}
			return Item;
		}
		Rarity = TBData::Epic;  // wszystkie legendy już masz
	}

	Item.Rarity = Rarity;
	Item.Slot = static_cast<uint8>(Random.RandRange(0, TBData::SlotCount - 1));
	TArray<uint8> Pool;
	for (int32 Index = 0; Index < 4; ++Index)
	{
		Pool.Add(TBData::SlotStatPool[Item.Slot][Index]);
	}
	for (int32 Index = Pool.Num() - 1; Index > 0; --Index)
	{
		Pool.Swap(Index, Random.RandRange(0, Index));
	}
	const int32 NumStats = FMath::Min(3, Rarity + 1);
	for (int32 Index = 0; Index < NumStats; ++Index)
	{
		const uint8 Id = Pool[Index];
		float Value = TBData::Stats[Id].ItemBase * Scale * Random.FRandRange(0.8f, 1.2f) * (1.f + 0.35f * Rarity);
		Value = Id == TBData::Regen ? FMath::RoundToFloat(Value * 10.f) / 10.f : FMath::Max(1.f, static_cast<float>(FMath::RoundToInt(Value)));
		Item.StatIds[Index] = Id;
		Item.StatValues[Index] = Value;
	}
	const int32 Tier = FMath::Clamp(Rarity + (Stage > 2 ? 1 : 0), 0, 3);
	Item.Name = FString::Printf(TEXT("%s %s"), TBData::SlotBaseNames[Item.Slot][Tier], TBData::StatSuffix[Pool[0]]);
	Item.Value = FMath::RoundToInt((10.f + 25.f * Rarity + 15.f * Rarity * Rarity) * (0.8f + 0.2f * Stage));
	FinishItem(Item, Floor);
	return Item;
}

void ATBTowerGame::GrantLoot(int32 Floor, bool bBoss)
{
	uint8 Rarity = TBData::Common;
	const float Roll = Random.FRand();
	if (bBoss)
	{
		Rarity = Roll < 0.2f ? TBData::Legendary : TBData::Epic;
	}
	else
	{
		const float LegendChance = 0.01f + 0.00004f * Floor;
		Rarity = Roll < LegendChance ? TBData::Legendary : (Roll < LegendChance + 0.08f ? TBData::Epic : (Roll < LegendChance + 0.38f ? TBData::Rare : TBData::Common));
	}
	FTBItem Item = RollItem(Floor, Rarity);
	// po wyborze specjalizacji najlepsze łupy bywają jej kompletem albo reliktem
	const int32 Spec = GetSpecClass() - TBData::Guardian;
	if (Spec >= 0 && Spec < TBData::SpecCount && Rarity >= TBData::Epic && Random.FRand() < (bBoss ? 0.7f : 0.4f))
	{
		Item = Rarity == TBData::Legendary ? MakeRelic(Spec, Floor) : MakeSetPiece(Spec, Random.RandRange(0, 2), Floor);
	}
	LootName = Item.Name;
	LootRarity = Item.Rarity;
	LootTime = GameTime;
	if (Bag.Num() >= TBData::BagSize)
	{
		Gold += Item.Value;
		ShowMessage(FString::Printf(TEXT("Plecak pełny - sprzedano: %s (+%d zł)"), *Item.Name, Item.Value));
		Sfx(TEXT("coin"));
		return;
	}
	Bag.Add(Item);
	if (Item.Rarity == TBData::Legendary)
	{
		Sfx(TEXT("levelup"));
		ShakeTime = 0.3f;
		ShakeStrength = 6.f;
		Speak(TEXT("Legenda!"));
	}
	else
	{
		Sfx(TEXT("coin"));
	}
	ShowMessage(FString::Printf(TEXT("Znaleziono: %s (%s)!  I - ekwipunek"), *Item.Name, TBData::RarityNames[Item.Rarity]));
}

bool ATBTowerGame::EquipFromBag(int32 Index)
{
	if (!Bag.IsValidIndex(Index))
	{
		return false;
	}
	const FTBItem Item = Bag[Index];
	if (!IsItemUsable(Item))
	{
		ShowMessage(FString::Printf(TEXT("%s - tylko dla klasy: %s"), *Item.Name, TBData::Classes[Item.ClassReq > 0 ? Item.ClassReq : Item.ClassFamily].Name));
		Sfx(TEXT("error"));
		return false;
	}
	Bag.RemoveAt(Index);
	if (Equipped[Item.Slot].bValid)
	{
		Bag.Insert(Equipped[Item.Slot], Index);
	}
	const float OldMax = GetMaxHealth();
	Equipped[Item.Slot] = Item;
	RecomputeStats();
	if (GetMaxHealth() > OldMax)
	{
		Health += GetMaxHealth() - OldMax;
	}
	Sfx(TEXT("buy"));
	ShowMessage(FString::Printf(TEXT("Założono: %s"), *Item.Name));
	if (Item.Slot == TBData::OffHand)
	{
		bOffhandStowed = false;
		NoteOffhand();
	}
	return true;
}

bool ATBTowerGame::Unequip(int32 Slot)
{
	if (Slot < 0 || Slot >= TBData::SlotCount || !Equipped[Slot].bValid)
	{
		return false;
	}
	if (Bag.Num() >= TBData::BagSize)
	{
		ShowMessage(TEXT("Plecak pełny!"));
		Sfx(TEXT("error"));
		return false;
	}
	Bag.Add(Equipped[Slot]);
	Equipped[Slot] = FTBItem();
	RecomputeStats();
	Sfx(TEXT("ui_click"));
	return true;
}

bool ATBTowerGame::SellBagItem(int32 Index)
{
	if (!Bag.IsValidIndex(Index))
	{
		return false;
	}
	Gold += Bag[Index].Value;
	ShowMessage(FString::Printf(TEXT("Sprzedano: %s (+%d zł)"), *Bag[Index].Name, Bag[Index].Value));
	Bag.RemoveAt(Index);
	Sfx(TEXT("coin"));
	return true;
}

bool ATBTowerGame::BuyOffer(int32 Index)
{
	if (!ShopOffers.IsValidIndex(Index))
	{
		return false;
	}
	const int32 Price = OfferPrice(ShopOffers[Index]);
	if (Gold < Price)
	{
		ShowMessage(TEXT("Za mało złota!"));
		Sfx(TEXT("error"));
		return false;
	}
	if (Bag.Num() >= TBData::BagSize)
	{
		ShowMessage(TEXT("Plecak pełny! Sprzedaj coś w ekwipunku (I)."));
		Sfx(TEXT("error"));
		return false;
	}
	Gold -= Price;
	Bag.Add(ShopOffers[Index]);
	ShowMessage(FString::Printf(TEXT("Kupiono: %s - załóż w ekwipunku (I)"), *ShopOffers[Index].Name));
	ShopOffers.RemoveAt(Index);
	Sfx(TEXT("buy"));
	return true;
}

// ================================================================== ruletka

void ATBTowerGame::SetRouletteStake(int32 Stake)
{
	if (!bRouletteSpinning)
	{
		RouletteStake = FMath::Max(1, Stake);
	}
}

bool ATBTowerGame::PlaceRouletteBet(int32 Bet)
{
	if (bRouletteSpinning || Bet < 0 || Bet >= TBData::BetCount || !UseGamble())
	{
		return false;
	}
	const int32 Stake = FMath::Min(RouletteStake, Gold);
	if (Stake < 1)
	{
		ShowMessage(TEXT("Nie masz złota na zakład!"));
		Sfx(TEXT("error"));
		return false;
	}
	Gold -= Stake;
	RoulettePlaced = Stake;
	RouletteBet = Bet;
	RouletteResult = Random.RandRange(0, 36);
	RouletteSpinStart = GetWorld()->GetRealTimeSeconds();
	bRouletteSpinning = true;
	RouletteLastWin = 0;
	Sfx(TEXT("ui_click"));
	return true;
}

void ATBTowerGame::UpdateRoulette()
{
	if (!bRouletteSpinning || GetWorld()->GetRealTimeSeconds() - RouletteSpinStart < RouletteSpinTime)
	{
		return;
	}
	bRouletteSpinning = false;
	RouletteHistory.Insert(RouletteResult, 0);
	if (RouletteHistory.Num() > 12)
	{
		RouletteHistory.SetNum(12);
	}
	if (TBData::RouletteBetWins(RouletteBet, RouletteResult))
	{
		const float Bonus = HasFlag(TBData::FlagLucky) ? 1.25f : 1.f;
		const int32 Payout = FMath::RoundToInt(RoulettePlaced * TBData::RouletteBetPayout[RouletteBet] * Bonus);
		Gold += Payout;
		RouletteLastWin = Payout - RoulettePlaced;
		Sfx(TEXT("roulette_win"));
		ShowMessage(FString::Printf(TEXT("Wypadło %d - WYGRANA! +%d zł"), RouletteResult, Payout));
	}
	else
	{
		RouletteLastWin = -RoulettePlaced;
		Sfx(TEXT("roulette_lose"));
		ShowMessage(FString::Printf(TEXT("Wypadło %d - przegrana (-%d zł)"), RouletteResult, RoulettePlaced));
	}
}

bool ATBTowerGame::UseGamble()
{
	// kasyno też ma godziny otwarcia
	FTBCheckpoint* Camp = Checkpoints.Find(LastCheckpointFloor);
	if (Camp && Camp->GambleUses <= 0)
	{
		ShowMessage(TEXT("Kasyno zamknięte. Przyjdź na następnym punkcie."));
		Sfx(TEXT("error"));
		return false;
	}
	if (Camp && Gold > 0)
	{
		--Camp->GambleUses;
	}
	return true;
}
