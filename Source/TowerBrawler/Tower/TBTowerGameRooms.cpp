// Tower Brawler – komnaty ze zwierzakami (miniboss strzeże klatki) i zagadki sfinksa.
#include "TBTowerGame.h"

#include "TBAudio.h"

namespace
{
	// nazwy kolejnych części komnat (cztery światy: lochy hycla, kapelusz magika, zimowy las, zalana kuchnia)
	const TCHAR* const RoomParts[TBData::PetCount][4] = {
		{ TEXT("Recepcja schroniska grozy"), TEXT("Aleja Smutnych Misek"), TEXT("Magazyn piszczących zabawek"), TEXT("Gabinet Hycla Zdzicha") },
		{ TEXT("Dno kapelusza"), TEXT("Pod dnem kapelusza"), TEXT("Jeszcze niżej, serio"), TEXT("Garderoba Magika") },
		{ TEXT("Las, w którym zawsze jest grudzień"), TEXT("Polana Zmarzniętych Skarpet"), TEXT("Zaspa numer siedem"), TEXT("Pracownia Kuśnierza Kornela") },
		{ TEXT("Zalana kuchnia"), TEXT("Rzeka rosołu"), TEXT("Wodospad kompotu"), TEXT("Stanowisko Szefa Rosołka") } };
	const uint8 RoomMobs[TBData::PetCount][4] = {
		{ TBData::Biter, TBData::Skeleton, TBData::Shield, TBData::Biter }, { TBData::Imp, TBData::Ghost, TBData::Bat, TBData::Mimic },
		{ TBData::Archer, TBData::Biter, TBData::Slime, TBData::Beetle }, { TBData::Slime, TBData::Bomber, TBData::Beetle, TBData::Slime } };
	const uint8 GuardKinds[TBData::PetCount] = { TBData::Biter, TBData::Archer, TBData::Beetle, TBData::Biter };
	const TCHAR* const GuardShouts[TBData::PetCount][3] = {
		{ TEXT("Bez smyczy? Mandat!"), TEXT("Do siatki, kolego!"), TEXT("Nawet koty się mnie boją! Kłamię!") },
		{ TEXT("Hokus-pokus, znikam!"), TEXT("Wybierz kartę. Dowolną!"), TEXT("Królik był mój! Miał umowę!") },
		{ TEXT("Ładne futerko... twoje też!"), TEXT("Ciach, ciach!"), TEXT("Zimą każdy chce czapkę!") },
		{ TEXT("Zupa sama się nie zrobi!"), TEXT("Za mało soli!"), TEXT("Kaczka była w przepisie!") } };
}

void ATBTowerGame::EnterRoom()
{
	FTBRoom* Room = Rooms.Find(GroundFloor);
	if (!Room || Room->bDone || bInRoom || !Ledges.Find(GroundFloor))
	{
		return;
	}
	bInRoom = true;
	RoomFloor = Room->Floor;
	PetRescueTime = 0.f;
	RoomBossId = -1;
	RoomWave = -1;
	bRoomFight = false;
	RoomTreats = 0;
	RoomPlatform = -1;
	RoomX = 120.f;
	RoomLastAngle = PlayerAngle;
	RoomFade = 0.7f;
	PlayerSpeed = 0.f;
	HookState = 0;
	// potwory i łupy z wieży czekają na zewnątrz
	StashedEnemies = MoveTemp(Enemies);
	Enemies.Reset();
	StashedPickups = MoveTemp(Pickups);
	Pickups.Reset();
	Projectiles.Reset();
	Particles.Reset();

	RoomProps.Reset();
	const auto AddProp = [this](uint8 Kind, float X, float Height, float Half, uint8 Text)
	{
		FTBRoomProp Prop;
		Prop.Kind = Kind;
		Prop.X = X;
		Prop.Height = Height;
		Prop.Half = Half;
		Prop.Text = Text;
		RoomProps.Add(Prop);
	};
	for (int32 Section = 0; Section < RoomSections; ++Section)
	{
		const float Base = Section * RoomSection;
		const bool bArena = Section == RoomSections - 1;
		AddProp(3, Base + 340.f, 0.f, 0.f, static_cast<uint8>(Section));
		// platformy: schodki w górę, przerwa z przeszkodą, znowu w górę
		static const float Steps[7][2] = { { 760.f, 150.f }, { 1010.f, 290.f }, { 1260.f, 290.f }, { 1700.f, 150.f }, { 1950.f, 290.f }, { 2200.f, 150.f }, { 1480.f, 430.f } };
		for (int32 Step = 0; Step < (bArena ? 2 : 7); ++Step)
		{
			const float X = Base + (bArena ? 800.f + Step * 800.f : Steps[Step][0] + Random.FRandRange(-40.f, 40.f));
			const float Height = bArena ? 170.f : Steps[Step][1];
			AddProp(0, X, Height, 96.f, 0);
			if (Step % 2 == 0 || Random.FRand() < 0.4f)
			{
				AddProp(2, X, Height + 46.f, 0.f, 0);
			}
		}
		if (!bArena)
		{
			for (float Spot : { 1130.f, 1480.f, 2080.f })
			{
				AddProp(1, Base + Spot, 0.f, 84.f, 0);
				AddProp(2, Base + Spot, 210.f, 0.f, 0);
			}
		}
	}
	Sfx(TEXT("chest"));
	Sfx(TEXT("zoom"), 0.8f);
	ShowMessage(FString::Printf(TEXT("%s. Gdzieś na końcu czeka %s!"), RoomParts[Room->Pet % TBData::PetCount][0], TBData::PetNames[Room->Pet]));
}

void ATBTowerGame::SyncRoomX()
{
	const float WalkR = GetWalkRadius();
	RoomX += AngleDelta(RoomLastAngle, PlayerAngle) * WalkR;
	const float Low = bRoomFight ? RoomWave * RoomSection + 70.f : 60.f;
	const float High = FMath::Min((bRoomFight ? RoomWave + 1 : RoomWave + 2) * RoomSection, RoomLength) - 70.f;
	const float Inside = FMath::Clamp(RoomX, Low, High);
	if (Inside != RoomX)
	{
		PlayerAngle = FMath::UnwindRadians(PlayerAngle + (Inside - RoomX) / WalkR);
		if ((RoomX - Inside) * PlayerSpeed > 0.f)
		{
			PlayerSpeed = 0.f;   // ściana albo zamknięta brama
		}
		RoomX = Inside;
	}
	RoomLastAngle = PlayerAngle;
}

bool ATBTowerGame::CatchInRoom(float FromHeight, float ToHeight, int32& OutPlatform, float& OutTop) const
{
	const float Base = RoomFloor * FloorSpacing;
	bool bFound = ToHeight <= Base;
	OutPlatform = -1;
	OutTop = Base;
	for (int32 Index = 0; Index < RoomProps.Num() && DropTime <= 0.f; ++Index)
	{
		const FTBRoomProp& Prop = RoomProps[Index];
		const float Top = Base + Prop.Height;
		if (Prop.Kind == 0 && Top <= FromHeight + 0.01f && Top >= ToHeight && Top > OutTop && FMath::Abs(RoomX - Prop.X) <= Prop.Half + 22.f)
		{
			bFound = true;
			OutPlatform = Index;
			OutTop = Top;
		}
	}
	return bFound;
}

bool ATBTowerGame::StandsInRoom() const
{
	return !RoomProps.IsValidIndex(RoomPlatform) || FMath::Abs(RoomX - RoomProps[RoomPlatform].X) <= RoomProps[RoomPlatform].Half + 22.f;
}

void ATBTowerGame::StartRoomWave()
{
	const FTBRoom* Room = Rooms.Find(RoomFloor);
	const FTBLedge* Found = Ledges.Find(RoomFloor);
	if (!Room || !Found)
	{
		return;
	}
	const FTBLedge Ledge = *Found;
	const int32 Pet = Room->Pet % TBData::PetCount;
	const float WalkR = GetWalkRadius();
	++RoomWave;
	bRoomFight = true;
	const float Base = RoomWave * RoomSection;
	const auto Place = [this, WalkR](FTBEnemy& Enemy, float X)
	{
		Enemy.Angle = FMath::UnwindRadians(PlayerAngle + (X - RoomX) / WalkR);
		Enemy.HomeAngle = Enemy.Angle;
	};
	Sfx(TEXT("crack"));
	if (RoomWave == RoomSections - 1)
	{
		SpawnEnemyOnFloor(Ledge, GuardKinds[Pet]);
		FTBEnemy& Guard = Enemies.Last();
		Place(Guard, Base + 1650.f);
		// każdy strażnik ma tyle samo życia i siły, niezależnie od tego, jaki potwór użycza mu ruchów
		const float LevelScale = Guard.MaxHealth / FMath::Max(1.f, TBData::Enemies[GuardKinds[Pet]].Health) / (Guard.bElite ? 2.5f : 1.f);
		Guard.MaxHealth = Guard.Health = 9.f * TBData::Enemies[TBData::Biter].Health * LevelScale;
		Guard.Damage *= Guard.bElite ? 1.1f : 1.5f;
		Guard.SizeScale = 1.9f;
		Guard.bElite = true;
		Guard.bRevived = true;
		RoomBossId = Guard.Id;
		GuardTimer = 3.5f;
		MobSpeech = GuardShouts[Pet][0];
		MobSpeechId = Guard.Id;
		MobSpeechTime = GameTime;
		Sfx(TEXT("boss_roar"), 0.7f);
	}
	else
	{
		const int32 Count = FMath::Min(3 + RoomWave + RoomFloor / 90, 6);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			SpawnEnemyOnFloor(Ledge, RoomMobs[Pet][(Index + RoomWave) % 4]);
			Place(Enemies.Last(), FMath::Clamp(RoomX + 620.f + Index * 230.f, Base + 200.f, Base + RoomSection - 200.f));
		}
	}
	ShowMessage(FString::Printf(TEXT("%s. Bramy zamknięte!"), RoomParts[Pet][RoomWave]));
}

void ATBTowerGame::UpdateGuard(float Dt)
{
	// popisowy numer strażnika co kilka sekund, zawsze zapowiedziany dymkiem
	const FTBRoom* Room = Rooms.Find(RoomFloor);
	FTBEnemy* Guard = Enemies.FindByPredicate([this](const FTBEnemy& Enemy) { return Enemy.Id == RoomBossId && !Enemy.bDead; });
	if (!Guard || !Room || Guard->StunTime > 0.f)
	{
		return;
	}
	const int32 Pet = Room->Pet % TBData::PetCount;
	const float Before = GuardTimer;
	GuardTimer -= Dt;
	if (Before > 0.8f && GuardTimer <= 0.8f)
	{
		MobSpeech = GuardShouts[Pet][Random.RandRange(0, 2)];
		MobSpeechId = Guard->Id;
		MobSpeechTime = GameTime;
		Sfx(TEXT("windup"), 0.8f);
	}
	if (GuardTimer > 0.f)
	{
		return;
	}
	GuardTimer = Random.FRandRange(4.f, 5.5f);
	const float WalkR = GetWalkRadius();
	if (Pet == 1)
	{
		// magik znika w dymie i pojawia się po drugiej stronie
		SpawnStars(16, Guard->Angle, Guard->Height + 110.f);
		const float GuardX = RoomX + AngleDelta(PlayerAngle, Guard->Angle) * WalkR;
		const float Side = GuardX > RoomX ? -1.f : 1.f;
		const float Target = FMath::Clamp(RoomX + Side * 520.f, RoomWave * RoomSection + 160.f, (RoomWave + 1) * RoomSection - 160.f);
		Guard->Angle = Guard->HomeAngle = FMath::UnwindRadians(PlayerAngle + (Target - RoomX) / WalkR);
		SpawnStars(16, Guard->Angle, Guard->Height + 110.f);
		Sfx(TEXT("zoom"), 0.7f);
	}
	const bool bLob = Pet != 1;   // karty lecą prosto, siatki, śnieżki i garnki łukiem
	const FVector2D To = OffsetTo(Guard->Angle, Guard->Height + 150.f, PlayerAngle, PlayerHeight + 60.f);
	for (int32 Shot = -1; Shot <= 1; ++Shot)
	{
		FTBProjectile Thing;
		Thing.Angle = Guard->Angle;
		Thing.Height = Guard->Height + 150.f;
		if (bLob)
		{
			const float Flight = 1.1f;
			Thing.Gravity = 1300.f;
			Thing.VelocityT = static_cast<float>(To.X + Shot * 210.0) / Flight;
			Thing.VelocityY = (static_cast<float>(To.Y) + 0.5f * Thing.Gravity * Flight * Flight) / Flight;
			Thing.Life = 1.9f;
			Thing.Type = Pet == 3 ? 10 : 3;
		}
		else
		{
			const FVector2D Dir = To.GetSafeNormal();
			Thing.VelocityT = static_cast<float>(Dir.X) * 430.f;
			Thing.VelocityY = static_cast<float>(Dir.Y) * 430.f + Shot * 110.f;
			Thing.Life = 3.f;
			Thing.Type = 3;
		}
		Thing.Damage = Guard->Damage * 0.7f;
		Thing.Radius = 18.f;
		Thing.bFromPlayer = false;
		Projectiles.Add(Thing);
	}
	Sfx(TEXT("swing"), 0.8f);
}

void ATBTowerGame::UpdateRoom(float Dt)
{
	RoomFade = FMath::Max(0.f, RoomFade - Dt);
	if (!bInRoom || !IsAlive())
	{
		return;
	}
	SyncRoomX();
	const float WalkR = GetWalkRadius();
	const float Base = RoomFloor * FloorSpacing;

	// smakołyki i przeszkody
	for (FTBRoomProp& Prop : RoomProps)
	{
		const float Dx = RoomX - Prop.X;
		if (Prop.Kind == 2 && !Prop.bTaken && FMath::Abs(Dx) < 62.f && FMath::Abs(PlayerHeight + 75.f - (Base + Prop.Height + 30.f)) < 105.f)
		{
			Prop.bTaken = true;
			++RoomTreats;
			const int32 Coins = 3 + RoomFloor / 12;
			Gold += Coins;
			Health = FMath::Min(GetMaxHealth(), Health + GetMaxHealth() * 0.02f);
			AddFloatText(PlayerAngle, Base + Prop.Height + 90.f, Coins, 1);
			SpawnStars(5, PlayerAngle, Base + Prop.Height + 40.f);
			Sfx(TEXT("coin"), 0.8f, 0.1f);
		}
		else if (Prop.Kind == 1 && FMath::Abs(Dx) < Prop.Half && PlayerHeight < Base + 34.f && InvulnerableTime <= 0.f && PetRescueTime <= 0.f)
		{
			HurtPlayer(12.f * FMath::Pow(1.15f, static_cast<float>(MaxFloorReached / 100)), Dx >= 0.f ? 1.f : -1.f);
			Quip(TBQuip::Spikes, 0.5f, 5.f);
			if (!bInRoom || !IsAlive())
			{
				return;
			}
		}
	}

	if (PetRescueTime > 0.f)
	{
		PetRescueTime -= Dt;
		Projectiles.RemoveAllSwap([](const FTBProjectile& Shot) { return !Shot.bFromPlayer; });   // po walce nic już nie rani
		if (PetRescueTime <= 0.f)
		{
			LeaveRoom(true);
		}
		return;
	}

	// kolejna część zaczyna się, gdy wejdziesz do niej głębiej
	if (!bRoomFight && RoomWave < RoomSections - 1 && RoomX > (RoomWave + 1) * RoomSection + 480.f)
	{
		const FTBRoom* Here = Rooms.Find(RoomFloor);
		const int32 Talk = TBData::SceneGuardFirst - TBData::SceneBossFirst + (Here ? Here->Pet % TBData::PetCount : 0);
		if (RoomWave == RoomSections - 2 && !(BossScenesSeen & (1u << Talk)))
		{
			BossScenesSeen |= 1u << Talk;
			PlayerSpeed = 0.f;
			OpenScene(TBData::SceneBossFirst + Talk);   // strażnik najpierw musi się wygadać
			return;
		}
		StartRoomWave();
	}
	if (bRoomFight)
	{
		bool bAnyAlive = false;
		const float Low = RoomWave * RoomSection + 70.f;
		const float High = (RoomWave + 1) * RoomSection - 70.f;
		const auto IsFoe = [this](const FTBEnemy& Enemy) { return IsRoomFoe(Enemy); };
		for (FTBEnemy& Enemy : Enemies)
		{
			if (!IsFoe(Enemy))
			{
				continue;
			}
			bAnyAlive = true;
			if (Enemy.Height > Base + 800.f || Enemy.Height < Base - 60.f)
			{
				Enemy.Height = Base;      // nikt nie może zgubić się nad sufitem ani pod podłogą
				Enemy.VelocityY = 0.f;
				Enemy.bFalling = false;
			}
			const float X = RoomX + AngleDelta(PlayerAngle, Enemy.Angle) * WalkR;
			const float Inside = FMath::Clamp(X, Low, High);
			if (Inside != X)
			{
				Enemy.Angle = FMath::UnwindRadians(PlayerAngle + (Inside - RoomX) / WalkR);
				Enemy.Direction *= -1.f;
			}
		}
		bAnyAlive = bAnyAlive || PendingEnemies.ContainsByPredicate(IsFoe);
		if (RoomWave == RoomSections - 1)
		{
			UpdateGuard(Dt);
		}
		else if (!bAnyAlive)
		{
			bRoomFight = false;
			Sfx(TEXT("quest"));
			ShowMessage(TEXT("Brama otwarta! Biegnij dalej w prawo."));
		}
	}
}

void ATBTowerGame::LeaveRoom(bool bRescued)
{
	FTBRoom* Room = Rooms.Find(RoomFloor);
	if (!bInRoom || !Room)
	{
		return;
	}
	bInRoom = false;
	bRoomFight = false;
	RoomBossId = -1;
	PetRescueTime = 0.f;
	RoomFade = 0.7f;
	RoomPlatform = -1;
	Enemies = MoveTemp(StashedEnemies);
	StashedEnemies.Reset();
	Pickups = MoveTemp(StashedPickups);
	StashedPickups.Reset();
	Projectiles.Reset();
	Particles.Reset();
	// z powrotem na pierścieniu, przy drzwiach
	PlayerAngle = Room->DoorAngle;
	PlayerHeight = PeakHeight = RoomFloor * FloorSpacing;
	CameraHeight = PlayerHeight + 60.f;
	PlayerSpeed = 0.f;
	PlayerVelocityY = 0.f;
	bGrounded = true;
	GroundFloor = RoomFloor;
	HookState = 0;
	InvulnerableTime = 1.5f;
	Sfx(TEXT("chest"));
	if (bRescued)
	{
		Room->bDone = true;
		const int32 Bonus = RoomTreats * (4 + RoomFloor / 10);
		Gold += Bonus;
		ShowMessage(FString::Printf(TEXT("Zwierzak pobiegł do schroniska przy sklepie. Smakołyki: %d (+%d złota)."), RoomTreats, Bonus));
	}
	else
	{
		ShowMessage(TEXT("Wracasz na wieżę. Zwierzak wciąż czeka w klatce..."));
	}
}

void ATBTowerGame::AnswerRiddle(int32 Answer)
{
	if (CurrentRiddle < 0 || !Boss.bAlive || Boss.Type != TBData::Sphinx)
	{
		OpenMenu = ETBMenu::None;
		return;
	}
	const TBData::FRiddle& Riddle = TBData::Riddles[CurrentRiddle];
	OpenMenu = ETBMenu::None;
	CurrentRiddle = -1;
	RiddleCooldown = 7.5f;   // pytanie dopiero, gdy oko się zamknie
	if (Answer == Riddle.Correct)
	{
		++RiddlesSolved;
		Sfx(TEXT("parry"));
		Speak(TEXT("Tak!"));
		ShowMessage(FString::Printf(TEXT("Dobrze! \"%s\" - sfinks otwiera oko! (odpowiedzi: %d)"), Riddle.Answers[Riddle.Correct], RiddlesSolved));
		bRiddleHit = true;
		Boss.Health = FMath::Max(1.f, Boss.Health - Boss.MaxHealth * 0.04f);
		ExposeBoss(5.5f, TEXT("OKO SFINKSA OTWARTE!"));
		bRiddleHit = false;
	}
	else
	{
		// zła odpowiedź: piorun z oczu sfinksa
		Sfx(TEXT("thunder"));
		FTBParticle Bolt;
		Bolt.Angle = PlayerAngle;
		Bolt.Height = PlayerHeight + 80.f;
		Bolt.Radius = GetWalkRadius() + 14.f;
		Bolt.MaxLife = Bolt.Life = 0.35f;
		Bolt.StartSize = Bolt.EndSize = 1.f;
		Bolt.Color = FLinearColor(0.6f, 0.9f, 1.f, 1.f);
		Bolt.Type = 7;
		Particles.Add(Bolt);
		const float OldInvulnerable = InvulnerableTime;
		InvulnerableTime = 0.f;
		HurtPlayer(GetMaxHealth() * 0.22f, 0.f);
		InvulnerableTime = FMath::Max(InvulnerableTime, OldInvulnerable);
		ShowMessage(FString::Printf(TEXT("Źle! Prawidłowa odpowiedź: \"%s\". Sfinks ciska piorunem!"), Riddle.Answers[Riddle.Correct]));
	}
}
