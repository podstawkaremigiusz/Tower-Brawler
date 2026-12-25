// Tower Brawler – v24: nowe QTE (wnyki, dobijanie bossa, wytrych, deszcz gratów), minigry u hazardzisty i kartki z dziennika.
#include "TBTowerGame.h"

#include "TBAudio.h"
#include "TBGameMode.h"

// ================================================================== QTE

void ATBTowerGame::StartQteKind(uint8 Kind)
{
	if (!IsAlive() || OpenMenu != ETBMenu::None)
	{
		return;
	}
	const float HeldAxis = FMath::Sign(MoveInput);
	const float Hard = FMath::Clamp(MaxFloorReached / 500.f, 0.f, 1.f);
	QteKind = Kind;
	QteState = 0;
	QteTimer = QteTimeMax = Kind == TBData::QteMash ? 0.55f : (Kind == TBData::QteJunk ? 1.5f : 1.2f);
	QteFlash = 0.f;
	QteMisses = 0;
	QteHits = 0;
	QteValue = Kind == TBData::QteFinisher ? 1.f : 0.f;
	QtePhase = 0.f;
	QteNeed = Kind == TBData::QteJunk ? 7 + FMath::RoundToInt(3.f * Hard) : 3;
	QteZone = Random.FRandRange(0.25f, 0.75f);
	QteWidth = FMath::Lerp(0.2f, 0.12f, Hard);
	QteLane = 1;
	QteLastKey = 9;
	QteIndex = 0;
	bQteWon = false;
	Junk.Reset();
	bChargingAttack = false;
	bAttackHeld = false;
	PlayerSpeed = 0.f;
	if (Kind == TBData::QteFinisher)
	{
		bFinisherUsed = true;
	}
	OpenScreen(ETBMenu::Qte);
	LastQteAxis = HeldAxis;
	Sfx(Kind == TBData::QteFinisher ? TEXT("charge_ready") : (Kind == TBData::QteLock ? TEXT("chest") : (Kind == TBData::QteJunk ? TEXT("whistle") : TEXT("spikes"))));
}

void ATBTowerGame::FinishQte(bool bWon)
{
	bQteWon = bWon;
	QteState = 2;
	QteTimer = QteTimeMax = QteKind == TBData::QteFinisher ? 1.5f : 1.1f;
	Sfx(bWon ? TEXT("crit") : TEXT("qte_bad"));
}

void ATBTowerGame::PlayQteKind(uint8 Key)
{
	if (QteState != 1)
	{
		return;
	}
	switch (QteKind)
	{
	case TBData::QteMash:
		// na zmianę A i D; ten sam klawisz dwa razy nic nie daje
		if ((Key == 1 || Key == 3) && Key != QteLastKey)
		{
			QteLastKey = Key;
			QteValue += 1.f / (9.f + FMath::Min(6.f, MaxFloorReached / 60.f));
			QteFlash = 0.12f;
			Sfx(TEXT("qte_ok"), 0.5f, 0.1f);
			if (QteValue >= 1.f)
			{
				FinishQte(true);
			}
		}
		break;
	case TBData::QteFinisher:
	{
		// pierścień ma się pokryć z kołem (wartość 0.3)
		const bool bGood = FMath::Abs(QteValue - 0.3f) < QteWidth * 0.55f;
		QteHits += bGood ? 1 : 0;
		QteMisses += bGood ? 0 : 1;
		QteFlash = bGood ? 0.3f : -0.3f;
		Sfx(bGood ? TEXT("hit_heavy") : TEXT("qte_bad"));
		if (bGood)
		{
			Sfx(TEXT("parry"), 0.6f);
		}
		QteValue = 1.f;
		if (++QteIndex >= QteNeed)
		{
			FinishQte(QteHits >= 2);
		}
		break;
	}
	case TBData::QteLock:
	{
		const float Pick = 0.5f + 0.5f * FMath::Sin(QtePhase);
		if (FMath::Abs(Pick - QteZone) < QteWidth * 0.5f + 0.015f)
		{
			++QteHits;
			QteFlash = 0.3f;
			QteZone = FMath::Fmod(QteZone + Random.FRandRange(0.3f, 0.6f), 0.8f) + 0.1f;
			QteWidth *= 0.82f;
			Sfx(TEXT("qte_ok"), 1.f, 0.05f);
			if (QteHits >= QteNeed)
			{
				FinishQte(true);
			}
		}
		else
		{
			++QteMisses;
			QteFlash = -0.3f;
			Sfx(TEXT("crack"), 0.7f);
			if (QteMisses >= 3)
			{
				FinishQte(false);
			}
		}
		break;
	}
	case TBData::QteJunk:
		if (Key == 1 || Key == 3)
		{
			QteLane = FMath::Clamp(QteLane + (Key == 1 ? -1 : 1), 0, 2);
			Sfx(TEXT("dash"), 0.4f, 0.15f);
		}
		break;
	default:
		break;
	}
}

void ATBTowerGame::UpdateQteKind(float Dt)
{
	const float Hard = FMath::Clamp(MaxFloorReached / 500.f, 0.f, 1.f);
	if (QteState == 0)
	{
		if (QteTimer <= 0.f)
		{
			QteState = 1;
			QteTimer = QteTimeMax = QteKind == TBData::QteMash ? 3.6f : (QteKind == TBData::QteLock ? 12.f : 60.f);
			QtePhase = 0.f;
		}
		return;
	}
	if (QteState == 2)
	{
		if (QteTimer <= 0.f)
		{
			EndQteKind();
		}
		return;
	}
	switch (QteKind)
	{
	case TBData::QteMash:
		QteValue = FMath::Max(0.f, QteValue - 0.1f * Dt);
		if (QteTimer <= 0.f)
		{
			FinishQte(false);
		}
		break;
	case TBData::QteFinisher:
		QteValue -= Dt * (0.75f + 0.2f * QteIndex + 0.35f * Hard);
		if (QteValue <= 0.f)
		{
			++QteMisses;
			QteFlash = -0.3f;
			QteValue = 1.f;
			Sfx(TEXT("qte_bad"));
			if (++QteIndex >= QteNeed)
			{
				FinishQte(QteHits >= 2);
			}
		}
		break;
	case TBData::QteLock:
		QtePhase += Dt * (2.1f + 0.7f * QteHits + 1.2f * Hard);
		if (QteTimer <= 0.f)
		{
			FinishQte(false);
		}
		break;
	case TBData::QteJunk:
	{
		// graty spadają na trzy tory; najpierw cień, potem fortepian
		QtePhase -= Dt;
		if (QtePhase <= 0.f && QteIndex < QteNeed)
		{
			FTBJunk Grat;
			Grat.Lane = Random.FRand() < 0.6f ? QteLane : Random.RandRange(0, 2);
			Grat.Kind = Random.RandRange(0, 3);
			Junk.Add(Grat);
			if (QteIndex >= 3 && Random.FRand() < 0.35f + 0.4f * Hard)
			{
				Grat.Lane = (Grat.Lane + Random.RandRange(1, 2)) % 3;   // dwa naraz: wolny zostaje jeden tor
				Grat.Kind = (Grat.Kind + 1) % 4;
				Junk.Add(Grat);
			}
			++QteIndex;
			QtePhase = FMath::Lerp(0.85f, 0.6f, Hard);
		}
		bool bBusy = QteIndex < QteNeed;
		for (FTBJunk& Grat : Junk)
		{
			Grat.Fall += Dt / FMath::Lerp(1.05f, 0.8f, Hard);
			if (!Grat.bJudged && Grat.Fall >= 1.f)
			{
				Grat.bJudged = true;
				const bool bHit = Grat.Lane == QteLane;
				QteMisses += bHit ? 1 : 0;
				QteHits += bHit ? 0 : 1;
				QteFlash = bHit ? -0.3f : QteFlash;
				Sfx(bHit ? TEXT("splat") : TEXT("boss_slam"), bHit ? 1.f : 0.4f, 0.2f);
			}
			bBusy |= Grat.Fall < 1.25f;
		}
		if (!bBusy)
		{
			FinishQte(QteMisses < 3);
		}
		break;
	}
	default:
		FinishQte(false);
		break;
	}
}

void ATBTowerGame::EndQteKind()
{
	OpenMenu = ETBMenu::None;
	bAttackHeld = false;
	MoveInput = 0.f;
	Junk.Reset();
	const float Side = bFacingRight ? -1.f : 1.f;
	switch (QteKind)
	{
	case TBData::QteMash:
		InvulnerableTime = 0.f;
		if (bQteWon)
		{
			InvulnerableTime = 1.f;
			AddXp(10 + MaxFloorReached);
			ShowMessage(TEXT("Noga wolna. But został, ale to był brzydki but."));
		}
		else
		{
			HurtPlayer(GetMaxHealth() * 0.14f, Side);
			SplatTime = IsAlive() ? 0.8f : 0.f;
			ShowMessage(TEXT("Wnyki puściły same. Z nudów."));
		}
		break;
	case TBData::QteFinisher:
		if (!Boss.bAlive)
		{
			break;
		}
		if (bQteWon)
		{
			ShakeTime = 0.6f;
			ShakeStrength = 18.f;
			HitStopTime = 0.12f;
			if (QteHits >= QteNeed)
			{
				Gold += 40 + MaxFloorReached / 2;
				ShowMessage(TEXT("PERFEKCYJNE WYKOŃCZENIE! Premia za styl."));
			}
			Boss.Health = 0.f;
			DefeatBoss();
		}
		else
		{
			Boss.Health = Boss.MaxHealth * 0.1f;
			InvulnerableTime = FMath::Max(InvulnerableTime, 1.2f);
			Sfx(TEXT("boss_roar"));
			ShowMessage(TEXT("Wstał! Teraz już naprawdę dobij go normalnie."));
		}
		break;
	case TBData::QteLock:
		if (bQteWon)
		{
			StartCase();
		}
		else
		{
			ShowMessage(TEXT("Wytrych pękł. Wyrwałeś z niej, co się dało."));
			GrantLoot(QteChestFloor, false);
		}
		break;
	case TBData::QteJunk:
		InvulnerableTime = 0.f;
		if (QteMisses > 0)
		{
			HurtPlayer(GetMaxHealth() * 0.07f * QteMisses, Side);
		}
		if (IsAlive() && bQteWon)
		{
			const int32 Reward = FMath::RoundToInt((20.f + MaxFloorReached) * (QteMisses == 0 ? 1.8f : 1.f));
			Gold += Reward;
			AddXp(20 + 3 * MaxFloorReached);
			AddFloatText(PlayerAngle, PlayerHeight + 170.f, Reward, 1);
			SpawnCoins(10, PlayerAngle, PlayerHeight + 90.f);
			ShowMessage(QteMisses == 0 ? TEXT("Ani jednego grata na głowie! Zbierasz złom na sprzedaż.") : TEXT("Prawie sucho. Resztę sprzedasz na złom."));
		}
		else if (IsAlive())
		{
			SplatTime = 0.8f;
			ShowMessage(TEXT("Ktoś na górze robi remont. Na twojej głowie."));
		}
		break;
	default:
		break;
	}
	InvulnerableTime = FMath::Max(InvulnerableTime, 0.8f);
}

// ================================================================== minigry u Lucka

bool ATBTowerGame::TakeStake()
{
	if (IsGameRunning() || !UseGamble())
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
	GameStake = Stake;
	GameNet = 0;
	return true;
}

void ATBTowerGame::PayGame(float Multiplier, const TCHAR* What)
{
	const int32 Payout = FMath::RoundToInt(GameStake * Multiplier * (Multiplier > 1.f && HasFlag(TBData::FlagLucky) ? 1.25f : 1.f));
	Gold += Payout;
	GameNet = Payout - GameStake;
	Sfx(GameNet > 0 ? TEXT("roulette_win") : TEXT("roulette_lose"));
	ShowMessage(FString::Printf(TEXT("%s  %+d zł"), What, GameNet));
}

bool ATBTowerGame::PlayCups()
{
	if (!TakeStake())
	{
		return false;
	}
	CupBall = Random.RandRange(0, 2);
	CupPick = -1;
	CupState = 1;
	CupStart = GetWorld()->GetRealTimeSeconds();
	CupSwaps.Reset();
	const int32 Count = 7 + FMath::Min(6, MaxFloorReached / 60);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		CupSwaps.Add(static_cast<uint8>(Random.RandRange(0, 2)));   // 0: lewy-środek, 1: środek-prawy, 2: lewy-prawy
	}
	Sfx(TEXT("dice"), 0.5f);
	return true;
}

void ATBTowerGame::PickCup(int32 Cup)
{
	if (CupState != 2 || Cup < 0 || Cup > 2)
	{
		return;
	}
	CupPick = Cup;
	CupState = 3;
	PayGame(Cup == CupBall ? 2.7f : 0.f, Cup == CupBall ? TEXT("Jest kulka! Lucek mruga podejrzanie.") : TEXT("Pusto. Lucek ma w rękawie chyba całą rodzinę kulek."));
}

bool ATBTowerGame::SpinSlots()
{
	if (!TakeStake())
	{
		return false;
	}
	static const int32 Weights[TBData::SlotSymbols] = { 5, 4, 4, 3, 2 };
	for (int32& Symbol : SlotResult)
	{
		int32 Pick = Random.RandRange(0, 17);
		Symbol = 0;
		while (Symbol < TBData::SlotSymbols - 1 && Pick >= Weights[Symbol])
		{
			Pick -= Weights[Symbol];
			++Symbol;
		}
	}
	SlotStart = GetWorld()->GetRealTimeSeconds();
	bSlotsSpinning = true;
	Sfx(TEXT("ui_click"));
	return true;
}

bool ATBTowerGame::RaceSnails(int32 Snail)
{
	if (Snail < 0 || Snail > 3 || !TakeStake())
	{
		return false;
	}
	SnailBet = Snail;
	SnailWinner = -1;
	int32 Best = 0;
	for (int32 Index = 0; Index < 4; ++Index)
	{
		SnailTimes[Index] = Random.FRandRange(5.2f, 7.4f);
		Best = SnailTimes[Index] < SnailTimes[Best] ? Index : Best;
	}
	SnailTimes[Best] -= 0.25f;   // żeby nikt nie wątpił, kto był pierwszy
	SnailStart = GetWorld()->GetRealTimeSeconds();
	bSnailRace = true;
	Sfx(TEXT("whistle"));
	return true;
}

float ATBTowerGame::SnailProgress(int32 Snail, float Age) const
{
	// każdy ślimak zwalnia i przyspiesza po swojemu, ale zawsze pełznie do przodu
	const float T = FMath::Clamp(Age / FMath::Max(1.f, SnailTimes[Snail]), 0.f, 1.f);
	const float Seed = SnailTimes[Snail] * 13.7f + Snail * 2.1f;
	return FMath::Clamp(T + (FMath::Sin(T * 9.f + Seed) - FMath::Sin(Seed) * (1.f - T) - FMath::Sin(9.f + Seed) * T) * 0.055f, 0.f, 1.f);
}

void ATBTowerGame::UpdateGames()
{
	const double Now = GetWorld()->GetRealTimeSeconds();
	if (CupState == 1 && Now - CupStart >= CupShow + CupSwapTime * CupSwaps.Num())
	{
		for (const uint8 Swap : CupSwaps)
		{
			const int32 A = Swap == 1 ? 1 : 0;
			const int32 B = Swap == 0 ? 1 : 2;
			CupBall = CupBall == A ? B : (CupBall == B ? A : CupBall);
		}
		CupState = 2;
	}
	if (bSlotsSpinning && Now - SlotStart >= SlotTime)
	{
		bSlotsSpinning = false;
		const int32 A = SlotResult[0];
		const int32 B = SlotResult[1];
		const int32 C = SlotResult[2];
		if (A == B && B == C)
		{
			PayGame(TBData::SlotThree[A], A == TBData::SlotSymbols - 1 ? TEXT("TRZY KROWY! MUUU-LTIWYGRANA!") : TEXT("TRZY TAKIE SAME!"));
			Sfx(A == TBData::SlotSymbols - 1 ? TEXT("goal") : TEXT("levelup"));
		}
		else if (A == B || B == C || A == C)
		{
			PayGame(TBData::SlotTwo[A == B || A == C ? A : B], TEXT("Dwa takie same."));
		}
		else
		{
			PayGame(0.f, TEXT("Nic. Maszyna beknęła."));
		}
	}
	if (bSnailRace)
	{
		int32 First = 0;
		for (int32 Index = 1; Index < 4; ++Index)
		{
			First = SnailTimes[Index] < SnailTimes[First] ? Index : First;
		}
		if (Now - SnailStart >= SnailTimes[First] + 0.35)
		{
			bSnailRace = false;
			SnailWinner = First;
			PayGame(First == SnailBet ? 3.7f : 0.f, *FString::Printf(TEXT("Wygrywa %s!"), TBData::SnailNames[First]));
		}
	}
}

// ================================================================== kartki z dziennika i cel wyprawy

int32 ATBTowerGame::CountNotes() const
{
	int32 Count = 0;
	for (int32 Index = 0; Index < TBData::NoteCount; ++Index)
	{
		Count += (NotesSeen & (1u << Index)) ? 1 : 0;
	}
	return Count;
}

void ATBTowerGame::UpdateNotes()
{
	if (!bGrounded || bInRoom || !IsAlive() || OpenMenu != ETBMenu::None)
	{
		return;
	}
	for (int32 Index = 0; Index < NoteDrops.Num(); ++Index)
	{
		const FTBNote& Drop = NoteDrops[Index];
		if (GroundFloor == Drop.Floor && FMath::Abs(AngleDelta(Drop.Angle, PlayerAngle) * GetWalkRadius()) < 60.f)
		{
			OpenNote = Drop.Index;
			NotesSeen |= 1u << Drop.Index;
			NoteDrops.RemoveAt(Index);
			AddXp(40 + MaxFloorReached * 2);
			Sfx(TEXT("quest"));
			OpenScreen(ETBMenu::Note);
			return;
		}
	}
	// w fabule: krótka scena w połowie niektórych poziomów
	if (bStory && !Boss.bAlive && PendingScene < 0 && SplatTime <= 0.f)
	{
		static const int32 Floors[4] = { 1 * 75 + 40, 4 * 75 + 40, 7 * 75 + 40, 11 * 75 + 40 };
		for (int32 Index = 0; Index < 4; ++Index)
		{
			if (MaxFloorReached >= Floors[Index] && MaxFloorReached < Floors[Index] + 12 && !(NotesSeen & (1u << (16 + Index))))
			{
				NotesSeen |= 1u << (16 + Index);
				PendingScene = TBData::SceneMidFirst + Index;
				PendingSceneTimer = 0.4f;
				return;
			}
		}
	}
}

FString ATBTowerGame::GetGoalText() const
{
	const int32 Target = (MaxFloorReached / TBData::BossEvery + 1) * TBData::BossEvery;
	if (Boss.bAlive)
	{
		return FString::Printf(TEXT("CEL: pokonaj bossa (%s)"), TBData::Bosses[Boss.Type].Name);
	}
	if (bStory)
	{
		const int32 LevelNow = FMath::Clamp(MaxFloorReached / TBData::FloorsPerLevel, 0, TBData::StoryLevelCount - 1);
		return Target >= TBData::StoryFinalFloor ? FString::Printf(TEXT("CEL: szczyt wieży, piętro %d"), TBData::StoryFinalFloor)
			: FString::Printf(TEXT("CEL: piętro %d i %s"), Target, TBData::Bosses[TBData::StoryLevels[LevelNow].Boss].Name);
	}
	return FString::Printf(TEXT("CEL: piętro %d, tam czeka boss"), Target);
}
