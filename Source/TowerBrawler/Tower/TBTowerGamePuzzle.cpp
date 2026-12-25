// Tower Brawler – v23: zagadki o uwięzionych. Ludzie mówią prawdę, potwory kłamią, rozwiązanie jest zawsze jedno.
#include "TBTowerGame.h"

#include "TBAudio.h"

namespace
{
	enum EClaim : uint8 { ClaimMonster, ClaimHuman, ClaimCount, ClaimSame, ClaimDifferent, ClaimEither, ClaimEven, ClaimKinds };

	const TCHAR* PrisonerNames[4] = { TEXT("Gniewko"), TEXT("Benek"), TEXT("Zosia"), TEXT("Dziadek Staszek") };

	int32 CountBits(uint8 Mask)
	{
		int32 Bits = 0;
		for (int32 Bit = 0; Bit < 8; ++Bit)
		{
			Bits += (Mask >> Bit) & 1;
		}
		return Bits;
	}
}

bool ATBTowerGame::IsStatementTrue(const FTBVillager& Cage, int32 Who, uint8 Mask) const
{
	const bool bA = ((Mask >> Cage.TargetA[Who]) & 1) != 0;
	const bool bB = ((Mask >> Cage.TargetB[Who]) & 1) != 0;
	switch (Cage.Kinds[Who])
	{
	case ClaimMonster: return bA;
	case ClaimHuman: return !bA;
	case ClaimCount: return CountBits(Mask) == Cage.TargetA[Who];
	case ClaimSame: return bA == bB;
	case ClaimDifferent: return bA != bB;
	case ClaimEither: return bA || bB;
	default: return CountBits(Mask) % 2 == 0;
	}
}

void ATBTowerGame::MakePuzzle(FTBVillager& Cage)
{
	const int32 Count = Cage.Floor >= 60 ? 4 : 3;
	Cage.Count = static_cast<uint8>(Count);
	for (int32 Index = 3; Index > 0; --Index)
	{
		const int32 Other = Random.RandRange(0, Index);
		const uint8 Look = Cage.Looks[Index];
		Cage.Looks[Index] = Cage.Looks[Other];
		Cage.Looks[Other] = Look;
	}
	const int32 Full = (1 << Count) - 1;
	for (int32 Try = 0; Try < 600; ++Try)
	{
		Cage.Monsters = static_cast<uint8>(Random.RandRange(1, Full - 1));   // zawsze jest i człowiek, i potwór
		for (int32 Who = 0; Who < Count; ++Who)
		{
			const bool bLiar = ((Cage.Monsters >> Who) & 1) != 0;
			for (int32 Roll = 0; Roll < 40; ++Roll)
			{
				Cage.Kinds[Who] = static_cast<uint8>(Random.RandRange(0, ClaimKinds - 1));
				Cage.TargetA[Who] = static_cast<uint8>((Who + Random.RandRange(1, Count - 1)) % Count);
				Cage.TargetB[Who] = static_cast<uint8>((Who + Random.RandRange(1, Count - 1)) % Count);
				if (Cage.Kinds[Who] == ClaimCount)
				{
					Cage.TargetA[Who] = static_cast<uint8>(Random.RandRange(1, Count - 1));
				}
				const bool bPair = Cage.Kinds[Who] == ClaimSame || Cage.Kinds[Who] == ClaimDifferent || Cage.Kinds[Who] == ClaimEither;
				if (bPair && Cage.TargetA[Who] == Cage.TargetB[Who])
				{
					continue;
				}
				if (IsStatementTrue(Cage, Who, Cage.Monsters) != bLiar)
				{
					break;
				}
			}
		}
		int32 Solutions = 0;
		for (int32 Mask = 1; Mask < Full; ++Mask)
		{
			bool bFits = true;
			for (int32 Who = 0; Who < Count && bFits; ++Who)
			{
				bFits = IsStatementTrue(Cage, Who, static_cast<uint8>(Mask)) != (((Mask >> Who) & 1) != 0);
			}
			Solutions += bFits ? 1 : 0;
		}
		if (Solutions == 1)
		{
			// jedno rozwiązanie i musi być tym prawdziwym
			bool bTrue = true;
			for (int32 Who = 0; Who < Count && bTrue; ++Who)
			{
				bTrue = IsStatementTrue(Cage, Who, Cage.Monsters) != (((Cage.Monsters >> Who) & 1) != 0);
			}
			if (bTrue)
			{
				return;
			}
		}
	}
	// awaryjnie: prosta zagadka, która na pewno ma jedno rozwiązanie
	Cage.Count = 3;
	Cage.Monsters = 2;
	Cage.Kinds[0] = ClaimMonster;
	Cage.TargetA[0] = 1;
	Cage.Kinds[1] = ClaimMonster;
	Cage.TargetA[1] = 2;
	Cage.Kinds[2] = ClaimCount;
	Cage.TargetA[2] = 1;
}

const FTBVillager* ATBTowerGame::GetCageHere() const
{
	const int32 Floor = GroundFloor;
	return Villagers.FindByPredicate([Floor](const FTBVillager& Cage) { return Cage.State == 0 && Cage.Floor == Floor; });
}

FString ATBTowerGame::GetPrisonerLine(const FTBVillager& Cage, int32 Who) const
{
	const TCHAR* A = PrisonerNames[Cage.Looks[Cage.TargetA[Who] % 4] % 4];
	const TCHAR* B = PrisonerNames[Cage.Looks[Cage.TargetB[Who] % 4] % 4];
	switch (Cage.Kinds[Who])
	{
	case ClaimMonster: return FString::Printf(TEXT("%s to potwór!"), A);
	case ClaimHuman: return FString::Printf(TEXT("%s to człowiek. Ręczę głową."), A);
	case ClaimCount: return FString::Printf(TEXT("Potworów siedzi tu dokładnie: %d."), static_cast<int32>(Cage.TargetA[Who]));
	case ClaimSame: return FString::Printf(TEXT("%s i %s: albo oboje ludzie, albo oboje potwory."), A, B);
	case ClaimDifferent: return FString::Printf(TEXT("%s i %s: jedno to człowiek, drugie to potwór."), A, B);
	case ClaimEither: return FString::Printf(TEXT("Potworem jest %s albo %s. A może i oboje."), A, B);
	default: return TEXT("Liczba potworów jest tu parzysta.");
	}
}

void ATBTowerGame::MarkPrisoner(int32 Who)
{
	const int32 Floor = GroundFloor;
	FTBVillager* Cage = Villagers.FindByPredicate([Floor](const FTBVillager& Other) { return Other.State == 0 && Other.Floor == Floor; });
	if (!Cage || Who < 0 || Who >= Cage->Count)
	{
		return;
	}
	Cage->Marks[Who] = static_cast<uint8>((Cage->Marks[Who] + 1) % 3);
	Sfx(TEXT("ui_click"));
}

void ATBTowerGame::OpenCages()
{
	const int32 Floor = GroundFloor;
	FTBVillager* Cage = Villagers.FindByPredicate([Floor](const FTBVillager& Other) { return Other.State == 0 && Other.Floor == Floor; });
	if (!Cage)
	{
		return;
	}
	for (int32 Who = 0; Who < Cage->Count; ++Who)
	{
		if (Cage->Marks[Who] == 0)
		{
			ShowMessage(TEXT("Najpierw oceń każdego: człowiek czy potwór?"));
			Sfx(TEXT("error"));
			return;
		}
	}
	int32 Saved = 0;
	int32 Left = 0;
	int32 Freed = 0;
	for (int32 Who = 0; Who < Cage->Count; ++Who)
	{
		const bool bMonster = ((Cage->Monsters >> Who) & 1) != 0;
		const bool bOpened = Cage->Marks[Who] == 1;
		Saved += bOpened && !bMonster ? 1 : 0;
		Left += !bOpened && !bMonster ? 1 : 0;
		Freed += bOpened && bMonster ? 1 : 0;
	}
	OpenMenu = ETBMenu::None;
	bAttackHeld = false;
	MoveInput = 0.f;
	Cage->Look = Cage->Looks[0];
	SavedCount += Saved;
	const int32 Before = Glory;
	AddGlory(Saved * 5 - Left * 9 - Freed * 3 + (Left == 0 && Freed == 0 ? 4 : 0));
	for (int32 Power = 0; Power < TBData::PowerCount; ++Power)
	{
		const int32 Need = TBData::Powers[Power].Glory;
		if (Need > 0 && Before < Need && Glory >= Need)
		{
			SelectedPower = Power;
		}
	}
	const float At = Cage->Floor * FloorSpacing;
	if (Left == 0 && Freed == 0)
	{
		// bezbłędnie: złoto, doświadczenie i zawsze coś do ekwipunku
		Cage->State = 2;
		Cage->Timer = 3.5f;
		const int32 Reward = FMath::RoundToInt((30.f + MaxFloorReached * 0.5f) * (1.f + Stat(TBData::GoldFind) / 100.f));
		Gold += Reward;
		AddXp(60 + 5 * MaxFloorReached);
		DropForge(2, 0.35f);
		SpawnAnim(TBData::AnimBless, Cage->Angle, At + 110.f, 460.f, 1.f, false);
		SpawnCoins(10, Cage->Angle, At + 80.f);
		Sfx(TEXT("holy"));
		GrantLoot(Cage->Floor, false);
		Speak(TEXT("Elementarne."));
		ShowMessage(FString::Printf(TEXT("BEZBŁĘDNIE! Wolni ludzie: %d, potwory zostały w klatkach. +%d zł, ruda i łup."), Saved, Reward));
		for (int32& Relation : Relations)
		{
			Relation = FMath::Min(100, Relation + 2);
		}
		return;
	}
	if (Freed > 0)
	{
		// wypuszczone potwory rzucają się na ciebie
		Cage->State = 1;
		if (const FTBLedge* Ledge = Ledges.Find(Cage->Floor))
		{
			for (int32 Index = 0; Index < Freed; ++Index)
			{
				SpawnEnemyOnFloor(*Ledge, Cage->Floor >= TBData::Enemies[TBData::Beetle].FirstFloor && Index % 2 == 1 ? static_cast<uint8>(TBData::Beetle) : static_cast<uint8>(TBData::Biter));
				FTBEnemy& Beast = Enemies.Last();
				if (!Beast.bElite)
				{
					Beast.bElite = true;
					Beast.MaxHealth = Beast.Health = Beast.MaxHealth * 3.f;
					Beast.Damage *= 1.5f;
					Beast.SizeScale = 1.25f;
					Beast.Barrier = Beast.BarrierMax = Beast.MaxHealth * 0.5f;
				}
				Beast.bFriendly = false;
				Beast.GuardFloor = Cage->Floor;
				Beast.AttackCooldown = 0.8f;
				SpawnStars(10, Beast.Angle, Beast.Height + 60.f);
			}
		}
		ShakeTime = 0.4f;
		ShakeStrength = 10.f;
		Sfx(TEXT("boss_roar"), 0.7f, 0.2f);
		ShowMessage(FString::Printf(TEXT("To był potwór w ludzkiej skórze! Wypuszczone: %d%s"), Freed, Left > 0 ? TEXT(", a ktoś niewinny został w klatce...") : TEXT(".")));
	}
	else
	{
		Cage->State = 2;
		Cage->Timer = 3.f;
		Sfx(TEXT("roulette_lose"));
		ShowMessage(FString::Printf(TEXT("Zostawiłeś w klatce człowieka (%d). Ludzie to zapamiętają."), Left));
	}
}
