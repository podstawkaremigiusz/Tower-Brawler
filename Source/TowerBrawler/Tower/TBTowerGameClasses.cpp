// Tower Brawler – klasy (drzewo jak w diep.io), mana i czary, granaty, skrzynia legendarna
// z losowaniem jak w CS, blackjack i kości.
#include "TBTowerGame.h"

#include "TBAudio.h"
#include "TBGameMode.h"

#include "Engine/World.h"

namespace
{
	int32 ClsStageOf(int32 Floor) { return Floor / 100 + 1; }
	float ClsScaleOf(int32 Floor) { return FMath::Pow(1.2f, Floor / 75.f); }
	constexpr int32 BossesForTier[4] = { 0, 0, 2, 6 };
}

// ================================================================== klasy

int32 ATBTowerGame::GetClassTier() const
{
	int32 Tier = 0;
	for (int32 Index = 1; Index < 4; ++Index)
	{
		if (ClassPath[Index] >= 0)
		{
			Tier = Index;
		}
	}
	return Tier;
}

TArray<int32> ATBTowerGame::GetPromotionOptions() const
{
	TArray<int32> Options;
	const int32 Next = GetClassTier() + 1;
	if (Next > 3)
	{
		return Options;
	}
	const int32 Current = GetCurrentClass();
	if (Next == 1)
	{
		Options = { TBData::Knight, TBData::Rogue, TBData::Mage, TBData::Ranger };
		return Options;
	}
	if (Next == 2)
	{
		for (int32 Class = 0; Class < TBData::ClassCount; ++Class)
		{
			const TBData::FClassDef& Def = TBData::Classes[Class];
			if (Def.Tier == 2 && (Def.Parent == Current || Def.Parent2 == Current))
			{
				Options.Add(Class);
			}
		}
		return Options;
	}
	// poziom 3: mistrzostwo twojej specjalizacji albo innej, która wyrasta z tej samej klasy
	const int32 Base = ClassPath[1];
	for (int32 Class = 0; Class < TBData::ClassCount; ++Class)
	{
		const TBData::FClassDef& Def = TBData::Classes[Class];
		if (Def.Tier != 3)
		{
			continue;
		}
		const TBData::FClassDef& From = TBData::Classes[Def.Parent];
		if (Def.Parent == Current)
		{
			Options.Insert(Class, 0);
		}
		else if (From.Parent == Base || From.Parent2 == Base)
		{
			Options.Add(Class);
		}
	}
	return Options;
}

bool ATBTowerGame::CanPromote() const
{
	const int32 Next = GetClassTier() + 1;
	return Next <= 3 && Level >= TBData::ClassLevel[Next] && BossesBeaten >= BossesForTier[Next] && GetPromotionOptions().Num() > 0;
}

bool ATBTowerGame::Promote(int32 Class)
{
	const int32 Next = GetClassTier() + 1;
	if (!CanPromote() || !GetPromotionOptions().Contains(Class))
	{
		ShowMessage(Next <= 3 ? FString::Printf(TEXT("Potrzebny poziom %d i pokonani bossowie: %d (masz: poziom %d, bossowie %d)."), TBData::ClassLevel[Next], BossesForTier[Next], Level, BossesBeaten) : TEXT("Masz już mistrzostwo."));
		Sfx(TEXT("error"));
		return false;
	}
	const float OldMax = GetMaxHealth();
	ClassPath[Next] = Class;
	FString StarterName;
	if (Next == 1)
	{
		// klasa bazowa dostaje swoją broń od razu do ręki, a bronie innych klas wracają do zwykłych
		for (int32 Weapon = 0; Weapon < TBData::WeaponCount; ++Weapon)
		{
			const int32 Model = ActiveModel[Weapon];
			if (Model >= 0 && TBData::WeaponModels[Model].Family > 0 && TBData::WeaponModels[Model].Family != Class)
			{
				ActiveModel[Weapon] = TBData::DefaultModel[Weapon];
				OwnedModels[TBData::DefaultModel[Weapon]] = true;
			}
		}
		const int32 Starter = TBData::ClassStarterModel[Class];
		if (Starter >= 0)
		{
			const TBData::FWeaponModel& Def = TBData::WeaponModels[Starter];
			OwnedModels[Starter] = true;
			OwnedWeapons[Def.Base] = true;
			ActiveModel[Def.Base] = Starter;
			CurrentWeapon = Def.Base;
			AttackCooldown = 0.f;
			bBlocking = false;
			StarterName = Def.Name;
		}
		GiveStarterOffhand();
	}
	if (Next == 1)
	{
		RefreshShopOffers();   // stragany od razu szyją pod nową klasę
	}
	GiveStarterSkills();
	RecomputeStats();
	if (GetMaxHealth() > OldMax)
	{
		Health += GetMaxHealth() - OldMax;
	}
	Mana = GetMaxMana();
	LevelUpTime = GameTime;
	CheerTime = 1.6f;
	SpawnStars(24, PlayerAngle, PlayerHeight + 100.f);
	Sfx(TEXT("levelup"));
	const TBData::FClassDef& Def = TBData::Classes[Class];
	Speak(FString::Printf(TEXT("Jestem: %s!"), Def.Name));
	if (!StarterName.IsEmpty())
	{
		ShowMessage(FString::Printf(TEXT("Nowa klasa: %s. Broń: %s, umiejętność: %s (klawisze 1-5 i R; wybór: J)"), Def.Name, *StarterName, TBData::Spells[Def.Spell].Name));
	}
	else
	{
		ShowMessage(FString::Printf(TEXT("Nowa klasa: %s. Umiejętność: %s (ustawisz ją pod J)"), Def.Name, TBData::Spells[Def.Spell].Name));
	}
	return true;
}

int32 ATBTowerGame::GetClassResetCost() const
{
	return 60 * FMath::Max(1, GetClassTier()) * ClsStageOf(MaxFloorReached);
}

int32 ATBTowerGame::GetRespecCost() const
{
	return 50 * ClsStageOf(MaxFloorReached);
}

bool ATBTowerGame::ResetClass()
{
	if (GetClassTier() == 0)
	{
		ShowMessage(TEXT("Nie masz jeszcze klasy - wciśnij C, żeby ją wybrać."));
		return false;
	}
	const int32 Cost = GetClassResetCost();
	if (Gold < Cost)
	{
		ShowMessage(TEXT("Za mało złota!"));
		Sfx(TEXT("error"));
		return false;
	}
	Gold -= Cost;
	ClassPath[1] = ClassPath[2] = ClassPath[3] = -1;
	RecomputeStats();
	Mana = FMath::Min(Mana, GetMaxMana());
	Sfx(TEXT("levelup"), 0.7f);
	ShowMessage(TEXT("Droga klasy zresetowana. Wybierz nową w drzewie klas!"));
	OpenScreen(ETBMenu::Classes);
	return true;
}

bool ATBTowerGame::RespecSkills()
{
	const int32 Cost = GetRespecCost();
	if (Gold < Cost)
	{
		ShowMessage(TEXT("Za mało złota!"));
		Sfx(TEXT("error"));
		return false;
	}
	const int32 Refund = GetTreeCount();
	if (Refund == 0)
	{
		ShowMessage(TEXT("Nie masz żadnych umiejętności do zwrotu."));
		return false;
	}
	Gold -= Cost;
	SkillPoints += Refund;
	for (bool& bNode : Allocated)
	{
		bNode = false;
	}
	RecomputeStats();
	Sfx(TEXT("levelup"), 0.7f);
	ShowMessage(FString::Printf(TEXT("Zwrócono %d punktów drzewka."), Refund));
	return true;
}

int32 ATBTowerGame::GetSpellInSlot(int32 Slot) const
{
	return GetSkillInSlot(Slot);
}

float ATBTowerGame::SpellScale() const
{
	return 11.f * ClsScaleOf(MaxFloorReached) * (1.f + 0.035f * (Level - 1)) * (1.f + Stat(TBData::SpellPower) / 100.f) * (1.f + 0.1f * ItemLevels[TBData::SpellTome])
		* (1.f + 0.05f * WeaponPlus[GetHeldModel()]) * AllDamageFactor() * (HasKey(TBData::KeyBlood) ? 1.25f : 1.f) * (HasKey(TBData::KeyRhythm) && RhythmTime > 0.f ? 1.f + 0.12f * Rhythm : 1.f);
}

void ATBTowerGame::UpdateClassesAndSpells(float Dt)
{
	if (IsAlive())
	{
		Mana = FMath::Min(GetMaxMana(), Mana + (4.5f + Stat(TBData::ManaRegen) + 1.5f * ItemLevels[TBData::RuneStone]) * Dt);
	}
	for (float& Cooldown : SpellCooldowns)
	{
		Cooldown = FMath::Max(0.f, Cooldown - Dt);
	}
	HolyShieldTime = FMath::Max(0.f, HolyShieldTime - Dt);
	PoisonBladesTime = FMath::Max(0.f, PoisonBladesTime - Dt);
}

// ================================================================== czary

void ATBTowerGame::CastSpell(int32 Slot)
{
	if (IsMenuOpen() || !IsAlive() || SplatTime > 0.f || DrinkTime > 0.f || PetTime > 0.f)
	{
		return;
	}
	const int32 Spell = GetSpellInSlot(Slot);
	if (Spell < 0)
	{
		ShowMessage(TEXT("Puste miejsce. Umiejętności wybierasz pod J."));
		Sfx(TEXT("error"), 0.5f);
		return;
	}
	const TBData::FSpellDef& Def = TBData::Spells[Spell];
	if (SpellCooldowns[Spell] > 0.f)
	{
		ShowMessage(FString::Printf(TEXT("%s odnawia się: %.1f s"), Def.Name, SpellCooldowns[Spell]));
		Sfx(TEXT("error"), 0.4f);
		return;
	}
	const float Cost = GetSkillCost(Spell);
	const float BloodCost = HasKey(TBData::KeyBlood) ? Cost * 0.0022f * GetMaxHealth() : 0.f;
	if (HasKey(TBData::KeyBlood) ? Health <= BloodCost + 1.f : Mana < Cost)
	{
		ShowMessage(HasKey(TBData::KeyBlood) ? TEXT("Za mało krwi!") : TEXT("Za mało many!"));
		Sfx(TEXT("error"));
		return;
	}
	if (HasKey(TBData::KeyBlood))
	{
		Health -= BloodCost;
	}
	else
	{
		Mana -= Cost;
	}
	SpellCooldowns[Spell] = HasKey(TBData::KeyEcho) && Random.FRand() < 0.25f ? 0.2f : GetCooldownMax(Spell);
	const int32 ShotsBefore = Projectiles.Num();
	HitSpell = Spell;
	bInProc = false;
	const float WalkR = GetWalkRadius();
	const float ChestHeight = PlayerHeight + 82.f;
	const float Power = SpellScale() * (1.f + 0.18f * SpellRanks[Spell]);
	if (HasKey(TBData::KeyRhythm))
	{
		Rhythm = RhythmTime > 0.f ? FMath::Min(5, Rhythm + 1) : 1;
		RhythmTime = 6.f;
	}
	if (FMath::Abs(AimDirection.X) > 0.05f)
	{
		bFacingRight = AimDirection.X > 0.f;
	}
	AttackAnimTime = 0.18f;
	auto MakeShot = [&](const FVector2D& Dir, float Speed, uint8 Type, float Damage)
	{
		FTBProjectile Shot;
		Shot.Angle = FMath::UnwindRadians(PlayerAngle + Dir.X * 40.f / WalkR);
		Shot.Height = ChestHeight + Dir.Y * 40.f;
		Shot.VelocityT = Dir.X * Speed;
		Shot.VelocityY = Dir.Y * Speed;
		Shot.Damage = Damage;
		Shot.Radius = 16.f;
		Shot.Life = 2.2f;
		Shot.Type = Type;
		Shot.bFromPlayer = true;
		return Shot;
	};
	auto Ring = [&](float Size, const FLinearColor& Color)
	{
		FTBParticle Wave;
		Wave.Angle = PlayerAngle;
		Wave.Height = ChestHeight;
		Wave.Radius = WalkR + 10.f;
		Wave.MaxLife = Wave.Life = 0.45f;
		Wave.StartSize = 60.f;
		Wave.EndSize = Size;
		Wave.Color = Color;
		Wave.Type = 4;
		Particles.Add(Wave);
	};

	// każdy czar ma swoją animację: kierunkowe błyskają przed postacią, reszta wokół niej albo w miejscu celu
	if (Spell <= TBData::SniperShot)
	{
		const float AimRotation = FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(-AimDirection.Y), static_cast<float>(AimDirection.X)));
		const bool bForward = Spell == TBData::Spark || Spell == TBData::Fireball || Spell == TBData::Volley || Spell == TBData::SniperShot;
		if (bForward)
		{
			SpawnAnim(Spell, PlayerAngle + static_cast<float>(AimDirection.X) * 120.f / WalkR, ChestHeight + static_cast<float>(AimDirection.Y) * 120.f, 270.f, 0.42f, false, AimRotation);
		}
		else if (Spell == TBData::MeteorRain)
		{
			SpawnAnim(Spell, PlayerAngle + static_cast<float>(AimDirection.X) * AimDistance / WalkR, ChestHeight + static_cast<float>(AimDirection.Y) * AimDistance + 80.f, 480.f, 0.9f, false);
		}
		else
		{
			const bool bWide = Spell == TBData::FrostNova || Spell == TBData::Drain || Spell == TBData::WarCry || Spell == TBData::Quake;
			SpawnAnim(Spell, PlayerAngle, ChestHeight + (Spell == TBData::Quake ? 90.f : 0.f), bWide ? 580.f : 360.f, Spell == TBData::HolyShield ? 0.9f : 0.65f, Spell != TBData::Blink);
		}
	}

	switch (Spell)
	{
	case TBData::Spark:
		Projectiles.Add(MakeShot(AimDirection, 950.f, 11, Power * 1.2f));
		Sfx(TEXT("reflect"), 0.6f, 0.15f);
		break;
	case TBData::Fireball:
	{
		FTBProjectile Ball = MakeShot(AimDirection, 820.f, 2, Power * 2.6f);
		Ball.SplashRadius = 150.f * (1.f + Stat(TBData::SplashRadius) / 100.f);
		Ball.Radius = 30.f;
		Ball.bCharged = true;
		Projectiles.Add(Ball);
		Sfx(TEXT("fireball"));
		break;
	}
	case TBData::FrostNova:
		for (FTBEnemy& Enemy : Enemies)
		{
			if (!Enemy.bDead && OffsetTo(PlayerAngle, ChestHeight, Enemy.Angle, Enemy.Height + EnemyCenterOffset(Enemy)).Size() < 290.f)
			{
				DamageEnemy(Enemy, Power * 0.8f, AngleDelta(PlayerAngle, Enemy.Angle) >= 0.f ? 1.f : -1.f, 200.f, false);
				if (!Enemy.bDead)
				{
					Enemy.StunTime = FMath::Max(Enemy.StunTime, Enemy.bElite ? 1.1f : 2.f);
					Enemy.bFrozen = true;
				}
			}
		}
		if (Boss.bAlive && OffsetTo(PlayerAngle, ChestHeight, Boss.Angle, BossCenterHeight()).Size() < 290.f + BossRadius())
		{
			HitBossWith(Spell, Power, PlayerAngle, PlayerHeight + 40.f);
			Boss.Slow = FMath::Max(Boss.Slow, 3.f);
		}
		Ring(620.f, FLinearColor(0.5f, 0.85f, 1.f, 1.f));
		Sfx(TEXT("freeze"));
		break;
	case TBData::Heal:
	{
		const float Heal = FMath::Min(GetMaxHealth() * 0.24f * (1.f + Stat(TBData::SpellPower) / 300.f), GetMaxHealth() - Health);
		Health += Heal;
		AddFloatText(PlayerAngle, PlayerHeight + 180.f, FMath::RoundToInt(Heal), 3);
		SpawnStars(14, PlayerAngle, PlayerHeight + 90.f);
		Sfx(TEXT("potion"), 0.8f);
		break;
	}
	case TBData::HolyShield:
		HolyShieldTime = 4.f;
		Ring(300.f, FLinearColor(1.f, 0.9f, 0.5f, 1.f));
		Sfx(TEXT("parry"), 0.7f);
		break;
	case TBData::PoisonBlades:
		PoisonBladesTime = 10.f;
		Sfx(TEXT("potion"), 0.6f, 0.2f);
		ShowMessage(TEXT("Zatrute ostrza: 10 s"));
		break;
	case TBData::Blink:
	{
		SpawnStars(8, PlayerAngle, ChestHeight);
		const FVector2D Jump = AimDirection * FMath::Min(AimDistance, 340.f);
		PlayerAngle = FMath::UnwindRadians(PlayerAngle + Jump.X / WalkR);
		PlayerHeight = PlayerHeight + Jump.Y;
		if (Boss.bAlive)
		{
			PlayerHeight = FMath::Min(PlayerHeight, GetBarrierHeight() - 20.f);
		}
		bGrounded = false;
		PlayerVelocityY = FMath::Max(PlayerVelocityY, 0.f);
		PeakHeight = PlayerHeight;
		InvulnerableTime = FMath::Max(InvulnerableTime, 0.3f);
		SpawnStars(10, PlayerAngle, PlayerHeight + 82.f);
		SpawnAnim(TBData::Blink, PlayerAngle, PlayerHeight + 82.f, 360.f, 0.5f, true);
		Sfx(TEXT("dash"), 0.9f);
		break;
	}
	case TBData::Volley:
	{
		const float Damage = FMath::Max(Power, WeaponDamage(TBData::Bow)) * 0.9f;
		for (int32 Index = 0; Index < 7; ++Index)
		{
			const float Spread = FMath::DegreesToRadians(-30.f + Index * 10.f);
			const FVector2D Dir(AimDirection.X * FMath::Cos(Spread) - AimDirection.Y * FMath::Sin(Spread), AimDirection.X * FMath::Sin(Spread) + AimDirection.Y * FMath::Cos(Spread));
			FTBProjectile Arrow = MakeShot(Dir, 1300.f, 0, Damage);
			Arrow.Gravity = 600.f;
			Arrow.Pierce = 1 + FMath::RoundToInt(Stat(TBData::Pierce));
			Projectiles.Add(Arrow);
		}
		Sfx(TEXT("shoot_bow"));
		break;
	}
	case TBData::ChainLightning:
	{
		FVector2D From(PlayerAngle, ChestHeight);
		TArray<int32> Hit;
		for (int32 Jump = 0; Jump < 5; ++Jump)
		{
			FTBEnemy* Best = nullptr;
			float BestDistance = 460.f;
			for (FTBEnemy& Enemy : Enemies)
			{
				if (Enemy.bDead || Hit.Contains(Enemy.Id))
				{
					continue;
				}
				const float Distance = OffsetTo(static_cast<float>(From.X), static_cast<float>(From.Y), Enemy.Angle, Enemy.Height + EnemyCenterOffset(Enemy)).Size();
				if (Distance < BestDistance)
				{
					BestDistance = Distance;
					Best = &Enemy;
				}
			}
			if (!Best)
			{
				break;
			}
			Hit.Add(Best->Id);
			From = FVector2D(Best->Angle, Best->Height + EnemyCenterOffset(*Best));
			FTBParticle Bolt;
			Bolt.Angle = Best->Angle;
			Bolt.Height = Best->Height + EnemyCenterOffset(*Best);
			Bolt.Radius = WalkR + 14.f;
			Bolt.MaxLife = Bolt.Life = 0.3f;
			Bolt.StartSize = Bolt.EndSize = 1.f;
			Bolt.Rotation = Random.FRandRange(0.f, 100.f);
			Bolt.Color = FLinearColor(0.6f, 0.85f, 1.f, 1.f);
			Bolt.Type = 7;
			Particles.Add(Bolt);
			SpawnAnim(TBData::ChainLightning, Best->Angle, Best->Height + EnemyCenterOffset(*Best), 220.f, 0.4f, false);
			DamageEnemy(*Best, Power * 1.6f, 0.f, 0.f, false);
		}
		if (Boss.bAlive && OffsetTo(static_cast<float>(From.X), static_cast<float>(From.Y), Boss.Angle, BossCenterHeight()).Size() < 460.f + BossRadius())
		{
			HitBossWith(Spell, Power * 1.8f, PlayerAngle, ChestHeight);
			SpawnAnim(TBData::ChainLightning, Boss.Angle, BossCenterHeight(), 320.f, 0.4f, false);
		}
		Sfx(TEXT("thunder"), 0.8f);
		break;
	}
	case TBData::WarCry:
		FuryTime = FMath::Max(FuryTime, 6.f);
		for (FTBEnemy& Enemy : Enemies)
		{
			if (!Enemy.bDead && OffsetTo(PlayerAngle, ChestHeight, Enemy.Angle, Enemy.Height + EnemyCenterOffset(Enemy)).Size() < 270.f)
			{
				Enemy.StunTime = FMath::Max(Enemy.StunTime, 1.2f);
				Enemy.WindUp = 0.f;
			}
		}
		Ring(560.f, FLinearColor(1.f, 0.45f, 0.2f, 1.f));
		ShakeTime = 0.3f;
		ShakeStrength = 8.f;
		Speak(TEXT("RAAAAH!"));
		Sfx(TEXT("boss_roar"), 0.6f, 0.1f);
		break;
	case TBData::Quake:
		for (FTBEnemy& Enemy : Enemies)
		{
			if (!Enemy.bDead && FMath::Abs(Enemy.Height - PlayerHeight) < 90.f && FMath::Abs(AngleDelta(PlayerAngle, Enemy.Angle)) * WalkR < 650.f)
			{
				DamageEnemy(Enemy, Power * 1.5f, AngleDelta(PlayerAngle, Enemy.Angle) >= 0.f ? 1.f : -1.f, 800.f, false);
				Enemy.StunTime = FMath::Max(Enemy.StunTime, 0.8f);
			}
		}
		if (Boss.bAlive && FMath::Abs(AngleDelta(PlayerAngle, Boss.Angle)) * WalkR < 650.f)
		{
			HitBossWith(Spell, Power * 1.6f, PlayerAngle, PlayerHeight + 10.f);   // idzie po ziemi: prosto w stopy
		}
		SpawnDust(20, 2.f);
		ShakeTime = 0.4f;
		ShakeStrength = 12.f;
		Sfx(TEXT("boss_slam"));
		break;
	case TBData::Drain:
	{
		float Total = 0.f;
		for (FTBEnemy& Enemy : Enemies)
		{
			if (!Enemy.bDead && OffsetTo(PlayerAngle, ChestHeight, Enemy.Angle, Enemy.Height + EnemyCenterOffset(Enemy)).Size() < 330.f)
			{
				DamageEnemy(Enemy, Power * 1.1f, 0.f, 0.f, false);
				Total += Power * 1.1f;
				SpawnStars(3, Enemy.Angle, Enemy.Height + EnemyCenterOffset(Enemy));
			}
		}
		if (Boss.bAlive && OffsetTo(PlayerAngle, ChestHeight, Boss.Angle, BossCenterHeight()).Size() < 330.f + BossRadius())
		{
			HitBossWith(Spell, Power * 1.2f, PlayerAngle, ChestHeight);
			Total += Power * 1.2f;
		}
		const float Heal = FMath::Min(FMath::Min(Total * 0.35f, GetMaxHealth() * 0.3f), GetMaxHealth() - Health);
		Health += Heal;
		if (Heal >= 1.f)
		{
			AddFloatText(PlayerAngle, PlayerHeight + 180.f, FMath::RoundToInt(Heal), 3);
		}
		Ring(660.f, FLinearColor(0.8f, 0.2f, 0.4f, 1.f));
		Sfx(TEXT("potion"), 0.7f, 0.2f);
		break;
	}
	case TBData::MeteorRain:
	{
		const FVector2D Target = AimDirection * AimDistance;
		for (int32 Index = 0; Index < 3; ++Index)
		{
			FTBProjectile Meteor;
			Meteor.Angle = FMath::UnwindRadians(PlayerAngle + (Target.X + (Index - 1) * 220.f - 220.f) / WalkR);
			Meteor.Height = ChestHeight + Target.Y + 900.f + Index * 170.f;
			Meteor.VelocityT = 300.f;
			Meteor.VelocityY = -1250.f;
			Meteor.Damage = Power * 2.f;
			Meteor.Radius = 42.f;
			Meteor.SplashRadius = 220.f * (1.f + Stat(TBData::SplashRadius) / 100.f);
			Meteor.Life = 1.6f;
			Meteor.Type = 2;
			Meteor.bFromPlayer = true;
			Meteor.bCharged = true;
			Projectiles.Add(Meteor);
		}
		Sfx(TEXT("fireball"));
		break;
	}
	case TBData::SniperShot:
	{
		FTBProjectile Bolt = MakeShot(AimDirection, 3200.f, 6, Power * 3.5f);
		Bolt.Pierce = 99;
		Bolt.Radius = 24.f;
		Bolt.Life = 0.7f;
		Bolt.bCharged = true;
		Projectiles.Add(Bolt);
		Sfx(TEXT("shoot_bolt"));
		Sfx(TEXT("thunder"), 0.5f);
		break;
	}	default:
		CastNewSkill(Spell, Power);
		break;
	}
	for (int32 Index = ShotsBefore; Index < Projectiles.Num(); ++Index)
	{
		Projectiles[Index].Spell = Spell;   // łamanie gardy i pancerza liczy się od umiejętności
	}
	HitSpell = -1;
}

// ================================================================== granaty

void ATBTowerGame::ThrowGrenade(bool bIce)
{
	if (IsMenuOpen() || !IsAlive() || SplatTime > 0.f || DrinkTime > 0.f || PetTime > 0.f)
	{
		return;
	}
	int32& Count = bIce ? IceGrenades : Grenades;
	if (Count <= 0)
	{
		ShowMessage(bIce ? TEXT("Brak granatów lodowych - kupisz je u sprzedawcy.") : TEXT("Brak granatów - kupisz je u sprzedawcy."));
		Sfx(TEXT("error"));
		return;
	}
	--Count;
	const float WalkR = GetWalkRadius();
	FTBProjectile Shot;
	Shot.Angle = FMath::UnwindRadians(PlayerAngle + AimDirection.X * 40.f / WalkR);
	Shot.Height = PlayerHeight + 100.f;
	Shot.VelocityT = AimDirection.X * 900.f;
	Shot.VelocityY = AimDirection.Y * 900.f + 300.f;
	Shot.Gravity = 1500.f;
	Shot.Spell = -2;
	Shot.Damage = (bIce ? 10.f : 36.f) * ClsScaleOf(MaxFloorReached) * (1.f + 0.15f * ItemLevels[TBData::Sharpen]);
	Shot.Radius = 18.f;
	Shot.SplashRadius = bIce ? 190.f : 160.f * (1.f + Stat(TBData::SplashRadius) / 100.f);
	Shot.Life = 1.4f;
	Shot.Type = bIce ? 9 : 8;
	Shot.bFromPlayer = true;
	Projectiles.Add(Shot);
	AttackAnimTime = 0.18f;
	Sfx(TEXT("swing"), 0.7f, 0.1f);
}

void ATBTowerGame::ExplodeEnemyBomb(const FTBProjectile& Bomb)
{
	if (IsAlive() && OffsetTo(Bomb.Angle, Bomb.Height, PlayerAngle, PlayerHeight + 70.f).Size() < 130.f)
	{
		const float Side = AngleDelta(Bomb.Angle, PlayerAngle) >= 0.f ? 1.f : -1.f;
		HurtPlayer(Bomb.Damage * (bBlocking ? 0.3f : 1.f), Side);
	}
	FTBParticle Boom;
	Boom.Angle = Bomb.Angle;
	Boom.Height = Bomb.Height;
	Boom.Radius = GetWalkRadius() + 8.f;
	Boom.MaxLife = Boom.Life = 0.4f;
	Boom.StartSize = 80.f;
	Boom.EndSize = 300.f;
	Boom.Color = FLinearColor(1.f, 0.5f, 0.15f, 1.f);
	Boom.Type = 4;
	Particles.Add(Boom);
	SpawnStars(8, Bomb.Angle, Bomb.Height);
	ShakeTime = 0.25f;
	ShakeStrength = 8.f;
	Sfx(TEXT("explode"), 0.8f);
}

// ================================================================== skrzynia legendarna

void ATBTowerGame::StartCase()
{
	const int32 Floor = FMath::Max(GroundFloor, MaxFloorReached);
	CaseItems.Reset();
	auto Roll = [this](float Common, float Rare, float Epic)
	{
		const float R = Random.FRand();
		return R < Common ? TBData::Common : (R < Common + Rare ? TBData::Rare : (R < Common + Rare + Epic ? TBData::Epic : TBData::Legendary));
	};
	for (int32 Index = 0; Index < 50; ++Index)
	{
		CaseItems.Add(RollItem(Floor, static_cast<uint8>(Roll(0.45f, 0.33f, 0.16f))));
	}
	CaseWinIndex = 42;
	CaseItems[CaseWinIndex] = RollItem(Floor, static_cast<uint8>(Roll(0.f, 0.5f, 0.35f)));
	CaseJitter = Random.FRandRange(-0.42f, 0.42f);
	CaseStart = GetWorld()->GetRealTimeSeconds();
	bCaseSpinning = true;
	bCaseClaimed = false;
	OpenScreen(ETBMenu::CaseOpen);
	Sfx(TEXT("chest"));
}

void ATBTowerGame::UpdateCase()
{
	if (bCaseSpinning && GetWorld()->GetRealTimeSeconds() - CaseStart >= CaseSpinTime)
	{
		bCaseSpinning = false;
		const FTBItem& Item = CaseItems[CaseWinIndex];
		Sfx(Item.Rarity == TBData::Legendary ? TEXT("levelup") : TEXT("roulette_win"));
	}
}

void ATBTowerGame::ClaimCase()
{
	if (bCaseSpinning || bCaseClaimed || !CaseItems.IsValidIndex(CaseWinIndex))
	{
		return;
	}
	bCaseClaimed = true;
	const FTBItem Item = CaseItems[CaseWinIndex];
	LootName = Item.Name;
	LootRarity = Item.Rarity;
	LootTime = GameTime;
	if (Bag.Num() >= TBData::BagSize)
	{
		Gold += Item.Value;
		ShowMessage(FString::Printf(TEXT("Plecak pełny - sprzedano: %s (+%d zł)"), *Item.Name, Item.Value));
	}
	else
	{
		Bag.Add(Item);
		ShowMessage(FString::Printf(TEXT("Zdobyto: %s!  I - ekwipunek"), *Item.Name));
	}
	OpenMenu = ETBMenu::None;
}

// ================================================================== blackjack

int32 ATBTowerGame::HandValue(const TArray<int32>& Hand, int32 Count)
{
	int32 Value = 0;
	int32 Aces = 0;
	for (int32 Index = 0; Index < FMath::Min(Count, Hand.Num()); ++Index)
	{
		const int32 Rank = Hand[Index] % 13;   // 0 = as, 1..9 = 2..10, 10..12 = figury
		if (Rank == 0)
		{
			Value += 11;
			++Aces;
		}
		else
		{
			Value += FMath::Min(10, Rank + 1);
		}
	}
	while (Value > 21 && Aces > 0)
	{
		Value -= 10;
		--Aces;
	}
	return Value;
}

int32 ATBTowerGame::BJDraw()
{
	if (BJDeck.Num() == 0)
	{
		for (int32 Card = 0; Card < 52; ++Card)
		{
			BJDeck.Add(Card);
		}
		for (int32 Index = BJDeck.Num() - 1; Index > 0; --Index)
		{
			BJDeck.Swap(Index, Random.RandRange(0, Index));
		}
	}
	return BJDeck.Pop();
}

bool ATBTowerGame::BJDeal()
{
	if (BJState == 1 || BJState == 2 || !UseGamble())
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
	BJDeck.Reset();
	Gold -= Stake;
	BJStake = Stake;
	BJNet = 0;
	BJPlayer.Reset();
	BJDealer.Reset();
	BJPlayerTimes.Reset();
	BJDealerTimes.Reset();
	const double Now = GetWorld()->GetRealTimeSeconds();
	BJPlayer.Add(BJDraw());
	BJPlayerTimes.Add(Now);
	BJDealer.Add(BJDraw());
	BJDealerTimes.Add(Now + 0.3);
	BJPlayer.Add(BJDraw());
	BJPlayerTimes.Add(Now + 0.6);
	BJDealer.Add(BJDraw());
	BJDealerTimes.Add(Now + 0.9);
	BJState = 1;
	if (HandValue(BJPlayer) == 21)
	{
		BJStand();
	}
	return true;
}

void ATBTowerGame::BJHit()
{
	if (BJState != 1)
	{
		return;
	}
	const double Now = GetWorld()->GetRealTimeSeconds();
	BJPlayer.Add(BJDraw());
	BJPlayerTimes.Add(FMath::Max(Now, BJPlayerTimes.Last() + 0.25));
	if (HandValue(BJPlayer) > 21)
	{
		BJResolve();
	}
}

void ATBTowerGame::BJStand()
{
	if (BJState != 1)
	{
		return;
	}
	BJState = 2;
	double When = FMath::Max(static_cast<double>(GetWorld()->GetRealTimeSeconds()), BJDealerTimes.Last()) + 0.6;
	while (HandValue(BJDealer) < 17)
	{
		BJDealer.Add(BJDraw());
		BJDealerTimes.Add(When);
		When += 0.5;
	}
	BJResolve();
}

void ATBTowerGame::BJDouble()
{
	if (BJState != 1 || BJPlayer.Num() != 2)
	{
		return;
	}
	if (Gold < BJStake)
	{
		ShowMessage(TEXT("Za mało złota na podwojenie!"));
		Sfx(TEXT("error"));
		return;
	}
	Gold -= BJStake;
	BJStake *= 2;
	BJHit();
	if (BJState == 1)
	{
		BJStand();
	}
}

void ATBTowerGame::BJResolve()
{
	const int32 PlayerValue = HandValue(BJPlayer);
	const int32 DealerValue = HandValue(BJDealer);
	const bool bPlayerBJ = BJPlayer.Num() == 2 && PlayerValue == 21;
	const bool bDealerBJ = BJDealer.Num() == 2 && DealerValue == 21;
	float Multiplier = 0.f;
	FString Text;
	if (PlayerValue > 21)
	{
		Text = TEXT("Fura! Przegrana.");
	}
	else if (bDealerBJ && !bPlayerBJ)
	{
		Text = TEXT("Krupier ma blackjacka. Przegrana.");
	}
	else if (bPlayerBJ && !bDealerBJ)
	{
		Multiplier = 2.5f;
		Text = TEXT("BLACKJACK!");
	}
	else if (DealerValue > 21 || PlayerValue > DealerValue)
	{
		Multiplier = 2.f;
		Text = TEXT("Wygrana!");
	}
	else if (PlayerValue == DealerValue)
	{
		Multiplier = 1.f;
		Text = TEXT("Remis - stawka wraca.");
	}
	else
	{
		Text = TEXT("Krupier wygrywa.");
	}
	if (Multiplier > 1.f && HasFlag(TBData::FlagLucky))
	{
		Multiplier *= 1.25f;
	}
	const int32 Payout = FMath::RoundToInt(BJStake * Multiplier);
	Gold += Payout;
	BJNet = Payout - BJStake;
	BJState = 3;
	Sfx(BJNet > 0 ? TEXT("roulette_win") : (BJNet < 0 ? TEXT("roulette_lose") : TEXT("ui_click")));
	ShowMessage(FString::Printf(TEXT("%s  (%d : %d)  %+d zł"), *Text, PlayerValue, DealerValue, BJNet));
}

// ================================================================== kości

bool ATBTowerGame::RollDice(int32 Bet)
{
	if (bDiceRolling || !UseGamble())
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
	DicePlaced = Stake;
	DiceBet = Bet;
	Dice[0] = Random.RandRange(1, 6);
	Dice[1] = Random.RandRange(1, 6);
	DiceStart = GetWorld()->GetRealTimeSeconds();
	bDiceRolling = true;
	DiceNet = 0;
	Sfx(TEXT("dice"));
	return true;
}

void ATBTowerGame::UpdateDice()
{
	if (!bDiceRolling || GetWorld()->GetRealTimeSeconds() - DiceStart < DiceRollTime)
	{
		return;
	}
	bDiceRolling = false;
	const int32 Sum = Dice[0] + Dice[1];
	const bool bWin = (DiceBet == 0 && Sum < 7) || (DiceBet == 1 && Sum == 7) || (DiceBet == 2 && Sum > 7);
	float Multiplier = bWin ? (DiceBet == 1 ? 5.f : 2.f) : 0.f;
	if (bWin && HasFlag(TBData::FlagLucky))
	{
		Multiplier *= 1.25f;
	}
	const int32 Payout = FMath::RoundToInt(DicePlaced * Multiplier);
	Gold += Payout;
	DiceNet = Payout - DicePlaced;
	Sfx(bWin ? TEXT("roulette_win") : TEXT("roulette_lose"));
	ShowMessage(FString::Printf(TEXT("Wyrzucono %d + %d = %d   %+d zł"), Dice[0], Dice[1], Sum, DiceNet));
}
