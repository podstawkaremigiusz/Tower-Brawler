// Tower Brawler – v23: ścieżki umiejętności (J), pasek 1-5 / R, nowe umiejętności i wielkie drzewko (T).
#include "TBTowerGame.h"

#include "TBAudio.h"

namespace
{
	/** Sąsiedzi węzłów drzewka, liczeni raz. */
	const TArray<TArray<int32>>& TreeLinks()
	{
		static TArray<TArray<int32>> Links;
		if (Links.Num() == 0)
		{
			Links.SetNum(TBData::TreeNodeCount);
			for (int32 Edge = 0; Edge < TBData::TreeEdgeCount; ++Edge)
			{
				const int32 A = TBData::TreeEdges[Edge][0];
				const int32 B = TBData::TreeEdges[Edge][1];
				Links[A].Add(B);
				Links[B].Add(A);
			}
		}
		return Links;
	}

	/** Ile trafień zadaje zwykle jedno użycie - tyle razy dzieli się łamanie gardy. */
	int32 SkillHits(int32 Spell)
	{
		switch (Spell)
		{
		case TBData::MeteorRain: return 3;
		case TBData::Volley: case TBData::KnifeFan: case TBData::IceSpears: case TBData::BackShot: return 4;
		case TBData::Whirl: case TBData::ArcaneOrb: case TBData::BlackHole: return 6;
		case TBData::PoisonCloud: case TBData::FireWall: case TBData::ArrowRain: case TBData::Falcon: return 8;
		case TBData::BladeStorm: case TBData::DoomBeam: case TBData::Turret: return 11;
		default: return 1;
		}
	}
}

// ================================================================== wielkie drzewko

bool ATBTowerGame::IsTreeRoot(int32 Node) const
{
	return Node == TBData::TreeHub || (GetClassFamily() > 0 && Node == TBData::TreeHub + GetClassFamily());
}

int32 ATBTowerGame::GetTreeCount() const
{
	int32 Count = 0;
	for (int32 Node = 0; Node < TBData::TreeNodeCount; ++Node)
	{
		Count += Allocated[Node] && !IsTreeRoot(Node) ? 1 : 0;
	}
	return Count;
}

bool ATBTowerGame::FindTreePath(int32 Node, TArray<int32>& OutPath) const
{
	// najkrótsza droga od tego, co już masz (szukanie wszerz)
	OutPath.Reset();
	if (Node < 0 || Node >= TBData::TreeNodeCount || Allocated[Node] || IsTreeRoot(Node))
	{
		return false;
	}
	TArray<int32> From;
	From.Init(-2, TBData::TreeNodeCount);
	TArray<int32> Queue;
	for (int32 Index = 0; Index < TBData::TreeNodeCount; ++Index)
	{
		if (Allocated[Index] || IsTreeRoot(Index))
		{
			From[Index] = -1;
			Queue.Add(Index);
		}
	}
	const TArray<TArray<int32>>& Links = TreeLinks();
	for (int32 Head = 0; Head < Queue.Num(); ++Head)
	{
		const int32 Current = Queue[Head];
		if (Current == Node)
		{
			break;
		}
		for (const int32 Next : Links[Current])
		{
			// drogę przez umiejętności innych klas i cudze starty omijamy
			const int32 Family = TBData::SkillFamily(Next);
			const bool bForeign = Next != Node && Family > 0 && Family != GetClassFamily();
			if (From[Next] == -2 && !bForeign)
			{
				From[Next] = Current;
				Queue.Add(Next);
			}
		}
	}
	if (From[Node] == -2)
	{
		return false;
	}
	for (int32 Step = Node; Step >= 0 && !Allocated[Step] && !IsTreeRoot(Step); Step = From[Step])
	{
		OutPath.Insert(Step, 0);
	}
	return OutPath.Num() > 0;
}

bool ATBTowerGame::CanLearnSkill(int32 Skill) const
{
	TArray<int32> Path;
	return FindTreePath(Skill, Path) && Path.Num() <= SkillPoints;
}

FString ATBTowerGame::SkillLockReason(int32 Skill) const
{
	const int32 Weapon = TBData::SkillWeapon(Skill);
	const int32 Family = TBData::SkillFamily(Skill);
	if (Family > 0 && Family != GetClassFamily())
	{
		return FString::Printf(TEXT("Działa tylko dla klasy: %s"), TBData::Classes[Family].Name);
	}
	if (Weapon >= 0 && !OwnsWeapon(Weapon))
	{
		return FString::Printf(TEXT("Działa z bronią z grupy: %s"), TBData::WeaponGroupNames[Weapon]);
	}
	return FString();
}

bool ATBTowerGame::LearnSkill(int32 Skill)
{
	TArray<int32> Path;
	if (!FindTreePath(Skill, Path))
	{
		return false;
	}
	const int32 Family = TBData::SkillFamily(Skill);
	if (Family > 0 && Family != GetClassFamily())
	{
		ShowMessage(SkillLockReason(Skill));
		Sfx(TEXT("error"));
		return false;
	}
	if (Path.Num() > SkillPoints)
	{
		ShowMessage(FString::Printf(TEXT("Ta droga kosztuje %d pkt, a masz %d."), Path.Num(), SkillPoints));
		Sfx(TEXT("error"));
		return false;
	}
	const float OldMax = GetMaxHealth();
	for (const int32 Node : Path)
	{
		Allocated[Node] = true;
	}
	SkillPoints -= Path.Num();
	RecomputeStats();
	if (GetMaxHealth() > OldMax)
	{
		Health += GetMaxHealth() - OldMax;
	}
	const TBData::FTreeNode& Def = TBData::TreeNodes[Skill];
	Sfx(TEXT("levelup"), Def.Kind == 0 ? 0.4f : 0.8f);
	if (Def.Kind == 2)
	{
		ShowMessage(FString::Printf(TEXT("KAMIEŃ WĘGIELNY: %s!"), Def.Name));
	}
	else if (Def.Kind == 1)
	{
		ShowMessage(FString::Printf(TEXT("Nowa umiejętność: %s"), Skill < TBData::SkillCount ? TBData::Skills[Skill].Name : Def.Name));
	}
	return true;
}

bool ATBTowerGame::RefundNode(int32 Node)
{
	if (Node < 0 || Node >= TBData::TreeNodeCount || !Allocated[Node] || IsTreeRoot(Node))
	{
		return false;
	}
	if (Gold < GetRefundCost())
	{
		ShowMessage(FString::Printf(TEXT("Zwrot punktu kosztuje %d zł."), GetRefundCost()));
		Sfx(TEXT("error"));
		return false;
	}
	// po zabraniu węzła reszta musi się dalej trzymać kupy
	Allocated[Node] = false;
	TArray<int32> Queue;
	TArray<uint8> Seen;
	Seen.Init(0, TBData::TreeNodeCount);
	for (int32 Index = 0; Index < TBData::TreeNodeCount; ++Index)
	{
		if (IsTreeRoot(Index))
		{
			Queue.Add(Index);
			Seen[Index] = 1;
		}
	}
	const TArray<TArray<int32>>& Links = TreeLinks();
	for (int32 Head = 0; Head < Queue.Num(); ++Head)
	{
		for (const int32 Next : Links[Queue[Head]])
		{
			if (Allocated[Next] && !Seen[Next])
			{
				Seen[Next] = 1;
				Queue.Add(Next);
			}
		}
	}
	for (int32 Index = 0; Index < TBData::TreeNodeCount; ++Index)
	{
		if (Allocated[Index] && !Seen[Index])
		{
			Allocated[Node] = true;
			ShowMessage(TEXT("Na tym punkcie trzyma się dalsza droga. Najpierw zwróć te na końcu."));
			Sfx(TEXT("error"));
			return false;
		}
	}
	Gold -= GetRefundCost();
	++SkillPoints;
	RecomputeStats();
	Sfx(TEXT("ui_click"));
	ShowMessage(TEXT("Punkt zwrócony."));
	return true;
}

// ================================================================== ścieżki umiejętności

int32 ATBTowerGame::PathLevel(int32 Spell) const
{
	const int32 Family = GetClassFamily();
	for (const int32 Row : { 0, Family })
	{
		for (int32 Step = 0; Step < TBData::PathLength; ++Step)
		{
			if (TBData::SkillPaths[Row][Step].Spell == Spell)
			{
				return TBData::SkillPaths[Row][Step].Level;
			}
		}
	}
	return 0;
}

bool ATBTowerGame::IsSpellKnown(int32 Spell) const
{
	return Spell >= 0 && Spell < TBData::SpellCount && LearnedSpell[Spell];
}

FString ATBTowerGame::AbilityLockReason(int32 Spell) const
{
	if (Spell < 0 || Spell >= TBData::SpellCount)
	{
		return TEXT("?");
	}
	const int32 Need = PathLevel(Spell);
	if (LearnedSpell[Spell])
	{
		if (SpellRanks[Spell] >= TBData::MaxSpellRank)
		{
			return TEXT("Najwyższa ranga.");
		}
		const int32 RankLevel = FMath::Max(1, Need) + 3 * (SpellRanks[Spell] + 1);
		return Level < RankLevel ? FString::Printf(TEXT("Następna ranga od poziomu %d."), RankLevel) : FString();
	}
	if (Need == 0)
	{
		return TEXT("Nie z twojej ścieżki. Zwój z tą umiejętnością kupisz u mistrza czarów.");
	}
	return Level < Need ? FString::Printf(TEXT("Dostępne od poziomu %d."), Need) : FString();
}

bool ATBTowerGame::LearnAbility(int32 Spell)
{
	const FString Lock = AbilityLockReason(Spell);
	if (!Lock.IsEmpty() || AbilityPoints < 1)
	{
		ShowMessage(!Lock.IsEmpty() ? Lock : FString(TEXT("Brak punktów mocy. Dostajesz je za poziomy i bossów.")));
		Sfx(TEXT("error"));
		return false;
	}
	--AbilityPoints;
	if (!LearnedSpell[Spell])
	{
		LearnedSpell[Spell] = true;
		for (int32& Slot : SlotSpell)
		{
			if (Slot < 0)
			{
				Slot = Spell;
				break;
			}
		}
		ShowMessage(FString::Printf(TEXT("Nowa umiejętność: %s!"), TBData::Spells[Spell].Name));
	}
	else
	{
		++SpellRanks[Spell];
		ShowMessage(FString::Printf(TEXT("%s: ranga %d (+18%% mocy, -6%% odnowienia na rangę)"), TBData::Spells[Spell].Name, SpellRanks[Spell] + 1));
	}
	Sfx(TEXT("levelup"), 0.7f);
	return true;
}

void ATBTowerGame::PutInSlot(int32 Slot, int32 Spell)
{
	if (Slot < 0 || Slot >= TBData::ActionSlots || (Spell >= 0 && !IsSpellKnown(Spell)))
	{
		return;
	}
	for (int32 Index = 0; Index < TBData::ActionSlots; ++Index)
	{
		if (Index != Slot && Spell >= 0 && SlotSpell[Index] == Spell)
		{
			SlotSpell[Index] = SlotSpell[Slot];   // zamiana miejsc
		}
	}
	SlotSpell[Slot] = Spell;
	Sfx(TEXT("ui_click"));
}

void ATBTowerGame::GiveStarterSkills()
{
	// klasa zawsze zna swoją umiejętność i pierwszy krok ścieżki
	TArray<int32> Wanted;
	const int32 Family = GetClassFamily();
	if (Family > 0)
	{
		Wanted.Add(TBData::SkillPaths[Family][0].Spell);
	}
	for (int32 Tier = 0; Tier < 4; ++Tier)
	{
		if (ClassPath[Tier] >= 0)
		{
			Wanted.Add(TBData::Classes[ClassPath[Tier]].Spell);
		}
	}
	for (const int32 Spell : Wanted)
	{
		if (LearnedSpell[Spell])
		{
			continue;
		}
		LearnedSpell[Spell] = true;
		for (int32& Slot : SlotSpell)
		{
			if (Slot < 0)
			{
				Slot = Spell;
				break;
			}
		}
	}
}

void ATBTowerGame::PressSlot(int32 Slot)
{
	if (IsMenuOpen())
	{
		SelectWeapon(Slot);   // w rozmowach i zagadkach cyfry wybierają odpowiedź
		return;
	}
	CastSpell(Slot);
}

float ATBTowerGame::GetCooldownMax(int32 Spell) const
{
	if (Spell < 0 || Spell >= TBData::SpellCount)
	{
		return 1.f;
	}
	return TBData::Spells[Spell].Cooldown * (1.f - 0.06f * SpellRanks[Spell]) / (1.f + FMath::Max(0.f, Stat(TBData::SkillHaste)) / 100.f) * (HasKey(TBData::KeyClock) ? 0.7f : 1.f);
}

float ATBTowerGame::GetSkillCost(int32 Spell) const
{
	if (Spell < 0 || Spell >= TBData::SpellCount)
	{
		return 0.f;
	}
	return TBData::Spells[Spell].ManaCost * (HasKey(TBData::KeyEcho) ? 1.4f : 1.f);
}

float ATBTowerGame::AllDamageFactor() const
{
	float Factor = 1.f;
	if (HasKey(TBData::KeyGlass)) { Factor *= 1.5f; }
	if (HasKey(TBData::KeyCalm)) { Factor *= 1.4f; }
	if (HasKey(TBData::KeyPack)) { Factor *= 0.8f; }
	if (HasKey(TBData::KeySky)) { Factor *= bGrounded ? 0.8f : 1.45f; }
	if (HasKey(TBData::KeyMidas)) { Factor *= 1.f + FMath::Min(0.6f, Gold / 6000.f); }
	if (HasKey(TBData::KeyMonk))
	{
		for (const FTBItem& Item : Equipped)
		{
			Factor *= Item.bValid ? 1.f : 1.14f;
		}
	}
	for (const FTBZone& Zone : Zones)
	{
		if (Zone.Spell == TBData::WarBanner && FMath::Abs(OffsetTo(Zone.Angle, Zone.Height, PlayerAngle, PlayerHeight).Size()) < Zone.Radius)
		{
			Factor *= 1.3f;
			break;
		}
	}
	return Factor;
}

// ================================================================== trafienia umiejętności

void ATBTowerGame::HitBossWith(int32 Spell, float Damage, float Angle, float Height)
{
	const int32 OldSpell = HitSpell;
	HitSpell = Spell;
	HitSpot = FVector2D(Angle, Height);
	bHitSpotSet = true;
	DamageBoss(Damage, false, false);
	bHitSpotSet = false;
	HitSpell = OldSpell;
}

void ATBTowerGame::HitArea(int32 Spell, float Angle, float Height, float Radius, float Damage, float Push, float Stun, bool bFreeze)
{
	const int32 OldSpell = HitSpell;
	HitSpell = Spell;
	float Bonus = 1.f;
	if (bAmbush && SmokeTime > 0.f)
	{
		Bonus = AmbushPower;
		bAmbush = false;
		SmokeTime = 0.f;
	}
	for (FTBEnemy& Enemy : Enemies)
	{
		if (Enemy.bDead || Enemy.bFriendly)
		{
			continue;
		}
		const FVector2D To = OffsetTo(Angle, Height, Enemy.Angle, Enemy.Height + EnemyCenterOffset(Enemy));
		if (To.Size() < Radius + TBData::Enemies[Enemy.Type].Radius * Enemy.SizeScale * 0.5f)
		{
			DamageEnemy(Enemy, Damage * Bonus, To.X >= 0.f ? 1.f : -1.f, Push, false);
			if (!Enemy.bDead && Stun > 0.f && Enemy.Totem == 0)
			{
				Enemy.StunTime = FMath::Max(Enemy.StunTime, Stun * (Enemy.bElite ? 0.6f : 1.f));
				Enemy.bFrozen = bFreeze;
				Enemy.WindUp = 0.f;
			}
		}
	}
	if (Boss.bAlive && OffsetTo(Angle, Height, Boss.Angle, BossCenterHeight()).Size() < Radius + BossRadius())
	{
		HitBossWith(Spell, Damage * Bonus, Angle, Height);
		if (bFreeze)
		{
			Boss.Slow = FMath::Max(Boss.Slow, 2.f);
		}
	}
	HitSpell = OldSpell;
}

void ATBTowerGame::AddGuardDamage(float Amount)
{
	if (!Boss.bAlive || Boss.Exposed > 0.f || Amount <= 0.f)
	{
		return;
	}
	const float Runes = 25.f * CountRune(TBData::RuneHammer) + ((GetWeaponTraits() & TBData::TraitBreaker) ? 50.f : 0.f);
	Boss.Guard += Amount * (1.f + (Stat(TBData::Stagger) + Runes) / 100.f);
	Boss.GuardDelay = 3.f;
	if (Boss.Guard >= GetGuardMax())
	{
		++Boss.Breaks;
		ExposeBoss(4.5f, TEXT("GARDA ZŁAMANA!"));
	}
}

// ================================================================== nowe umiejętności

void ATBTowerGame::CastNewSkill(int32 Spell, float Power)
{
	const float WalkR = GetWalkRadius();
	const float Chest = PlayerHeight + 82.f;
	const float Dir = bFacingRight ? 1.f : -1.f;
	const float Lasting = 1.f + Stat(TBData::SkillDuration) / 100.f;
	const FVector2D Aim = AimDirection * FMath::Min(AimDistance, 720.f);
	const float TargetAngle = FMath::UnwindRadians(PlayerAngle + static_cast<float>(Aim.X) / WalkR);
	const float TargetHeight = Chest + static_cast<float>(Aim.Y);
	// podłoga pod kursorem: tam stają ściany, miny i chmury
	const FTBLedge* Under = FindLedgeBelow(TargetAngle, TargetHeight + 60.f);
	const float GroundUnder = Under ? Under->Floor * FloorSpacing : PlayerHeight;

	auto AddZone = [&](float Angle, float Height, float Radius, float Time) -> FTBZone&
	{
		FTBZone Zone;
		Zone.Spell = static_cast<uint8>(Spell);
		Zone.Angle = FMath::UnwindRadians(Angle);
		Zone.Height = Height;
		Zone.Radius = Radius;
		Zone.Time = Zone.MaxTime = Time;
		Zone.Power = Power;
		Zone.Seed = Random.FRandRange(0.f, 10.f);
		Zones.Add(Zone);
		return Zones.Last();
	};
	auto Shoot = [&](const FVector2D& Way, float Speed, uint8 Type, float Damage, float Radius) -> FTBProjectile&
	{
		FTBProjectile Shot;
		Shot.Angle = FMath::UnwindRadians(PlayerAngle + static_cast<float>(Way.X) * 40.f / WalkR);
		Shot.Height = Chest + static_cast<float>(Way.Y) * 40.f;
		Shot.VelocityT = static_cast<float>(Way.X) * Speed;
		Shot.VelocityY = static_cast<float>(Way.Y) * Speed;
		Shot.Damage = Damage;
		Shot.Radius = Radius;
		Shot.Life = 2.2f;
		Shot.Type = Type;
		Shot.bFromPlayer = true;
		Shot.Spell = Spell;
		Projectiles.Add(Shot);
		return Projectiles.Last();
	};
	auto Turned = [&](float Degrees)
	{
		const float Rad = FMath::DegreesToRadians(Degrees);
		const float X = static_cast<float>(AimDirection.X);
		const float Y = static_cast<float>(AimDirection.Y);
		return FVector2D(X * FMath::Cos(Rad) - Y * FMath::Sin(Rad), X * FMath::Sin(Rad) + Y * FMath::Cos(Rad));
	};

	switch (Spell)
	{
	case TBData::ShieldBash:
		DashDirection = Dir;
		DashTime = 0.14f;
		InvulnerableTime = FMath::Max(InvulnerableTime, 0.3f);
		HitArea(Spell, PlayerAngle + Dir * 110.f / WalkR, Chest, 150.f, Power * 1.9f, 950.f, 1.4f);
		SpawnAnim(TBData::HolyShield, PlayerAngle + Dir * 110.f / WalkR, Chest, 300.f, 0.4f, false);
		SpawnDust(10, 1.4f);
		ShakeTime = 0.25f;
		ShakeStrength = 9.f;
		Sfx(TEXT("hit_heavy"));
		break;
	case TBData::LeapSlam:
		DiveSpell = Spell;
		DiveFrom = PlayerHeight;
		HeldPower = Power;
		PlayerSpeed = FMath::Clamp(static_cast<float>(Aim.X) / 0.62f, -1150.f, 1150.f);
		PlayerVelocityY = 1080.f + FMath::Clamp(static_cast<float>(Aim.Y), 0.f, 400.f) * 0.9f;
		LaunchTime = 0.8f;
		bGrounded = false;
		bJumpCuttable = false;
		InvulnerableTime = FMath::Max(InvulnerableTime, 0.35f);
		SpawnDust(12, 1.4f);
		Sfx(TEXT("jump"));
		break;
	case TBData::Whirl:
		WhirlTime = 2.f * Lasting;
		WhirlTick = 0.f;
		Sfx(TEXT("swing"));
		break;
	case TBData::StoneSpikes:
	{
		const FTBLedge* Mine = FindLedgeBelow(PlayerAngle, PlayerHeight + 5.f);
		const float Top = Mine ? Mine->Floor * FloorSpacing : PlayerHeight;
		for (int32 Index = 0; Index < 7; ++Index)
		{
			FTBZone& Zone = AddZone(PlayerAngle + Dir * (90.f + Index * 85.f) / WalkR, Top, 70.f, 0.6f + Index * 0.07f);
			Zone.Seed = 0.f;
		}
		ShakeTime = 0.3f;
		ShakeStrength = 7.f;
		Sfx(TEXT("spikes"));
		break;
	}
	case TBData::WarBanner:
		AddZone(PlayerAngle, bGrounded ? PlayerHeight : GroundUnder, 340.f, 8.f * Lasting);
		Speak(TEXT("Pod sztandar!"));
		Sfx(TEXT("holy"), 0.7f);
		break;
	case TBData::Judgement:
		AddZone(TargetAngle, GroundUnder, 260.f, 1.25f);
		Sfx(TEXT("holy"));
		break;
	case TBData::ShadowStep:
	{
		// cel najbliżej kursora
		float Best = 560.f;
		float ToAngle = 0.f;
		float ToHeight = -1.f;
		for (const FTBEnemy& Enemy : Enemies)
		{
			const float Distance = Enemy.bDead || Enemy.bFriendly ? 99999.f : static_cast<float>(OffsetTo(TargetAngle, TargetHeight, Enemy.Angle, Enemy.Height).Size());
			if (Distance < Best)
			{
				Best = Distance;
				ToAngle = Enemy.Angle + (Enemy.bFacingRight ? -1.f : 1.f) * 80.f / WalkR;
				ToHeight = FMath::Max(Enemy.Height, Enemy.HomeFloor * FloorSpacing);
			}
		}
		if (Boss.bAlive && OffsetTo(TargetAngle, TargetHeight, Boss.Angle, BossCenterHeight()).Size() < Best + BossRadius())
		{
			ToAngle = Boss.Angle + (Boss.bFacingRight ? -1.f : 1.f) * (BossRadius() * 0.8f + 60.f) / WalkR;
			ToHeight = Boss.Floor * FloorSpacing;
		}
		if (ToHeight < 0.f)
		{
			ToAngle = TargetAngle;
			ToHeight = FMath::Max(TargetHeight - 82.f, PlayerHeight - 200.f);
		}
		SpawnAnim(TBData::Blink, PlayerAngle, Chest, 320.f, 0.4f, false);
		PlayerAngle = FMath::UnwindRadians(ToAngle);
		PlayerHeight = FMath::Min(ToHeight + 4.f, Boss.bAlive ? GetBarrierHeight() - 20.f : ToHeight + 4.f);
		PlayerVelocityY = 0.f;
		PlayerSpeed = 0.f;
		PeakHeight = PlayerHeight;
		bGrounded = false;
		bAmbush = true;
		AmbushPower = 2.f;
		SmokeTime = FMath::Max(SmokeTime, 0.8f);
		InvulnerableTime = FMath::Max(InvulnerableTime, 0.4f);
		SpawnAnim(TBData::Blink, PlayerAngle, PlayerHeight + 82.f, 320.f, 0.4f, true);
		Sfx(TEXT("dash"));
		break;
	}
	case TBData::KnifeFan:
		for (int32 Index = 0; Index < 12; ++Index)
		{
			FTBProjectile& Knife = Shoot(Turned(Index * 30.f), 1100.f, 16, Power * 0.9f, 14.f);
			Knife.Life = 0.6f;
			Knife.Pierce = 2;
		}
		Sfx(TEXT("shoot_bow"));
		break;
	case TBData::SmokeBomb:
		SmokeTime = 3.f * Lasting;
		bAmbush = true;
		AmbushPower = 3.f;
		for (int32 Index = 0; Index < 4; ++Index)
		{
			SpawnDust(12, 1.f + Index);
		}
		Sfx(TEXT("explode"), 0.5f, 0.3f);
		break;
	case TBData::PoisonCloud:
		AddZone(TargetAngle, GroundUnder, 200.f, 6.f * Lasting);
		Sfx(TEXT("potion"));
		break;
	case TBData::DeathMark:
	{
		FTBEnemy* Marked = nullptr;
		float Best = 420.f;
		for (FTBEnemy& Enemy : Enemies)
		{
			const float Distance = Enemy.bDead || Enemy.bFriendly ? 99999.f : static_cast<float>(OffsetTo(TargetAngle, TargetHeight, Enemy.Angle, Enemy.Height + EnemyCenterOffset(Enemy)).Size());
			if (Distance < Best)
			{
				Best = Distance;
				Marked = &Enemy;
			}
		}
		if (Boss.bAlive)
		{
			Boss.Mark = 7.f * Lasting;
			Boss.MarkDamage = 0.f;
			AddGuardDamage(TBData::Spells[Spell].Stagger);
		}
		else if (Marked)
		{
			Marked->bMarked = true;
		}
		else
		{
			SpellCooldowns[Spell] = 1.f;
			ShowMessage(TEXT("Brak celu przy kursorze."));
		}
		Sfx(TEXT("ritual"), 0.6f);
		break;
	}
	case TBData::BladeStorm:
		StormTime = 1.5f;
		StormTick = 0.f;
		HeldPower = Power;
		Speak(TEXT("Nic osobistego!"));
		Sfx(TEXT("dash"));
		break;
	case TBData::IceSpears:
		for (int32 Index = 0; Index < 5; ++Index)
		{
			FTBProjectile& Spear = Shoot(Turned(-36.f + Index * 18.f), 760.f, 13, Power * 0.95f, 18.f);
			Spear.bHoming = true;
			Spear.bFrost = true;
		}
		Sfx(TEXT("freeze"));
		break;
	case TBData::FireWall:
		AddZone(TargetAngle, GroundUnder, 95.f, 6.f * Lasting);
		Sfx(TEXT("fireball"));
		break;
	case TBData::ArcaneOrb:
	{
		FTBProjectile& Orb = Shoot(AimDirection, 270.f, 18, Power * 0.95f, 62.f);
		Orb.Life = 3.6f * Lasting;
		Orb.Pierce = 999;
		Orb.bCharged = true;
		Sfx(TEXT("thunder"), 0.6f);
		break;
	}
	case TBData::BlackHole:
		AddZone(TargetAngle, TargetHeight, 380.f, 3.f * Lasting);
		Sfx(TEXT("shades"));
		break;
	case TBData::TimeWarp:
		WarpTime = 5.f * Lasting;
		SpawnAnim(TBData::AnimBless, PlayerAngle, Chest, 620.f, 0.9f, true);
		Speak(TEXT("Poczekajcie chwilę."));
		Sfx(TEXT("holy"), 0.6f, 0.3f);
		break;
	case TBData::DoomBeam:
		BeamTime = 2.f;
		BeamTick = 0.f;
		HeldPower = Power;
		Sfx(TEXT("boss_roar"), 0.4f, 0.3f);
		break;
	case TBData::ArrowRain:
		AddZone(TargetAngle, GroundUnder, 190.f, 3.f * Lasting);
		Sfx(TEXT("shoot_bow"));
		break;
	case TBData::ExplosiveTrap:
	{
		int32 Count = 0;
		int32 Oldest = -1;
		for (int32 Index = 0; Index < Zones.Num(); ++Index)
		{
			if (Zones[Index].Spell == TBData::ExplosiveTrap)
			{
				++Count;
				Oldest = Oldest < 0 ? Index : Oldest;
			}
		}
		if (Count >= 3)
		{
			Zones.RemoveAt(Oldest);
		}
		AddZone(PlayerAngle, bGrounded ? PlayerHeight : GroundUnder, 200.f, 25.f);
		Sfx(TEXT("block"), 0.6f);
		break;
	}
	case TBData::FrostArrow:
	{
		FTBProjectile& Arrow = Shoot(AimDirection, 1700.f, 13, Power * 2.8f, 26.f);
		Arrow.bFrost = true;
		Arrow.bCharged = true;
		Arrow.Pierce = 2;
		Sfx(TEXT("shoot_bow"));
		break;
	}
	case TBData::Falcon:
		FalconTime = 12.f * Lasting;
		FalconTick = 0.4f;
		FalconAngle = PlayerAngle;
		FalconHeight = Chest + 160.f;
		Sfx(TEXT("quest"), 0.6f, 0.3f);
		break;
	case TBData::BackShot:
		PlayerSpeed = -Dir * 820.f;
		PlayerVelocityY = 700.f;
		LaunchTime = 0.4f;
		bGrounded = false;
		bJumpCuttable = false;
		InvulnerableTime = FMath::Max(InvulnerableTime, 0.35f);
		for (int32 Index = 0; Index < 5; ++Index)
		{
			FTBProjectile& Arrow = Shoot(Turned(-14.f + Index * 7.f), 1500.f, 0, Power * 0.85f, 14.f);
			Arrow.Pierce = 1 + FMath::RoundToInt(Stat(TBData::Pierce));
		}
		Sfx(TEXT("shoot_bow"));
		break;
	case TBData::Turret:
		AddZone(PlayerAngle, bGrounded ? PlayerHeight : GroundUnder, 700.f, 12.f * Lasting);
		Sfx(TEXT("block"));
		break;
	case TBData::SkyDive:
		if (bGrounded)
		{
			SpellCooldowns[Spell] = 0.3f;
			Mana = FMath::Min(GetMaxMana(), Mana + GetSkillCost(Spell));
			ShowMessage(TEXT("Bomba z góry: użyj w locie!"));
			break;
		}
		DiveSpell = Spell;
		DiveFrom = PlayerHeight;
		HeldPower = Power;
		PlayerVelocityY = -2400.f;
		PlayerSpeed *= 0.2f;
		if (HookState == 4)
		{
			HookState = 3;
		}
		InvulnerableTime = FMath::Max(InvulnerableTime, 0.5f);
		Sfx(TEXT("dash"));
		break;
	default:   // drugi oddech
	{
		Mana = FMath::Min(GetMaxMana(), Mana + 60.f);
		const float Heal = FMath::Min(GetMaxHealth() * 0.15f, GetMaxHealth() - Health);
		Health += Heal;
		AddFloatText(PlayerAngle, PlayerHeight + 180.f, FMath::RoundToInt(Heal), 3);
		for (int32 Index = 0; Index < TBData::SpellCount; ++Index)
		{
			if (Index != Spell)
			{
				SpellCooldowns[Index] = FMath::Max(0.f, SpellCooldowns[Index] - 4.f);
			}
		}
		SpawnAnim(TBData::Heal, PlayerAngle, Chest, 360.f, 0.6f, true);
		Sfx(TEXT("potion"));
		break;
	}
	}
}

void ATBTowerGame::LandSlam()
{
	if (DiveSpell < 0)
	{
		return;
	}
	const int32 Spell = DiveSpell;
	DiveSpell = -1;
	LaunchTime = 0.f;
	const float Drop = FMath::Max(0.f, FMath::Max(PeakHeight, DiveFrom) - PlayerHeight);
	const float Strength = Spell == TBData::SkyDive ? 1.4f + FMath::Min(4.f, Drop / 260.f) : 2.6f;
	PeakHeight = PlayerHeight;   // to był plan, nie upadek: bez leżenia plackiem
	HitArea(Spell, PlayerAngle, PlayerHeight + 40.f, 240.f, HeldPower * Strength, 900.f, 0.9f);
	SpawnAnim(TBData::Quake, PlayerAngle, PlayerHeight + 130.f, 560.f, 0.6f, false);
	SpawnDust(20, 2.2f);
	ShakeTime = 0.4f;
	ShakeStrength = 13.f;
	InvulnerableTime = FMath::Max(InvulnerableTime, 0.25f);
	Sfx(TEXT("boss_slam"));
}

// ================================================================== to, co trwa

void ATBTowerGame::UpdateSkills(float Dt)
{
	const float WalkR = GetWalkRadius();
	const float Chest = PlayerHeight + 82.f;
	SmokeTime = FMath::Max(0.f, SmokeTime - Dt);
	WarpTime = FMath::Max(0.f, WarpTime - Dt);
	RhythmTime = FMath::Max(0.f, RhythmTime - Dt);
	LaunchTime = FMath::Max(0.f, LaunchTime - Dt);
	if (SmokeTime <= 0.f)
	{
		bAmbush = false;
	}
	if (!IsAlive())
	{
		WhirlTime = StormTime = BeamTime = FalconTime = 0.f;
		return;
	}
	const float Power = SpellScale();

	if (WhirlTime > 0.f)
	{
		WhirlTime -= Dt;
		WhirlTick -= Dt;
		SpinAngle += 1080.f * Dt;
		if (WhirlTick <= 0.f)
		{
			WhirlTick = 0.25f;
			HitArea(TBData::Whirl, PlayerAngle, Chest, 185.f, Power * 0.85f * (1.f + 0.18f * SpellRanks[TBData::Whirl]), 260.f);
			Sfx(TEXT("swing"), 0.6f, 0.2f);
		}
	}
	if (StormTime > 0.f)
	{
		StormTime -= Dt;
		StormTick -= Dt;
		InvulnerableTime = FMath::Max(InvulnerableTime, 0.2f);
		if (StormTick <= 0.f)
		{
			StormTick = 0.125f;
			TArray<FVector2D> Spots;
			for (const FTBEnemy& Enemy : Enemies)
			{
				if (!Enemy.bDead && !Enemy.bFriendly && OffsetTo(PlayerAngle, Chest, Enemy.Angle, Enemy.Height).Size() < 700.f)
				{
					Spots.Add(FVector2D(Enemy.Angle, Enemy.Height + EnemyCenterOffset(Enemy)));
				}
			}
			if (Boss.bAlive)
			{
				// tnie zza pleców bossa
				Spots.Add(FVector2D(Boss.Angle + (Boss.bFacingRight ? -1.f : 1.f) * BossRadius() * 0.7f / WalkR, Boss.Floor * FloorSpacing + 50.f));
			}
			if (Spots.Num() > 0)
			{
				const FVector2D Spot = Spots[Random.RandRange(0, Spots.Num() - 1)];
				HitArea(TBData::BladeStorm, static_cast<float>(Spot.X), static_cast<float>(Spot.Y), 120.f, HeldPower * 1.15f, 120.f, 0.3f);
				FTBParticle Slash;
				Slash.Angle = static_cast<float>(Spot.X);
				Slash.Height = static_cast<float>(Spot.Y);
				Slash.Radius = WalkR + 12.f;
				Slash.MaxLife = Slash.Life = 0.2f;
				Slash.StartSize = 220.f;
				Slash.EndSize = 300.f;
				Slash.Rotation = Random.FRandRange(0.f, 360.f);
				Slash.Color = FLinearColor(0.7f, 1.f, 0.8f, 1.f);
				Slash.Type = 3;
				Particles.Add(Slash);
				Sfx(TEXT("swing"), 0.7f, 0.25f);
			}
		}
	}
	if (BeamTime > 0.f)
	{
		BeamTime -= Dt;
		BeamTick -= Dt;
		if (BeamTick <= 0.f)
		{
			BeamTick = 0.1f;
			const float Damage = HeldPower * 0.6f;
			HitSpell = TBData::DoomBeam;
			for (FTBEnemy& Enemy : Enemies)
			{
				if (Enemy.bDead || Enemy.bFriendly)
				{
					continue;
				}
				const FVector2D To = OffsetTo(PlayerAngle, Chest, Enemy.Angle, Enemy.Height + EnemyCenterOffset(Enemy));
				const float Along = static_cast<float>(FVector2D::DotProduct(To, AimDirection));
				if (Along > 0.f && Along < 1000.f && (To - AimDirection * Along).Size() < 55.f + TBData::Enemies[Enemy.Type].Radius)
				{
					DamageEnemy(Enemy, Damage, AimDirection.X >= 0.f ? 1.f : -1.f, 60.f, false);
				}
			}
			HitSpell = -1;
			if (Boss.bAlive)
			{
				const FVector2D To = OffsetTo(PlayerAngle, Chest, Boss.Angle, BossCenterHeight());
				const float Along = static_cast<float>(FVector2D::DotProduct(To, AimDirection));
				if (Along > 0.f && Along < 1000.f + BossRadius() && (To - AimDirection * Along).Size() < 40.f + BossRadius())
				{
					// punkt, w którym promień dotyka bossa, decyduje o trafieniu w słabe miejsce
					const float Touch = FMath::Max(0.f, Along - BossRadius() * 0.7f);
					HitBossWith(TBData::DoomBeam, Damage, PlayerAngle + static_cast<float>(AimDirection.X) * Touch / WalkR, Chest + static_cast<float>(AimDirection.Y) * Touch);
				}
			}
			ShakeTime = 0.1f;
			ShakeStrength = 4.f;
			Sfx(TEXT("fireball"), 0.35f, 0.3f);
		}
	}
	if (FalconTime > 0.f)
	{
		FalconTime -= Dt;
		FalconTick -= Dt;
		float ToAngle = PlayerAngle - (bFacingRight ? 90.f : -90.f) / WalkR;
		float ToHeight = Chest + 120.f + FMath::Sin(GameTime * 3.f) * 14.f;
		float Found = 0.f;
		float FoundHeight = 0.f;
		if (FalconTick <= 0.5f && FindTarget(760.f, Found, FoundHeight))
		{
			ToAngle = Found;
			ToHeight = FoundHeight;
			if (FalconTick <= 0.f)
			{
				FalconTick = 1.2f;
				HitArea(TBData::Falcon, Found, FoundHeight, 60.f, Power * 1.3f * (1.f + 0.18f * SpellRanks[TBData::Falcon]) * (1.f + Stat(TBData::CompanionPower) / 100.f), 200.f, 0.3f);
				SpawnStars(4, Found, FoundHeight);
			}
		}
		else if (FalconTick <= 0.f)
		{
			FalconTick = 0.2f;
		}
		FalconAngle = FMath::UnwindRadians(FalconAngle + AngleDelta(FalconAngle, ToAngle) * FMath::Min(1.f, 9.f * Dt));
		FalconHeight += (ToHeight - FalconHeight) * FMath::Min(1.f, 9.f * Dt);
	}
	// kula tajemna razi wciąż od nowa
	for (FTBProjectile& Shot : Projectiles)
	{
		if (Shot.Type == 18 && FMath::FloorToInt(Shot.Life / 0.35f) != FMath::FloorToInt((Shot.Life + Dt) / 0.35f))
		{
			Shot.HitEnemyIds.Reset();
		}
	}
	UpdateZones(Dt);
}

void ATBTowerGame::UpdateZones(float Dt)
{
	const float WalkR = GetWalkRadius();
	for (int32 Index = 0; Index < Zones.Num(); ++Index)
	{
		FTBZone& Zone = Zones[Index];
		Zone.Time -= Dt;
		Zone.Tick -= Dt;
		const float Age = Zone.MaxTime - Zone.Time;
		switch (Zone.Spell)
		{
		case TBData::StoneSpikes:
			if (!Zone.bDone && Zone.Time < 0.55f)
			{
				Zone.bDone = true;
				HitArea(Zone.Spell, Zone.Angle, Zone.Height + 60.f, 85.f, Zone.Power * 1.5f, 200.f, 0.7f);
				SpawnDust(3, 0.8f);
			}
			break;
		case TBData::WarBanner:
			if (Zone.Tick <= 0.f)
			{
				Zone.Tick = 0.5f;
				if (OffsetTo(Zone.Angle, Zone.Height, PlayerAngle, PlayerHeight).Size() < Zone.Radius)
				{
					Health = FMath::Min(GetMaxHealth(), Health + GetMaxHealth() * 0.008f);
				}
			}
			break;
		case TBData::Judgement:
			if (!Zone.bDone && Zone.Time < 0.45f)
			{
				Zone.bDone = true;
				HitArea(Zone.Spell, Zone.Angle, Zone.Height + 80.f, 280.f, Zone.Power * 9.f, 700.f, 2.f);
				ShakeTime = 0.6f;
				ShakeStrength = 18.f;
				SpawnStars(24, Zone.Angle, Zone.Height + 60.f);
				Sfx(TEXT("boss_slam"));
				Sfx(TEXT("explode"));
			}
			break;
		case TBData::PoisonCloud:
			if (Zone.Tick <= 0.f)
			{
				Zone.Tick = 0.5f;
				HitArea(Zone.Spell, Zone.Angle, Zone.Height + 70.f, Zone.Radius, Zone.Power * 0.4f * (1.f + Stat(TBData::DotDamage) / 100.f), 0.f);
				for (FTBEnemy& Enemy : Enemies)
				{
					if (!Enemy.bDead && !Enemy.bFriendly && OffsetTo(Zone.Angle, Zone.Height + 70.f, Enemy.Angle, Enemy.Height).Size() < Zone.Radius)
					{
						Enemy.PoisonTime = 3.f;
						Enemy.PoisonDps = FMath::Max(Enemy.PoisonDps, Zone.Power * 0.4f);
					}
				}
			}
			break;
		case TBData::FireWall:
			if (Zone.Tick <= 0.f)
			{
				Zone.Tick = 0.4f;
				HitArea(Zone.Spell, Zone.Angle, Zone.Height + 100.f, Zone.Radius, Zone.Power * 0.55f * (1.f + 0.5f * Stat(TBData::DotDamage) / 100.f), 120.f);
			}
			for (FTBProjectile& Shot : Projectiles)
			{
				if (!Shot.bFromPlayer && Shot.Type != 12 && FMath::Abs(AngleDelta(Zone.Angle, Shot.Angle)) * WalkR < 50.f && Shot.Height > Zone.Height && Shot.Height < Zone.Height + 300.f)
				{
					Shot.bDead = true;
				}
			}
			break;
		case TBData::BlackHole:
			for (FTBEnemy& Enemy : Enemies)
			{
				if (Enemy.bDead || Enemy.bFriendly || Enemy.Totem > 0 || Enemy.bFalling)
				{
					continue;
				}
				const FVector2D To = OffsetTo(Enemy.Angle, Enemy.Height, Zone.Angle, Zone.Height);
				if (To.Size() < Zone.Radius)
				{
					Enemy.Angle = FMath::UnwindRadians(Enemy.Angle + FMath::Sign(static_cast<float>(To.X)) * FMath::Min(FMath::Abs(static_cast<float>(To.X)), 340.f * Dt) / WalkR);
					Enemy.WindUp = 0.f;
				}
			}
			if (Zone.Tick <= 0.f)
			{
				Zone.Tick = 0.45f;
				HitArea(Zone.Spell, Zone.Angle, Zone.Height, 190.f, Zone.Power * 0.45f, 0.f);
			}
			if (!Zone.bDone && Zone.Time <= 0.05f)
			{
				Zone.bDone = true;
				HitArea(Zone.Spell, Zone.Angle, Zone.Height, 280.f, Zone.Power * 3.2f, 800.f, 0.8f);
				SpawnAnim(TBData::MeteorRain, Zone.Angle, Zone.Height, 560.f, 0.6f, false);
				ShakeTime = 0.4f;
				ShakeStrength = 12.f;
				Sfx(TEXT("explode"));
			}
			break;
		case TBData::ArrowRain:
			if (Zone.Tick <= 0.f)
			{
				Zone.Tick = 0.11f;
				FTBProjectile Arrow;
				Arrow.Angle = FMath::UnwindRadians(Zone.Angle + Random.FRandRange(-1.f, 1.f) * Zone.Radius / WalkR);
				Arrow.Height = Zone.Height + 620.f;
				Arrow.VelocityT = Random.FRandRange(-60.f, 60.f);
				Arrow.VelocityY = -1500.f;
				Arrow.Damage = Zone.Power * 0.62f;
				Arrow.Radius = 14.f;
				Arrow.Life = 0.5f;
				Arrow.bFromPlayer = true;
				Arrow.Spell = Zone.Spell;
				Projectiles.Add(Arrow);
			}
			break;
		case TBData::ExplosiveTrap:
		{
			bool bStep = Boss.bAlive && FMath::Abs(AngleDelta(Zone.Angle, Boss.Angle)) * WalkR < BossRadius() * 0.8f && FMath::Abs(Boss.Height - Zone.Height) < 120.f;
			for (const FTBEnemy& Enemy : Enemies)
			{
				bStep |= !Enemy.bDead && !Enemy.bFriendly && OffsetTo(Zone.Angle, Zone.Height, Enemy.Angle, Enemy.Height).Size() < 90.f;
			}
			if (Age > 0.5f && bStep)
			{
				HitArea(Zone.Spell, Zone.Angle, Zone.Height + 20.f, Zone.Radius * (1.f + Stat(TBData::SplashRadius) / 200.f), Zone.Power * 3.f, 800.f, 0.7f);
				SpawnAnim(TBData::Fireball, Zone.Angle, Zone.Height + 60.f, 420.f, 0.5f, false);
				ShakeTime = 0.3f;
				ShakeStrength = 9.f;
				Sfx(TEXT("explode"));
				Zone.Time = 0.f;
			}
			break;
		}
		case TBData::Turret:
			if (Zone.Tick <= 0.f)
			{
				Zone.Tick = 0.42f;
				float BestDistance = Zone.Radius;
				FVector2D Way = FVector2D::ZeroVector;
				const float Muzzle = Zone.Height + 90.f;
				for (const FTBEnemy& Enemy : Enemies)
				{
					const FVector2D To = OffsetTo(Zone.Angle, Muzzle, Enemy.Angle, Enemy.Height + EnemyCenterOffset(Enemy));
					if (!Enemy.bDead && !Enemy.bFriendly && To.Size() < BestDistance)
					{
						BestDistance = static_cast<float>(To.Size());
						Way = To;
					}
				}
				if (Way.IsNearlyZero() && Boss.bAlive)
				{
					Way = OffsetTo(Zone.Angle, Muzzle, Boss.Angle, BossCenterHeight());
				}
				if (!Way.IsNearlyZero())
				{
					const FVector2D Unit = Way.GetSafeNormal();
					Zone.Seed = static_cast<float>(FMath::Atan2(Unit.Y, Unit.X));
					FTBProjectile Bolt;
					Bolt.Angle = Zone.Angle;
					Bolt.Height = Muzzle;
					Bolt.VelocityT = static_cast<float>(Unit.X) * 1700.f;
					Bolt.VelocityY = static_cast<float>(Unit.Y) * 1700.f;
					Bolt.Damage = Zone.Power * 0.95f;
					Bolt.Radius = 14.f;
					Bolt.Life = 0.7f;
					Bolt.Type = 1;
					Bolt.bFromPlayer = true;
					Bolt.Spell = Zone.Spell;
					Projectiles.Add(Bolt);
					Sfx(TEXT("shoot_bolt"), 0.35f, 0.15f);
				}
			}
			break;
		default:
			break;
		}
	}
	Zones.RemoveAll([](const FTBZone& Zone) { return Zone.Time <= 0.f; });
}

/** Ile gardy zabiera jedno trafienie tej umiejętności (-2: granat albo odbity pocisk, -3: atak F). */
float ATBTowerGame::SkillGuard(int32 Spell)
{
	if (Spell == -2)
	{
		return 13.f;
	}
	if (Spell < 0 || Spell >= TBData::SpellCount)
	{
		return Spell == -3 ? 4.f : 0.f;
	}
	return TBData::Spells[Spell].Stagger / SkillHits(Spell);
}
