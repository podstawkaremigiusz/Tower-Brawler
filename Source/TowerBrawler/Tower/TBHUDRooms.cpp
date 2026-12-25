// Tower Brawler – komnaty ze zwierzakami, zagadki sfinksa, pikselowe paski życia.
#include "TBHUD.h"

#include "TBData.h"
#include "TBGameMode.h"
#include "TBTowerGame.h"

#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"

namespace
{
	FLinearColor RoomRgb(uint8 R, uint8 G, uint8 B, float Alpha = 1.f)
	{
		FLinearColor Color(FColor(R, G, B));
		Color.A = Alpha;
		return Color;
	}

	FLinearColor RoomGray(float Value)
	{
		return FLinearColor(Value, Value, Value, 1.f);
	}
}

FString ATBHUD::ItemIconName(const FTBItem& Item) const
{
	const int32 Count = TBData::LookCount(Item.Slot);
	if (Count > 0)
	{
		static const TCHAR Keys[] = { TEXT('h'), TEXT('c'), TEXT('b'), TEXT('-'), TEXT('-'), TEXT('s') };
		return FString::Printf(TEXT("icon_look_%c%d"), Keys[Item.Slot], FMath::Clamp(static_cast<int32>(Item.Look), 1, Count));
	}
	return TBData::SlotIcons[Item.Slot];
}

void ATBHUD::DrawPixelBar(float X, float Y, float W, float H, float Ratio, float Ghost, const FLinearColor& Top, const FLinearColor& Bottom)
{
	const float B = FMath::Max(2.f, 3.f * Scale);
	DrawRectColor(X - B, Y - B, W + 2.f * B, H + 2.f * B, RoomRgb(10, 4, 16), RoomRgb(10, 4, 16));
	DrawRectColor(X, Y, W, H, RoomRgb(40, 30, 50), RoomRgb(26, 18, 34));
	if (Ghost > Ratio)
	{
		DrawRectColor(X, Y, W * Ghost, H, RoomRgb(255, 240, 220, 0.85f), RoomRgb(255, 200, 180, 0.85f));   // biały ślad ubytku
	}
	DrawRectColor(X, Y, W * Ratio, H, Top, Bottom);
	DrawRectColor(X, Y, W * Ratio, B, FMath::Lerp(Top, FLinearColor::White, 0.45f), FMath::Lerp(Top, FLinearColor::White, 0.45f));   // blask
	for (int32 Tick = 1; Tick < 10; ++Tick)
	{
		DrawRectColor(X + W * Tick / 10.f - Scale, Y + H - 2.f * B, 2.f * Scale, 2.f * B, RoomRgb(0, 0, 0, 0.35f), RoomRgb(0, 0, 0, 0.35f));
	}
}

namespace
{
	// barwa światła w kolejnych częściach: im bliżej klatki, tym inny nastrój
	const float RoomLight[TBData::PetCount][5][3] = {
		{ { 1.f, 1.f, 1.1f }, { 0.75f, 1.05f, 1.f }, { 1.15f, 0.85f, 1.1f }, { 1.35f, 0.75f, 0.65f }, { 1.4f, 1.1f, 0.8f } },
		{ { 1.f, 1.f, 1.f }, { 0.7f, 0.95f, 1.35f }, { 0.75f, 1.25f, 0.95f }, { 1.4f, 0.75f, 0.85f }, { 1.3f, 1.15f, 0.8f } },
		{ { 1.f, 1.f, 1.f }, { 0.8f, 0.85f, 1.25f }, { 0.75f, 1.15f, 1.1f }, { 1.3f, 0.85f, 0.9f }, { 1.4f, 1.1f, 0.85f } },
		{ { 1.f, 1.f, 1.f }, { 1.2f, 0.95f, 0.7f }, { 0.8f, 1.1f, 1.25f }, { 1.3f, 0.75f, 0.65f }, { 1.3f, 1.15f, 0.9f } } };
	const TCHAR* const RoomSigns[TBData::PetCount][4] = {
		{ TEXT("Zakaz głaskania. Zakaz!"), TEXT("Miski puste od wtorku"), TEXT("Kto piszczy, ten kapuś"), TEXT("Hycel przyjmuje bez kolejki") },
		{ TEXT("Uwaga: brak dna"), TEXT("Królik był tu. Zniknął."), TEXT("To nie magia, to dług"), TEXT("Garderoba. Pukać różdżką.") },
		{ TEXT("Do szczytu: w górę. Do lasu: tu."), TEXT("Nie lizać słupów"), TEXT("Bałwan pilnuje. Chyba."), TEXT("Czapki z was!") },
		{ TEXT("Umyj ręce i sumienie"), TEXT("Rosół głęboki: 2 metry"), TEXT("Kompot tylko dla personelu"), TEXT("Szef zawsze ma rację. I chochlę.") } };
	const TCHAR* const GuardNames[TBData::PetCount] = { TEXT("Hycel Zdzich"), TEXT("Magik bez Kapelusza"), TEXT("Kuśnierz Kornel"), TEXT("Szef Rosołek") };

	float RoomNoise(int32 Seed)
	{
		return FMath::Frac(FMath::Abs(FMath::Sin(Seed * 12.9898f + 3.7f)) * 43758.5453f);
	}
}

float ATBHUD::RoomScreenX(float X) const
{
	return Center.X + (X - Game->GetRoomX()) * Scale;
}

void ATBHUD::DrawRoomBackground()
{
	const FTBRoom* Room = Game->GetRooms().Find(Game->GetRoomFloor());
	if (!Room)
	{
		return;
	}
	const int32 Pet = Room->Pet % TBData::PetCount;
	const float X = Game->GetRoomX();
	const float Part = FMath::Clamp(X / ATBTowerGame::RoomSection, 0.f, 3.99f);
	const int32 Section = FMath::FloorToInt(Part);
	const float* From = RoomLight[Pet][Section];
	const float* To = RoomLight[Pet][Section + 1];
	const float Mix = FMath::SmoothStep(0.55f, 1.f, Part - Section);
	const FLinearColor Light(FMath::Lerp(From[0], To[0], Mix), FMath::Lerp(From[1], To[1], Mix), FMath::Lerp(From[2], To[2], Mix), 1.f);
	const FLinearColor Half = FMath::Lerp(Light, FLinearColor::White, 0.4f);
	const float FullH = 1080.f * Scale;
	// każdy plan przesuwa się z inną prędkością
	DrawTiledLayer(Art(*FString::Printf(TEXT("bg_room%d_far"), Pet)), 0.f, FullH, X * 0.12f + (Pet == 1 ? Time * 9.f : 0.f), Light);
	DrawTiledLayer(Art(*FString::Printf(TEXT("bg_room%d_mid"), Pet)), 0.f, FullH, X * 0.4f, Half);

	// żywe drobinki: kurz, konfetti, śnieg albo para
	const float Px = bLowRes ? 1.f : FMath::Max(2.f, 4.f * Scale);
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	for (int32 Index = 0; Index < (Pet == 2 ? 90 : 44); ++Index)
	{
		const float A = RoomNoise(Index);
		const float B = RoomNoise(Index + 400);
		const float Fall = Pet == 3 ? -0.06f : (Pet == 0 ? 0.015f : 0.07f);
		const float U = FMath::Frac(FMath::Frac(A - X * (0.25f + 0.4f * B) / 1920.f + 0.02f * FMath::Sin(Time + Index)) + 1.f);
		const float V = FMath::Frac(FMath::Frac(A * 7.f + Time * Fall * (0.6f + B)) + 1.f);
		const float Size = Px * (B > 0.7f ? 2.f : 1.f);
		const FLinearColor Dot = Pet == 0 ? RoomRgb(150, 160, 220, 0.4f) : (Pet == 1 ? RoomRgb(Index % 2 ? 255 : 120, Index % 3 ? 220 : 110, Index % 2 ? 110 : 255, 0.9f)
			: (Pet == 2 ? RoomRgb(255, 255, 255, 0.9f) : RoomRgb(255, 240, 220, 0.35f)));
		const float DotX = FMath::FloorToFloat(U * W / Px) * Px;
		const float DotY = FMath::FloorToFloat(V * H / Px) * Px;
		DrawRectColor(DotX, DotY, Size, Size, Dot, Dot);
	}
	DrawTiledLayer(Art(*FString::Printf(TEXT("bg_room%d_near"), Pet)), 0.f, FullH, X * 0.7f, FLinearColor::White);
	DrawTiledLayer(Art(*FString::Printf(TEXT("bg_room%d_floor"), Pet)), 840.f * Scale, 296.f * Scale, X - Canvas->ClipX * 0.5f / Scale, FLinearColor::White);
	if (Pet == 3)
	{
		// fale biegną po rosole
		for (int32 Wave = 0; Wave < 12; ++Wave)
		{
			const float U = FMath::Frac(FMath::Frac((Wave * 160.f + Time * 60.f - X) / 1920.f) + 1.f);
			const float WaveY = (886.f + (Wave % 4) * 44.f) * Scale;
			DrawRectColor(FMath::FloorToFloat(U * W / Px) * Px, WaveY, Px * 10.f, Px, RoomRgb(200, 250, 250, 0.6f), RoomRgb(200, 250, 250, 0.6f));
		}
	}
}

void ATBHUD::DrawRoomWorld()
{
	const FTBRoom* Room = Game->GetRooms().Find(Game->GetRoomFloor());
	if (!Room)
	{
		return;
	}
	const int32 Pet = Room->Pet % TBData::PetCount;
	const float WalkR = Game->GetWalkRadius();
	const float Base = Room->Floor * Game->FloorSpacing;
	const float FloorY = Project(WalkR, 0.f, Base).Y;
	const float Margin = 320.f * Scale;
	const auto Seen = [this, Margin](float X) { return X > -Margin && X < Canvas->ClipX + Margin; };

	// drzwi, którymi się tu weszło
	const float DoorX = RoomScreenX(120.f);
	if (Seen(DoorX))
	{
		DrawSprite(Art(TEXT("fx_glow")), FVector2D(DoorX, FloorY - 110.f * Scale), FVector2D(380.f, 420.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, RoomRgb(255, 220, 140, 0.4f), SE_BLEND_Additive);
		DrawSprite(Art(TEXT("door_1")), FVector2D(DoorX, FloorY), FVector2D(160.f, 224.f) * Scale, FVector2D(0.5f, 1.f));
		if (Game->GetNearbyNpc() == 14 && !Game->IsMenuOpen())
		{
			DrawTextShadowed(TEXT("[E] Wróć na wieżę"), DoorX, FloorY - 290.f * Scale, 0.85f, RoomRgb(255, 255, 200), true);
		}
	}
	// bramy między częściami: otwierają się, unosząc do góry
	for (int32 Gate = 0; Gate < ATBTowerGame::RoomSections - 1; ++Gate)
	{
		const float GateX = RoomScreenX((Gate + 1) * ATBTowerGame::RoomSection);
		if (Seen(GateX))
		{
			const bool bOpen = Game->IsRoomGateOpen(Gate);
			DrawSprite(Art(*FString::Printf(TEXT("room_gate%d"), Pet)), FVector2D(GateX, FloorY - (bOpen ? 380.f : 0.f) * Scale), FVector2D(112.f, 440.f) * Scale, FVector2D(0.5f, 1.f));
			if (bOpen)
			{
				const float Nudge = FMath::Abs(FMath::Sin(RealTime * 4.f)) * 14.f * Scale;
				DrawTextShadowed(TEXT(">>>"), GateX + Nudge, FloorY - 250.f * Scale, 1.2f, RoomRgb(150, 255, 150), true);
			}
		}
	}
	for (const FTBRoomProp& Prop : Game->GetRoomProps())
	{
		const float X = RoomScreenX(Prop.X);
		if (!Seen(X) || Prop.bTaken)
		{
			continue;
		}
		const float Y = FloorY - Prop.Height * Scale;
		if (Prop.Kind == 0)
		{
			DrawSprite(Art(*FString::Printf(TEXT("room_plat%d"), Pet)), FVector2D(X, Y - 16.f * Scale), FVector2D(192.f, 64.f) * Scale, FVector2D(0.5f, 0.f));
		}
		else if (Prop.Kind == 1)
		{
			DrawSprite(Art(*FString::Printf(TEXT("room_trap%d"), Pet)), FVector2D(X, Y + 4.f * Scale), FVector2D(192.f, 72.f) * Scale, FVector2D(0.5f, 1.f));
		}
		else if (Prop.Kind == 2)
		{
			const float Bob = FMath::Sin(Time * 3.f + Prop.X) * 8.f * Scale;
			DrawSprite(Art(TEXT("fx_glow")), FVector2D(X, Y - 36.f * Scale + Bob), FVector2D(120.f, 120.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, RoomRgb(255, 230, 140, 0.4f), SE_BLEND_Additive);
			DrawSprite(Art(*FString::Printf(TEXT("room_treat%d"), Pet)), FVector2D(X, Y + Bob), FVector2D(72.f, 72.f) * Scale, FVector2D(0.5f, 1.f));
		}
		else
		{
			DrawSprite(Art(TEXT("room_sign")), FVector2D(X, Y), FVector2D(160.f, 160.f) * Scale, FVector2D(0.5f, 1.f));
			DrawTextShadowed(RoomSigns[Pet][Prop.Text % 4], X, Y - 170.f * Scale - TextHeight(0.75f), 0.75f, RoomRgb(255, 240, 200), true);
		}
	}

	// klatka i zwierzak: po uwolnieniu biegnie prosto do ciebie
	const float Rescue = Game->GetPetRescueTime();
	const bool bFree = Rescue > 0.f;
	const float CageX = RoomScreenX(ATBTowerGame::RoomCageX);
	const float Since = bFree ? ATBTowerGame::RoomRescueTime - Rescue : 0.f;
	const float PlayerX = RoomScreenX(Game->GetRoomX());
	const float Side = PlayerX < CageX ? 1.f : -1.f;
	const float Goal = PlayerX + Side * 120.f * Scale;
	const float Walk = FMath::Clamp((Since - 0.6f) / 1.9f, 0.f, 1.f);
	if (Seen(CageX))
	{
		DrawSprite(Art(TEXT("fx_glow")), FVector2D(CageX, FloorY - 100.f * Scale), FVector2D(420.f, 380.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, RoomRgb(255, 220, 130, 0.4f), SE_BLEND_Additive);
	}
	if (!bFree)
	{
		if (Seen(CageX))
		{
			DrawSprite(Art(*FString::Printf(TEXT("%s_0"), TBData::PetArt[Pet])), FVector2D(CageX + 20.f * Scale, FloorY - 26.f * Scale), FVector2D(192.f, 144.f) * Scale, FVector2D(0.5f, 1.f));
			DrawTextShadowed(TEXT("Pomocy!"), CageX, FloorY - 262.f * Scale + FMath::Sin(Time * 6.f) * 5.f * Scale, 0.9f, RoomRgb(255, 230, 230), true);
		}
	}
	if (Seen(CageX))
	{
		DrawSprite(Art(bFree ? TEXT("room_cage_1") : TEXT("room_cage_0")), FVector2D(CageX, FloorY), FVector2D(224.f, 208.f) * Scale, FVector2D(0.5f, 1.f));
	}
	if (bFree)
	{
		const FVector2D Spot(FMath::Lerp(CageX, Goal, Walk), FloorY);
		const float Hop = Walk >= 1.f ? FMath::Abs(FMath::Sin(Time * 7.f)) * 46.f * Scale : 0.f;
		const int32 Frame = Walk >= 1.f || Walk <= 0.f ? 1 : (FMath::Fmod(Time * 9.f, 2.f) < 1.f ? 2 : 3);
		DrawSprite(Art(*FString::Printf(TEXT("%s_%d"), TBData::PetArt[Pet], Frame)), Spot - FVector2D(0.f, Hop), FVector2D(192.f, 144.f) * Scale, FVector2D(0.5f, 1.f), Side > 0.f);
		for (int32 Heart = 0; Heart < 8 && Walk >= 1.f; ++Heart)
		{
			const float Rise = FMath::Frac(Time * 0.6f + Heart / 8.f);
			DrawSprite(Art(TEXT("icon_heart")), Spot + FVector2D((Heart - 3.5f) * 34.f, -130.f - Rise * 200.f) * Scale, FVector2D(44.f, 44.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f,
				FLinearColor(1.f, 1.f, 1.f, 1.f - Rise));
		}
	}
}

void ATBHUD::DrawRoomFront()
{
	// plan pierwszy: sople, łańcuchy, kiełbasy i cienie przedmiotów mijane tuż przed kamerą
	if (const FTBRoom* Room = Game->GetRooms().Find(Game->GetRoomFloor()))
	{
		DrawTiledLayer(Art(*FString::Printf(TEXT("bg_room%d_fore"), Room->Pet % TBData::PetCount)), 0.f, 1080.f * Scale, Game->GetRoomX() * 1.5f, FLinearColor::White);
	}
}

void ATBHUD::DrawRoomFade()
{
	const float Fade = Game->GetRoomFade();
	if (Fade > 0.f)
	{
		// przejście w grubych klockach, jak w starych grach
		const float Side = 120.f * Scale;
		const float Progress = Fade / 0.7f;
		for (int32 Row = 0; Row * Side < Canvas->ClipY; ++Row)
		{
			for (int32 Col = 0; Col * Side < Canvas->ClipX; ++Col)
			{
				if (RoomNoise(Row * 57 + Col) < Progress * 1.3f)
				{
					DrawRectColor(Col * Side, Row * Side, Side + 1.f, Side + 1.f, RoomRgb(8, 4, 14), RoomRgb(8, 4, 14));
				}
			}
		}
	}
}

void ATBHUD::DrawRooms()
{
	// drzwi do komnat widoczne na wieży
	const float WalkR = Game->GetWalkRadius();
	for (const TPair<int32, FTBRoom>& Pair : Game->GetRooms())
	{
		const FTBRoom& Room = Pair.Value;
		const float Top = Room.Floor * Game->FloorSpacing;
		const float Phi = ATBTowerGame::AngleDelta(CameraAngle, Room.DoorAngle);
		const float Facing = FMath::Cos(Phi);
		if (FMath::Abs(Top - CameraHeight) > ATBTowerGame::ViewHalfHeight + 300.f || Facing <= 0.15f)
		{
			continue;
		}
		const FVector2D Feet = Project(WalkR + 4.f, Phi, Top);
		if (!Room.bDone)
		{
			DrawSprite(Art(TEXT("fx_glow")), Feet - FVector2D(0.f, 110.f * Scale), FVector2D(400.f, 440.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, RoomRgb(255, 200, 110, 0.4f * Facing), SE_BLEND_Additive);
		}
		DrawSprite(Art(Room.bDone ? TEXT("door_1") : TEXT("door_0")), Feet, FVector2D(160.f, 224.f) * Scale, FVector2D(0.5f, 1.f), false, 0.f, RoomGray(0.55f + 0.45f * Facing));
		if (Room.bDone)
		{
			DrawTextShadowed(FString::Printf(TEXT("Uratowano: %s"), TBData::PetNames[Room.Pet]), Feet.X, Feet.Y - 250.f * Scale, 0.7f, RoomRgb(150, 240, 150, Facing), true);
			continue;
		}
		const float Bob = FMath::Sin(RealTime * 3.f) * 6.f * Scale;
		DrawSprite(Art(*FString::Printf(TEXT("%s_h"), TBData::PetArt[Room.Pet])), Feet - FVector2D(0.f, 226.f * Scale + Bob), FVector2D(104.f, 104.f) * Scale, FVector2D(0.5f, 1.f), false, 0.f, RoomGray(Facing));
		if (Game->GetNearbyNpc() == 10 && !Game->IsMenuOpen())
		{
			DrawTextShadowed(FString::Printf(TEXT("[E] Wejdź i uratuj: %s"), TBData::PetNames[Room.Pet]), Feet.X, Feet.Y - 345.f * Scale - TextHeight(0.85f), 0.85f, RoomRgb(255, 255, 200), true);
		}
		else
		{
			DrawTextShadowed(TEXT("POMOCY!"), Feet.X, Feet.Y - 345.f * Scale - TextHeight(0.9f), 0.9f, RoomRgb(255, 210, 120, Facing), true);
		}
	}
}

void ATBHUD::DrawRoomBanner()
{
	const FTBRoom* Room = Game->IsInRoom() ? Game->GetRooms().Find(Game->GetRoomFloor()) : nullptr;
	if (!Room)
	{
		return;
	}
	const float W = Canvas->ClipX;
	const int32 Pet = Room->Pet % TBData::PetCount;
	if (Game->GetPetRescueTime() > 0.f)
	{
		DrawPixelText3D(TEXT("URATOWANO!"), W * 0.5f, 170.f * Scale, 3.2f * Scale, RoomRgb(255, 250, 180), RoomRgb(255, 170, 60), RoomRgb(120, 60, 20), 6);
		DrawTextShadowed(FString::Printf(TEXT("%s jest wolny!  +1 sympatii, doświadczenie i złoto"), TBData::PetNames[Pet]), W * 0.5f, 170.f * Scale + TextHeight(3.2f) * 0.95f, 1.1f,
			RoomRgb(255, 230, 230), true);
		return;
	}
	const float BarW = 760.f * Scale;
	const float BarX = (W - BarW) * 0.5f;
	const float BarY = 150.f * Scale;
	for (const FTBEnemy& Enemy : Game->GetEnemies())
	{
		if (Enemy.Id == Game->GetRoomBossId() && !Enemy.bDead)
		{
			DrawTextShadowed(GuardNames[Pet], W * 0.5f, BarY - TextHeight(1.2f) - 8.f * Scale, 1.2f, RoomRgb(255, 200, 120), true);
			DrawPixelBar(BarX, BarY, BarW, 30.f * Scale, FMath::Clamp(Enemy.Health / FMath::Max(1.f, Enemy.MaxHealth), 0.f, 1.f), 0.f, RoomRgb(255, 90, 70), RoomRgb(170, 30, 40));
			return;
		}
	}
	// droga do klatki: pasek z bramami i główką zwierzaka na końcu
	const float Progress = FMath::Clamp(Game->GetRoomX() / ATBTowerGame::RoomCageX, 0.f, 1.f);
	DrawPixelBar(BarX, BarY, BarW, 18.f * Scale, Progress, 0.f, RoomRgb(150, 230, 120), RoomRgb(70, 160, 80));
	for (int32 Gate = 0; Gate < ATBTowerGame::RoomSections - 1; ++Gate)
	{
		const float GateX = BarX + BarW * (Gate + 1) * ATBTowerGame::RoomSection / ATBTowerGame::RoomCageX;
		const FLinearColor GateColor = Game->IsRoomGateOpen(Gate) ? RoomRgb(150, 255, 150) : RoomRgb(255, 110, 90);
		DrawRectColor(GateX - 4.f * Scale, BarY - 10.f * Scale, 8.f * Scale, 38.f * Scale, GateColor, GateColor);
	}
	DrawSprite(Art(*FString::Printf(TEXT("%s_h"), TBData::PetArt[Pet])), FVector2D(BarX + BarW + 60.f * Scale, BarY + 10.f * Scale), FVector2D(104.f, 104.f) * Scale, FVector2D(0.5f, 0.5f));
	int32 Foes = 0;
	int32 FoesLeft = 0;
	int32 FoesRight = 0;
	for (const FTBEnemy& Enemy : Game->GetEnemies())
	{
		if (Game->IsRoomFoe(Enemy))
		{
			++Foes;
			const float FoeX = Center.X + ATBTowerGame::AngleDelta(Game->GetPlayerAngle(), Enemy.Angle) * Game->GetWalkRadius() * Scale;
			FoesLeft += FoeX < 0.f ? 1 : 0;
			FoesRight += FoeX > W ? 1 : 0;
		}
	}
	// strzałki na brzegach ekranu pokazują, gdzie schowali się wrogowie
	const float Nudge = FMath::Abs(FMath::Sin(RealTime * 5.f)) * 16.f * Scale;
	if (Game->IsRoomFight() && FoesLeft > 0)
	{
		DrawTextShadowed(FString::Printf(TEXT("<<< %d"), FoesLeft), 130.f * Scale - Nudge, Canvas->ClipY * 0.55f, 1.6f, RoomRgb(255, 120, 90), true);
	}
	if (Game->IsRoomFight() && FoesRight > 0)
	{
		DrawTextShadowed(FString::Printf(TEXT("%d >>>"), FoesRight), W - 130.f * Scale + Nudge, Canvas->ClipY * 0.55f, 1.6f, RoomRgb(255, 120, 90), true);
	}
	const FString Task = Game->IsRoomFight() ? FString::Printf(TEXT("Pokonaj wrogów: %d"), Foes) : FString(TEXT("Biegnij w prawo!"));
	DrawTextShadowed(FString::Printf(TEXT("%s    Smakołyki: %d"), *Task, Game->GetRoomTreats()), W * 0.5f, BarY + 34.f * Scale, 0.9f, RoomRgb(235, 225, 255), true);
}

void ATBHUD::DrawRiddleMenu()
{
	const int32 RiddleIndex = Game->GetCurrentRiddle();
	if (RiddleIndex < 0)
	{
		return;
	}
	const TBData::FRiddle& Riddle = TBData::Riddles[RiddleIndex];
	float PX, PY, PW, PH;
	DrawMenuPanel(TEXT("ZAGADKA SFINKSA"), PX, PY, PW, PH, 1500.f, 860.f);
	const FVector2D Portrait(PX + 250.f * Scale, PY + PH - 110.f * Scale);
	DrawSprite(Art(TEXT("fx_glow")), Portrait - FVector2D(0.f, 180.f * Scale), FVector2D(560.f, 460.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, RoomRgb(255, 200, 90, 0.35f),
		SE_BLEND_Additive);
	DrawSprite(Art(FMath::Fmod(RealTime, 1.6f) < 0.8f ? TEXT("sphinx_0") : TEXT("sphinx_1")), Portrait, FVector2D(420.f, 350.f) * Scale, FVector2D(0.5f, 1.f), true);
	DrawTextShadowed(FString::Printf(TEXT("Rozwiązane: %d / 3"), Game->GetRiddlesSolved()), Portrait.X, PY + 110.f * Scale, 1.f, RoomRgb(255, 215, 90), true);

	const float RX = PX + 520.f * Scale;
	const float RW = PX + PW - 50.f * Scale - RX;
	float Y = PY + 110.f * Scale;
	DrawTextShadowed(TEXT("\"Odpowiedz poprawnie, śmiertelniku, a zejdę ci z drogi...\""), RX + RW * 0.5f, Y, 0.75f, RoomRgb(220, 200, 160), true);
	Y += TextHeight(0.75f) + 20.f * Scale;
	Y += DrawWrapped(Riddle.Question, RX + RW * 0.5f, Y, RW - 20.f * Scale, 1.15f, RoomRgb(255, 250, 235)) + 30.f * Scale;
	const float BH = (54.f + 12.f * TextMul) * Scale;
	const float BW = (RW - 20.f * Scale) * 0.5f;
	for (int32 Answer = 0; Answer < 4; ++Answer)
	{
		MenuButton(Riddle.Answers[Answer], RX + (Answer % 2) * (BW + 20.f * Scale), Y + (Answer / 2) * (BH + 18.f * Scale), BW, BH, ETBUiAction::RiddleAnswer, Answer, RoomRgb(150, 110, 50));
	}
	Y += 2.f * (BH + 18.f * Scale) + 10.f * Scale;
	DrawTextShadowed(TEXT("Zła odpowiedź = piorun (22% życia). Trzy dobre = sfinks pokonany."), RX + RW * 0.5f, Y, 0.7f, RoomRgb(255, 160, 140), true);
}
