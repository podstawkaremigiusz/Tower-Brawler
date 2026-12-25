// Tower Brawler – tajemniczy wędrowiec: pojawia się losowo na zwykłych piętrach i daje zlecenia z nagrodami.
#include "TBTowerGame.h"

#include "TBAudio.h"

namespace
{
	int32 WandStageOf(int32 Floor) { return Floor / 100 + 1; }

	const TCHAR* const WandererLines[] = {
		TEXT("Wieża pamięta każdego, kto upadł... Ty jeszcze stoisz. Ciekawe."),
		TEXT("Hm. Wyglądasz na kogoś, kto lubi wyzwania. Mam jedno."),
		TEXT("Nie pytaj, skąd się tu wziąłem. Zapytaj raczej, co dla ciebie mam."),
		TEXT("Ciii... Kot przy sklepie wie więcej, niż mówi."),
		TEXT("Dawno nikt nie zaszedł tak wysoko. Zasłużyłeś na propozycję."),
		TEXT("Moja latarnia gaśnie tylko przy tchórzach. Widzisz? Wciąż świeci."),
	};
}

void ATBTowerGame::TrySpawnWanderer(int32 LandedFloor)
{
	if (WandererFloor >= 0 || bWQActive || LandedFloor < NextWandererFloor)
	{
		return;
	}
	if (Random.FRand() > 0.35f)
	{
		NextWandererFloor = LandedFloor + 3;
		return;
	}
	for (int32 Offset = 3; Offset <= 6; ++Offset)
	{
		const int32 Floor = LandedFloor + Offset;
		const FTBLedge* Ledge = Ledges.Find(Floor);
		if (Ledge && !Ledge->bFullRing && Ledge->Style != 2 && Ledge->Kind == 0 && !Sirens.ContainsByPredicate([Floor](const FTBSiren& Siren) { return Siren.Floor == Floor; }) &&
			!FoundCompanions.ContainsByPredicate([Floor](const FTBFoundCompanion& Found) { return Found.Floor == Floor; }) && !Checkpoints.Contains(Floor))
		{
			WandererFloor = Floor;
			WandererAngle = Ledge->CenterAngle;
			WandererFade = 0.f;
			bWandererLeaving = false;
			bWandererTalked = false;
			WandererLine = Random.RandRange(0, UE_ARRAY_COUNT(WandererLines) - 1);
			RollWandererQuest();
			NextWandererFloor = LandedFloor + Random.RandRange(20, 35);
			ShowMessage(TEXT("Coś mignęło kilka pięter wyżej... Tajemniczy wędrowiec?"));
			return;
		}
	}
	NextWandererFloor = LandedFloor + 2;
}

void ATBTowerGame::RollWandererQuest()
{
	const int32 Floor = FMath::Max(MaxFloorReached, GroundFloor);
	const int32 Stage = WandStageOf(Floor);
	WQType = static_cast<uint8>(Random.RandRange(0, 5));
	if (WQType == 3 && Floor < 30)
	{
		WQType = 0;
	}
	switch (WQType)
	{
	case 0: WQTarget = 12 + Random.RandRange(0, 8); break;
	case 1:
	{
		TArray<uint8> Types;
		for (int32 Type = 0; Type < TBData::EnemyTypeCount; ++Type)
		{
			if (Type != TBData::Mimic && TBData::Enemies[Type].FirstFloor <= Floor + 5)
			{
				Types.Add(static_cast<uint8>(Type));
			}
		}
		WQEnemy = Types.Num() > 0 ? Types[Random.RandRange(0, Types.Num() - 1)] : 0;
		WQTarget = Random.RandRange(4, 7);
		break;
	}
	case 2: WQTarget = 10; break;
	case 3: WQTarget = 1; break;
	case 4: WQTarget = 6; break;
	default: WQTarget = 120 * Stage + Random.RandRange(0, 4) * 20; break;
	}
	WQReward = static_cast<uint8>(Random.RandRange(0, 3));
	// wędrowiec, który cię lubi, płaci więcej
	WQRewardAmount = WQReward == 0 ? FMath::RoundToInt((90 * Stage + Random.RandRange(0, 5) * 15) * (1.f + 0.005f * FMath::Max(0, Relations[0]))) : (WQReward == 1 ? ((WQType == 3 || WQType == 4) ? 2 : 1) : 1);
	WQProgress = 0;
}

FString ATBTowerGame::GetWandererLine() const
{
	return WandererLines[FMath::Clamp(WandererLine, 0, static_cast<int32>(UE_ARRAY_COUNT(WandererLines)) - 1)];
}

FString ATBTowerGame::GetWandererQuestText() const
{
	switch (WQType)
	{
	case 0: return FString::Printf(TEXT("Pokonaj %d wrogów."), WQTarget);
	case 1: return FString::Printf(TEXT("Pokonaj %d x %s."), WQTarget, TBData::Enemies[WQEnemy].Name);
	case 2: return FString::Printf(TEXT("Wespnij się o %d pięter w 70 sekund."), WQTarget);
	case 3: return TEXT("Pokonaj elitarnego wroga (ten ze złotą poświatą).");
	case 4: return FString::Printf(TEXT("Pokonaj %d wrogów z rzędu, nie obrywając ani razu."), WQTarget);
	default: return FString::Printf(TEXT("Zbierz %d złota."), WQTarget);
	}
}

FString ATBTowerGame::GetWandererRewardText() const
{
	switch (WQReward)
	{
	case 0: return FString::Printf(TEXT("%d złota"), WQRewardAmount);
	case 1: return FString::Printf(TEXT("%d pkt umiejętności"), WQRewardAmount);
	case 2: return TEXT("skrzynia legendarna (losowanie!)");
	default: return TEXT("epicki przedmiot");
	}
}

void ATBTowerGame::AcceptWandererQuest()
{
	if (bWQActive || WandererFloor < 0)
	{
		return;
	}
	bWQActive = true;
	WQProgress = 0;
	WQStartFloor = MaxFloorReached;
	WQTimer = 70.f;
	WQGoldLast = Gold;
	bWandererLeaving = true;
	OpenMenu = ETBMenu::None;
	Sfx(TEXT("levelup"), 0.5f);
	ShowMessage(FString::Printf(TEXT("Zlecenie przyjęte: %s"), *GetWandererQuestText()));
}

void ATBTowerGame::DeclineWandererQuest()
{
	bWandererLeaving = true;
	OpenMenu = ETBMenu::None;
	ShowMessage(TEXT("Wędrowiec wzrusza ramionami i rozpływa się w mroku."));
}

void ATBTowerGame::WandererEvent(uint8 Kind, const FTBEnemy* Enemy)
{
	if (!bWQActive)
	{
		return;
	}
	if (Kind == 1)
	{
		if (WQType == 4 && WQProgress > 0)
		{
			WQProgress = 0;
			ShowMessage(TEXT("Oberwałeś! Seria wędrowca od nowa."));
		}
		return;
	}
	if (!Enemy)
	{
		return;
	}
	if (WQType == 0 || WQType == 4 || (WQType == 1 && Enemy->Type == WQEnemy) || (WQType == 3 && Enemy->bElite))
	{
		++WQProgress;
	}
}

void ATBTowerGame::UpdateWanderer(float Dt)
{
	if (WandererFloor >= 0)
	{
		if (bWandererLeaving)
		{
			WandererFade -= Dt * 1.2f;
			if (WandererFade <= 0.f)
			{
				WandererFloor = -1;
			}
		}
		else
		{
			WandererFade = FMath::Min(1.f, WandererFade + Dt * 0.8f);
			if (WandererFloor <= AbyssFloor || MaxFloorReached > WandererFloor + 12)
			{
				bWandererLeaving = true;   // gracz go minął - znika
			}
		}
	}
	if (!bWQActive)
	{
		return;
	}
	if (WQType == 2)
	{
		WQProgress = FMath::Max(0, MaxFloorReached - WQStartFloor);
		WQTimer -= Dt;
		if (WQTimer <= 0.f && WQProgress < WQTarget)
		{
			bWQActive = false;
			Sfx(TEXT("error"));
			ShowMessage(TEXT("Czas minął. Gdzieś z mroku dobiega rozczarowane westchnienie..."));
			return;
		}
	}
	if (WQType == 5)
	{
		if (Gold > WQGoldLast)
		{
			WQProgress += Gold - WQGoldLast;
		}
		WQGoldLast = Gold;
	}
	if (WQProgress >= WQTarget)
	{
		bWQActive = false;
		Sfx(TEXT("levelup"));
		const FString Reward = GetWandererRewardText();
		switch (WQReward)
		{
		case 0:
			Gold += WQRewardAmount;
			WQGoldLast = Gold;
			break;
		case 1:
			SkillPoints += WQRewardAmount;
			break;
		case 2:
			StartCase();
			break;
		default:
		{
			const FTBItem Item = RollItem(FMath::Max(MaxFloorReached, GroundFloor), TBData::Epic);
			if (Bag.Num() < TBData::BagSize)
			{
				Bag.Add(Item);
			}
			else
			{
				Gold += Item.Value;
			}
			break;
		}
		}
		SpawnStars(20, PlayerAngle, PlayerHeight + 100.f);
		ShowMessage(FString::Printf(TEXT("Szept wędrowca: \"Dobra robota.\"  Nagroda: %s"), *Reward));
	}
}
