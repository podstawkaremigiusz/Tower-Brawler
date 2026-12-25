// Tower Brawler – v23: garda i słabe punkty bossów, filary na arenie, totemy oraz czterej wielcy bossowie
// (smok Zenobiusz, buldożer Bogumił, Zegarmistrz, Krowa Sołtysa).
#include "TBTowerGame.h"

#include "TBAudio.h"

namespace
{
	constexpr float PillarRebuild = 16.f;
}

// ================================================================== wspólne narzędzia

void ATBTowerGame::AddHazard(float Angle, float Timer, float Damage, uint8 Style)
{
	FTBHazard Hazard;
	Hazard.Angle = FMath::UnwindRadians(Angle);
	Hazard.Floor = Boss.Floor;
	Hazard.Timer = Timer;
	Hazard.Damage = Damage;
	Hazard.Style = Style;
	Hazards.Add(Hazard);
}

void ATBTowerGame::BossShot(uint8 Type, const FVector2D& Dir, float Speed, float Damage, float Radius, float HeightOffset, float ShotGravity)
{
	FTBProjectile Shot;
	Shot.Angle = Boss.Angle;
	Shot.Height = BossCenterHeight() + HeightOffset;
	Shot.VelocityT = static_cast<float>(Dir.X) * Speed;
	Shot.VelocityY = static_cast<float>(Dir.Y) * Speed;
	Shot.Gravity = ShotGravity;
	Shot.Damage = Damage;
	Shot.Radius = Radius;
	Shot.Life = 4.f;
	Shot.Type = Type;
	Shot.bFromPlayer = false;
	Projectiles.Add(Shot);
}

void ATBTowerGame::SpawnTotems(uint8 Kind, int32 Count, float Life)
{
	for (int32 Index = 0; Index < Count; ++Index)
	{
		FTBEnemy Totem;
		Totem.Id = NextEnemyId++;
		Totem.Type = TBData::Biter;
		Totem.Totem = Kind;
		Totem.HomeFloor = Boss.Floor;
		const float Around = Kind == 2 ? (Index == 0 ? 1.f : -1.f) * (430.f + 160.f * (Index / 2)) / GetWalkRadius() : 2.f * PI / Count * Index + 0.5f;
		Totem.Angle = Totem.HomeAngle = FMath::UnwindRadians((Kind == 2 ? Boss.Angle : PlayerAngle) + Around);
		Totem.Height = Totem.HomeHeight = Boss.Floor * FloorSpacing;
		Totem.MaxHealth = Totem.Health = Life;
		Totem.SizeScale = 1.4f;
		Totem.bRevived = true;
		PendingEnemies.Add(Totem);
	}
}

void ATBTowerGame::OnTotemBroken(const FTBEnemy& Enemy)
{
	if (!Boss.bAlive)
	{
		return;
	}
	if (Enemy.Totem == 2)
	{
		// fałszywy zegarmistrz: tyka i wybucha
		for (int32 Index = -1; Index <= 1; ++Index)
		{
			AddHazard(Enemy.Angle + Index * 110.f / GetWalkRadius(), 0.55f, Boss.Damage * 1.2f, 0);
		}
		Boss.Health = FMath::Min(Boss.MaxHealth, Boss.Health + Boss.MaxHealth * 0.02f);
		ShowMessage(TEXT("To była kopia! Prawdziwy rzuca cień."));
		return;
	}
	int32 Left = 0;
	for (const FTBEnemy& Other : Enemies)
	{
		Left += !Other.bDead && Other.Totem == 1 && Other.Id != Enemy.Id ? 1 : 0;
	}
	if (Left == 0)
	{
		ExposeBoss(6.f, TEXT("KRĄG PRZERWANY!"));
	}
	else
	{
		ShowMessage(FString::Printf(TEXT("Totem rozbity! Zostało: %d"), Left));
	}
}

bool ATBTowerGame::HitPillar(float Angle, float Reach)
{
	for (FTBPillar& Pillar : Pillars)
	{
		if (Pillar.Broken <= 0.f && FMath::Abs(AngleDelta(Angle, Pillar.Angle)) * GetWalkRadius() < Reach)
		{
			Pillar.Broken = PillarRebuild;
			for (int32 Index = 0; Index < 10; ++Index)
			{
				SpawnDust(2, 1.8f);
			}
			SpawnStars(16, Pillar.Angle, Boss.Floor * FloorSpacing + 120.f);
			ShakeTime = 0.5f;
			ShakeStrength = 16.f;
			Sfx(TEXT("boss_slam"));
			Sfx(TEXT("crack"));
			return true;
		}
	}
	return false;
}

void ATBTowerGame::ExposeBoss(float Seconds, const FString& Text)
{
	if (!Boss.bAlive)
	{
		return;
	}
	const bool bFresh = Boss.Exposed <= 0.f;
	Boss.Exposed = FMath::Max(Boss.Exposed, Seconds);
	Boss.Guard = 0.f;
	Boss.Rewind = 0.f;
	Boss.VelocityY = 0.f;
	SetBossState(3, Boss.Type == TBData::StoneGolem || Boss.Type == TBData::Footballer ? 1 : 0);
	Boss.StateTime = Seconds;
	if (bFresh)
	{
		SlowMotionTime = FMath::Max(SlowMotionTime, 0.35f);
		ShakeTime = 0.35f;
		ShakeStrength = 11.f;
		SpawnStars(20, Boss.Angle, BossCenterHeight() + 60.f);
		Sfx(TEXT("parry"));
		ShowMessage(FString::Printf(TEXT("%s Bij, ile wlezie!"), *Text));
	}
}

FVector2D ATBTowerGame::GetWeakSpot() const
{
	const float Front = Boss.bFacingRight ? 1.f : -1.f;
	const float R = BossRadius();
	const float Ground = Boss.Floor * FloorSpacing;
	switch (Boss.Type)
	{
	case TBData::RatKing: return FVector2D(-Front * R * 0.7f, Boss.Height + 90.f);
	case TBData::StoneGolem: return FVector2D(Front * 20.f, Boss.Height + 26.f);
	case TBData::FrostKnight: return FVector2D(-Front * R * 0.55f, Boss.Height + 130.f);
	case TBData::Dragon: return FVector2D(0.f, Boss.Height + 96.f);
	case TBData::Bulldozer: return FVector2D(-Front * R * 0.95f, Boss.Height + 150.f);
	case TBData::Cow: return FVector2D(Front * R * 0.75f, Boss.Height + 95.f);
	default: return FVector2D(0.f, FMath::Max(Ground + 60.f, BossCenterHeight()));
	}
}

FString ATBTowerGame::GetBossTip() const
{
	if (Boss.Exposed > 0.f)
	{
		return FString::Printf(TEXT("BEZ GARDY! Bij, jeszcze %.1f s"), Boss.Exposed);
	}
	switch (Boss.Type)
	{
	case TBData::RatKing: return TEXT("Z przodu nic mu nie zrobisz. Bij w plecy albo stań za filarem, gdy szarżuje!");
	case TBData::StoneGolem: return TEXT("Kamień nie boli, bolą stopy. Celuj nisko, przeskakuj fale.");
	case TBData::StormWitch: return FString::Printf(TEXT("Tarcza: %d. Zbijasz ją odbitymi kulami, liną albo granatem. Potem spadnie."), Boss.Charges);
	case TBData::Sphinx: return TEXT("Podejdź i odpowiadaj. Po dobrej odpowiedzi otwiera oko - tylko wtedy go zranisz.");
	case TBData::Footballer: return TEXT("Odbij w niego piłkę. Tylko GOL go przewraca!");
	case TBData::FrostKnight: return TEXT("Lód chroni go z przodu. Zajdź go od tyłu albo sparuj szarżę (PPM w ostatniej chwili).");
	case TBData::BeastWarlock: return TEXT("Dopóki stoją totemy, jest nietykalny. Rozbij krąg!");
	case TBData::Dragon: return TEXT("Łuski są twarde. Bij w brzuch od dołu albo wrzuć mu coś do pyska, gdy nabiera powietrza.");
	case TBData::Bulldozer: return TEXT("Spychacz zatrzyma wszystko. Zwab go na filar, a potem bij w chłodnicę z tyłu.");
	case TBData::Clockmaster: return TEXT("Kopie nie rzucają cienia. Gdy cofa czas, złam mu gardę umiejętnościami!");
	case TBData::Cow: return TEXT("Nigdy nie stój za krową. Bij w dzwonek z przodu, a szarżę puść na filar.");
	default: return FString();
	}
}

// ================================================================== czy ten cios w ogóle zaboli

float ATBTowerGame::BossGuardFactor(bool bMelee, uint8& OutTag)
{
	OutTag = 0;
	const float WalkR = GetWalkRadius();
	const float FromAngle = bHitSpotSet ? static_cast<float>(HitSpot.X) : PlayerAngle;
	const float FromHeight = bHitSpotSet ? static_cast<float>(HitSpot.Y) : PlayerHeight + 82.f + static_cast<float>(AimDirection.Y) * 70.f;
	const float Side = AngleDelta(Boss.Angle, FromAngle) * WalkR;
	const float Front = Boss.bFacingRight ? 1.f : -1.f;
	const bool bFront = Side * Front > 0.f;
	const float Low = FromHeight - Boss.Height;
	const bool bSkill = HitSpell != -1;
	const bool bBlade = HasKey(TBData::KeyBlade);
	if (Boss.Exposed > 0.f)
	{
		OutTag = 1;
		return bSkill ? (bBlade ? 0.9f : 1.5f) : 1.1f;
	}
	// zwykłe ciosy ledwo drapią, mocne są lepsze, umiejętności robią robotę
	const float Base = bSkill ? (bBlade ? 0.4f : 0.65f) : (bBlade ? 0.9f : (bHeavyHit ? 0.42f : 0.22f));
	switch (Boss.Type)
	{
	case TBData::RatKing:
		return bFront ? 0.f : Base;
	case TBData::StoneGolem:
		if (Low < 95.f)
		{
			OutTag = 1;
			return Base * 1.3f;
		}
		return Base * 0.08f;
	case TBData::StormWitch:
		return Boss.Charges > 0 ? 0.f : Base;
	case TBData::Sphinx:
		return 0.f;
	case TBData::Footballer:
		return Base * 0.2f;
	case TBData::FrostKnight:
		return bFront ? 0.f : Base * 1.1f;
	case TBData::BeastWarlock:
		return Enemies.ContainsByPredicate([](const FTBEnemy& Enemy) { return !Enemy.bDead && Enemy.Totem == 1; }) ? 0.f : Base;
	case TBData::Dragon:
		if (Boss.State == 1 && Boss.Attack == 0 && bFront && !bMelee)
		{
			ExposeBoss(5.f, TEXT("SMOK SIĘ ZAKRZTUSIŁ!"));
			OutTag = 1;
			return 1.2f;
		}
		return FromHeight < BossCenterHeight() - 30.f ? Base * 1.2f : Base * 0.08f;
	case TBData::Bulldozer:
		return bFront ? 0.f : Base * 0.9f;
	case TBData::Clockmaster:
		return Base;
	case TBData::Cow:
		return bFront ? Base * 1.1f : 0.f;
	default:
		return Base;
	}
}

void ATBTowerGame::DamageBoss(float Amount, bool bMelee, bool bAllowProcs)
{
	if (!Boss.bAlive || OpenMenu == ETBMenu::Qte)
	{
		return;   // trwa scena dobijania
	}
	const bool bSkill = HitSpell != -1;
	uint8 Tag = 0;
	float Multiplier = BossGuardFactor(bMelee, Tag);

	// wiedźma: tarczę zbijają odbite kule, granaty i lina
	if (Boss.Type == TBData::StormWitch && Boss.Charges > 0 && Boss.Exposed <= 0.f && HitSpell == -2 && Boss.Refused <= 0.f)
	{
		--Boss.Charges;
		Boss.Refused = 0.25f;
		Boss.HitFlash = 0.3f;
		SpawnStars(14, Boss.Angle, BossCenterHeight());
		Sfx(TEXT("crack"));
		if (Boss.Charges <= 0)
		{
			ExposeBoss(6.f, TEXT("TARCZA PĘKŁA!"));
		}
		else
		{
			ShowMessage(FString::Printf(TEXT("Tarcza pęka! Jeszcze %d."), Boss.Charges));
		}
		return;
	}
	// krowa kopie każdego, kto stoi za nią
	if (Boss.Type == TBData::Cow && bMelee && Multiplier <= 0.f && Boss.Refused <= 0.f)
	{
		HurtPlayer(Boss.Damage * 0.8f, AngleDelta(Boss.Angle, PlayerAngle) >= 0.f ? 1.f : -1.f);
		ShowMessage(TEXT("KOP! Nigdy nie stój za krową."));
	}
	AddGuardDamage((bSkill ? SkillGuard(HitSpell) : (bHeavyHit ? 4.5f : 0.8f)) * (Multiplier <= 0.f ? 0.35f : (Tag == 1 ? 1.3f : 1.f)));
	if (!Boss.bAlive)
	{
		return;
	}
	if (Multiplier <= 0.f)
	{
		if (Boss.Refused <= 0.f)
		{
			Boss.Refused = 0.45f;
			AddFloatText(Boss.Angle, BossCenterHeight() + BossRadius() * 0.8f, 0, 11);
			SpawnStars(3, Boss.Angle, BossCenterHeight());
			Sfx(TEXT("block"), 0.55f, 0.15f);
		}
		return;
	}
	const bool bCrit = bAllowProcs && !HasKey(TBData::KeyCalm) && (bForceCrit || Random.FRand() < GetCritChance());
	if (HasKey(TBData::KeyChaos)) { Multiplier *= Random.FRandRange(0.4f, 2.2f); }
	if (HasKey(TBData::KeyFirst)) { Multiplier *= Boss.Health > Boss.MaxHealth * 0.9f ? 2.f : 0.9f; }
	if (Boss.Mark > 0.f) { Multiplier *= 1.4f; }
	Multiplier *= 1.f + Stat(TBData::BossDamage) / 100.f;
	if (bAmbush && SmokeTime > 0.f)
	{
		Multiplier *= AmbushPower;
		bAmbush = false;
		SmokeTime = 0.f;
	}
	float Final = Amount * Multiplier * (bCrit ? GetCritMultiplier() : 1.f);
	// limit: w ciągu sekundy boss traci najwyżej kilka procent zdrowia, reszta prawie się nie liczy
	const float Cap = Boss.MaxHealth * (Boss.Exposed > 0.f ? 0.045f : 0.024f);
	const float Room = FMath::Max(0.f, Cap - Boss.Burst);
	Final = Final <= Room ? Final : Room + (Final - Room) * 0.12f;
	Boss.Burst += Final;
	Boss.Health -= Final;
	Boss.HitFlash = 0.12f;
	if (Boss.Mark > 0.f)
	{
		Boss.MarkDamage += Final * 0.35f;
	}
	AddFloatText(Boss.Angle, BossCenterHeight() + BossRadius() * 0.8f, FMath::Max(1, FMath::RoundToInt(Final)), bCrit ? 5 : (Tag == 1 ? 0 : 4));
	Sfx(bCrit ? TEXT("crit") : TEXT("hit"), 0.8f, 0.1f);
	{
		const bool bRightSide = AngleDelta(Boss.Angle, PlayerAngle) >= 0.f;
		const float SpotAngle = bHitSpotSet ? HitSpot.X + AngleDelta(static_cast<float>(HitSpot.X), Boss.Angle) * 0.6f : Boss.Angle;
		SpawnImpact(SpotAngle, bHitSpotSet ? static_cast<float>(HitSpot.Y) : BossCenterHeight(), bCrit ? 125.f : 84.f, (bRightSide ? 200.f : -20.f) + Random.FRandRange(-30.f, 30.f), bCrit ? FLinearColor(1.f, 0.42f, 0.08f, 1.f) : FLinearColor(1.f, 0.82f, 0.35f, 1.f), bCrit);
	}
	if (Stat(TBData::LifeSteal) > 0.f && IsAlive())
	{
		Health = FMath::Min(GetMaxHealth(), Health + FMath::Min(GetMaxHealth() * 0.04f, Final * Stat(TBData::LifeSteal) / 100.f * (HasKey(TBData::KeyVampire) ? 2.f : 1.f)));
	}
	if (Boss.Health <= 0.f)
	{
		if (!bFinisherUsed && IsAlive())
		{
			Boss.Health = 1.f;
			StartQteKind(TBData::QteFinisher);   // ostatni cios trzeba zadać samemu
			return;
		}
		DefeatBoss();
		return;
	}
	if (bAllowProcs && !bInProc && HasFlag(TBData::FlagLightning) && Random.FRand() < 0.15f)
	{
		LightningStrike(Boss.Angle, BossCenterHeight(), Amount * 0.8f);
	}
}

// ================================================================== zasady walki liczone co klatkę

void ATBTowerGame::UpdateBossRules(float Dt)
{
	const float FloorTop = Boss.Floor * FloorSpacing;
	Boss.Refused = FMath::Max(0.f, Boss.Refused - Dt);
	Boss.Slow = FMath::Max(0.f, Boss.Slow - Dt);
	Boss.Burst = FMath::Max(0.f, Boss.Burst - Boss.MaxHealth * (Boss.Exposed > 0.f ? 0.045f : 0.024f) * Dt);
	Boss.GuardDelay = FMath::Max(0.f, Boss.GuardDelay - Dt);
	if (Boss.GuardDelay <= 0.f)
	{
		Boss.Guard = FMath::Max(0.f, Boss.Guard - 4.f * Dt);
	}
	for (FTBPillar& Pillar : Pillars)
	{
		Pillar.Broken = FMath::Max(0.f, Pillar.Broken - Dt);
	}
	if (Boss.Mark > 0.f)
	{
		Boss.Mark -= Dt;
		if (Boss.Mark <= 0.f && Boss.MarkDamage > 0.f)
		{
			// znak wybucha częścią zadanych obrażeń
			const float Blast = FMath::Min(Boss.MarkDamage, Boss.MaxHealth * 0.06f);
			Boss.MarkDamage = 0.f;
			Boss.Health = FMath::Max(1.f, Boss.Health - Blast);
			AddFloatText(Boss.Angle, BossCenterHeight() + BossRadius(), FMath::RoundToInt(Blast), 5);
			SpawnAnim(TBData::Drain, Boss.Angle, BossCenterHeight(), 420.f, 0.5f, false);
			AddGuardDamage(20.f);
			Sfx(TEXT("explode"), 0.7f);
		}
	}
	if (Boss.Exposed > 0.f)
	{
		Boss.Exposed -= Dt;
		const bool bFlyer = Boss.Type == TBData::StormWitch || Boss.Type == TBData::Dragon;
		if (bFlyer || Boss.Height > FloorTop)
		{
			// kto latał, ten leży
			const float Rest = FloorTop + (Boss.Type == TBData::StormWitch ? 70.f : 0.f);
			Boss.Height = FMath::Max(Rest, Boss.Height - 900.f * Dt);
		}
		if (Boss.Exposed <= 0.f)
		{
			SetBossState(0);
			Boss.StateTime = 1.f;
			if (Boss.Type == TBData::StormWitch)
			{
				Boss.Charges = FMath::Min(5, 3 + Boss.Breaks / 2);
				ShowMessage(TEXT("Wiedźma odnowiła tarczę."));
			}
			else if (Boss.Type == TBData::BeastWarlock)
			{
				SpawnTotems(1, 3, Boss.MaxHealth * 0.035f);
				ShowMessage(TEXT("Czarownik stawia nowe totemy!"));
			}
			ShakeTime = 0.2f;
			ShakeStrength = 6.f;
			Sfx(TEXT("boss_roar"), 0.5f, 0.15f);
		}
	}
}

// ================================================================== wielcy bossowie

void ATBTowerGame::UpdateDragon(float Dt, const FVector2D& ToPlayer, float TowardPlayer, bool bPhaseTwo, float Pace)
{
	const float WalkR = GetWalkRadius();
	const float FloorTop = Boss.Floor * FloorSpacing;
	const float Hover = FloorTop + 170.f + FMath::Sin(GameTime * 1.8f) * 26.f;
	if (Boss.State != 2)
	{
		Boss.bFacingRight = TowardPlayer > 0.f;
		Boss.Height += (Hover - Boss.Height) * FMath::Min(1.f, 2.5f * Dt);
	}
	if (Boss.State == 0)
	{
		const float Gap = FMath::Abs(static_cast<float>(ToPlayer.X));
		Boss.Angle = FMath::UnwindRadians(Boss.Angle + TowardPlayer * (Gap > 420.f ? 1.f : (Gap < 260.f ? -0.6f : 0.f)) * 150.f * Pace / WalkR * Dt);
		if (Boss.StateTime <= 0.f)
		{
			++Boss.AttackCounter;
			SetBossState(1, static_cast<uint8>(Boss.AttackCounter % 3));
			Boss.StateTime = Boss.Attack == 0 ? 1.25f : 0.8f;
			if (Boss.Attack == 0)
			{
				ShowMessage(TEXT("Smok nabiera powietrza! Strzel mu w pysk!"));
				Sfx(TEXT("windup"));
			}
		}
	}
	else if (Boss.State == 1 && Boss.StateTime <= 0.f)
	{
		if (Boss.Attack == 0)        // ogień idzie po podłodze przed smokiem
		{
			const float Way = Boss.bFacingRight ? 1.f : -1.f;
			for (int32 Index = 0; Index < (bPhaseTwo ? 11 : 8); ++Index)
			{
				AddHazard(Boss.Angle + Way * (120.f + Index * 105.f) / WalkR, 0.35f + Index * 0.09f, Boss.Damage * 1.3f, 3);
			}
			Sfx(TEXT("fireball"));
			SetBossState(3, 0);
			Boss.StateTime = 1.3f;
		}
		else if (Boss.Attack == 1)   // przelot nad areną: z łap lecą ogniste kule
		{
			Boss.Direction = TowardPlayer;
			SetBossState(2, 1);
			Boss.StateTime = 1.7f;
			Boss.VelocityY = 0.f;
			Sfx(TEXT("dash"));
		}
		else                         // ląduje z hukiem
		{
			SetBossState(2, 2);
			Boss.StateTime = 2.f;
			Boss.VelocityY = 300.f;
		}
	}
	else if (Boss.State == 2)
	{
		if (Boss.Attack == 1)
		{
			const float Before = Boss.StateTime + Dt;
			Boss.Height += (FloorTop + 330.f - Boss.Height) * FMath::Min(1.f, 4.f * Dt);
			Boss.Angle = FMath::UnwindRadians(Boss.Angle + Boss.Direction * 760.f * Pace / WalkR * Dt);
			Boss.bFacingRight = Boss.Direction > 0.f;
			if (FMath::FloorToInt(Before / 0.24f) != FMath::FloorToInt(Boss.StateTime / 0.24f))
			{
				BossShot(17, FVector2D(0.15f * Boss.Direction, -1.f), 260.f, Boss.Damage, 24.f, -90.f, 900.f);
			}
			if (Boss.StateTime <= 0.f)
			{
				SetBossState(3, 0);
				Boss.StateTime = 0.9f;
			}
		}
		else
		{
			Boss.VelocityY -= 2600.f * Dt;
			Boss.Height += Boss.VelocityY * Dt;
			if (Boss.Height <= FloorTop)
			{
				Boss.Height = FloorTop;
				SpawnShockwaves(Boss.Angle, Boss.Floor, 480.f * Pace, Boss.Damage);
				if (bPhaseTwo)
				{
					SpawnShockwaves(Boss.Angle, Boss.Floor, 300.f, Boss.Damage);
				}
				SetBossState(3, 0);
				Boss.StateTime = 1.2f;
			}
		}
	}
	else if (Boss.State == 3 && Boss.StateTime <= 0.f)
	{
		SetBossState(0);
		Boss.StateTime = 1.4f / Pace;
	}
}

void ATBTowerGame::UpdateBulldozer(float Dt, const FVector2D& ToPlayer, float TowardPlayer, bool bPhaseTwo, float Pace)
{
	const float WalkR = GetWalkRadius();
	if (Boss.State == 0)
	{
		// powoli zawraca: masz chwilę, żeby zajść go od tyłu
		const bool bWrongWay = Boss.bFacingRight != (TowardPlayer > 0.f);
		Boss.Turn = bWrongWay ? Boss.Turn + Dt : 0.f;
		if (Boss.Turn > 1.1f)
		{
			Boss.bFacingRight = !Boss.bFacingRight;
			Boss.Turn = 0.f;
		}
		Boss.Angle = FMath::UnwindRadians(Boss.Angle + (Boss.bFacingRight ? 1.f : -1.f) * 95.f * Pace / WalkR * Dt);
		if (Boss.StateTime <= 0.f && !bWrongWay)
		{
			++Boss.AttackCounter;
			SetBossState(1, static_cast<uint8>(Boss.AttackCounter % 3 == 0 ? 1 : (Boss.AttackCounter % 3 == 1 ? 0 : 2)));
			Boss.StateTime = Boss.Attack == 0 ? 1.f : 0.75f;
			Sfx(TEXT("windup"));
		}
	}
	else if (Boss.State == 1 && Boss.StateTime <= 0.f)
	{
		if (Boss.Attack == 0)        // szarża na pełnym gazie
		{
			Boss.Direction = Boss.bFacingRight ? 1.f : -1.f;
			SetBossState(2, 0);
			Boss.StateTime = 2.4f;
			Sfx(TEXT("boss_roar"));
			return;
		}
		if (Boss.Attack == 1)        // sypie gruzem z łyżki
		{
			for (int32 Index = 0; Index < (bPhaseTwo ? 6 : 4); ++Index)
			{
				const float Flight = 0.9f + Index * 0.2f;
				const float Aim = static_cast<float>(ToPlayer.X) + (Index - 2) * 120.f;
				BossShot(4, FVector2D(Aim / Flight, 0.5f * 1500.f * Flight - 60.f), 1.f, Boss.Damage, 30.f, 40.f, 1500.f);
			}
			Sfx(TEXT("crack"));
		}
		else                         // klakson: ogłusza falą
		{
			SpawnShockwaves(Boss.Angle, Boss.Floor, 620.f * Pace, Boss.Damage * 0.8f);
			ShowMessage(TEXT("TIIIT!"));
			Sfx(TEXT("whistle"));
		}
		SetBossState(3, 0);
		Boss.StateTime = 0.9f;
	}
	else if (Boss.State == 2)
	{
		Boss.Angle = FMath::UnwindRadians(Boss.Angle + Boss.Direction * 830.f * Pace / WalkR * Dt);
		if (HitPillar(Boss.Angle + Boss.Direction * 90.f / WalkR, 80.f))
		{
			ExposeBoss(bPhaseTwo ? 5.f : 6.f, TEXT("SILNIK SIĘ ZAGOTOWAŁ!"));
		}
		else if (Boss.StateTime <= 0.f)
		{
			SetBossState(3, 0);
			Boss.StateTime = 1.f;
		}
	}
	else if (Boss.State == 3 && Boss.StateTime <= 0.f)
	{
		SetBossState(0);
		Boss.StateTime = 1.5f / Pace;
	}
}

void ATBTowerGame::UpdateClockmaster(float Dt, const FVector2D& ToPlayer, float TowardPlayer, bool bPhaseTwo, float Pace)
{
	const float WalkR = GetWalkRadius();
	if (Boss.State != 2)
	{
		Boss.bFacingRight = TowardPlayer > 0.f;
	}
	if (Boss.Rewind > 0.f)
	{
		// cofa czas: albo złamiesz mu gardę, albo zdrowie wróci
		Boss.Rewind -= Dt;
		if (Boss.Rewind <= 0.f)
		{
			const float Back = FMath::Min(Boss.MaxHealth, FMath::Max(Boss.Health, FMath::Min(RewindHealth, Boss.Health + Boss.MaxHealth * 0.1f)));
			AddFloatText(Boss.Angle, BossCenterHeight() + 120.f, FMath::RoundToInt(Back - Boss.Health), 3);
			Boss.Health = Back;
			ShowMessage(TEXT("Czas się cofnął... Następnym razem złam mu gardę."));
			SpawnAnim(TBData::AnimBless, Boss.Angle, BossCenterHeight(), 460.f, 0.8f, false);
			SetBossState(0);
			Boss.StateTime = 1.4f;
		}
		return;
	}
	if (Boss.State == 0)
	{
		const float Gap = FMath::Abs(static_cast<float>(ToPlayer.X));
		Boss.Angle = FMath::UnwindRadians(Boss.Angle + TowardPlayer * (Gap > 520.f ? 1.f : (Gap < 300.f ? -1.f : 0.f)) * 140.f * Pace / WalkR * Dt);
		if (Boss.StateTime <= 0.f)
		{
			++Boss.AttackCounter;
			SetBossState(1, static_cast<uint8>(Boss.AttackCounter % 4));
			Boss.StateTime = 0.7f / Pace;
		}
	}
	else if (Boss.State == 1 && Boss.StateTime <= 0.f)
	{
		if (Boss.Attack == 1)        // kopie: wszyscy stoją tak samo, ale tylko jeden rzuca cień
		{
			if (!Enemies.ContainsByPredicate([](const FTBEnemy& Enemy) { return !Enemy.bDead && Enemy.Totem == 2; }))
			{
				SpawnStars(18, Boss.Angle, BossCenterHeight());
				Boss.Angle = FMath::UnwindRadians(PlayerAngle + (Random.FRand() < 0.5f ? -1.f : 1.f) * 420.f / WalkR);
				SpawnTotems(2, bPhaseTwo ? 3 : 2, 1.f);
				Sfx(TEXT("shades"));
				ShowMessage(TEXT("Który jest prawdziwy? Patrz pod nogi."));
			}
		}
		else if (Boss.Attack == 2)   // bomby zegarowe wokół gracza
		{
			for (int32 Index = 0; Index < (bPhaseTwo ? 8 : 6); ++Index)
			{
				AddHazard(PlayerAngle + (Index - 3) * 130.f / WalkR, 0.8f + ((Index * 5) % 7) * 0.17f, Boss.Damage * 1.3f, 0);
			}
			Sfx(TEXT("windup"));
		}
		else if (Boss.Attack == 3 && Boss.Health < Boss.MaxHealth * 0.85f)
		{
			Boss.Rewind = 2.6f;
			RewindHealth = Boss.Health + Boss.MaxHealth * 0.1f;
			Boss.Guard = FMath::Max(Boss.Guard, GetGuardMax() * 0.45f);
			ShowMessage(TEXT("COFA CZAS! Łam gardę umiejętnościami!"));
			Sfx(TEXT("ritual"));
			return;
		}
		else                         // wskazówki: dwie fale z różną prędkością
		{
			SpawnShockwaves(Boss.Angle, Boss.Floor, 560.f * Pace, Boss.Damage);
			SpawnShockwaves(Boss.Angle, Boss.Floor, 240.f * Pace, Boss.Damage);
			for (int32 Index = -2; Index <= 2; ++Index)
			{
				const float Turn = Index * 0.22f;
				const FVector2D Way = ToPlayer.GetSafeNormal();
				BossShot(19, FVector2D(Way.X * FMath::Cos(Turn) - Way.Y * FMath::Sin(Turn), Way.X * FMath::Sin(Turn) + Way.Y * FMath::Cos(Turn)), 480.f, Boss.Damage * 0.8f, 20.f);
			}
		}
		SetBossState(3, 0);
		Boss.StateTime = 0.9f;
	}
	else if (Boss.State == 3 && Boss.StateTime <= 0.f)
	{
		SetBossState(0);
		Boss.StateTime = 1.3f / Pace;
	}
}

void ATBTowerGame::UpdateCow(float Dt, const FVector2D& ToPlayer, float TowardPlayer, bool bPhaseTwo, float Pace)
{
	const float WalkR = GetWalkRadius();
	const float FloorTop = Boss.Floor * FloorSpacing;
	if (Boss.State == 0)
	{
		const bool bWrongWay = Boss.bFacingRight != (TowardPlayer > 0.f);
		Boss.Turn = bWrongWay ? Boss.Turn + Dt : 0.f;
		if (Boss.Turn > 0.6f)
		{
			Boss.bFacingRight = !Boss.bFacingRight;
			Boss.Turn = 0.f;
		}
		Boss.Angle = FMath::UnwindRadians(Boss.Angle + (Boss.bFacingRight ? 1.f : -1.f) * 70.f / WalkR * Dt);
		if (Boss.StateTime <= 0.f && !bWrongWay)
		{
			++Boss.AttackCounter;
			SetBossState(1, static_cast<uint8>(Boss.AttackCounter % 4 == 3 ? 3 : Boss.AttackCounter % 3));
			Boss.StateTime = 0.85f / Pace;
		}
	}
	else if (Boss.State == 1 && Boss.StateTime <= 0.f)
	{
		if (Boss.Attack == 1)        // szarża z rogami
		{
			Boss.Direction = Boss.bFacingRight ? 1.f : -1.f;
			SetBossState(2, 1);
			Boss.StateTime = 1.9f;
			Sfx(TEXT("boss_roar"));
			return;
		}
		if (Boss.Attack == 2)        // wielki skok
		{
			Boss.VelocityY = 1350.f;
			SetBossState(2, 2);
			Boss.StateTime = 3.f;
			Sfx(TEXT("jump"));
			return;
		}
		if (Boss.Attack == 3)        // MUUU: fala dźwięku i placki z nieba
		{
			for (int32 Index = 0; Index < (bPhaseTwo ? 10 : 7); ++Index)
			{
				AddHazard(PlayerAngle + Random.FRandRange(-520.f, 520.f) / WalkR, 0.8f + Index * 0.14f, Boss.Damage, 4);
			}
			ShowMessage(TEXT("MUUUUU!"));
			Sfx(TEXT("boss_roar"), 1.f, 0.3f);
		}
		else                         // strumień mleka
		{
			const FVector2D Way = ToPlayer.GetSafeNormal();
			for (int32 Index = 0; Index < (bPhaseTwo ? 9 : 6); ++Index)
			{
				const float Turn = (Index - 3) * 0.11f;
				BossShot(20, FVector2D(Way.X * FMath::Cos(Turn) - Way.Y * FMath::Sin(Turn), Way.X * FMath::Sin(Turn) + Way.Y * FMath::Cos(Turn)), 420.f + 45.f * Index, Boss.Damage * 0.7f, 20.f);
			}
			Sfx(TEXT("potion"));
		}
		SetBossState(3, 0);
		Boss.StateTime = 0.8f;
	}
	else if (Boss.State == 2)
	{
		if (Boss.Attack == 1)
		{
			Boss.Angle = FMath::UnwindRadians(Boss.Angle + Boss.Direction * 900.f * Pace / WalkR * Dt);
			if (HitPillar(Boss.Angle + Boss.Direction * 90.f / WalkR, 80.f))
			{
				ExposeBoss(5.5f, TEXT("ROGI UTKNĘŁY W FILARZE!"));
			}
			else if (Boss.StateTime <= 0.f)
			{
				SetBossState(3, 0);
				Boss.StateTime = 0.8f;
			}
		}
		else
		{
			Boss.VelocityY -= 3000.f * Dt;
			Boss.Height += Boss.VelocityY * Dt;
			Boss.Angle = FMath::UnwindRadians(Boss.Angle + TowardPlayer * 260.f / WalkR * Dt);
			if (Boss.Height <= FloorTop && Boss.VelocityY < 0.f)
			{
				Boss.Height = FloorTop;
				Boss.VelocityY = 0.f;
				SpawnShockwaves(Boss.Angle, Boss.Floor, 520.f * Pace, Boss.Damage);
				SetBossState(3, 0);
				Boss.StateTime = 1.f;
			}
		}
	}
	else if (Boss.State == 3 && Boss.StateTime <= 0.f)
	{
		SetBossState(0);
		Boss.StateTime = 1.2f / Pace;
	}
}
