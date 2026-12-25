// Tower Brawler – kot przy handlarzach. Chodzi, kica, siada. E = głaskanie (z durnym zbliżeniem w HUD).
#include "TBTowerGame.h"

#include "TBAudio.h"

void ATBTowerGame::UpdateCat(float Dt)
{
	const FTBCheckpoint* Checkpoint = Checkpoints.Find(LastCheckpointFloor);
	const bool bStart = LastCheckpointFloor == 0;   // na parterze kot czeka od samego początku gry
	if (!bStart && (!Checkpoint || (Checkpoint->bBoss && !Checkpoint->bBossDefeated)))
	{
		if (PetTime <= 0.f)
		{
			CatFloor = -1;
		}
		return;
	}
	if (CatFloor != LastCheckpointFloor)
	{
		// kot przeprowadza się do nowego punktu kontrolnego, siada koło sprzedawcy
		CatFloor = LastCheckpointFloor;
		CatAngle = bStart ? 0.36f : FMath::UnwindRadians(Checkpoint->VendorAngle + 0.3f);
		CatHome = CatAngle;
		CatState = 1;
		CatTimer = 2.f;
	}
	CatAnim += Dt;
	const float WalkR = GetWalkRadius();

	if (PetTime > 0.f)
	{
		PetTime -= Dt;
		CatState = 3;
		CatHop = 0.f;
		PlayerSpeed = 0.f;
		CatDir = AngleDelta(CatAngle, PlayerAngle) >= 0.f ? 1.f : -1.f;   // kot patrzy na głaszczącego
		bFacingRight = AngleDelta(PlayerAngle, CatAngle) >= 0.f;
		PetStrokeTimer -= Dt;
		if (PetStrokeTimer <= 0.f)
		{
			PetStrokeTimer = 1.04f;
			Sfx(TEXT("purr"), 0.45f, 0.08f);
		}
		if (PetTime <= 0.f)
		{
			PetTime = 0.f;
			CatState = 1;
			CatTimer = Random.FRandRange(2.f, 4.f);
			const float Heal = FMath::Min(GetMaxHealth() * 0.1f, GetMaxHealth() - Health);
			Health += Heal;
			static const TCHAR* Lines[] = {
				TEXT("Kot mruczy z rozkoszy. Ty też."), TEXT("Kot przyjął twój hołd."), TEXT("Kot ocenił głaskanie na 10/10."),
				TEXT("Kot uznał cię za swojego człowieka."), TEXT("Kot zapomniał, że miał cię ignorować."), TEXT("Wieża może poczekać. Kot nie."),
			};
			const FString Line = CatPets % 10 == 0 ? FString::Printf(TEXT("Pogłaskano kota %d razy. Jesteś legendą."), CatPets)
				: FString(Lines[Random.RandRange(0, UE_ARRAY_COUNT(Lines) - 1)]);
			ShowMessage(Heal >= 1.f ? FString::Printf(TEXT("%s  Mruczenie leczy: +%d HP"), *Line, FMath::RoundToInt(Heal)) : Line);
		}
		return;
	}

	CatTimer -= Dt;
	if (CatTimer <= 0.f)
	{
		const float Roll = Random.FRand();
		const float ToPlayer = AngleDelta(CatAngle, PlayerAngle) * WalkR;
		const float RandomDir = Random.FRand() < 0.5f ? -1.f : 1.f;
		if (Roll < 0.35f)
		{
			CatState = 0;   // spacer, czasem do gracza
			CatDir = (CanPetCat() && FMath::Abs(ToPlayer) < 900.f && Random.FRand() < 0.45f) ? (ToPlayer >= 0.f ? 1.f : -1.f) : RandomDir;
			CatTimer = Random.FRandRange(1.5f, 3.5f);
		}
		else if (Roll < 0.65f)
		{
			CatState = 2;   // kicanie
			CatDir = RandomDir;
			CatTimer = Random.FRandRange(1.2f, 2.4f);
		}
		else
		{
			CatState = 1;   // siad
			CatTimer = Random.FRandRange(2.f, 4.5f);
			if (CanPetCat() && FMath::Abs(ToPlayer) < 500.f && Random.FRand() < 0.35f)
			{
				Sfx(TEXT("meow"), 0.3f, 0.15f);
			}
		}
	}
	const float Speed = CatState == 0 ? 55.f : (CatState == 2 ? 130.f : 0.f);
	const float FromHome = AngleDelta(CatHome, CatAngle) * WalkR;
	if (FMath::Abs(FromHome) > 420.f)
	{
		CatDir = FromHome > 0.f ? -1.f : 1.f;   // nie odchodzi daleko, żeby było go widać
	}
	CatAngle = FMath::UnwindRadians(CatAngle + CatDir * Speed / WalkR * Dt);
	CatHop = CatState == 2 ? FMath::Abs(FMath::Sin(CatAnim * 6.5f)) * 34.f : 0.f;
}

void ATBTowerGame::StartPetting()
{
	if (!CanPetCat() || PetTime > 0.f)
	{
		return;
	}
	const float WalkR = GetWalkRadius();
	const float Side = AngleDelta(PlayerAngle, CatAngle) >= 0.f ? 1.f : -1.f;
	CatAngle = FMath::UnwindRadians(PlayerAngle + Side * 84.f / WalkR);   // kot podchodzi pod rękę
	PetTime = PetDuration;
	PetStrokeTimer = 0.6f;
	++CatPets;
	PlayerSpeed = 0.f;
	bFacingRight = Side > 0.f;
	bChargingAttack = false;
	AttackCharge = 0.f;
	bBlocking = false;
	Sfx(TEXT("zoom"), 0.8f, 0.f);
	Sfx(TEXT("meow"), 0.8f, 0.1f);
	Sfx(TEXT("choir"), 0.55f, 0.f);
}
