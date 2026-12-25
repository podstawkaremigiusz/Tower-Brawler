// Tower Brawler – v24: jeż, kret, dynia, szaman, gołąb i gargulec oraz piła, but na łańcuchu, wnyki, prasa i banan.
#include "TBTowerGame.h"

#include "TBAudio.h"

// ================================================================== potwory

void ATBTowerGame::WalkMob(FTBEnemy& Enemy, const FTBLedge* Home, float Speed, float Dt)
{
	const float Next = FMath::UnwindRadians(Enemy.Angle + Enemy.Direction * Speed / GetWalkRadius() * Dt);
	if (Home && !IsOnLedge(*Home, Next, -30.f))
	{
		Enemy.Direction *= -1.f;
	}
	else
	{
		Enemy.Angle = Next;
	}
}

void ATBTowerGame::UpdateNewMob(FTBEnemy& Enemy, const FTBLedge* Home, const FVector2D& ToPlayer, bool bPlayerHere, float Dt)
{
	const float WalkR = GetWalkRadius();
	const bool bAlive = IsAlive();
	const float Distance = FMath::Abs(static_cast<float>(ToPlayer.X));
	const float Toward = ToPlayer.X >= 0.f ? 1.f : -1.f;
	switch (Enemy.Type)
	{
	case TBData::Hedgehog:
	{
		// zwija się w kulę i toczy od brzegu do brzegu; potem kręci mu się w głowie
		if (Enemy.AttackTime > 0.f)
		{
			Enemy.AttackTime -= Dt;
			WalkMob(Enemy, Home, Enemy.bElite ? 620.f : 500.f, Dt);
			if (Enemy.AttackTime <= 0.f)
			{
				Enemy.AttackCooldown = 2.2f;
				Enemy.StunTime = 1.f;
			}
		}
		else if (Enemy.WindUp > 0.f)
		{
			Enemy.WindUp -= Dt;
			if (Enemy.WindUp <= 0.f)
			{
				Enemy.AttackTime = 1.9f;
				Sfx(TEXT("swing"), 0.6f, 0.2f);
			}
		}
		else
		{
			if (bPlayerHere && bAlive && Distance < 620.f)
			{
				Enemy.Direction = Toward;
				if (Enemy.AttackCooldown <= 0.f)
				{
					StartWindUp(Enemy, 0.6f);
				}
			}
			WalkMob(Enemy, Home, Enemy.WindUp > 0.f ? 0.f : 55.f, Dt);
		}
		Enemy.bFacingRight = Enemy.Direction > 0.f;
		break;
	}
	case TBData::Mole:
	{
		// pod ziemią nietykalny (Fade = 1), wyskakuje pod nogami i przez chwilę sapie na wierzchu
		if (Enemy.AttackTime > 0.f)
		{
			Enemy.AttackTime -= Dt;
			Enemy.Timer = 2.2f;
		}
		else if (Enemy.WindUp > 0.f)
		{
			Enemy.WindUp -= Dt;
			Enemy.Fade = 1.f;
			if (Enemy.WindUp <= 0.f)
			{
				Enemy.Fade = 0.f;
				Enemy.AttackTime = 0.35f;
				SpawnDust(8, 1.f);
				Sfx(TEXT("crack"), 0.6f, 0.2f);
			}
		}
		else if (Enemy.Fade > 0.5f)
		{
			Enemy.Timer -= Dt;
			if (!bPlayerHere || !bAlive)
			{
				if (Enemy.Timer <= 0.f)
				{
					Enemy.Fade = 0.f;
					Enemy.Timer = 1.5f;
				}
			}
			else if (Distance < 46.f || Enemy.Timer <= 0.f)
			{
				StartWindUp(Enemy, 0.55f);
			}
			else
			{
				Enemy.Direction = Toward;
				WalkMob(Enemy, Home, Enemy.bElite ? 300.f : 230.f, Dt);
			}
		}
		else
		{
			Enemy.Timer -= Dt;
			Enemy.Direction = Toward;
			if (Enemy.Timer <= 0.f && bPlayerHere && bAlive)
			{
				Enemy.Fade = 1.f;
				Enemy.Timer = 2.6f;
				Sfx(TEXT("land"), 0.4f, 0.3f);
			}
		}
		Enemy.bFacingRight = Enemy.Direction > 0.f;
		break;
	}
	case TBData::Pumpkin:
	{
		// biegnie z zapalonym lontem i wybucha; rozbita wcześniej nie zdąży
		if (Enemy.WindUp > 0.f)
		{
			Enemy.WindUp -= Dt;
			Enemy.Direction = Toward;
			WalkMob(Enemy, Home, 90.f, Dt);
			if (Enemy.WindUp <= 0.f)
			{
				FTBProjectile Blast;
				Blast.Angle = Enemy.Angle;
				Blast.Height = Enemy.Height + 60.f;
				Blast.Damage = Enemy.Damage * 1.4f;
				ExplodeEnemyBomb(Blast);
				KillEnemy(Enemy);
				return;
			}
		}
		else if (bPlayerHere && bAlive && Distance < 650.f)
		{
			Enemy.Direction = Toward;
			WalkMob(Enemy, Home, Enemy.bElite ? 330.f : 260.f, Dt);
			if (Distance < 105.f)
			{
				StartWindUp(Enemy, 0.85f);
				Sfx(TEXT("charge"), 0.7f);
			}
		}
		else
		{
			WalkMob(Enemy, Home, 45.f, Dt);
		}
		Enemy.bFacingRight = Enemy.Direction > 0.f;
		break;
	}
	case TBData::Shaman:
	{
		// sam prawie nie walczy: leczy kolegów i zakłada im pancerze - więc bij go pierwszego
		Enemy.Timer -= Dt;
		Enemy.bFacingRight = ToPlayer.X > 0.f;
		if (Enemy.WindUp > 0.f)
		{
			Enemy.WindUp -= Dt;
			Enemy.bAttacking = true;
			if (Enemy.WindUp > 0.f)
			{
				break;
			}
			Enemy.Timer = Random.FRandRange(3.2f, 4.4f);
			int32 Helped = 0;
			for (FTBEnemy& Friend : Enemies)
			{
				if (Friend.bDead || Friend.bFriendly || Friend.Id == Enemy.Id || Friend.Totem > 0 || Friend.Type == TBData::Shaman
					|| OffsetTo(Enemy.Angle, Enemy.Height, Friend.Angle, Friend.Height).Size() > 640.f)
				{
					continue;
				}
				Friend.Health = FMath::Min(Friend.MaxHealth, Friend.Health + Friend.MaxHealth * 0.3f);
				if (Friend.Barrier <= 0.f)
				{
					Friend.Barrier = Friend.BarrierMax = Friend.MaxHealth * 0.35f;
				}
				SpawnStars(4, Friend.Angle, Friend.Height + 70.f);
				++Helped;
			}
			if (Helped > 0)
			{
				Sfx(TEXT("holy"), 0.6f, 0.1f);
			}
			else if (bAlive)
			{
				FTBProjectile Orb;
				Orb.Angle = Enemy.Angle;
				Orb.Height = Enemy.Height + 130.f;
				Orb.VelocityY = 160.f;
				Orb.Damage = Enemy.Damage;
				Orb.Radius = 18.f;
				Orb.Life = 4.f;
				Orb.Type = 5;
				Orb.bFromPlayer = false;
				Projectiles.Add(Orb);
				Sfx(TEXT("zoom"), 0.5f, 0.15f);
			}
		}
		else if (Enemy.Timer <= 0.f && bAlive && !IsResting() && ToPlayer.Size() < 800.f)
		{
			StartWindUp(Enemy, 1.f);
		}
		else if (bPlayerHere && Distance < 260.f)
		{
			Enemy.Direction = -Toward;
			WalkMob(Enemy, Home, 110.f, Dt);
		}
		break;
	}
	case TBData::Pigeon:
	{
		// krąży nad głową i zrzuca jajka; złośliwość czysto zawodowa
		const bool bHunt = bAlive && !IsResting() && ToPlayer.Size() < 760.f;
		if (Enemy.WindUp > 0.f)
		{
			Enemy.WindUp -= Dt;
			if (Enemy.WindUp <= 0.f)
			{
				FTBProjectile Egg;
				Egg.Angle = Enemy.Angle;
				Egg.Height = Enemy.Height - 34.f;
				Egg.VelocityT = Enemy.VelocityT * 0.4f;
				Egg.VelocityY = -60.f;
				Egg.Gravity = 1100.f;
				Egg.Damage = Enemy.Damage;
				Egg.Radius = 15.f;
				Egg.Life = 1.6f;
				Egg.Type = 21;
				Egg.bFromPlayer = false;
				Projectiles.Add(Egg);
				Enemy.AttackCooldown = Enemy.bElite ? 1.1f : 1.9f;
				Sfx(TEXT("swing"), 0.3f, 0.3f);
			}
			break;
		}
		const float WantHeight = bHunt ? FMath::Clamp(PlayerHeight + 200.f, Enemy.HomeHeight - 60.f, Enemy.HomeHeight + 330.f) : Enemy.HomeHeight + FMath::Sin(Enemy.AnimTime * 1.7f) * 24.f;
		const float WantX = bHunt ? static_cast<float>(ToPlayer.X) + FMath::Sin(Enemy.AnimTime * 1.3f + Enemy.Id) * 90.f : AngleDelta(Enemy.Angle, Enemy.HomeAngle) * WalkR + FMath::Sin(Enemy.AnimTime) * 160.f;
		Enemy.VelocityT = FMath::Clamp(WantX * 2.f, -190.f, 190.f);
		Enemy.Angle = FMath::UnwindRadians(Enemy.Angle + Enemy.VelocityT / WalkR * Dt);
		Enemy.Height += FMath::Clamp((WantHeight - Enemy.Height) * 2.f, -160.f, 160.f) * Dt;
		Enemy.bFacingRight = Enemy.VelocityT > 0.f;
		if (bHunt && Distance < 60.f && Enemy.AttackCooldown <= 0.f && Enemy.Height > PlayerHeight + 140.f)
		{
			StartWindUp(Enemy, 0.35f);
		}
		break;
	}
	case TBData::Gargoyle:
	{
		// rusza się tylko wtedy, gdy na niego nie patrzysz (Fade = 1: kamień)
		if (Enemy.AttackTime > 0.f)
		{
			Enemy.AttackTime -= Dt;
			WalkMob(Enemy, Home, 420.f, Dt);
			if (Enemy.AttackTime <= 0.f)
			{
				Enemy.AttackCooldown = 1.6f;
				Enemy.Timer = 1.5f;   // po ciosie jeszcze chwilę jest żywy i miękki
			}
			break;
		}
		if (Enemy.WindUp > 0.f)
		{
			Enemy.WindUp -= Dt;
			Enemy.Fade = 0.f;
			if (Enemy.WindUp <= 0.f)
			{
				Enemy.AttackTime = 0.3f;
				Sfx(TEXT("swing"), 0.6f, 0.2f);
			}
			break;
		}
		Enemy.Timer -= Dt;
		const bool bWatched = (bFacingRight ? -1.f : 1.f) * ToPlayer.X > 0.f && FMath::Abs(static_cast<float>(ToPlayer.Y)) < 260.f && Distance < 760.f;
		const bool bWasStone = Enemy.Fade > 0.5f;
		Enemy.Fade = Enemy.Timer > 0.f ? 0.f : (bWatched || !bPlayerHere ? 1.f : 0.f);
		if (bWasStone != (Enemy.Fade > 0.5f) && Distance < 500.f)
		{
			Sfx(TEXT("crack"), 0.35f, 0.3f);
		}
		if (Enemy.Fade > 0.5f || !bPlayerHere || !bAlive)
		{
			break;
		}
		Enemy.Direction = Toward;
		Enemy.bFacingRight = Enemy.Direction > 0.f;
		if (Distance < 125.f && Enemy.AttackCooldown <= 0.f)
		{
			StartWindUp(Enemy, 0.42f);
		}
		else
		{
			WalkMob(Enemy, Home, Distance > 80.f ? 290.f : 0.f, Dt);
		}
		break;
	}
	default:
		break;
	}
}

// ================================================================== pułapki

float ATBTowerGame::CrusherLift(const FTBTrap& Trap)
{
	switch (TrapPhase(Trap))
	{
	case 0: return 1.f;
	case 1: return 1.f - 0.05f * FMath::Abs(FMath::Sin(Trap.Timer * 38.f));
	case 2: return FMath::Max(0.f, 1.f - (Trap.Timer - 2.5f) / 0.09f);
	default: return FMath::Clamp((Trap.Timer - 3.1f) / 0.7f, 0.f, 1.f);
	}
}

void ATBTowerGame::UpdateNewTrap(FTBTrap& Trap, float Dt, float Damage)
{
	const float WalkR = GetWalkRadius();
	const float Top = Trap.Floor * FloorSpacing;
	const bool bNear = FMath::Abs(PlayerHeight - Top) < 700.f;
	const bool bTouchable = IsAlive() && !bInRoom && InvulnerableTime <= 0.f;
	const bool bAtLevel = PlayerHeight >= Top - 8.f && PlayerHeight < Top + 60.f;
	if (Trap.Type == TBData::TrapBear || Trap.Type == TBData::TrapBanana)
	{
		// czekają, aż ktoś wejdzie; po zadziałaniu przez jakiś czas są spokojne
		if (Trap.Timer > 0.f)
		{
			Trap.Timer = FMath::Max(0.f, Trap.Timer - Dt);
			return;
		}
		const float Dx = AngleDelta(Trap.Angle, PlayerAngle) * WalkR;
		if (!bTouchable || !bAtLevel || !bGrounded || SplatTime > 0.f || GroundFloor != Trap.Floor)
		{
			return;
		}
		if (Trap.Type == TBData::TrapBear && FMath::Abs(Dx) < 34.f && SlideTime <= 0.f && DashTime <= 0.f)
		{
			Trap.Timer = 14.f;
			HurtPlayer(Damage * 0.7f, 0.f);
			Sfx(TEXT("spikes"));
			if (IsAlive())
			{
				StartQteKind(TBData::QteMash);
			}
		}
		else if (Trap.Type == TBData::TrapBanana && FMath::Abs(Dx) < 30.f && FMath::Abs(PlayerSpeed) > 180.f)
		{
			Trap.Timer = 12.f;
			SplatTime = 0.7f;
			PlayerSpeed = FMath::Sign(PlayerSpeed) * 760.f;
			bChargingAttack = false;
			ShakeTime = 0.2f;
			ShakeStrength = 6.f;
			Sfx(TEXT("splat"));
			ShowMessage(TEXT("Skórka od banana. Klasyka."));
		}
		return;
	}

	const uint8 OldPhase = Trap.Type == TBData::TrapCrusher ? TrapPhase(Trap) : 0;
	const float OldTimer = Trap.Timer;
	Trap.Timer += Dt * (Trap.Type == TBData::TrapSaw ? 1.25f : (Trap.Type == TBData::TrapBoot ? 2.1f : 1.f));
	if (Trap.Timer >= TrapCycle(Trap.Type))
	{
		Trap.Timer -= TrapCycle(Trap.Type);
		Trap.bHitThisCycle = false;
	}
	if (Trap.Type == TBData::TrapSaw)
	{
		if (bTouchable && PlayerHeight >= Top - 8.f && PlayerHeight < Top + 48.f && FMath::Abs(AngleDelta(SawAngle(Trap), PlayerAngle) * WalkR) < 52.f)
		{
			HurtPlayer(Damage * 1.1f, AngleDelta(SawAngle(Trap), PlayerAngle) >= 0.f ? 1.f : -1.f);
			Quip(TBQuip::Spikes);
		}
		return;
	}
	if (Trap.Type == TBData::TrapBoot)
	{
		if ((OldTimer < PI) != (Trap.Timer < PI) && bNear)
		{
			Sfx(TEXT("swing"), 0.35f, 0.2f);
		}
		const float Rad = FMath::DegreesToRadians(BootSwing(Trap));
		const FVector2D Boot(FMath::Sin(Rad) * BootChain, 262.f - FMath::Cos(Rad) * BootChain);
		const FVector2D ToMe = OffsetTo(Trap.Angle, Top, PlayerAngle, PlayerHeight + 70.f);
		if (bTouchable && (ToMe - Boot).Size() < 74.f)
		{
			// kopniak: mało boli, za to daleko się leci
			const float Way = FMath::Cos(Trap.Timer) >= 0.f ? 1.f : -1.f;
			HurtPlayer(Damage * 0.6f, Way);
			if (IsAlive())
			{
				PlayerSpeed = Way * 1050.f;
				PlayerVelocityY = 620.f;
				bGrounded = false;
				InvulnerableTime = FMath::Max(InvulnerableTime, 0.9f);
				Sfx(TEXT("hit_heavy"));
				ShowMessage(TEXT("KOP! Ktoś to tu powiesił specjalnie."));
			}
		}
		return;
	}
	// prasa: drży, wali w podłogę i powoli wraca pod sufit
	const uint8 Phase = TrapPhase(Trap);
	if (Phase == 2 && OldPhase != 2 && bNear)
	{
		Sfx(TEXT("boss_slam"), 0.6f, 0.1f);
		ShakeTime = FMath::Max(ShakeTime, 0.2f);
		ShakeStrength = FMath::Max(ShakeStrength, 6.f);
	}
	if (Phase == 2 && !Trap.bHitThisCycle && bTouchable && PlayerHeight >= Top - 8.f && PlayerHeight < Top + 150.f && FMath::Abs(AngleDelta(Trap.Angle, PlayerAngle) * WalkR) < 92.f)
	{
		Trap.bHitThisCycle = true;
		HurtPlayer(Damage * 2.f, AngleDelta(Trap.Angle, PlayerAngle) >= 0.f ? 1.f : -1.f);
		if (IsAlive())
		{
			SplatTime = 0.7f;
			PlayerSpeed = 0.f;
			ShowMessage(TEXT("Naleśnik. Wersja z zawodnikiem."));
		}
	}
}
