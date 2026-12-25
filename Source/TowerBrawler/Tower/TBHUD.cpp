// Tower Brawler – renderer 2.5D: rysuje niebo, obracającą się wieżę, platformy,
// postać, wrogów, efekty, sklep, drzewko umiejętności i interfejs.
// Grafiki to pliki PNG z folderu GameArt projektu.
#include "TBHUD.h"

#include "TBData.h"
#include "TBGameMode.h"
#include "TBTowerGame.h"

#include "CanvasItem.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "TBAudio.h"

namespace
{
	// Kolory zapisane jak w programie graficznym (sRGB).
	FLinearColor Srgb(uint8 R, uint8 G, uint8 B, float Alpha = 1.f)
	{
		FLinearColor Color(FColor(R, G, B));
		Color.A = Alpha;
		return Color;
	}

	FLinearColor Gray(float Value, float Alpha = 1.f)
	{
		return FLinearColor(Value, Value, Value, Alpha);
	}


	// Przesunięcie tła na pełny obrót wieży musi być wielokrotnością szerokości tekstury,
	// inaczej przy przejściu przez 360° tło by "skakało".
	float SeamlessParallax(float TextureWidth, int32 Repeats)
	{
		return TextureWidth * Repeats / (2.f * PI);
	}
}

// ------------------------------------------------------------------ grafiki

void ATBHUD::BeginPlay()
{
	Super::BeginPlay();
	LoadArt();
	// cała gra to rysunki 2D: scena 3D pod spodem jest pusta, więc wyłączamy jej światła, cienie i wygładzanie
	if (UGameViewportClient* View = GetWorld()->GetGameViewport())
	{
		View->EngineShowFlags.SetPostProcessing(false);
		View->EngineShowFlags.SetAntiAliasing(false);
		View->EngineShowFlags.SetTemporalAA(false);
		View->EngineShowFlags.SetLighting(false);
		View->EngineShowFlags.SetDynamicShadows(false);
		View->EngineShowFlags.SetAtmosphere(false);
		View->EngineShowFlags.SetFog(false);
		View->EngineShowFlags.SetBloom(false);
		View->EngineShowFlags.SetMotionBlur(false);
		View->EngineShowFlags.SetAmbientOcclusion(false);
	}
}

// ------------------------------------------------------------------ podstawy rysowania

FVector2D ATBHUD::Project(float Radius, float Phi, float Height) const
{
	// Rzut walca: x po sinusie kąta, wysokość w pionie, a lekkie spojrzenie z góry
	// przesuwa w dół punkty bliższe widzowi (cos > 0).
	const float Tilt = Game.IsValid() ? Game->ViewTilt : 0.2f;
	const bool bShake = !Mode.IsValid() || Mode->GetSettings().bScreenShake;
	const FVector2D Shake = (Game.IsValid() && bShake) ? Game->GetShakeOffset() : FVector2D::ZeroVector;
	if (Game.IsValid() && Game->IsInRoom())
	{
		// komnata za drzwiami to płaski świat, bez zakrzywienia wieży
		return FVector2D(Center.X + (Radius * Phi + Shake.X) * Scale, Center.Y + ((CameraHeight - Height) + Radius * Tilt + Shake.Y) * Scale);
	}
	return FVector2D(
		Center.X + (Radius * FMath::Sin(Phi) + Shake.X) * Scale,
		Center.Y + ((CameraHeight - Height) + Radius * FMath::Cos(Phi) * Tilt + Shake.Y) * Scale);
}

void ATBHUD::AddQuad(TArray<FCanvasUVTri>& Tris,
	const FVector2D& P0, const FVector2D& P1, const FVector2D& P2, const FVector2D& P3,
	const FVector2D& UV0, const FVector2D& UV1, const FVector2D& UV2, const FVector2D& UV3,
	const FLinearColor& C0, const FLinearColor& C1, const FLinearColor& C2, const FLinearColor& C3)
{
	FCanvasUVTri A;
	A.V0_Pos = P0; A.V0_UV = UV0; A.V0_Color = C0;
	A.V1_Pos = P1; A.V1_UV = UV1; A.V1_Color = C1;
	A.V2_Pos = P2; A.V2_UV = UV2; A.V2_Color = C2;
	FCanvasUVTri B;
	B.V0_Pos = P0; B.V0_UV = UV0; B.V0_Color = C0;
	B.V1_Pos = P2; B.V1_UV = UV2; B.V1_Color = C2;
	B.V2_Pos = P3; B.V2_UV = UV3; B.V2_Color = C3;
	Tris.Add(A);
	Tris.Add(B);
}

void ATBHUD::DrawSprite(FTBArt* Texture, const FVector2D& Position, const FVector2D& Size, const FVector2D& Pivot,
	bool bFlipX, float RotationDegrees, const FLinearColor& Color, ESimpleElementBlendMode Blend)
{
	if (!Texture)
	{
		return;
	}
	// Pivot: (0.5, 1) = środek dołu obrazka trafia w Position.
	FVector2D Drawn = Size;
	FVector2D Anchor = Position;
	if (bLowRes && FMath::Abs(RotationDegrees) < 0.5f)
	{
		// jeden piksel rysunku = jeden piksel ekranu 480x270 (grafiki są zapisane w powiększeniu 4x)
		const FVector2D Cells(FMath::Max(1, Texture->GetSizeX() / 4), FMath::Max(1, Texture->GetSizeY() / 4));
		Drawn.X = FMath::Abs(Size.X / Cells.X - 1.0) < 0.075 ? Cells.X : FMath::Max(1.0, FMath::RoundToDouble(Size.X));
		Drawn.Y = FMath::Abs(Size.Y / Cells.Y - 1.0) < 0.075 ? Cells.Y : FMath::Max(1.0, FMath::RoundToDouble(Size.Y));
		Anchor.X = FMath::FloorToDouble(Position.X - Pivot.X * Drawn.X + 0.5) + Pivot.X * Drawn.X;
		Anchor.Y = FMath::FloorToDouble(Position.Y - Pivot.Y * Drawn.Y + 0.5) + Pivot.Y * Drawn.Y;
	}
	const FVector2D Local[4] = {
		FVector2D(-Pivot.X * Drawn.X, -Pivot.Y * Drawn.Y),
		FVector2D((1.f - Pivot.X) * Drawn.X, -Pivot.Y * Drawn.Y),
		FVector2D((1.f - Pivot.X) * Drawn.X, (1.f - Pivot.Y) * Drawn.Y),
		FVector2D(-Pivot.X * Drawn.X, (1.f - Pivot.Y) * Drawn.Y),
	};
	const float Rad = FMath::DegreesToRadians(RotationDegrees);
	const float C = FMath::Cos(Rad);
	const float S = FMath::Sin(Rad);
	FVector2D P[4];
	for (int32 Index = 0; Index < 4; ++Index)
	{
		P[Index] = Anchor + FVector2D(Local[Index].X * C - Local[Index].Y * S, Local[Index].X * S + Local[Index].Y * C);
	}
	const float U0 = bFlipX ? 1.f : 0.f;
	const float U1 = bFlipX ? 0.f : 1.f;

	TArray<FCanvasUVTri> Tris;
	AddQuad(Tris, P[0], P[1], P[2], P[3],
		FVector2D(U0, 0.f), FVector2D(U1, 0.f), FVector2D(U1, 1.f), FVector2D(U0, 1.f),
		Color, Color, Color, Color);
	DrawTris(Texture, Tris, Blend);
}

void ATBHUD::DrawRectColor(float X, float Y, float W, float H, const FLinearColor& Top, const FLinearColor& Bottom)
{
	TArray<FCanvasUVTri> Tris;
	if (bLowRes)
	{
		if (W <= 0.f || H <= 0.f)
		{
			return;
		}
		// równo do pikseli, najcieńsza kreska ma cały piksel, a gradient zamienia się w pasy
		const float X0 = FMath::FloorToFloat(X + 0.5f);
		const float Y0 = FMath::FloorToFloat(Y + 0.5f);
		const float X1 = FMath::Max(X0 + 1.f, FMath::FloorToFloat(X + W + 0.5f));
		const float Y1 = FMath::Max(Y0 + 1.f, FMath::FloorToFloat(Y + H + 0.5f));
		const int32 Bands = Top.Equals(Bottom, 0.002f) || Y1 - Y0 < 6.f ? 1 : FMath::Clamp(FMath::RoundToInt((Y1 - Y0) / 6.f), 2, 20);
		for (int32 Band = 0; Band < Bands; ++Band)
		{
			const FLinearColor Flat = FMath::Lerp(Top, Bottom, Bands > 1 ? static_cast<float>(Band) / (Bands - 1) : 0.5f);
			const float A = Y0 + FMath::RoundToFloat((Y1 - Y0) * Band / Bands);
			const float Z = Y0 + FMath::RoundToFloat((Y1 - Y0) * (Band + 1) / Bands);
			AddQuad(Tris, FVector2D(X0, A), FVector2D(X1, A), FVector2D(X1, Z), FVector2D(X0, Z), FVector2D(0, 0), FVector2D(1, 0), FVector2D(1, 1), FVector2D(0, 1), Flat, Flat, Flat, Flat);
		}
		DrawTris(Art(TEXT("white")), Tris);
		return;
	}
	AddQuad(Tris, FVector2D(X, Y), FVector2D(X + W, Y), FVector2D(X + W, Y + H), FVector2D(X, Y + H),
		FVector2D(0, 0), FVector2D(1, 0), FVector2D(1, 1), FVector2D(0, 1), Top, Top, Bottom, Bottom);
	DrawTris(Art(TEXT("white")), Tris);
}

void ATBHUD::DrawTiledLayer(FTBArt* Texture, float Top, float Height, float OffsetPixels, const FLinearColor& Color)
{
	// Pas na całą szerokość ekranu, powtarzany w poziomie (tekstura ma zawijanie).
	if (!Texture || Top > Canvas->ClipY || Top + Height < 0.f)
	{
		return;
	}
	if (bLowRes)
	{
		// pas przesuwa się całymi pikselami
		Top = FMath::FloorToFloat(Top + 0.5f);
		Height = FMath::Max(1.f, FMath::RoundToFloat(Height));
		OffsetPixels = FMath::RoundToFloat(OffsetPixels / 4.f) * 4.f;
	}
	const float TexWidth = Texture->GetSizeX() * Scale;
	const float U0 = OffsetPixels / Texture->GetSizeX();
	const float U1 = U0 + Canvas->ClipX / TexWidth;
	TArray<FCanvasUVTri> Tris;
	AddQuad(Tris, FVector2D(0, Top), FVector2D(Canvas->ClipX, Top), FVector2D(Canvas->ClipX, Top + Height), FVector2D(0, Top + Height),
		FVector2D(U0, 0.f), FVector2D(U1, 0.f), FVector2D(U1, 1.f), FVector2D(U0, 1.f), Color, Color, Color, Color);
	DrawTris(Texture, Tris);
}

void ATBHUD::DrawTextShadowed(const FString& Text, float X, float Y, float TextScale, const FLinearColor& Color, bool bCenter)
{
	float FinalScale = TextScale * Scale * TextMul;
	float DrawX = X;
	if (bCenter)
	{
		float Width = 0.f;
		float Height = 0.f;
		MeasureText(Text, Width, Height, FinalScale);
		const float Room = Canvas->ClipX * 0.94f;
		if (Width > Room)
		{
			// za długi napis zmniejszamy, zamiast ucinać go na krawędzi ekranu
			FinalScale *= Room / Width;
			MeasureText(Text, Width, Height, FinalScale);
		}
		DrawX = X - Width * 0.5f;
	}
	DrawPixelText(Text, DrawX, Y, FinalScale, Color, true);
}

void ATBHUD::DrawFrame(float X, float Y, float W, float H, float Thickness, const FLinearColor& Color)
{
	DrawRectColor(X, Y, W, Thickness, Color, Color);
	DrawRectColor(X, Y + H - Thickness, W, Thickness, Color, Color);
	DrawRectColor(X, Y, Thickness, H, Color, Color);
	DrawRectColor(X + W - Thickness, Y, Thickness, H, Color, Color);
}

float ATBHUD::DrawWrapped(const FString& Text, float CenterX, float Y, float MaxWidth, float TextScale, const FLinearColor& Color)
{
	// Prosty podział na linie po słowach; zwraca wysokość tekstu.
	TArray<FString> Words;
	Text.ParseIntoArray(Words, TEXT(" "));
	FString Line;
	float LineY = Y;
	float Width = 0.f;
	float Height = 0.f;
	const float LineStep = TextHeight(TextScale);
	for (int32 Index = 0; Index < Words.Num(); ++Index)
	{
		const FString Candidate = Line.IsEmpty() ? Words[Index] : Line + TEXT(" ") + Words[Index];
		MeasureText(Candidate, Width, Height, TextScale * Scale * TextMul);
		if (Width > MaxWidth && !Line.IsEmpty())
		{
			DrawTextShadowed(Line, CenterX, LineY, TextScale, Color, true);
			LineY += LineStep;
			Line = Words[Index];
		}
		else
		{
			Line = Candidate;
		}
	}
	if (!Line.IsEmpty())
	{
		DrawTextShadowed(Line, CenterX, LineY, TextScale, Color, true);
		LineY += LineStep;
	}
	return LineY - Y;
}

bool ATBHUD::IsMouseOver(float X, float Y, float W, float H) const
{
	return Mouse.X >= X && Mouse.X <= X + W && Mouse.Y >= Y && Mouse.Y <= Y + H;
}

// ------------------------------------------------------------------ klatka

void ATBHUD::DrawHUD()
{
	Super::DrawHUD();
	const double DrawStart = FPlatformTime::Seconds();
	DrawCalls = 0;

	if (!Canvas)
	{
		return;
	}
	if (!Mode.IsValid())
	{
		Mode = GetWorld()->GetAuthGameMode<ATBGameMode>();
	}
	if (!Game.IsValid() && Mode.IsValid())
	{
		Game = Mode->GetTowerGame();
	}
	if (!Game.IsValid() || !Mode.IsValid())
	{
		return;
	}

	Scale = Canvas->ClipY / 1080.f;
	Center = FVector2D(Canvas->ClipX * 0.5f, Canvas->ClipY * 0.5f);
	CameraAngle = Game->GetCameraAngle();
	CameraHeight = Game->GetCameraHeight();
	Time = Game->GetGameTime();
	RealTime = GetWorld()->GetRealTimeSeconds();
	TextMul = Mode->GetSettings().TextScale;
	const bool bTitle = Game->GetOpenMenu() == ETBMenu::Title;
	if (bTitle)
	{
		CameraAngle += RealTime * 0.12f;   // w menu głównym wieża powoli się obraca
		CameraHeight += 160.f;
	}
	if (Game->GetOpenMenu() != LastMenu)
	{
		LastMenu = Game->GetOpenMenu();
		MenuOpenedAt = RealTime;
		SelectedBag = -1;
		SelectedSlot = -1;
	}
	Buttons.Reset();
	Tooltip.Reset();

	if (Game->IsInRoom())
	{
		// kamera w komnacie stoi na stałej wysokości; celownik musi liczyć od tej samej kamery co obraz
		CameraHeight = Game->GetRoomFloor() * Game->FloorSpacing + 312.f - Game->GetWalkRadius() * Game->ViewTilt;
	}
	UpdateAimAndCursor();

	UpdateZoneColors();
	if (bTitle && DrawBoot())
	{
		DrawCrt();
		FlushTris();
		return;
	}
	const bool bRetroPass = Mode->GetSettings().bRetroPixels && BeginRetro();
	const bool bRoom = Game->IsInRoom();
	if (bRoom)
	{
		// wieży w ogóle nie widać
		DrawRoomBackground();
		DrawRoomWorld();
		DrawPickups();
	}
	else
	{
		DrawBackground();
		DrawZoneAmbient();
		DrawLedges(true);   // tylne półki wystające zza wieży
		DrawTower();
		DrawGround();
		DrawShade();
		DrawDecorations();
		DrawLedges(false);  // przednie półki
		DrawTraps();
		DrawCheckpointLabels();
		DrawRooms();
		DrawChests();
		DrawPickups();
		DrawNoteDrops();
		DrawNpcs();
		DrawFunWorld();
		DrawStoryWorld();
		DrawWanderer();
	}
	DrawArena();
	DrawZones();
	DrawBossEffects();
	DrawBoss();
	DrawEnemies();
	DrawParticles(false);  // kurz i cienie uniku za postacią
	if (!bTitle)
	{
		DrawCompanions();
		DrawPlayer();
		DrawHook();
	}
	DrawProjectiles();
	DrawDrain();
	DrawParticles(true);   // gwiazdki, monety, cięcia
	if (bRoom)
	{
		DrawRoomFront();
	}
	else
	{
		DrawAir();
		DrawMist();
	}
	DrawFloatTexts();
	DrawAim();
	DrawVignette();
	DrawMobSpeech();
	if (bRetroPass)
	{
		EndRetro();
	}
	DrawRoomFade();
	DrawRoomBanner();
	const bool bFullScreen = Game->GetOpenMenu() == ETBMenu::Qte || Game->GetOpenMenu() == ETBMenu::Scene || Game->GetOpenMenu() == ETBMenu::Victory;
	if (!bTitle && !bFullScreen)
	{
		DrawFunBanners();
		DrawStoryBanners();
		DrawBuffColumn();
	}
	DrawInterface();
	DrawTooltip();
	DrawCatCloseup();   // durne zbliżenie na kota przykrywa wszystko
	DrawCrt();
	DrawPerf(FPlatformTime::Seconds() - DrawStart);
	FlushTris();

	// cichy dźwięk przy najechaniu na przycisk
	int32 HoverAction = -1;
	int32 HoverIndex = -1;
	for (const FTBUIButton& Button : Buttons)
	{
		if (Mouse.X >= Button.Min.X && Mouse.X <= Button.Max.X && Mouse.Y >= Button.Min.Y && Mouse.Y <= Button.Max.Y)
		{
			HoverAction = Button.Action;
			HoverIndex = Button.Index;
		}
	}
	if ((HoverAction != LastHoverAction || HoverIndex != LastHoverIndex) && HoverAction >= 0)
	{
		PlayUiSound(TEXT("ui_hover"));
	}
	LastHoverAction = HoverAction;
	LastHoverIndex = HoverIndex;
}

UTextureRenderTarget2D* ATBHUD::MakeRetroTarget(int32 Width, ETextureRenderTargetFormat Format, float Gamma)
{
	UTextureRenderTarget2D* Target = NewObject<UTextureRenderTarget2D>(this);
	Target->RenderTargetFormat = Format;
	Target->ClearColor = FLinearColor::Black;
	Target->TargetGamma = Gamma;
	Target->Filter = TF_Nearest;
	Target->bAutoGenerateMips = false;
	Target->InitAutoFormat(Width, 270);
	Target->UpdateResourceImmediate(true);
	return Target;
}

void ATBHUD::DrawBlit(UTextureRenderTarget2D* Source, float Width, float Height)
{
	const FTexture* Resource = Source ? Source->GetResource() : nullptr;
	FlushTris();
	if (Canvas && Resource)
	{
		++DrawCalls;
		FCanvasTileItem Tile(FVector2D(0.f, 0.f), Resource, FVector2D(Width, Height), FLinearColor::White);
		Tile.BlendMode = SE_BLEND_Opaque;
		Canvas->DrawItem(Tile);
	}
}

bool ATBHUD::BeginRetro()
{
	if (!Canvas || Canvas->ClipY < 300.f)
	{
		return false;   // okno i tak jest już mniejsze niż retro ekran
	}
	const int32 Width = FMath::Clamp(FMath::RoundToInt(270.f * Canvas->ClipX / Canvas->ClipY), 160, 1200);
	if (!RetroTarget || !RetroLinear || RetroTarget->SizeX != Width)
	{
		// pierwszy obraz trzyma kolory tak jak ekran (gamma 2,2), dzięki temu poświaty mieszają się jak dotąd;
		// drugi zamienia je z powrotem na liniowe, bo końcowe rysowanie samo dokłada gammę
		RetroTarget = MakeRetroTarget(Width, RTF_RGBA8, 2.2f);
		RetroLinear = MakeRetroTarget(Width, RTF_RGBA16f, 1.f / 2.2f);
	}
	UCanvas* Small = nullptr;
	FVector2D SmallSize = FVector2D::ZeroVector;
	UKismetRenderingLibrary::ClearRenderTarget2D(this, RetroTarget, FLinearColor::Black);
	UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this, RetroTarget, Small, SmallSize, RetroContext);
	if (!Small)
	{
		return false;
	}
	FlushTris();
	FullCanvas = Canvas;
	FullMouse = Mouse;
	RetroUp = Canvas->ClipY / 270.f;
	RetroText.Reset();
	Canvas = Small;
	Canvas->ClipX = static_cast<float>(Width);
	Canvas->ClipY = 270.f;
	Mouse = Mouse / RetroUp;
	Scale = 0.25f;
	Center = FVector2D(Width * 0.5f, 135.f);
	bLowRes = true;
	return true;
}

void ATBHUD::EndRetro()
{
	FlushTris();
	bLowRes = false;
	UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this, RetroContext);

	UCanvas* Small = nullptr;
	FVector2D SmallSize = FVector2D::ZeroVector;
	FDrawToRenderTargetContext LinearContext;
	UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this, RetroLinear, Small, SmallSize, LinearContext);
	if (Small)
	{
		Canvas = Small;
		DrawBlit(RetroTarget, static_cast<float>(RetroTarget->SizeX), 270.f);
	}
	UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this, LinearContext);

	Canvas = FullCanvas;
	FullCanvas = nullptr;
	Mouse = FullMouse;
	Scale = Canvas->ClipY / 1080.f;
	Center = FVector2D(Canvas->ClipX * 0.5f, Canvas->ClipY * 0.5f);
	DrawBlit(RetroLinear, Canvas->ClipX, Canvas->ClipY);
	DrawTris(&RetroTextArt, RetroText);   // ostre napisy na wierzchu
	RetroText.Reset();
}

void ATBHUD::PlayUiSound(const TCHAR* Name) const
{
	if (UTBAudio* Audio = UTBAudio::Get(this))
	{
		Audio->Play(FName(Name), 1.f, 0.02f);
	}
}

void ATBHUD::UpdateAimAndCursor()
{
	APlayerController* PC = GetOwningPlayerController();
	if (!PC)
	{
		return;
	}
	float MouseX = 0.f;
	float MouseY = 0.f;
	if (PC->GetMousePosition(MouseX, MouseY))
	{
		Mouse = FVector2D(MouseX, MouseY);
	}
	PC->CurrentMouseCursor = Game->IsMenuOpen() ? EMouseCursor::Default : EMouseCursor::Crosshairs;

	if (!Game->IsMenuOpen())
	{
		// Kierunek ataku: od piersi postaci do kursora (oś Y w górę).
		const float Phi = ATBTowerGame::AngleDelta(CameraAngle, Game->GetPlayerAngle());
		const FVector2D Chest = Project(Game->GetWalkRadius(), Phi, Game->GetPlayerHeight() + 82.f);
		Game->SetAimDirection(FVector2D(Mouse.X - Chest.X, -(Mouse.Y - Chest.Y)), 1.f / FMath::Max(0.01f, Scale));
	}
}

void ATBHUD::DrawBackground()
{
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;

	// Niebo ciemnieje, im wyżej jesteśmy.
	const float Altitude = FMath::Clamp(CameraHeight / (Game->FloorSpacing * 250.f), 0.f, 1.f);
	// kolory nieba płynnie przechodzą między strefami wieży
	DrawRectColor(0.f, 0.f, W, H, SkyTopNow, SkyBottomNow);

	// Gwiazdy: jedna płachta z zawijaniem w obu osiach.
	if (FTBArt* Stars = Art(TEXT("bg_stars")))
	{
		const float TexW = Stars->GetSizeX();
		const float OffsetU = CameraAngle * SeamlessParallax(TexW, 1) / TexW;
		const float OffsetV = -CameraHeight * 0.03f / TexW;
		const float U1 = OffsetU + W / (TexW * Scale);
		const float V1 = OffsetV + H / (TexW * Scale);
		TArray<FCanvasUVTri> Tris;
		const FLinearColor Twinkle = Gray(1.f, 0.75f + 0.25f * Altitude);
		AddQuad(Tris, FVector2D(0, 0), FVector2D(W, 0), FVector2D(W, H), FVector2D(0, H),
			FVector2D(OffsetU, OffsetV), FVector2D(U1, OffsetV), FVector2D(U1, V1), FVector2D(OffsetU, V1),
			Twinkle, Twinkle, Twinkle, Twinkle);
		DrawTris(Stars, Tris);
	}

	// Księżyc z poświatą.
	const FVector2D MoonPos(W * 0.8f, H * 0.17f);
	DrawSprite(Art(TEXT("fx_glow")), MoonPos, FVector2D(520.f, 520.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f,
		Srgb(255, 230, 180, 0.35f), SE_BLEND_Additive);
	DrawSprite(Art(TEXT("bg_moon")), MoonPos, FVector2D(190.f, 190.f) * Scale, FVector2D(0.5f, 0.5f));

	// Warstwy paralaksy: im bliżej, tym szybciej przesuwają się przy obrocie wieży
	// i tym szybciej chowają się w dół, gdy się wspinamy.
	if (FTBArt* Far = Art(TEXT("bg_mountains_far")))
	{
		const float Top = (560.f + CameraHeight * 0.08f) * Scale;
		DrawTiledLayer(Far, Top, Far->GetSizeY() * Scale, CameraAngle * SeamlessParallax(Far->GetSizeX(), 1), Gray(1.f));
	}
	if (FTBArt* Clouds = Art(TEXT("bg_clouds")))
	{
		const float Top = (330.f + CameraHeight * 0.12f) * Scale;
		const float Offset = CameraAngle * SeamlessParallax(Clouds->GetSizeX(), 2) + Time * 14.f;
		DrawTiledLayer(Clouds, Top, Clouds->GetSizeY() * Scale, Offset, Gray(1.f, 0.55f));
	}
	if (FTBArt* Hills = Art(TEXT("bg_hills_near")))
	{
		const float Top = (740.f + CameraHeight * 0.2f) * Scale;
		DrawTiledLayer(Hills, Top, Hills->GetSizeY() * Scale, CameraAngle * SeamlessParallax(Hills->GetSizeX(), 3), Gray(1.f));
		// pod wzgórzami ciemna dolina aż do dołu ekranu
		const float Bottom = Top + Hills->GetSizeY() * Scale - 2.f;
		if (Bottom < H)
		{
			DrawRectColor(0.f, Bottom, W, H - Bottom + 2.f, Srgb(34, 30, 62), Srgb(20, 18, 40));
		}
	}
}

// ------------------------------------------------------------------ wieża

void ATBHUD::DrawTower()
{
	FTBArt* Bricks = Art(TEXT("tower_bricks"));
	if (!Bricks)
	{
		return;
	}

	const float R = Game->TowerRadius;
	const float Top = CameraHeight + ATBTowerGame::ViewHalfHeight + 260.f;
	const float Bottom = FMath::Max(-600.f, CameraHeight - ATBTowerGame::ViewHalfHeight - 300.f);
	const int32 Strips = 96;
	const float Repeats = FMath::RoundToFloat(2.f * PI * R / 420.f);   // cegły dookoła wieży (większe cegły)
	const float TexelsPerPixel = Repeats * 512.f / (2.f * PI * R);
	// Cieniowanie walca: jasny środek, ciemne boki, lekki blask księżyca z prawej.
	const bool bBands = bLowRes;
	auto Shade = [bBands](float Phi)
	{
		const float Facing = FMath::Pow(FMath::Max(0.f, FMath::Cos(Phi)), 0.65f);
		float Light = (0.2f + 0.8f * Facing) * (1.f + 0.12f * FMath::Sin(Phi));
		if (bBands)
		{
			Light = FMath::RoundToFloat(Light * 9.f) / 9.f;   // kilka równych odcieni zamiast gładkiego przejścia
		}
		return FLinearColor(Light * 0.97f, Light * 0.95f, Light * 1.05f, 1.f);
	};
	// każda strefa wieży ma swoje cegły: rysujemy widoczne pasy po kolei
	const float BandHeight = TBData::FloorsPerZone * Game->FloorSpacing;
	const int32 FirstBand = FMath::Max(0, FMath::FloorToInt(Bottom / BandHeight));
	const int32 LastBand = FMath::Max(0, FMath::FloorToInt(Top / BandHeight));
	for (int32 Band = FirstBand; Band <= LastBand; ++Band)
	{
		const int32 Zone = TBData::ZoneOf(Band * TBData::FloorsPerZone);
		FTBArt* ZoneBricks = Zone > 0 ? Art(*ZoneArt(TEXT("tower_z"), Zone, TEXT(""))) : nullptr;
		const float BandTop = FMath::Min(Top, (Band + 1) * BandHeight);
		const float BandBottom = Band == 0 ? Bottom : FMath::Max(Bottom, Band * BandHeight);
		const float V0 = -BandTop * TexelsPerPixel / 512.f;
		const float V1 = -BandBottom * TexelsPerPixel / 512.f;
		TArray<FCanvasUVTri> Tris;
		Tris.Reserve(Strips * 2);
		for (int32 Index = 0; Index < Strips; ++Index)
		{
			const float PhiA = -HALF_PI + PI * Index / Strips;
			const float PhiB = -HALF_PI + PI * (Index + 1) / Strips;
			const float UA = (CameraAngle + PhiA) / (2.f * PI) * Repeats;
			const float UB = (CameraAngle + PhiB) / (2.f * PI) * Repeats;
			const FLinearColor CA = Shade(bBands ? (PhiA + PhiB) * 0.5f : PhiA);
			const FLinearColor CB = Shade(bBands ? (PhiA + PhiB) * 0.5f : PhiB);
			AddQuad(Tris,
				Project(R, PhiA, BandTop), Project(R, PhiB, BandTop), Project(R, PhiB, BandBottom), Project(R, PhiA, BandBottom),
				FVector2D(UA, V0), FVector2D(UB, V0), FVector2D(UB, V1), FVector2D(UA, V1),
				CA, CB, CB, CA);
		}
		DrawTris(ZoneBricks ? ZoneBricks : Bricks, Tris);
	}
}

void ATBHUD::DrawGround()
{
	// Gdy dół wieży się rozkruszył, zamiast trawy jest czarna otchłań.
	if (Game->GetAbyssFloor() > 0)
	{
		const float AbyssY = Project(Game->TowerRadius, 0.f, Game->GetAbyssHeight() - 60.f).Y;
		if (AbyssY < Canvas->ClipY + 400.f * Scale)
		{
			const float FadeH = 380.f * Scale;
			DrawRectColor(0.f, AbyssY - FadeH, Canvas->ClipX, FadeH, FLinearColor(0.01f, 0.f, 0.03f, 0.f), FLinearColor(0.01f, 0.f, 0.03f, 0.92f));
			if (AbyssY < Canvas->ClipY)
			{
				DrawRectColor(0.f, AbyssY, Canvas->ClipX, Canvas->ClipY - AbyssY + 2.f, FLinearColor(0.01f, 0.f, 0.03f, 0.92f), FLinearColor(0.f, 0.f, 0.f, 1.f));
			}
			// unoszące się okruchy wieży
			for (int32 Index = 0; Index < 14; ++Index)
			{
				const float Seed = Index * 37.13f;
				const float X = FMath::Fmod(Seed * 53.f + CameraAngle * 900.f, Canvas->ClipX);
				const float Rise = FMath::Fmod(RealTime * (30.f + Index * 6.f) + Seed * 11.f, FadeH / Scale);
				DrawSprite(Art(TEXT("proj_rock")), FVector2D(X, AbyssY - Rise * Scale), FVector2D(18.f + Index % 4 * 6.f, 18.f + Index % 4 * 6.f) * Scale,
					FVector2D(0.5f, 0.5f), false, RealTime * 40.f + Seed, FLinearColor(0.35f, 0.3f, 0.4f, 0.8f * (1.f - Rise * Scale / FadeH)));
			}
			DrawTextShadowed(TEXT("OTCHŁAŃ"), Canvas->ClipX * 0.5f, AbyssY + 30.f * Scale, 1.1f, Srgb(170, 120, 255, 0.7f), true);
		}
		return;
	}

	// Trawa i ziemia u stóp wieży; zasłaniają dolny koniec muru.
	FTBArt* Grass = Art(TEXT("ground_grass"));
	const float GroundY = Project(Game->TowerRadius + Game->LedgeDepth, 0.f, 0.f).Y;
	if (!Grass || GroundY - 40.f * Scale > Canvas->ClipY)
	{
		return;
	}
	const float Height = Grass->GetSizeY() * Scale;
	const float Offset = CameraAngle * SeamlessParallax(Grass->GetSizeX(), 12);
	DrawTiledLayer(Grass, GroundY - 44.f * Scale, Height, Offset, Gray(0.85f));
	const float Below = GroundY - 44.f * Scale + Height - 2.f;
	if (Below < Canvas->ClipY)
	{
		DrawRectColor(0.f, Below, Canvas->ClipX, Canvas->ClipY - Below + 2.f, Srgb(42, 26, 18), Srgb(18, 12, 10));
	}
}

void ATBHUD::DrawDecorations()
{
	const float R = Game->TowerRadius;
	for (const FTBDecoration& Deco : Game->GetDecorations())
	{
		if (FMath::Abs(Deco.Height - CameraHeight) > ATBTowerGame::ViewHalfHeight + 200.f)
		{
			continue;
		}
		const float Phi = ATBTowerGame::AngleDelta(CameraAngle, Deco.Angle);
		const float Facing = FMath::Cos(Phi);
		if (Facing < 0.12f)
		{
			continue;
		}
		const FVector2D Pos = Project(R, Phi, Deco.Height);
		const float Light = 0.35f + 0.65f * Facing;

		if (Deco.Type >= 3)
		{
			DrawWallDeco(Deco, Pos, Facing, TBData::ZoneOf(FMath::FloorToInt(Deco.Height / Game->FloorSpacing)));
		}
		else if (Deco.Type == 0)  // okno ze światłem
		{
			// snop światła z okna pada ukosem w dół
			{
				const float Wide = 42.f * Facing * Scale;
				const FVector2D Drift(110.f * Scale, 330.f * Scale);
				const FLinearColor Ray0 = Srgb(255, 190, 100, (0.2f + 0.04f * FMath::Sin(Time * 0.9f + Deco.Seed)) * Facing);
				const FLinearColor Ray1 = Srgb(255, 170, 80, 0.f);
				TArray<FCanvasUVTri> Beam;
				AddQuad(Beam, Pos + FVector2D(-Wide, -30.f * Scale), Pos + FVector2D(Wide, -30.f * Scale), Pos + Drift + FVector2D(Wide * 2.3f, 0.f), Pos + Drift - FVector2D(Wide * 1.6f, 0.f),
					FVector2D(0, 0), FVector2D(1, 0), FVector2D(1, 1), FVector2D(0, 1), Ray0, Ray0, Ray1, Ray1);
				DrawTris(Art(TEXT("white")), Beam, SE_BLEND_Additive);
			}
			DrawSprite(Art(TEXT("fx_glow")), Pos, FVector2D(220.f * Facing, 220.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f,
				Srgb(255, 170, 70, 0.18f * Facing), SE_BLEND_Additive);
			DrawSprite(Art(TEXT("deco_window")), Pos, FVector2D(86.f * Facing, 115.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f,
				Gray(Light));
		}
		else if (Deco.Type == 1)  // pochodnia z migoczącym płomieniem
		{
			const float Flicker = 0.85f + 0.15f * FMath::Sin(Time * 17.f + Deco.Seed) * FMath::Sin(Time * 7.3f + Deco.Seed * 2.f);
			DrawSprite(Art(TEXT("fx_glow")), Pos + FVector2D(0.f, -40.f * Scale), FVector2D(520.f * Facing, 520.f) * Scale * Flicker,
				FVector2D(0.5f, 0.5f), false, 0.f, Srgb(255, 130, 45, 0.4f * Facing), SE_BLEND_Additive);
			DrawEmbers(Pos, Deco.Seed, Srgb(255, 190, 80), Facing);
			DrawSprite(Art(TEXT("deco_torch")), Pos + FVector2D(0.f, 40.f * Scale), FVector2D(56.f * Facing, 112.f * Flicker) * Scale,
				FVector2D(0.5f, 1.f), false, 0.f, Gray(FMath::Max(Light, 0.8f)));
		}
		else if (TBData::ZoneOf(FMath::FloorToInt(Deco.Height / Game->FloorSpacing)) > 0)  // ozdoba strefy zamiast sztandaru
		{
			const int32 Zone = TBData::ZoneOf(FMath::FloorToInt(Deco.Height / Game->FloorSpacing));
			const TBData::FZoneDef& Def = TBData::Zones[Zone];
			DrawSprite(Art(TEXT("fx_glow")), Pos, FVector2D(200.f * Facing, 200.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f,
				Srgb(Def.Glow[0], Def.Glow[1], Def.Glow[2], (0.25f + 0.1f * FMath::Sin(Time * 3.f + Deco.Seed)) * Facing), SE_BLEND_Additive);
			DrawSprite(Art(*ZoneArt(TEXT("deco_z"), Zone, TEXT(""))), Pos, FVector2D(64.f * Facing, 128.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Gray(FMath::Max(Light, 0.7f)));
		}
		else  // sztandar
		{
			FTBBend Cloth;
			Cloth.Wave = 8.f;
			Cloth.Phase = Time * 2.4f + Deco.Seed;
			Cloth.Lean = FMath::Sin(Time * 0.9f + Deco.Seed) * 7.f;
			DrawSpriteBent(Art(TEXT("deco_banner")), Pos + FVector2D(0.f, -70.f * Scale), FVector2D(62.f * Facing, 138.f) * Scale, FVector2D(0.5f, 0.f), false, 0.f, Gray(Light), Cloth);
		}
	}
}

// ------------------------------------------------------------------ platformy

void ATBHUD::DrawLedges(bool bBackHalf)
{
	struct FSegment
	{
		const FTBLedge* Ledge;
		float PhiA;
		float PhiB;
		float Depth;
		bool bCapStart;
		bool bCapEnd;
	};
	TArray<FSegment> Segments;

	const float VisibleLimit = FMath::DegreesToRadians(112.f);
	const float Step = 0.035f;

	for (const TPair<int32, FTBLedge>& Pair : Game->GetLedges())
	{
		const FTBLedge& Ledge = Pair.Value;
		if (Game->IsInRoom() && Ledge.Floor != Game->GetRoomFloor())
		{
			continue;
		}
		const float LedgeTop = Ledge.Floor * Game->FloorSpacing;
		if (LedgeTop < CameraHeight - ATBTowerGame::ViewHalfHeight - 260.f || LedgeTop > CameraHeight + ATBTowerGame::ViewHalfHeight + 120.f)
		{
			continue;
		}

		float A0, A1;
		bool bHasEnds = !Ledge.bFullRing;
		if (Ledge.bFullRing)
		{
			A0 = -VisibleLimit;
			A1 = VisibleLimit;
		}
		else
		{
			const float Mid = ATBTowerGame::AngleDelta(CameraAngle, Ledge.CenterAngle);
			A0 = Mid - Ledge.HalfAngle;
			A1 = Mid + Ledge.HalfAngle;
		}
		const float ClipA = FMath::Max(A0, -VisibleLimit);
		const float ClipB = FMath::Min(A1, VisibleLimit);
		if (ClipB <= ClipA)
		{
			continue;
		}
		const int32 Count = FMath::Max(1, FMath::CeilToInt((ClipB - ClipA) / Step));
		for (int32 Index = 0; Index < Count; ++Index)
		{
			FSegment Segment;
			Segment.Ledge = &Ledge;
			Segment.PhiA = ClipA + (ClipB - ClipA) * Index / Count;
			Segment.PhiB = ClipA + (ClipB - ClipA) * (Index + 1) / Count;
			Segment.Depth = FMath::Cos((Segment.PhiA + Segment.PhiB) * 0.5f);
			Segment.bCapStart = bHasEnds && Index == 0 && FMath::IsNearlyEqual(ClipA, A0);
			Segment.bCapEnd = bHasEnds && Index == Count - 1 && FMath::IsNearlyEqual(ClipB, A1);
			if ((Segment.Depth < 0.f) == bBackHalf)
			{
				Segments.Add(Segment);
			}
		}
	}

	// Od najdalszych do najbliższych, a na tej samej głębokości od dołu do góry.
	Segments.Sort([](const FSegment& L, const FSegment& R)
	{
		if (!FMath::IsNearlyEqual(L.Depth, R.Depth, 0.02f))
		{
			return L.Depth < R.Depth;
		}
		return L.Ledge->Floor > R.Ledge->Floor;
	});

	for (TPair<FTBArt*, TArray<FCanvasUVTri>>& Pair : LedgeFronts)
	{
		Pair.Value.Reset();
	}
	for (TPair<FTBArt*, TArray<FCanvasUVTri>>& Pair : LedgeTops)
	{
		Pair.Value.Reset();
	}
	for (const FSegment& Segment : Segments)
	{
		DrawLedgeSegment(*Segment.Ledge, Segment.PhiA, Segment.PhiB, Segment.bCapStart, Segment.bCapEnd);
	}
	// przody i wierzchy platform nie zasłaniają się nawzajem, więc każda grafika idzie jedną paczką
	for (const TPair<FTBArt*, TArray<FCanvasUVTri>>& Pair : LedgeFronts)
	{
		DrawTris(Pair.Key, Pair.Value);
	}
	for (const TPair<FTBArt*, TArray<FCanvasUVTri>>& Pair : LedgeTops)
	{
		DrawTris(Pair.Key, Pair.Value);
	}
}

void ATBHUD::DrawLedgeSegment(const FTBLedge& Ledge, float PhiA, float PhiB, bool bCapStart, bool bCapEnd)
{
	const bool bStone = Ledge.Style == 1;
	const bool bCracked = Ledge.Style == 2;
	const int32 Zone = TBData::ZoneOf(Ledge.Floor);
	static const TCHAR* KindArt[5] = { TEXT(""), TEXT("ledge_move"), TEXT("ledge_bouncy"), TEXT("ledge_blink"), TEXT("ledge_hot") };
	FString Kind = bStone ? TEXT("ledge_stone") : (bCracked ? TEXT("ledge_crack") : TEXT("ledge_wood"));
	if (Ledge.Kind > 0 && Ledge.Kind < 5)
	{
		Kind = KindArt[Ledge.Kind];
	}
	else if (!bStone && !bCracked && Zone > 0)
	{
		Kind = ZoneArt(TEXT("ledge_z"), Zone, TEXT(""));
	}
	FTBArt* TopTex = Art(*(Kind + TEXT("_top")));
	FTBArt* FrontTex = Art(*(Kind + TEXT("_front")));
	// znikająca platforma: miga przed zniknięciem, a potem zostaje po niej blady ślad; rozżarzona czerwienieje pod stopami
	const float Alpha = Ledge.bGone ? 0.14f : (Ledge.bWarning ? (FMath::Fmod(Time, 0.2f) < 0.1f ? 0.4f : 1.f) : 1.f);
	const float Heat = Ledge.Kind == 4 ? FMath::Clamp(Ledge.HeatTime / 0.9f, 0.f, 1.f) : 0.f;
	auto Tone = [Alpha, Heat](float Value) { return FLinearColor(Value * (1.f + 1.4f * Heat), Value * (1.f - 0.3f * Heat), Value * (1.f - 0.6f * Heat), Alpha); };

	TArray<FCanvasUVTri>& Fronts = LedgeFronts.FindOrAdd(FrontTex);
	TArray<FCanvasUVTri>& Tops = LedgeTops.FindOrAdd(TopTex);
	const float Ri = Game->TowerRadius - 4.f;
	const float Ro = Game->TowerRadius + Game->LedgeDepth;
	// kruszejąca platforma drży i lekko opada
	const float Shake = Ledge.CrumbleTime >= 0.f ? FMath::Sin(Time * 70.f + Ledge.Floor) * 3.f - Ledge.CrumbleTime * 8.f : 0.f;
	const float Top = Ledge.Floor * Game->FloorSpacing + Shake;
	const float Bottom = Top - Game->LedgeThickness;

	auto Light = [](float Phi)
	{
		const float Facing = FMath::Max(0.f, FMath::Cos(Phi));
		return (0.35f + 0.65f * Facing) * (1.f + 0.1f * FMath::Sin(Phi));
	};
	const float LA = Light(PhiA);
	const float LB = Light(PhiB);

	// u liczone po łuku zewnętrznym, tak żeby deski nie "pływały" przy obrocie
	const float UA = (CameraAngle + PhiA) * Ro / 256.f;
	const float UB = (CameraAngle + PhiB) * Ro / 256.f;

	// boczne ścianki na końcach platformy (widoczne tylko te zwrócone do kamery)
	auto DrawCap = [&](float Phi, float L)
	{
		const FLinearColor Dark = Tone(L * 0.5f);
		AddQuad(Fronts, Project(Ri, Phi, Top), Project(Ro, Phi, Top), Project(Ro, Phi, Bottom), Project(Ri, Phi, Bottom),
			FVector2D(0, 0), FVector2D(0.5f, 0), FVector2D(0.5f, 1), FVector2D(0, 1), Dark, Dark, Dark, Dark);
	};
	if (bCapStart && FMath::Sin(PhiA) > 0.f)
	{
		DrawCap(PhiA, LA);
	}
	if (bCapEnd && FMath::Sin(PhiB) < 0.f)
	{
		DrawCap(PhiB, LB);
	}

	// przednia ścianka (tylko gdy patrzy w stronę kamery)
	if (FMath::Cos((PhiA + PhiB) * 0.5f) > -0.05f)
	{
		AddQuad(Fronts, Project(Ro, PhiA, Top), Project(Ro, PhiB, Top), Project(Ro, PhiB, Bottom), Project(Ro, PhiA, Bottom),
			FVector2D(UA, 0), FVector2D(UB, 0), FVector2D(UB, 1), FVector2D(UA, 1),
			Tone(LA * 0.9f), Tone(LB * 0.9f), Tone(LB * 0.9f), Tone(LA * 0.9f));
	}

	// wierzch platformy; przy ścianie wieży ciemniej (cień)
	{
		AddQuad(Tops, Project(Ri, PhiA, Top), Project(Ri, PhiB, Top), Project(Ro, PhiB, Top), Project(Ro, PhiA, Top),
			FVector2D(UA, 0), FVector2D(UB, 0), FVector2D(UB, 1), FVector2D(UA, 1),
			Tone(LA * 0.55f), Tone(LB * 0.55f), Tone(LB * 1.05f), Tone(LA * 1.05f));
	}
}

void ATBHUD::DrawTraps()
{
	const float WalkR = Game->GetWalkRadius();
	for (const FTBTrap& Trap : Game->GetTraps())
	{
		const float Top = Trap.Floor * Game->FloorSpacing;
		if (FMath::Abs(Top - CameraHeight) > ATBTowerGame::ViewHalfHeight + 300.f)
		{
			continue;
		}
		const float Phi = ATBTowerGame::AngleDelta(CameraAngle, Trap.Angle);
		const float Facing = FMath::Cos(Phi);
		if (Facing < 0.1f)
		{
			continue;
		}
		const uint8 Phase = ATBTowerGame::TrapPhase(Trap);
		const float Light = 0.5f + 0.5f * Facing;
		if (Trap.Type >= TBData::TrapSaw)
		{
			DrawNewTrap(Trap, Phi, Top, Facing);
		}
		else if (Trap.Type == 0)
		{
			// kolce wysuwają się z platformy
			float Extend = 0.12f;
			if (Phase == 1)
			{
				Extend = 0.25f + 0.06f * FMath::Sin(RealTime * 40.f);
			}
			else if (Phase == 2)
			{
				Extend = FMath::Min(1.f, (Trap.Timer - 1.9f) / 0.06f);
			}
			const FVector2D Base = Project(WalkR, Phi, Top);
			const FVector2D Size(150.f * Facing + 20.f, 70.f * Extend);
			DrawSprite(Art(TEXT("trap_spikes")), Base, Size * Scale, FVector2D(0.5f, 0.95f), false, 0.f, Gray(Light));
			if (Phase == 1)
			{
				DrawSprite(Art(TEXT("fx_glow")), Base, FVector2D(170.f, 40.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Srgb(255, 60, 40, 0.45f), SE_BLEND_Additive);
			}
		}
		else
		{
			// dysza w ścianie wieży i słup ognia przy niej
			const FVector2D Vent = Project(Game->TowerRadius + 2.f, Phi, Top + 22.f);
			DrawSprite(Art(TEXT("trap_vent")), Vent, FVector2D(90.f * Facing + 10.f, 64.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Gray(Light));
			const FVector2D Base = Project(WalkR - 30.f, Phi, Top);
			if (Phase == 1)
			{
				for (int32 Index = 0; Index < 3; ++Index)
				{
					const float Rise = FMath::Fmod(RealTime * 90.f + Index * 30.f, 90.f);
					DrawSprite(Art(TEXT("fx_glow")), Base - FVector2D(0.f, Rise * Scale), FVector2D(40.f, 40.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f,
						Srgb(255, 140, 40, 0.6f * (1.f - Rise / 90.f)), SE_BLEND_Additive);
				}
			}
			else if (Phase == 2)
			{
				const float Flicker = 0.9f + 0.1f * FMath::Sin(RealTime * 50.f);
				DrawSprite(Art(TEXT("fx_glow")), Base - FVector2D(0.f, 110.f * Scale), FVector2D(190.f, 320.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f,
					Srgb(255, 110, 30, 0.5f), SE_BLEND_Additive);
				DrawSprite(Art(TEXT("fx_firejet")), Base, FVector2D(110.f * Flicker, 250.f * Flicker) * Scale, FVector2D(0.5f, 1.f), false, 0.f,
					Gray(1.f, 0.95f), SE_BLEND_Additive);
			}
		}
	}
}

void ATBHUD::DrawCheckpointLabels()
{
	for (const TPair<int32, FTBLedge>& Pair : Game->GetLedges())
	{
		const FTBLedge& Ledge = Pair.Value;
		if (!Ledge.bFullRing || Ledge.Floor == 0)
		{
			continue;
		}
		const float Top = Ledge.Floor * Game->FloorSpacing;
		if (FMath::Abs(Top - CameraHeight) > ATBTowerGame::ViewHalfHeight + 100.f)
		{
			continue;
		}
		const FVector2D Pos = Project(Game->TowerRadius + Game->LedgeDepth, 0.f, Top - Game->LedgeThickness * 0.2f);
		DrawTextShadowed(FString::Printf(TEXT("%d"), Ledge.Floor), Pos.X, Pos.Y - 4.f * Scale, 1.3f, Srgb(255, 236, 160), true);
	}
}

// ------------------------------------------------------------------ NPC, wrogowie, postać

void ATBHUD::DrawNpcs()
{
	const float WalkR = Game->GetWalkRadius();
	for (const TPair<int32, FTBCheckpoint>& Pair : Game->GetCheckpoints())
	{
		const FTBCheckpoint& Checkpoint = Pair.Value;
		const float Top = Checkpoint.Floor * Game->FloorSpacing;
		if (Checkpoint.bBoss && !Checkpoint.bBossDefeated)
		{
			continue;  // sprzedawca i czarodziej przychodzą dopiero po walce
		}
		if (FMath::Abs(Top - CameraHeight) > ATBTowerGame::ViewHalfHeight + 300.f)
		{
			continue;
		}
		for (int32 Npc = 1; Npc <= 7; ++Npc)
		{
			const float NpcAngles[7] = { Checkpoint.VendorAngle, Checkpoint.WizardAngle, Checkpoint.GamblerAngle, Checkpoint.MasterAngle,
				Checkpoint.WeaponsmithAngle, Checkpoint.ArmorerAngle, Checkpoint.SpellShopAngle };
			if (Checkpoint.GoneMask & (1u << Npc))
			{
				continue;   // zbuntował się
			}
			const float Angle = NpcAngles[Npc - 1];
			const float Phi = ATBTowerGame::AngleDelta(CameraAngle, Angle);
			const float Facing = FMath::Cos(Phi);
			if (Facing < 0.15f)
			{
				continue;
			}
			const FVector2D Feet = Project(WalkR + 8.f, Phi, Top);
			const bool bAlt = FMath::Fmod(Time + Npc * 0.37f, 1.2f) < 0.6f;
			static const TCHAR* NpcFrames[3][2] = {
				{ TEXT("npc_vendor_0"), TEXT("npc_vendor_1") }, { TEXT("npc_wizard_0"), TEXT("npc_wizard_1") }, { TEXT("npc_gambler_0"), TEXT("npc_gambler_1") } };
			const int32 MasterKind = Checkpoint.MasterKind % 4;
			const FString MasterFrame = FString::Printf(TEXT("%s_%d"), TBData::MasterArt[MasterKind], bAlt ? 1 : 0);
			static const TCHAR* MerchantArt[3] = { TEXT("npc_weaponsmith"), TEXT("npc_armorer"), TEXT("npc_spellmerchant") };
			const FString MerchantFrame = Npc >= 5 ? FString::Printf(TEXT("%s_%d"), MerchantArt[Npc - 5], bAlt ? 1 : 0) : FString();
			const TCHAR* Frame = Npc == 4 ? *MasterFrame : (Npc >= 5 ? *MerchantFrame : NpcFrames[Npc - 1][bAlt ? 1 : 0]);
			const float Light = 0.55f + 0.45f * Facing;
			const FLinearColor MasterColor = ClassColor(MasterKind + 1);

			if (Npc >= 2 && Npc != 5 && Npc != 6)  // poświata magii wokół czarodzieja i mistrza czarów, złota wokół hazardzisty, w kolorze klasy wokół mistrza
			{
				const FLinearColor Aura = (Npc == 2 || Npc == 7) ? Srgb(120, 180, 255, 0.25f * Facing) : (Npc == 3 ? Srgb(255, 200, 80, 0.2f * Facing)
					: FLinearColor(MasterColor.R, MasterColor.G, MasterColor.B, 0.3f * Facing));
				DrawSprite(Art(TEXT("fx_glow")), Feet + FVector2D(0.f, -120.f * Scale), FVector2D(320.f, 320.f) * Scale, FVector2D(0.5f, 0.5f),
					false, 0.f, Aura, SE_BLEND_Additive);
			}
			FTBBend Idle;
			Idle.Lift = 2.f + 2.5f * FMath::Sin(Time * 2.1f + Npc * 1.3f);
			Idle.Lean = FMath::Sin(Time * 0.8f + Npc * 2.1f) * 4.f;
			DrawSpriteBent(Art(Frame), Feet, FVector2D(230.f, 230.f) * Scale, FVector2D(0.5f, 245.f / 256.f), false, 0.f, Gray(Light), Idle);

			static const TCHAR* NpcNames[7] = { TEXT("Sprzedawca"), TEXT("Czarodziej"), TEXT("Hazardzista"), TEXT(""), TEXT("Zbrojmistrz"), TEXT("Płatnerz"), TEXT("Mistrz czarów") };
			const FString Name = Npc == 4 ? FString(TBData::MasterNames[MasterKind]) : FString(NpcNames[Npc - 1]);
			const FLinearColor NameColor = (Npc == 1 || Npc == 5 || Npc == 6) ? Srgb(255, 220, 120, Facing) : ((Npc == 2 || Npc == 7) ? Srgb(160, 210, 255, Facing)
				: (Npc == 3 ? Srgb(255, 150, 120, Facing) : FLinearColor(MasterColor.R, MasterColor.G, MasterColor.B, Facing)));
			DrawTextShadowed(Name, Feet.X, Feet.Y - 250.f * Scale, 0.95f, NameColor, true);
			if (Game->GetGlory() <= -30)
			{
				DrawTextShadowed(TEXT("(gardzi tobą)"), Feet.X, Feet.Y - 218.f * Scale, 0.7f, Srgb(255, 110, 110, Facing), true);
			}
			else if (Game->IsResting() && Game->HasNewTalk(Npc))
			{
				DrawTalkMark(Feet);
			}
			if (Game->GetNearbyNpc() == Npc && !Game->IsMenuOpen())
			{
				const float Bob = FMath::Sin(RealTime * 5.f) * 4.f * Scale;
				static const TCHAR* Prompts[7] = { TEXT("[E] Mikstury i granaty"), TEXT("[E] Drzewko umiejętności"), TEXT("[E] Hazard"), TEXT("[E] Klasy, reset"),
					TEXT("[E] Bronie"), TEXT("[E] Zbroje i rzeczy klas"), TEXT("[E] Księgi czarów") };
				const FString Prompt = Prompts[Npc - 1];
				DrawTextShadowed(Prompt, Feet.X, Feet.Y - 290.f * Scale + Bob, 1.2f, Gray(1.f), true);
			}
		}
	}
	// kot na samym wierzchu, żeby nikt go nie zasłaniał
	if (Game->HasCat() && FMath::Abs(Game->GetCatFloor() * Game->FloorSpacing - CameraHeight) < ATBTowerGame::ViewHalfHeight + 300.f)
	{
		DrawCat(Game->GetCatFloor() * Game->FloorSpacing, WalkR);
	}
}

void ATBHUD::DrawEnemies()
{
	const float WalkR = Game->GetWalkRadius();
	for (const FTBEnemy& Enemy : Game->GetEnemies())
	{
		if (FMath::Abs(Enemy.Height - CameraHeight) > ATBTowerGame::ViewHalfHeight + 250.f)
		{
			continue;
		}
		const float Phi = ATBTowerGame::AngleDelta(CameraAngle, Enemy.Angle);
		const float Facing = FMath::Cos(Phi);
		if (Facing < 0.1f)
		{
			continue;  // za wieżą
		}
		const FVector2D Pos = Project(WalkR, Phi, Enemy.Height);
		if (Enemy.Totem > 0)
		{
			DrawTotem(Enemy, Pos, Facing);
			continue;
		}
		const float Light = 0.5f + 0.5f * Facing;
		const bool bFlip = !Enemy.bFacingRight;
		const int32 Step = FMath::FloorToInt(Enemy.AnimTime * 8.f) % 2;

		const TCHAR* Frame = nullptr;
		FVector2D Size(100.f, 100.f);
		FVector2D Pivot(0.5f, 1.f);
		switch (Enemy.Type)
		{
		case TBData::Biter:
			Frame = (Enemy.bAttacking || Enemy.WindUp > 0.f) ? TEXT("enemy_biter_2") : (Step ? TEXT("enemy_biter_1") : TEXT("enemy_biter_0"));
			Size = FVector2D(138.f, 115.f);
			Pivot = FVector2D(0.5f, 148.f / 160.f);
			break;
		case TBData::Archer:
			Frame = Enemy.WindUp > 0.f ? TEXT("enemy_archer_2") : ((Enemy.bAttacking || Enemy.AnimTime < 0.35f) ? TEXT("enemy_archer_1") : TEXT("enemy_archer_0"));
			Size = FVector2D(125.f, 150.f);
			Pivot = FVector2D(0.5f, 186.f / 192.f);
			break;
		case TBData::Bat:
			Frame = FMath::FloorToInt(Enemy.AnimTime * (Enemy.WindUp > 0.f ? 22.f : 10.f)) % 2 ? TEXT("enemy_bat_1") : TEXT("enemy_bat_0");
			Size = FVector2D(150.f, 100.f);
			Pivot = FVector2D(0.5f, 0.5f);
			break;
		case TBData::Shield:
			Frame = (Enemy.WindUp > 0.f || Enemy.AttackTime > 0.f) ? TEXT("enemy_shield_2") : (Step ? TEXT("enemy_shield_1") : TEXT("enemy_shield_0"));
			Size = FVector2D(140.f, 152.f);
			Pivot = FVector2D(0.5f, 186.f / 192.f);
			break;
		case TBData::Bomber:
			Frame = Enemy.WindUp > 0.f ? TEXT("enemy_bomber_1") : (Enemy.AnimTime < 0.35f ? TEXT("enemy_bomber_2") : TEXT("enemy_bomber_0"));
			Size = FVector2D(140.f, 152.f);
			Pivot = FVector2D(0.5f, 186.f / 192.f);
			break;
		case TBData::Ghost:
			Frame = (Enemy.WindUp > 0.f || Enemy.AttackTime > 0.f) ? TEXT("enemy_ghost_2") : (FMath::Fmod(Enemy.AnimTime, 0.8f) < 0.4f ? TEXT("enemy_ghost_0") : TEXT("enemy_ghost_1"));
			Size = FVector2D(130.f, 143.f);
			Pivot = FVector2D(0.5f, 0.5f);
			break;
		case TBData::Skeleton:
			Frame = (Enemy.StunTime > 0.f && Enemy.bRevived) ? TEXT("enemy_skeleton_3")
				: ((Enemy.WindUp > 0.f || Enemy.AttackTime > 0.f) ? TEXT("enemy_skeleton_2") : (Step ? TEXT("enemy_skeleton_1") : TEXT("enemy_skeleton_0")));
			Size = FVector2D(130.f, 143.f);
			Pivot = FVector2D(0.5f, 1.f);
			break;
		case TBData::Imp:
			Frame = Enemy.WindUp > 0.f ? TEXT("enemy_imp_2") : (FMath::FloorToInt(Enemy.AnimTime * 12.f) % 2 ? TEXT("enemy_imp_1") : TEXT("enemy_imp_0"));
			Size = FVector2D(120.f, 108.f);
			Pivot = FVector2D(0.5f, 0.5f);
			break;
		case TBData::Mimic:
			Frame = Enemy.AttackTime > 0.f ? TEXT("enemy_mimic_2") : (Enemy.WindUp > 0.f ? TEXT("enemy_mimic_1") : TEXT("enemy_mimic_0"));
			Size = FVector2D(125.f, 109.f);
			Pivot = FVector2D(0.5f, 138.f / 140.f);
			break;
		case TBData::Beetle:
			Frame = (Enemy.WindUp > 0.f || Enemy.AttackTime > 0.f) ? TEXT("enemy_beetle_2") : (Step ? TEXT("enemy_beetle_1") : TEXT("enemy_beetle_0"));
			Size = FVector2D(150.f, 109.f);
			Pivot = FVector2D(0.5f, 1.f);
			break;
		case TBData::Spider:
			Frame = (Enemy.WindUp > 0.f || Enemy.AttackTime > 0.f || Enemy.VelocityY < -1.f) ? TEXT("enemy_spider_2") : (Step ? TEXT("enemy_spider_1") : TEXT("enemy_spider_0"));
			Size = FVector2D(140.f, 94.f);
			Pivot = FVector2D(0.5f, 120.f / 128.f);
			break;
		case TBData::Hedgehog:
			Frame = Enemy.AttackTime > 0.f ? TEXT("enemy_hog_2") : (Enemy.StunTime > 0.f ? TEXT("enemy_hog_3") : (Step ? TEXT("enemy_hog_1") : TEXT("enemy_hog_0")));
			Size = FVector2D(140.f, 116.f);
			break;
		case TBData::Mole:
			Frame = Enemy.Fade > 0.5f ? TEXT("enemy_mole_2") : (Enemy.AttackTime > 0.f ? TEXT("enemy_mole_1") : TEXT("enemy_mole_0"));
			Size = FVector2D(144.f, 136.f);
			break;
		case TBData::Pumpkin:
			Frame = Enemy.WindUp > 0.f ? (FMath::Fmod(Time, 0.16f) < 0.08f ? TEXT("enemy_pumpkin_2") : TEXT("enemy_pumpkin_1")) : (Step ? TEXT("enemy_pumpkin_1") : TEXT("enemy_pumpkin_0"));
			Size = FVector2D(136.f, 140.f) * (Enemy.WindUp > 0.f ? 1.f + 0.3f * (1.f - Enemy.WindUp / FMath::Max(0.05f, Enemy.WindUpMax)) : 1.f);
			break;
		case TBData::Shaman:
			Frame = Enemy.WindUp > 0.f ? TEXT("enemy_shaman_2") : (FMath::Fmod(Enemy.AnimTime, 1.f) < 0.5f ? TEXT("enemy_shaman_0") : TEXT("enemy_shaman_1"));
			Size = FVector2D(144.f, 152.f);
			break;
		case TBData::Pigeon:
			Frame = FMath::FloorToInt(Enemy.AnimTime * 9.f) % 2 ? TEXT("enemy_pigeon_1") : TEXT("enemy_pigeon_0");
			Size = FVector2D(148.f, 108.f);
			Pivot = FVector2D(0.5f, 0.5f);
			break;
		case TBData::Gargoyle:
			Frame = Enemy.Fade > 0.5f && Enemy.StunTime <= 0.f ? TEXT("enemy_gargoyle_0") : ((Enemy.WindUp > 0.f || Enemy.AttackTime > 0.f) ? TEXT("enemy_gargoyle_2") : TEXT("enemy_gargoyle_1"));
			Size = FVector2D(152.f, 160.f);
			break;
		default:
		{
			const bool bCrouch = Enemy.VelocityY == 0.f && (Enemy.Timer < 0.3f || Enemy.WindUp > 0.f);
			Frame = bCrouch ? TEXT("enemy_slime_1") : TEXT("enemy_slime_0");
			const float Stretch = Enemy.VelocityY != 0.f ? 1.12f : 1.f;
			Size = FVector2D(122.f / Stretch, 100.f * Stretch) * Enemy.SizeScale;
			Pivot = FVector2D(0.5f, 136.f / 144.f);
			break;
		}
		}

		FString LookFrame;
		const bool bGuard = Game->IsInRoom() && Enemy.Id == Game->GetRoomBossId();
		if (bGuard)
		{
			// strażnik komnaty ma własną postać
			const FTBRoom* Room = Game->GetRooms().Find(Game->GetRoomFloor());
			const bool bStrike = Enemy.WindUp > 0.f || Enemy.AttackTime > 0.f || Enemy.bAttacking;
			LookFrame = FString::Printf(TEXT("guard%d_%d"), Room ? static_cast<int32>(Room->Pet) : 0, bStrike ? 2 : Step);
			Frame = *LookFrame;
			Size = FVector2D(240.f, 240.f);   // elita rysuje się 1,25 raza większa
			Pivot = FVector2D(0.5f, 245.f / 256.f);
		}
		else if (Enemy.NpcLook > 0)
		{
			// zbuntowani mieszkańcy i łowcy światła
			const bool bHunter = Enemy.NpcLook >= 20;
			const bool bStrike = Enemy.WindUp > 0.f || Enemy.AttackTime > 0.f || Enemy.bAttacking;
			LookFrame = NpcArtName(Enemy.NpcLook, bStrike ? (bHunter ? 2 : 1) : Step);
			Frame = *LookFrame;
			Size = bHunter ? FVector2D(150.f, 175.f) : FVector2D(230.f, 230.f);
			Pivot = bHunter ? FVector2D(0.5f, 54.f / 56.f) : FVector2D(0.5f, 245.f / 256.f);
			DrawSprite(Art(TEXT("fx_glow")), Pos - FVector2D(0.f, Size.Y * 0.45f * Scale), Size * 1.5f * Scale, FVector2D(0.5f, 0.5f), false, 0.f,
				bHunter ? Srgb(255, 235, 150, 0.3f * Facing) : Srgb(255, 60, 40, 0.3f * Facing), SE_BLEND_Additive);
			if (!bHunter)
			{
				DrawTextShadowed(TBData::RelationNames[FMath::Clamp<int32>(Enemy.NpcLook, 1, 8)], Pos.X, Pos.Y - 262.f * Scale, 0.85f, Srgb(255, 130, 110, Facing), true);
			}
		}
		if (Enemy.bFriendly)
		{
			DrawSprite(Art(TEXT("fx_glow")), Pos - FVector2D(0.f, Size.Y * 0.4f * Scale), Size * 1.9f * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Srgb(190, 60, 255, 0.45f * Facing), SE_BLEND_Additive);
			DrawTextShadowed(TEXT("Sługa"), Pos.X, Pos.Y - (Size.Y + 34.f) * Scale, 0.65f, Srgb(215, 150, 255, Facing), true);
		}
		if (Enemy.bElite)
		{
			Size *= 1.25f;
			// złota aura elity
			const float Pulse = 0.7f + 0.3f * FMath::Sin(Time * 4.f + Enemy.Id);
			DrawSprite(Art(TEXT("fx_glow")), Pos - FVector2D(0.f, Size.Y * 0.4f * Scale), FVector2D(Size.X * 2.f, Size.Y * 2.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f,
				Srgb(255, 190, 60, 0.35f * Pulse * Facing), SE_BLEND_Additive);
		}
		FVector2D DrawPos = Pos;
		float DrawRotation = 0.f;
		FVector2D DrawPivot = Pivot;
		FVector2D DrawSize = Size;
		const bool bFloating = TBData::IsFlyer(Enemy.Type);
		float Alpha = 1.f;
		if (Enemy.Type == TBData::Ghost)
		{
			Alpha = 1.f - 0.88f * Enemy.Fade;
			DrawPos.Y += FMath::Sin(Enemy.AnimTime * 3.f) * 8.f * Scale;
			DrawSprite(Art(TEXT("fx_glow")), DrawPos, Size * 1.8f * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Srgb(150, 200, 255, 0.25f * Alpha * Facing), SE_BLEND_Additive);
		}
		FLinearColor DrawColor = Gray(Light, Alpha);
		const bool bStunned = Enemy.StunTime > 0.f;
		const bool bFrozen = Enemy.bFrozen && bStunned;
		const bool bWinding = Enemy.WindUp > 0.f;
		const float Dir = Enemy.bFacingRight ? 1.f : -1.f;
		if (Enemy.Type == TBData::Spider && (Enemy.bHanging || Enemy.VelocityY < -1.f))
		{
			// nić pająka z platformy powyżej
			const FVector2D ThreadTop = Project(WalkR, Phi, Enemy.Height + 420.f);
			DrawLineQuad(ThreadTop, DrawPos - FVector2D(0.f, Size.Y * 0.7f * Scale), 2.f * Scale, Srgb(230, 230, 240, 0.7f * Facing));
		}
		if (bFrozen)
		{
			// zamrożony stoi w bryle lodu
			DrawColor = FLinearColor(Light * 0.65f, Light * 0.85f, Light * 1.15f, Alpha);
		}
		else if (bStunned && !(Enemy.Type == TBData::Skeleton && Enemy.bRevived))
		{
			// przewrócony na plecy
			DrawRotation = bFlip ? 90.f : -90.f;
			DrawPivot = FVector2D(0.5f, 0.5f);
			DrawPos = Pos - FVector2D(0.f, Size.X * 0.3f * Scale);
		}
		else if (bWinding)
		{
			// zapowiedź ataku z ruchu: przysiad, odchylenie do tyłu jak przed zamachem i drżenie tuż przed ciosem
			const float Ready = 1.f - Enemy.WindUp / FMath::Max(0.05f, Enemy.WindUpMax);
			const float Squash = FMath::Sin(Ready * PI * 0.5f);
			DrawSize = FVector2D(Size.X * (1.f + 0.1f * Squash), Size.Y * (1.f - 0.14f * Squash));
			DrawRotation = -Dir * 14.f * Squash;
			if (bFloating)
			{
				DrawPos.Y -= 18.f * Squash * Scale;   // nabiera wysokości przed nurkowaniem
			}
			else
			{
				DrawPos.X -= Dir * 10.f * Squash * Scale;
			}
			if (Ready > 0.7f)
			{
				DrawPos.X += FMath::Sin(Time * 70.f) * 2.5f * Scale;
			}
		}
		else if (Enemy.AttackTime > 0.f)
		{
			// sam cios: wyciągnięcie do przodu
			DrawSize = FVector2D(Size.X * 1.12f, Size.Y * 0.95f);
			DrawRotation = Dir * 10.f;
		}
		if (Enemy.Type == TBData::Hedgehog && Enemy.AttackTime > 0.f)
		{
			// toczy się: obrót wokół środka
			DrawSize = Size;
			DrawPivot = FVector2D(0.5f, 0.5f);
			DrawPos = Pos - FVector2D(0.f, Size.Y * 0.46f * Scale);
			DrawRotation = Dir * FMath::Fmod(Enemy.AnimTime * 720.f, 360.f);
		}
		if (Enemy.Type == TBData::Shaman && bWinding && !bStunned)
		{
			// zielony krąg: tu zaraz będzie leczenie
			DrawSprite(Art(TEXT("fx_ring")), Pos - FVector2D(0.f, 60.f * Scale), FVector2D(1.f, 1.f) * (120.f + 420.f * (1.f - Enemy.WindUp / FMath::Max(0.05f, Enemy.WindUpMax))) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Srgb(110, 240, 120, 0.6f * Facing), SE_BLEND_Additive);
		}
		if (Enemy.PoisonTime > 0.f && !bFrozen)
		{
			const float Pulse = 0.5f + 0.5f * FMath::Sin(Time * 6.f);
			DrawColor = FLinearColor(DrawColor.R * (0.75f - 0.15f * Pulse), DrawColor.G, DrawColor.B * (0.7f - 0.2f * Pulse), DrawColor.A);
		}
		// żywy ruch: oddech, kołysanie w marszu, odchylenie przy zamachu, szarpnięcie po trafieniu
		FTBBend Bend;
		Bend.Phase = Enemy.AnimTime * 5.f + Enemy.Id;
		if (!bFrozen && !bStunned)
		{
			Bend.Lift = 2.5f + 2.5f * FMath::Sin(Enemy.AnimTime * (bWinding ? 20.f : 6.f) + Enemy.Id);
			Bend.Wave = Enemy.Type == TBData::Ghost || Enemy.Type == TBData::Slime ? 9.f : 2.5f;
			Bend.Lean = bWinding ? -Dir * 16.f * (1.f - Enemy.WindUp / FMath::Max(0.05f, Enemy.WindUpMax)) : (Enemy.AttackTime > 0.f ? Dir * 18.f : Dir * 4.f + FMath::Sin(Enemy.AnimTime * 8.f) * 3.f);
			Bend.Lean += FMath::Clamp(Enemy.KnockVelocity * 0.06f, -26.f, 26.f);
		}
		if (Enemy.Type == TBData::Gargoyle && Enemy.Fade > 0.5f)
		{
			Bend = FTBBend();   // kamień stoi jak kamień
		}
		if (!bFloating && !(Enemy.Type == TBData::Mole && Enemy.Fade > 0.5f))
		{
			DrawSprite(Art(TEXT("fx_blob")), Pos + FVector2D(0.f, 2.f * Scale), FVector2D(Size.X * 0.8f, 22.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FLinearColor(0.f, 0.f, 0.f, 0.35f * Facing));
		}
		if (Enemy.Type == TBData::Hedgehog && Enemy.AttackTime > 0.f)
		{
			Bend = FTBBend();
			for (int32 Ghost = 1; Ghost <= 3; ++Ghost)
			{
				DrawSprite(Art(Frame), DrawPos - FVector2D(Dir * Ghost * 26.f * Scale, 0.f), DrawSize * Scale, DrawPivot, bFlip, DrawRotation - Dir * Ghost * 40.f, FLinearColor(1.f, 0.9f, 0.8f, 0.28f - Ghost * 0.07f));
			}
		}
		DrawSpriteBent(Art(Frame), DrawPos, DrawSize * Scale, DrawPivot, bFlip, DrawRotation, DrawColor, Bend);
		if (Enemy.HitFlash > 0.f)
		{
			for (int32 Pass = 0; Pass < 2; ++Pass)
			{
				DrawSpriteBent(Art(Frame), DrawPos, DrawSize * Scale, DrawPivot, bFlip, DrawRotation, Gray(1.f, Alpha * FMath::Min(1.f, Enemy.HitFlash / 0.1f)), Bend, SE_BLEND_Additive);
			}
		}
		if (bFrozen)
		{
			DrawSprite(Art(Frame), DrawPos, DrawSize * Scale, DrawPivot, bFlip, DrawRotation, Srgb(120, 200, 255, 0.45f), SE_BLEND_Additive);
			DrawSprite(Art(TEXT("fx_glow")), DrawPos - FVector2D(0.f, DrawSize.Y * (bFloating ? 0.f : 0.45f) * Scale), DrawSize * 1.5f * Scale, FVector2D(0.5f, 0.5f), false, 0.f,
				Srgb(150, 220, 255, 0.35f), SE_BLEND_Additive);
		}
		if (Enemy.PoisonTime > 0.f)
		{
			for (int32 Bubble = 0; Bubble < 3; ++Bubble)
			{
				const float Rise = FMath::Fmod(Time * 0.9f + Bubble * 0.33f + Enemy.Id * 0.17f, 1.f);
				const FVector2D BubblePos = DrawPos + FVector2D((Bubble - 1) * 22.f, -DrawSize.Y * 0.4f - Rise * 70.f) * Scale;
				DrawSprite(Art(TEXT("fx_glow")), BubblePos, FVector2D(22.f, 22.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Srgb(120, 255, 90, 0.7f * (1.f - Rise)), SE_BLEND_Additive);
			}
		}
		const float HeadY = bFloating ? Pos.Y - Size.Y * 0.5f * Scale : Pos.Y - Size.Y * Pivot.Y * Scale;
		if (bWinding && !bStunned)
		{
			const float Ready = 1.f - Enemy.WindUp / FMath::Max(0.05f, Enemy.WindUpMax);
			// błysk broni / oczu tuż przed ciosem
			if (Ready > 0.72f)
			{
				const float Glint = FMath::Sin((Ready - 0.72f) / 0.28f * PI);
				const FVector2D GlintPos(DrawPos.X + Dir * DrawSize.X * 0.3f * Scale, HeadY + DrawSize.Y * 0.25f * Scale);
				DrawSprite(Art(TEXT("fx_glow")), GlintPos, FVector2D(70.f, 70.f) * Glint * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Srgb(255, 250, 220, 0.9f * Glint), SE_BLEND_Additive);
				DrawSprite(Art(TEXT("fx_glow")), GlintPos, FVector2D(110.f, 10.f) * Glint * Scale, FVector2D(0.5f, 0.5f), false, 25.f, Srgb(255, 255, 240, Glint), SE_BLEND_Additive);
				DrawSprite(Art(TEXT("fx_glow")), GlintPos, FVector2D(10.f, 90.f) * Glint * Scale, FVector2D(0.5f, 0.5f), false, 25.f, Srgb(255, 255, 240, Glint), SE_BLEND_Additive);
			}
			const float Pop = 1.f + 0.25f * Ready;
			DrawTextShadowed(TEXT("!"), Pos.X, HeadY - (40.f + 8.f * Ready) * Scale, 1.1f * Pop, Srgb(255, static_cast<uint8>(120.f + 110.f * (1.f - Ready)), 60, 0.4f + 0.6f * Ready), true);
			if (Enemy.Type == TBData::Archer || Enemy.Type == TBData::Bomber)
			{
				// delikatne kropki toru strzału
				const FVector2D Hand = Project(WalkR, Phi, Enemy.Height + (Enemy.Type == TBData::Bomber ? 150.f : 100.f));
				const FVector2D Target = Project(WalkR, ATBTowerGame::AngleDelta(CameraAngle, Game->GetPlayerAngle()), Game->GetPlayerHeight() + 80.f);
				for (int32 Dot = 1; Dot < 9; ++Dot)
				{
					FVector2D P = FMath::Lerp(Hand, Target, Dot / 9.f);
					if (Enemy.Type == TBData::Bomber)
					{
						P.Y -= FMath::Sin(Dot / 9.f * PI) * 140.f * Scale;   // łuk rzutu
					}
					DrawSprite(Art(TEXT("fx_glow")), P, FVector2D(14.f, 14.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Srgb(255, 230, 200, 0.45f * Ready), SE_BLEND_Additive);
				}
			}
			if (Enemy.Type == TBData::Bomber)
			{
				// iskrzący lont nad głową
				const FVector2D Fuse(DrawPos.X, HeadY - 6.f * Scale);
				DrawSprite(Art(TEXT("fx_glow")), Fuse, FVector2D(40.f, 40.f) * (0.8f + 0.4f * FMath::Sin(Time * 40.f)) * Scale, FVector2D(0.5f, 0.5f), false, 0.f,
					Srgb(255, 180, 60, 0.9f), SE_BLEND_Additive);
			}
		}
		if (bStunned && !bFrozen)
		{
			for (int32 Index = 0; Index < 3; ++Index)
			{
				const float A = Time * 5.f + Index * 2.1f;
				const FVector2D StarPos = DrawPos + FVector2D(FMath::Cos(A) * 40.f, -50.f + FMath::Sin(A) * 12.f) * Scale;
				DrawSprite(Art(TEXT("fx_glow")), StarPos, FVector2D(26.f, 26.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Srgb(255, 230, 90, 0.9f), SE_BLEND_Additive);
				DrawTextShadowed(TEXT("*"), StarPos.X, StarPos.Y - 14.f * Scale, 0.8f, Srgb(255, 240, 140), true);
			}
		}
		if (Enemy.bElite && !bStunned && !bGuard)
		{
			DrawTextShadowed(Enemy.Id == Game->GetKeeperId() ? TEXT("KLUCZNIK") : TEXT("ELITA"), Pos.X, HeadY - 30.f * Scale, 0.65f, Srgb(255, 200, 80, Facing), true);
		}

		if (Enemy.bMarked)
		{
			DrawSprite(Art(TEXT("proj_skull")), FVector2D(Pos.X, HeadY - 58.f * Scale), FVector2D(48.f, 48.f) * Scale, FVector2D(0.5f, 0.5f), false, FMath::Sin(Time * 6.f) * 10.f);
		}
		if (Enemy.Barrier > 0.f)
		{
			// pancerz: niebieski pasek nad zdrowiem i zimna poświata
			const float ArmorW = 82.f * Scale;
			DrawSprite(Art(TEXT("fx_ring")), DrawPos - FVector2D(0.f, DrawSize.Y * (bFloating ? 0.f : 0.45f) * Scale), DrawSize * 1.35f * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Srgb(120, 190, 255, 0.55f * Facing), SE_BLEND_Additive);
			DrawRectColor(Pos.X - ArmorW * 0.5f - 2.f * Scale, HeadY - 30.f * Scale, ArmorW + 4.f * Scale, 10.f * Scale, FLinearColor(0, 0, 0, 0.7f), FLinearColor(0, 0, 0, 0.7f));
			DrawRectColor(Pos.X - ArmorW * 0.5f, HeadY - 28.f * Scale, ArmorW * FMath::Clamp(Enemy.Barrier / FMath::Max(1.f, Enemy.BarrierMax), 0.f, 1.f), 6.f * Scale, Srgb(150, 215, 255), Srgb(70, 130, 230));
		}

		// pasek życia po pierwszym trafieniu
		if (Enemy.Health < Enemy.MaxHealth)
		{
			const float BarW = 74.f * Scale;
			const float TopY = Enemy.Type == TBData::Bat ? Pos.Y - Size.Y * 0.5f * Scale : Pos.Y - Size.Y * Pivot.Y * Scale;
			const float Ratio = FMath::Clamp(Enemy.Health / Enemy.MaxHealth, 0.f, 1.f);
			DrawRectColor(Pos.X - BarW * 0.5f - 2.f * Scale, TopY - 18.f * Scale, BarW + 4.f * Scale, 10.f * Scale, FLinearColor(0, 0, 0, 0.7f), FLinearColor(0, 0, 0, 0.7f));
			DrawRectColor(Pos.X - BarW * 0.5f, TopY - 16.f * Scale, BarW * Ratio, 6.f * Scale, Srgb(255, 90, 80), Srgb(200, 30, 30));
		}
	}
}

void ATBHUD::DrawPlayer()
{
	const float WalkR = Game->GetWalkRadius();
	const float Phi = ATBTowerGame::AngleDelta(CameraAngle, Game->GetPlayerAngle());
	const float Height = Game->GetPlayerHeight();
	const FVector2D Feet = Project(WalkR, Phi, Height);

	// cień na platformie pod postacią
	if (const FTBLedge* Below = Game->FindLedgeBelow(Game->GetPlayerAngle(), Height + 1.f))
	{
		const float Top = Below->Floor * Game->FloorSpacing;
		const float Distance = Height - Top;
		if (Distance < 900.f)
		{
			const float Fade = 1.f - Distance / 900.f;
			const FVector2D ShadowPos = Project(WalkR, Phi, Top);
			DrawSprite(Art(TEXT("fx_blob")), ShadowPos, FVector2D(130.f * (0.5f + 0.5f * Fade), 32.f * (0.5f + 0.5f * Fade)) * Scale,
				FVector2D(0.5f, 0.5f), false, 0.f, FLinearColor(0.f, 0.f, 0.f, 0.5f * Fade));
		}
	}

	// miganie po otrzymaniu obrażeń (nie podczas uniku)
	if (Game->GetInvulnerableTime() > 0.f && !Game->IsDashing() && !Mode->IsGameOver() && FMath::Fmod(Game->GetInvulnerableTime(), 0.16f) < 0.08f)
	{
		return;
	}

	// klatka ciała
	const bool bDead = Mode->IsGameOver() || Game->GetOpenMenu() == ETBMenu::Death;
	const float Speed = FMath::Abs(Game->GetPlayerSpeed());
	const TCHAR* Frame = TEXT("knight_idle_0");
	bool bFullBody = false;     // klatka ma własną rękę - nie dorysowujemy ramienia z bronią
	float ChargeShake = 0.f;
	const bool bShooter = !Game->GetActiveDef(Game->GetCurrentWeapon()).bMelee;
	const bool bAttacking = Game->GetAttackAnimTime() > 0.f || Game->IsChargingAttack() || (bShooter && Game->GetAttackCooldownRatio() > 0.f);
	const bool bMeleeWeapon = Game->GetActiveDef(Game->GetCurrentWeapon()).bMelee;
	if (!bDead && Game->GetPetTime() > 0.f)
	{
		Frame = TEXT("knight_crouch");   // przykuca do kota
		bFullBody = true;
	}
	else if (!bDead && Game->GetSplatTime() > 0.f)
	{
		Frame = TEXT("knight_splat");
		bFullBody = true;
	}
	else if (!bDead && Game->IsBlocking())
	{
		Frame = Game->GetBlockStartTime() > Time - 0.1f ? TEXT("knight_block_1") : TEXT("knight_block_0");
		bFullBody = true;
	}
	else if (!bDead && Game->IsSliding())
	{
		Frame = TEXT("knight_slide");
		bFullBody = true;
	}
	else if (!bDead && Game->GetDrinkTime() > 0.f)
	{
		Frame = Game->GetDrinkTime() > 0.35f ? TEXT("knight_drink_0") : TEXT("knight_drink_1");
		bFullBody = true;
	}
	else if (!bDead && Game->IsChargingAttack() && bMeleeWeapon)
	{
		Frame = TEXT("knight_brace");
		ChargeShake = Game->GetAttackCharge() >= 1.f ? FMath::Sin(Time * 80.f) * 2.f : 0.f;
	}
	else if (bDead || Game->GetHurtFlash() > 0.12f)
	{
		Frame = TEXT("knight_hurt");
	}
	else if (Game->IsChargingJump())
	{
		Frame = TEXT("knight_crouch");
		bFullBody = true;
		ChargeShake = Game->GetChargeRatio() > 0.95f ? FMath::Sin(Time * 70.f) * 2.f : 0.f;
	}
	else if (Game->IsDashing())
	{
		Frame = TEXT("knight_dash");
	}
	else if (!Game->IsPlayerGrounded())
	{
		Frame = Game->GetPlayerVerticalVelocity() > 150.f ? TEXT("knight_jump") : TEXT("knight_fall");
	}
	else if (Game->GetLandTime() > 0.f)
	{
		Frame = TEXT("knight_land");
		bFullBody = !bAttacking;
	}
	else if (Game->GetSkidTime() > 0.f && !bAttacking)
	{
		Frame = TEXT("knight_skid");
		bFullBody = true;
	}
	else if (Speed > 40.f)
	{
		Frame = HeroRunFrame(Game->GetRunCycle());
	}
	else if (Game->GetCheerTime() > 0.f && !bAttacking)
	{
		Frame = TEXT("knight_cheer");
		bFullBody = true;
	}
	else if (Game->IsNearEdge() && !bAttacking)
	{
		Frame = FMath::Fmod(Time, 0.5f) < 0.25f ? TEXT("knight_teeter_0") : TEXT("knight_teeter_1");
		bFullBody = true;
	}
	else if (Game->GetIdleTime() > 12.f && !bAttacking)
	{
		Frame = TEXT("knight_sit");
		bFullBody = true;
	}
	else if (Game->GetIdleTime() > 4.f && !bAttacking)
	{
		Frame = FMath::Fmod(Time, 1.6f) < 0.8f ? TEXT("knight_look_0") : TEXT("knight_look_1");
		bFullBody = true;
	}
	else
	{
		Frame = HeroIdleFrame(Time);
	}

	// lekkie spłaszczenie po lądowaniu (bez gumowego rozciągania w locie)
	float StretchY = 1.f - Game->GetLandSquash() * 0.6f;
	if (Game->IsChargingJump())
	{
		StretchY -= 0.08f * Game->GetChargeRatio();   // sprężyna przed skokiem
	}
	const float StretchX = 1.f + (1.f - StretchY) * 0.6f;
	const float Size = Game->GetEventTime(TBData::EventGiant) > 0.f ? 200.f * (1.f + 0.5f * FMath::Clamp(Game->GetEventTime(TBData::EventGiant) * 2.f, 0.f, 1.f)) : 200.f;
	const bool bRight = Game->IsFacingRight();
	const float Tilt = bDead ? FMath::Sin(Time * 9.f) * 12.f : 0.f;
	const FLinearColor Tint = Game->GetSmokeTime() > 0.f || Game->GetStormTime() > 0.f ? FLinearColor(0.6f, 0.7f, 0.9f, 0.4f) : (Game->GetHurtFlash() > 0.f ? FLinearColor(1.f, 0.6f, 0.6f, 1.f) : Gray(1.f));
	const FVector2D BodySize(Size * StretchX * Scale, Size * StretchY * Scale);

	// stopy na obrazku są na wysokości 238/256
	if (Game->GetHolyShieldTime() > 0.f)
	{
		const float Fade = FMath::Min(1.f, Game->GetHolyShieldTime() / 0.5f);
		DrawSprite(Art(TEXT("fx_glow")), Feet - FVector2D(0.f, BodySize.Y * 0.42f), FVector2D(BodySize.X, BodySize.Y) * 1.2f, FVector2D(0.5f, 0.5f), false, 0.f,
			Srgb(255, 220, 120, 0.35f * Fade), SE_BLEND_Additive);
	}
	if (DrawBeastForm(Feet, BodySize))
	{
		return;
	}
	DrawMoralAura(Feet, BodySize);
	// mina: nokaut, okrzyk przy ciosie albo wzrok wędrujący za kursorem
	const float LookY = Game->GetAimDirection().Y;
	const TCHAR* Face = bDead ? TEXT("x") : ((bAttacking || Game->IsChargingAttack()) ? TEXT("a") : (LookY > 0.5f ? TEXT("u") : (LookY < -0.5f ? TEXT("d") : nullptr)));
	// ręce: ciało lekko idzie za ciosem, a dalsza ręka chowa się za tułowiem
	const FVector2D Aim = Game->GetAimDirection();
	FTBArmView View;
	View.BodySize = BodySize;
	View.Frame = Frame;
	View.bRight = bRight;
	View.Aim = FMath::RadiansToDegrees(FMath::Atan2(-Aim.Y, bRight ? Aim.X : -Aim.X));
	View.Attack = 1.f - FMath::Clamp(Game->GetAttackAnimTime() / FMath::Max(0.05f, Game->GetAttackAnimMax()), 0.f, 1.f);
	View.Charge = Game->IsChargingAttack() ? FMath::Max(0.01f, Game->GetAttackCharge()) : 0.f;
	View.Reload = FMath::Clamp(Game->GetAttackCooldownRatio(), 0.f, 1.f);
	View.Power = bAttacking ? Game->GetAttackPower() : 0.f;
	View.Spin = Game->GetActiveSpecial() == TBData::Axe ? -Game->GetSpinAngle() - 0.01f : 0.f;
	View.Tint = Tint;
	const bool bArms = !bDead && !bFullBody;
	const FVector2D Lean(ChargeShake * Scale + (bArms ? ArmLunge(View) * (bRight ? 1.f : -1.f) * BodySize.X / 256.f : 0.f), 0.f);
	View.Feet = Feet + Lean;
	bOwnBackArm = false;
	if (bArms)
	{
		DrawBackArm(View);
	}
	{
		// peleryna z tkaniny: przypięta do karku tej klatki
		const int32 Worn = EquippedLook(TBData::Chest);
		const FLinearColor Dye = Game->GetCurrentClass() > 0 ? ClassColor(Game->GetCurrentClass()) : Srgb(235, 60, 56);
		const FVector2D Spot = HeroShoulder(Frame);
		const bool bLying = bDead || Game->GetSplatTime() > 0.f;
		bOwnCape = !bLying;
		if (bOwnCape)
		{
			DrawCape(View.Feet + FVector2D((bRight ? 1.f : -1.f) * (Spot.X - 30.f) * BodySize.X / 256.f, (Spot.Y - 6.f) * BodySize.Y / 256.f), bRight ? 1.f : -1.f, FLinearColor(Dye.R * Tint.R, Dye.G * Tint.G, Dye.B * Tint.B, Tint.A),
				Worn == 1 || Worn == 2 || Worn == 6 || Worn == 8 || Worn == 9, BodySize.X / 256.f);
		}
	}
	DrawKnightLayers(Frame, View.Feet, BodySize, !bRight, Tilt, Tint, Face);
	bOwnBackArm = false;
	bOwnCape = false;
	if (!bDead && Game->IsBlocking() && Game->HasSecondBlade())
	{
		DrawBlockBlades(Feet, BodySize, bRight, Tint);
	}
	DrawMoralMarks(Feet, BodySize);
	DrawCharacterExtras(Feet, BodySize);
	if (!bDead && Game->GetPetTime() > 0.f)
	{
		DrawPetHand();
	}
	if (bDead || bFullBody)
	{
		return;
	}

	DrawFrontArm(View);
}

void ATBHUD::DrawCharacterExtras(const FVector2D& Feet, const FVector2D& BodySize)
{
	const FVector2D Head = Feet - FVector2D(0.f, BodySize.Y * 0.78f);

	// idealne parowanie: biały pierścień i błysk
	const float ParryAge = Time - Game->GetParryTime();
	if (ParryAge >= 0.f && ParryAge < 0.5f)
	{
		const float T = ParryAge / 0.5f;
		const FVector2D Chest = Feet - FVector2D(0.f, BodySize.Y * 0.4f);
		DrawSprite(Art(TEXT("fx_ring")), Chest, FVector2D(120.f + 420.f * T, 120.f + 420.f * T) * Scale, FVector2D(0.5f, 0.5f), false, 0.f,
			Srgb(255, 250, 210, 1.f - T), SE_BLEND_Additive);
		DrawSprite(Art(TEXT("fx_glow")), Chest, FVector2D(300.f, 300.f) * (1.f - T) * Scale, FVector2D(0.5f, 0.5f), false, 0.f,
			Srgb(255, 240, 180, 0.8f * (1.f - T)), SE_BLEND_Additive);
	}
	// blok: łuk energii przed tarczą; w oknie parowania jaśniejszy i złoty
	if (Game->IsBlocking())
	{
		const float Dir = Game->IsFacingRight() ? 1.f : -1.f;
		const float Age = Time - Game->GetBlockStartTime();
		const bool bParry = Age < Game->GetParryWindow();
		const float Grow = FMath::Min(1.f, Age / 0.08f);
		const float Flicker = 0.85f + 0.15f * FMath::Sin(Time * 23.f);
		const FVector2D ArcPos = Feet + FVector2D(Dir * BodySize.X * 0.3f, -BodySize.Y * 0.44f);
		const FVector2D ArcSize = FVector2D(105.f, 140.f) * (bParry ? 1.15f : 1.f) * (0.6f + 0.4f * Grow) * (BodySize.Y / (200.f * Scale)) * Scale;
		DrawSprite(Art(TEXT("fx_shield")), ArcPos, ArcSize, FVector2D(0.5f, 0.5f), !Game->IsFacingRight(), 0.f,
			bParry ? Srgb(255, 235, 150, Flicker) : Srgb(130, 200, 255, 0.7f * Flicker), SE_BLEND_Additive);
		if (bParry)
		{
			DrawSprite(Art(TEXT("fx_glow")), ArcPos, ArcSize * 1.4f, FVector2D(0.5f, 0.5f), false, 0.f, Srgb(255, 230, 140, 0.35f), SE_BLEND_Additive);
		}
	}

	// słup światła po awansie na poziom
	const float LevelAge = Time - Game->GetLevelUpTime();
	if (LevelAge >= 0.f && LevelAge < 1.6f)
	{
		const float Alpha = FMath::Clamp(FMath::Min(LevelAge * 5.f, (1.6f - LevelAge) * 1.5f), 0.f, 1.f);
		DrawSprite(Art(TEXT("fx_ray")), Feet + FVector2D(0.f, 20.f * Scale), FVector2D(220.f * (0.6f + 0.4f * Alpha), 900.f) * Scale, FVector2D(0.5f, 1.f), false, 0.f,
			Srgb(255, 230, 150, Alpha), SE_BLEND_Additive);
		DrawTextShadowed(FString::Printf(TEXT("POZIOM %d!"), Game->GetLevel()), Feet.X, Feet.Y - (300.f + LevelAge * 60.f) * Scale, 1.6f,
			Srgb(255, 225, 110, Alpha), true);
	}

	// pasek mocnego ataku
	if (Game->IsChargingAttack())
	{
		const float Ratio = Game->GetAttackCharge();
		const float W = 110.f * Scale;
		const float H = 12.f * Scale;
		const float X = Feet.X - W * 0.5f;
		const float Y = Feet.Y + 30.f * Scale;
		DrawRectColor(X - 2.f * Scale, Y - 2.f * Scale, W + 4.f * Scale, H + 4.f * Scale, FLinearColor(0.f, 0.f, 0.f, 0.7f), FLinearColor(0.f, 0.f, 0.f, 0.7f));
		const FLinearColor Fill = Ratio >= 1.f ? Srgb(255, 215, 90) : Srgb(110, 190, 255);
		DrawRectColor(X, Y, W * Ratio, H, Fill, Fill * 0.7f);
		if (Ratio >= 1.f)
		{
			DrawTextShadowed(TEXT("PUŚĆ!"), Feet.X, Y + 14.f * Scale, 0.8f, Srgb(255, 230, 140, 0.7f + 0.3f * FMath::Sin(Time * 14.f)), true);
		}
	}

	// pasek ładowania skoku
	if (Game->IsChargingJump())
	{
		const float Ratio = Game->GetChargeRatio();
		const float W = 90.f * Scale;
		const float H = 12.f * Scale;
		const float X = Feet.X - W * 0.5f;
		const float Y = Feet.Y + 12.f * Scale;
		DrawRectColor(X - 2.f * Scale, Y - 2.f * Scale, W + 4.f * Scale, H + 4.f * Scale, FLinearColor(0.f, 0.f, 0.f, 0.7f), FLinearColor(0.f, 0.f, 0.f, 0.7f));
		const FLinearColor Fill = Ratio > 0.95f ? FLinearColor(1.f, 0.9f, 0.3f, 1.f) : FLinearColor(0.3f + 0.7f * Ratio, 0.8f - 0.3f * Ratio, 1.f - 0.8f * Ratio, 1.f);
		DrawRectColor(X, Y, W * Ratio, H, Fill, FLinearColor(Fill.R * 0.75f, Fill.G * 0.75f, Fill.B * 0.75f, 1.f));
	}

	// gwiazdki nad głową po twardym upadku
	if (Game->GetSplatTime() > 0.f)
	{
		const FVector2D StarCenter = Feet - FVector2D(0.f, 50.f * Scale);
		for (int32 Index = 0; Index < 4; ++Index)
		{
			const float A = Time * 6.f + Index * PI * 0.5f;
			const FVector2D Pos = StarCenter + FVector2D(FMath::Cos(A) * 46.f, FMath::Sin(A) * 14.f) * Scale;
			DrawSprite(Art(TEXT("fx_glow")), Pos, FVector2D(26.f, 26.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f,
				FLinearColor(1.f, 0.9f, 0.3f, 0.9f), SE_BLEND_Additive);
			DrawTextShadowed(TEXT("*"), Pos.X, Pos.Y - 14.f * Scale, 0.9f, FLinearColor(1.f, 0.95f, 0.5f, 1.f), true);
		}
	}

	// drzemka
	if (Game->GetIdleTime() > 12.f && Game->IsPlayerGrounded())
	{
		for (int32 Index = 0; Index < 3; ++Index)
		{
			const float T = FMath::Fmod(Time * 0.5f + Index / 3.f, 1.f);
			const FVector2D Pos = Head + FVector2D(30.f + T * 40.f, 30.f - T * 90.f) * Scale;
			DrawTextShadowed(TEXT("z"), Pos.X, Pos.Y, 0.7f + T * 0.6f, FLinearColor(0.9f, 0.95f, 1.f, 1.f - T), true);
		}
	}

	// dymek z tekstem
	DrawSpeechBubble(Game->GetSpeech(), Game->GetSpeechAge(), Head - FVector2D(0.f, 20.f * Scale));
}

void ATBHUD::DrawSpeechBubble(const FString& Text, float Age, const FVector2D& Tail)
{
	const float SpeechDuration = FMath::Max(2.2f, 1.2f + 0.055f * Text.Len());   // dłuższy żart wisi dłużej
	if (Text.IsEmpty() || Age < 0.f || Age >= SpeechDuration)
	{
		return;
	}
	const float Pop = FMath::Min(1.f, Age / 0.12f);
	const float Alpha = FMath::Clamp((SpeechDuration - Age) / 0.4f, 0.f, 1.f);
	float TextW = 0.f;
	float TextH = 0.f;
	MeasureText(Text, TextW, TextH, 0.85f * Scale * TextMul);
	const float BubbleW = FMath::Max(150.f * Scale, TextW + 60.f * Scale) * (0.7f + 0.3f * Pop);
	const float BubbleH = (52.f + 30.f * TextMul) * Scale * (0.7f + 0.3f * Pop);
	const float Half = FMath::Min(BubbleW * 0.5f + 8.f * Scale, Canvas->ClipX * 0.5f);
	const FVector2D Spot(FMath::Clamp(static_cast<float>(Tail.X), Half, Canvas->ClipX - Half), Tail.Y);   // dymek nie wychodzi za ekran
	DrawSprite(Art(TEXT("ui_bubble")), Spot, FVector2D(BubbleW, BubbleH), FVector2D(0.5f, 1.f), false, 0.f, FLinearColor(1.f, 1.f, 1.f, Alpha));
	const float TextY = Spot.Y - BubbleH * 0.62f - TextH * 0.5f;
	DrawPixelText(Text, Spot.X - TextW * 0.5f, TextY, 0.85f * Scale * TextMul, FLinearColor(0.12f, 0.1f, 0.18f, Alpha), false);
}

void ATBHUD::DrawMobSpeech()
{
	if (Game->GetMobSpeechAge() > 5.f || Game->GetMobSpeech().IsEmpty())
	{
		return;
	}
	const float WalkR = Game->GetWalkRadius();
	const int32 Id = Game->GetMobSpeechId();
	if (Id < 0)
	{
		if (Game->IsBossActive())
		{
			const float Phi = ATBTowerGame::AngleDelta(CameraAngle, Game->GetBoss().Angle);
			if (FMath::Cos(Phi) > 0.05f)
			{
				DrawSpeechBubble(Game->GetMobSpeech(), Game->GetMobSpeechAge(), Project(WalkR, Phi, Game->GetBoss().Height + 330.f));
			}
		}
		return;
	}
	for (const FTBEnemy& Enemy : Game->GetEnemies())
	{
		const float Phi = ATBTowerGame::AngleDelta(CameraAngle, Enemy.Angle);
		if (Enemy.Id == Id && !Enemy.bDead && FMath::Cos(Phi) > 0.15f)
		{
			DrawSpeechBubble(Game->GetMobSpeech(), Game->GetMobSpeechAge(), Project(WalkR, Phi, Enemy.Height + (Game->IsInRoom() && Enemy.Id == Game->GetRoomBossId() ? 320.f : 215.f)));
			return;
		}
	}
}

void ATBHUD::DrawHook()
{
	if (Game->GetHookState() == 0)
	{
		return;
	}
	const float WalkR = Game->GetWalkRadius();
	const FVector2D Hand = Project(WalkR + 12.f, ATBTowerGame::AngleDelta(CameraAngle, Game->GetPlayerAngle()), Game->GetPlayerHeight() + 92.f);
	const FVector2D Tip = Project(WalkR + 12.f, ATBTowerGame::AngleDelta(CameraAngle, Game->GetHookTipAngle()), Game->GetHookTipHeight());
	const FVector2D Delta = Tip - Hand;
	const float Length = static_cast<float>(Delta.Size());
	if (Length < 2.f)
	{
		return;
	}
	const float Angle = FMath::RadiansToDegrees(FMath::Atan2(Delta.Y, Delta.X));
	// lina lekko faluje, gdy leci
	const int32 Segments = 12;
	FVector2D Prev = Hand;
	const FVector2D Normal(-Delta.Y / Length, Delta.X / Length);
	for (int32 Index = 1; Index <= Segments; ++Index)
	{
		const float T = static_cast<float>(Index) / Segments;
		const float Wave = Game->GetHookState() == 1 ? FMath::Sin(T * PI * 3.f + Time * 30.f) * 6.f * (1.f - T) * Scale : 0.f;
		const FVector2D P = Hand + Delta * T + Normal * Wave;
		const FVector2D D = P - Prev;
		const float SegAngle = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
		DrawSprite(Art(TEXT("white")), (P + Prev) * 0.5f, FVector2D(static_cast<float>(D.Size()) + 1.f, 7.f * Scale), FVector2D(0.5f, 0.5f), false, SegAngle, Srgb(40, 26, 18));
		DrawSprite(Art(TEXT("white")), (P + Prev) * 0.5f, FVector2D(static_cast<float>(D.Size()) + 1.f, 4.f * Scale), FVector2D(0.5f, 0.5f), false, SegAngle, Srgb(176, 128, 74));
		Prev = P;
	}
	DrawSprite(Art(TEXT("proj_hook")), Tip, FVector2D(56.f, 56.f) * Scale, FVector2D(0.5f, 0.6f), false, Angle + 90.f);
}

void ATBHUD::DrawBoss()
{
	if (!Game->IsBossActive())
	{
		return;
	}
	const FTBBoss& Boss = Game->GetBoss();
	const float Phi = ATBTowerGame::AngleDelta(CameraAngle, Boss.Angle);
	const float Facing = FMath::Cos(Phi);
	if (Facing < 0.05f)
	{
		return;
	}
	const FVector2D Pos = Project(Game->GetWalkRadius(), Phi, Boss.Height);
	const FVector2D FloorPos = Project(Game->GetWalkRadius(), Phi, Boss.Floor * Game->FloorSpacing);

	const TCHAR* Frame = TEXT("boss_rat_0");
	FVector2D Size(330.f, 264.f);
	FVector2D Pivot(0.5f, 244.f / 256.f);
	FString GreatFrame;
	if (GreatBossFrame(Boss, GreatFrame, Size, Pivot))
	{
		Frame = *GreatFrame;
	}
	else if (Boss.Type == TBData::RatKing)
	{
		const bool bAngry = Boss.State == 1 || (Boss.State == 2 && Boss.Attack == 0);
		Frame = bAngry ? TEXT("boss_rat_1") : TEXT("boss_rat_0");
	}
	else if (Boss.Type == TBData::StoneGolem)
	{
		Frame = Boss.State == 1 ? TEXT("boss_golem_1") : ((Boss.State == 3 && Boss.Attack == 1) ? TEXT("boss_golem_2") : TEXT("boss_golem_0"));
		Size = FVector2D(340.f, 340.f);
		Pivot = FVector2D(0.5f, 306.f / 320.f);
	}
	else if (Boss.Type == TBData::FrostKnight)
	{
		Frame = Boss.State == 1 || Boss.State == 2 ? TEXT("boss_frost_2") : (Boss.State == 3 && Boss.Attack != 0 ? TEXT("boss_frost_3") : (FMath::Fmod(Time, 0.5f) < 0.25f ? TEXT("boss_frost_0") : TEXT("boss_frost_1")));
		Size = FVector2D(300.f, 317.f);
		Pivot = FVector2D(0.5f, 74.f / 76.f);
		DrawSprite(Art(TEXT("fx_glow")), Pos - FVector2D(0.f, 150.f * Scale), FVector2D(480.f, 480.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Srgb(120, 210, 255, 0.35f), SE_BLEND_Additive);
	}
	else if (Boss.Type == TBData::BeastWarlock)
	{
		const bool bBeast = Boss.Health < Boss.MaxHealth * 0.5f;   // w połowie życia zmienia się w bestię
		const bool bAct = Boss.State == 1 || Boss.State == 2;
		Frame = bBeast ? (bAct ? TEXT("boss_lock_3") : TEXT("boss_lock_2")) : (bAct ? TEXT("boss_lock_1") : TEXT("boss_lock_0"));
		Size = bBeast ? FVector2D(360.f, 380.f) : FVector2D(290.f, 306.f);
		Pivot = FVector2D(0.5f, 74.f / 76.f);
		DrawSprite(Art(TEXT("fx_glow")), Pos - FVector2D(0.f, 150.f * Scale), FVector2D(500.f, 500.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Srgb(210, 50, 230, 0.4f), SE_BLEND_Additive);
	}
	else if (Boss.Type == TBData::Footballer)
	{
		const bool bDown = Boss.State == 3 && Boss.Attack == 1;
		Frame = bDown ? TEXT("boss_foot_3") : (Boss.State == 1 || Boss.State == 2 || (Boss.State == 3 && Boss.StateTime > 0.45f) ? TEXT("boss_foot_2")
			: (FMath::Fmod(Time, 0.36f) < 0.18f ? TEXT("boss_foot_0") : TEXT("boss_foot_1")));
		Size = FVector2D(250.f, 297.f);
		Pivot = FVector2D(0.5f, 74.f / 76.f);
		if (Boss.State == 1)
		{
			// piłka czeka przy nodze
			const float Side = Boss.bFacingRight ? 1.f : -1.f;
			DrawSprite(Art(TEXT("proj_ball")), FloorPos + FVector2D(Side * 96.f, -28.f) * Scale, FVector2D(58.f, 58.f) * Scale, FVector2D(0.5f, 0.5f), false, Time * 200.f);
		}
	}
	else if (Boss.Type == TBData::Sphinx)
	{
		Frame = FMath::Fmod(Time, 1.6f) < 0.8f ? TEXT("sphinx_0") : TEXT("sphinx_1");
		Size = FVector2D(400.f, 333.f);
		Pivot = FVector2D(0.5f, 1.f);
		DrawSprite(Art(TEXT("fx_glow")), Pos - FVector2D(0.f, 160.f * Scale), FVector2D(520.f, 420.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Srgb(255, 200, 90, 0.3f), SE_BLEND_Additive);
	}
	else
	{
		Frame = Boss.State == 1 ? TEXT("boss_witch_1") : TEXT("boss_witch_0");
		Size = FVector2D(250.f, 250.f);
		Pivot = FVector2D(0.5f, 0.5f);
		DrawSprite(Art(TEXT("fx_glow")), Pos, FVector2D(420.f, 420.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Srgb(170, 90, 255, 0.35f), SE_BLEND_Additive);
	}

	// cień na arenie (prawdziwy zegarmistrz ma go zawsze wyraźny)
	DrawSprite(Art(TEXT("fx_blob")), FloorPos, FVector2D(Size.X * 0.8f, 46.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FLinearColor(0, 0, 0, 0.45f));

	const bool bFlip = !Boss.bFacingRight;
	const float Light = 0.6f + 0.4f * Facing;
	const FTBBend Bend = BossBend(Boss, Size);
	DrawSpriteBent(Art(Frame), Pos, Size * Scale, Pivot, bFlip, 0.f, Gray(Light), Bend);

	// zapowiedź ataku: boss błyska (czas na unik!)
	if (Boss.State == 1)
	{
		const float Pulse = 0.3f + 0.3f * FMath::Sin(Time * 30.f);
		DrawSpriteBent(Art(Frame), Pos, Size * Scale, Pivot, bFlip, 0.f, FLinearColor(1.f, 0.4f, 0.3f, Pulse), Bend, SE_BLEND_Additive);
	}
	if (Boss.HitFlash > 0.f)
	{
		DrawSpriteBent(Art(Frame), Pos, Size * Scale, Pivot, bFlip, 0.f, Gray(1.f, FMath::Min(1.f, Boss.HitFlash / 0.12f)), Bend, SE_BLEND_Additive);
	}
	DrawBossMarks(Boss, Pos, FloorPos, Size);
}

void ATBHUD::DrawBossEffects()
{
	const float WalkR = Game->GetWalkRadius();

	// fale uderzeniowe
	for (const FTBShockwave& Wave : Game->GetShockwaves())
	{
		const float Phi = ATBTowerGame::AngleDelta(CameraAngle, Wave.Angle);
		if (FMath::Cos(Phi) < 0.05f)
		{
			continue;
		}
		const FVector2D Pos = Project(WalkR, Phi, Wave.Floor * Game->FloorSpacing);
		const float Alpha = FMath::Clamp(Wave.Life * 2.f, 0.f, 1.f);
		DrawSprite(Art(TEXT("fx_glow")), Pos, FVector2D(150.f, 70.f) * Scale, FVector2D(0.5f, 0.75f), false, 0.f, Srgb(255, 150, 60, 0.9f * Alpha), SE_BLEND_Additive);
		DrawSprite(Art(TEXT("fx_glow")), Pos, FVector2D(70.f, 34.f) * Scale, FVector2D(0.5f, 0.8f), false, 0.f, Srgb(255, 240, 200, Alpha), SE_BLEND_Additive);
		DrawSprite(Art(TEXT("fx_slash")), Pos + FVector2D(0.f, -20.f * Scale), FVector2D(70.f, 70.f) * Scale, FVector2D(0.5f, 0.5f), Wave.Direction < 0.f,
			-90.f, Srgb(255, 200, 120, 0.7f * Alpha), SE_BLEND_Additive);
	}

	// pioruny: najpierw czerwony krąg ostrzeżenia, potem uderzenie
	for (const FTBHazard& Strike : Game->GetHazards())
	{
		const float Phi = ATBTowerGame::AngleDelta(CameraAngle, Strike.Angle);
		if (FMath::Cos(Phi) < 0.05f)
		{
			continue;
		}
		const FVector2D Pos = Project(WalkR, Phi, Strike.Floor * Game->FloorSpacing);
		if (!Strike.bStruck)
		{
			const float Urgency = FMath::Clamp(1.f - Strike.Timer / 1.2f, 0.f, 1.f);
			const float Pulse = 0.5f + 0.5f * FMath::Sin(Time * (10.f + 20.f * Urgency));
			DrawSprite(Art(TEXT("fx_ring")), Pos, FVector2D(170.f, 50.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f,
				Srgb(255, 60, 50, 0.35f + 0.5f * Urgency * Pulse), SE_BLEND_Additive);
		}
		else
		{
			const float A = FMath::Clamp(Strike.StrikeTime / 0.3f, 0.f, 1.f);
			if (Strike.Style == 3)   // słup ognia smoka
			{
				DrawSprite(Art(A > 0.5f ? TEXT("prop_flame_0") : TEXT("prop_flame_1")), Pos + FVector2D(0.f, 6.f * Scale), FVector2D(130.f, 330.f * (0.4f + 0.6f * A)) * Scale, FVector2D(0.5f, 1.f));
				DrawSprite(Art(TEXT("fx_glow")), Pos - FVector2D(0.f, 90.f * Scale), FVector2D(340.f, 340.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Srgb(255, 120, 40, A), SE_BLEND_Additive);
				continue;
			}
			if (Strike.Style == 4)   // placek z nieba
			{
				DrawSprite(Art(TEXT("prop_splat")), Pos + FVector2D(0.f, 6.f * Scale), FVector2D(150.f, 60.f) * Scale, FVector2D(0.5f, 1.f), false, 0.f, Gray(1.f, FMath::Min(1.f, A * 2.f)));
				continue;
			}
			if (Strike.Style > 0)
			{
				const float Side = Strike.Style == 1 ? 270.f : 330.f;
				DrawSheet(AnimArt(Strike.Style == 1 ? static_cast<int32>(TBData::Quake) : static_cast<int32>(TBData::AnimRitual)), 0.15f + 0.75f * (1.f - A), Pos - FVector2D(0.f, Side * (Strike.Style == 1 ? 0.4f : 0.37f) * Scale),
					FVector2D(Side, Side) * Scale, 0.f, Strike.Style == 1 ? FLinearColor(0.7f, 1.3f, 2.2f, 1.f) : FLinearColor(1.5f, 0.5f, 0.7f, 1.f));
				continue;
			}
			DrawRectColor(Pos.X - 12.f * Scale, 0.f, 24.f * Scale, Pos.Y, Srgb(200, 240, 255, 0.2f * A), Srgb(255, 255, 255, 0.95f * A));
			DrawSprite(Art(TEXT("fx_glow")), Pos, FVector2D(260.f, 260.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Srgb(180, 220, 255, A), SE_BLEND_Additive);
		}
	}

	// bariera nad areną
	if (Game->IsBossActive())
	{
		const float BarrierY = Project(Game->TowerRadius + Game->LedgeDepth, 0.f, Game->GetBarrierHeight() + 160.f).Y;
		const float Pulse = 0.5f + 0.2f * FMath::Sin(Time * 4.f);
		DrawRectColor(0.f, BarrierY - 30.f * Scale, Canvas->ClipX, 30.f * Scale, Srgb(170, 90, 255, 0.f), Srgb(190, 120, 255, Pulse));
		DrawRectColor(0.f, BarrierY, Canvas->ClipX, 10.f * Scale, Srgb(230, 200, 255, Pulse), Srgb(170, 90, 255, 0.f));
	}
}

void ATBHUD::DrawChests()
{
	const float WalkR = Game->GetWalkRadius();
	for (const FTBChest& Chest : Game->GetChests())
	{
		const float Top = Chest.Floor * Game->FloorSpacing;
		if (FMath::Abs(Top - CameraHeight) > ATBTowerGame::ViewHalfHeight + 200.f)
		{
			continue;
		}
		const float Phi = ATBTowerGame::AngleDelta(CameraAngle, Chest.Angle);
		const float Facing = FMath::Cos(Phi);
		if (Facing < 0.1f)
		{
			continue;
		}
		const FVector2D Pos = Project(WalkR + 10.f, Phi, Top);
		if (Chest.bLegendary)
		{
			if (!Chest.bOpened)
			{
				const float Pulse = 0.6f + 0.4f * FMath::Sin(Time * 3.f + Chest.Angle * 10.f);
				DrawSprite(Art(TEXT("fx_glow")), Pos + FVector2D(0.f, -50.f * Scale), FVector2D(300.f, 300.f) * Scale, FVector2D(0.5f, 0.5f),
					false, 0.f, Srgb(255, 150, 40, 0.5f * Pulse), SE_BLEND_Additive);
				DrawSprite(Art(TEXT("fx_ray")), Pos + FVector2D(0.f, 10.f * Scale), FVector2D(120.f, 420.f) * Scale, FVector2D(0.5f, 1.f), false, 0.f,
					Srgb(255, 190, 80, 0.35f * Pulse), SE_BLEND_Additive);
				for (int32 Spark = 0; Spark < 4; ++Spark)
				{
					const float A = Time * 1.7f + Spark * PI * 0.5f;
					const FVector2D SparkPos = Pos + FVector2D(FMath::Cos(A) * 80.f, -60.f + FMath::Sin(A * 1.3f) * 40.f) * Scale;
					DrawSprite(Art(TEXT("fx_glow")), SparkPos, FVector2D(24.f, 24.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Srgb(255, 230, 150, 0.9f), SE_BLEND_Additive);
				}
				DrawTextShadowed(TEXT("LEGENDARNA SKRZYNIA"), Pos.X, Pos.Y - 170.f * Scale, 0.7f, Srgb(255, 200, 90, Facing), true);
			}
			DrawSprite(Art(Chest.bOpened ? TEXT("chest_legend_1") : TEXT("chest_legend_0")), Pos, FVector2D(150.f, 131.f) * Scale,
				FVector2D(0.5f, 134.f / 140.f), false, 0.f, Gray(0.6f + 0.4f * Facing));
			continue;
		}
		const float ChestScale = Chest.bBossReward ? 1.5f : 1.f;
		if (!Chest.bOpened)
		{
			const float Pulse = 0.25f + 0.15f * FMath::Sin(Time * 4.f + Chest.Angle * 10.f);
			DrawSprite(Art(TEXT("fx_glow")), Pos + FVector2D(0.f, -40.f * Scale), FVector2D(180.f, 180.f) * ChestScale * Scale, FVector2D(0.5f, 0.5f),
				false, 0.f, Srgb(255, 220, 120, Pulse), SE_BLEND_Additive);
		}
		DrawSprite(Art(Chest.bOpened ? TEXT("chest_1") : TEXT("chest_0")), Pos, FVector2D(110.f, 96.f) * ChestScale * Scale,
			FVector2D(0.5f, 104.f / 112.f), false, 0.f, Gray(0.6f + 0.4f * Facing));
	}
}

void ATBHUD::DrawPickups()
{
	const float WalkR = Game->GetWalkRadius();
	for (const FTBPickup& Pickup : Game->GetPickups())
	{
		const float Phi = ATBTowerGame::AngleDelta(CameraAngle, Pickup.Angle);
		if (FMath::Cos(Phi) < 0.1f)
		{
			continue;
		}
		const float Bob = FMath::Sin(Time * 3.f + Pickup.Seed) * 8.f;
		const FVector2D Pos = Project(WalkR + 10.f, Phi, Pickup.Height + Bob);
		const float Blink = Pickup.Life < 3.f ? (FMath::Fmod(Pickup.Life, 0.3f) < 0.15f ? 0.35f : 1.f) : 1.f;
		if (Pickup.Type >= 2)
		{
			const FString Icon = Pickup.Type == 2 ? FString(TEXT("fx_coin")) : (Pickup.Type == 3 ? FString(TEXT("icon_chicken")) : FString::Printf(TEXT("icon_energy_%d"), static_cast<int32>(Pickup.Variant)));
			const float Turn = Pickup.Type == 2 ? 0.f : Time * (Pickup.FallSpeed > 0.f ? 160.f : 0.f) + Pickup.Seed * 40.f;
			const float Thin = Pickup.Type == 2 ? FMath::Max(0.2f, FMath::Abs(FMath::Cos(Time * 6.f + Pickup.Seed))) : 1.f;
			const float IconSize = Pickup.Type == 2 ? 46.f : 70.f;
			DrawSprite(Art(TEXT("fx_glow")), Pos, FVector2D(120.f, 120.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Pickup.Type == 4 ? Srgb(120, 240, 255, 0.55f * Blink) : Srgb(255, 210, 90, 0.4f * Blink), SE_BLEND_Additive);
			DrawSprite(Art(*Icon), Pos, FVector2D(IconSize * Thin, IconSize) * Scale, FVector2D(0.5f, 0.5f), false, Turn, Gray(1.f, Blink));
			continue;
		}
		const bool bPotion = Pickup.Type == 1;
		DrawSprite(Art(TEXT("fx_glow")), Pos, FVector2D(110.f, 110.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f,
			bPotion ? Srgb(255, 120, 160, 0.5f * Blink) : Srgb(255, 90, 90, 0.45f * Blink), SE_BLEND_Additive);
		DrawSprite(Art(bPotion ? TEXT("icon_potion") : TEXT("ui_heart")), Pos, FVector2D(54.f, 54.f) * Scale, FVector2D(0.5f, 0.5f), false,
			FMath::Sin(Time * 2.f + Pickup.Seed) * 10.f, Gray(1.f, Blink));
	}
}

void ATBHUD::DrawMist()
{
	// Fioletowa mgła od dołu: górna krawędź falująca, niżej gęsta.
	const float MistY = Project(Game->TowerRadius + Game->LedgeDepth, 0.f, Game->GetMistHeight()).Y;
	if (MistY > Canvas->ClipY + 150.f * Scale)
	{
		return;
	}
	const bool bLava = Game->GetZone() == TBData::ZoneLava;   // w strefie lawy zamiast mgły podnosi się lawa
	FTBArt* Mist = Art(TEXT("fx_mist"));
	const float BandH = 256.f * Scale;
	const float Top = MistY - 150.f * Scale;
	if (Mist)
	{
		DrawTiledLayer(Mist, Top - 30.f * Scale, BandH, CameraAngle * SeamlessParallax(Mist->GetSizeX(), 6) - Time * 25.f, bLava ? FLinearColor(2.4f, 0.7f, 0.1f, 0.6f) : Gray(1.f, 0.55f));
		DrawTiledLayer(Mist, Top, BandH, CameraAngle * SeamlessParallax(Mist->GetSizeX(), 9) + Time * 40.f, bLava ? FLinearColor(2.2f, 0.5f, 0.05f, 0.95f) : Gray(1.f, 0.9f));
	}
	const float Solid = Top + BandH - 2.f;
	if (Solid < Canvas->ClipY)
	{
		DrawRectColor(0.f, Solid, Canvas->ClipX, Canvas->ClipY - Solid + 2.f, bLava ? Srgb(255, 120, 30, 0.97f) : Srgb(150, 90, 210, 0.95f), bLava ? Srgb(170, 30, 16, 0.99f) : Srgb(70, 30, 110, 0.98f));
	}
}

void ATBHUD::DrawAim()
{
	if (Game->IsMenuOpen() || Mode->IsGameOver())
	{
		return;
	}
	// Trzy kropki od postaci w stronę kursora.
	const float Phi = ATBTowerGame::AngleDelta(CameraAngle, Game->GetPlayerAngle());
	const FVector2D Chest = Project(Game->GetWalkRadius(), Phi, Game->GetPlayerHeight() + 82.f);
	const FVector2D Aim = Game->GetAimDirection();
	const FVector2D ScreenDir(Aim.X, -Aim.Y);
	for (int32 Index = 0; Index < 3; ++Index)
	{
		const float Distance = (70.f + Index * 32.f) * Scale;
		const float Alpha = 0.55f - Index * 0.13f;
		DrawSprite(Art(TEXT("fx_glow")), Chest + ScreenDir * Distance, FVector2D(26.f, 26.f) * Scale, FVector2D(0.5f, 0.5f),
			false, 0.f, Srgb(255, 240, 200, Alpha), SE_BLEND_Additive);
	}
}

void ATBHUD::DrawProjectiles()
{
	const float WalkR = Game->GetWalkRadius();
	for (const FTBProjectile& Shot : Game->GetProjectiles())
	{
		const float Phi = ATBTowerGame::AngleDelta(CameraAngle, Shot.Angle);
		if (FMath::Cos(Phi) < 0.05f)
		{
			continue;
		}
		const FVector2D Pos = Project(WalkR + 8.f, Phi, Shot.Height);
		const float ScreenAngle = FMath::RadiansToDegrees(FMath::Atan2(-Shot.VelocityY, Shot.VelocityT));
		const float K = Shot.bCharged ? 1.8f : 1.f;   // mocne pociski są większe i świecą
		if (Shot.bCharged && Shot.Type != 2)
		{
			DrawSprite(Art(TEXT("fx_glow")), Pos, FVector2D(120.f, 120.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Srgb(140, 200, 255, 0.7f), SE_BLEND_Additive);
		}
		switch (Shot.Type)
		{
		case 0:
			for (int32 Index = 3; Shot.Ammo > 0 && Index >= 0; --Index)
			{
				DrawAmmoGlow(Shot.Ammo, Pos - FVector2D(Shot.VelocityT, -Shot.VelocityY).GetSafeNormal() * Index * 26.f * Scale, 0.9f - Index * 0.2f);
			}
			DrawStreak(Pos, FVector2D(Shot.VelocityT, -Shot.VelocityY).GetSafeNormal(), 150.f * K * Scale, 9.f * K * Scale, Gray(1.f, 0.5f));
			DrawSprite(Art(TEXT("proj_arrow")), Pos, FVector2D(84.f, 28.f) * K * Scale, FVector2D(0.7f, 0.5f), false, ScreenAngle);
			break;
		case 1:
			for (int32 Index = 3; Shot.Ammo > 0 && Index >= 0; --Index)
			{
				DrawAmmoGlow(Shot.Ammo, Pos - FVector2D(Shot.VelocityT, -Shot.VelocityY).GetSafeNormal() * Index * 26.f * Scale, 0.9f - Index * 0.2f);
			}
			DrawStreak(Pos, FVector2D(Shot.VelocityT, -Shot.VelocityY).GetSafeNormal(), 150.f * K * Scale, 9.f * K * Scale, Gray(1.f, 0.5f));
			DrawSprite(Art(TEXT("proj_bolt")), Pos, FVector2D(100.f, 30.f) * K * Scale, FVector2D(0.7f, 0.5f), false, ScreenAngle);
			break;
		case 2:
			DrawSprite(Art(TEXT("fx_glow")), Pos, FVector2D(110.f, 110.f) * K * Scale, FVector2D(0.5f, 0.5f), false, 0.f,
				FLinearColor(1.f, 0.45f, 0.1f, 0.9f), SE_BLEND_Additive);
			DrawSprite(Art(TEXT("fx_glow")), Pos, FVector2D(40.f, 40.f) * K * Scale, FVector2D(0.5f, 0.5f), false, 0.f,
				FLinearColor(1.f, 0.95f, 0.6f, 1.f), SE_BLEND_Additive);
			if (Shot.bCharged)  // ogon meteoru
			{
				for (int32 Index = 1; Index <= 4; ++Index)
				{
					const FVector2D Tail = Pos - FVector2D(Shot.VelocityT, -Shot.VelocityY).GetSafeNormal() * Index * 34.f * Scale;
					DrawSprite(Art(TEXT("fx_glow")), Tail, FVector2D(150.f, 150.f) * (1.f - Index * 0.18f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f,
						FLinearColor(1.f, 0.35f, 0.05f, 0.5f - Index * 0.1f), SE_BLEND_Additive);
				}
			}
			break;
		case 7:  // fala mocy
			DrawSprite(Art(TEXT("fx_slash")), Pos, FVector2D(190.f, 190.f) * Scale, FVector2D(0.5f, 0.5f), false, ScreenAngle, Srgb(120, 200, 255, 0.95f), SE_BLEND_Additive);
			DrawSprite(Art(TEXT("fx_glow")), Pos, FVector2D(170.f, 120.f) * Scale, FVector2D(0.5f, 0.5f), false, ScreenAngle, Srgb(160, 220, 255, 0.6f), SE_BLEND_Additive);
			break;
		case 6:  // bełt burzy
			DrawSprite(Art(TEXT("fx_glow")), Pos, FVector2D(260.f, 70.f) * Scale, FVector2D(0.6f, 0.5f), false, ScreenAngle, Srgb(120, 210, 255, 0.9f), SE_BLEND_Additive);
			DrawSprite(Art(TEXT("proj_bolt")), Pos, FVector2D(130.f, 40.f) * Scale, FVector2D(0.7f, 0.5f), false, ScreenAngle, Srgb(200, 240, 255));
			break;
		case 13:  // odłamek lodu
			DrawSprite(Art(TEXT("fx_glow")), Pos, FVector2D(120.f, 90.f) * Scale, FVector2D(0.5f, 0.5f), false, ScreenAngle, Srgb(120, 210, 255, 0.7f), SE_BLEND_Additive);
			DrawSprite(Art(TEXT("proj_shard")), Pos, FVector2D(76.f, 46.f) * Scale, FVector2D(0.5f, 0.5f), false, ScreenAngle);
			break;
		case 14:  // czaszka
			for (int32 Index = 0; Index < 3; ++Index)
			{
				const FVector2D Tail = Pos - FVector2D(Shot.VelocityT, -Shot.VelocityY).GetSafeNormal() * Index * 24.f * Scale;
				DrawSprite(Art(TEXT("fx_glow")), Tail, FVector2D(100.f, 100.f) * (1.f - Index * 0.22f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Srgb(200, 70, 255, 0.6f), SE_BLEND_Additive);
			}
			DrawSprite(Art(TEXT("proj_skull")), Pos, FVector2D(56.f, 56.f) * Scale, FVector2D(0.5f, 0.5f), Shot.VelocityT < 0.f, FMath::Sin(Time * 14.f) * 12.f);
			break;
		case 15:  // miecz światła
		{
			const FVector2D Way = FVector2D(Shot.VelocityT, -Shot.VelocityY).GetSafeNormal();
			const FVector2D Side(-Way.Y, Way.X);
			DrawSprite(Art(TEXT("fx_glow")), Pos, FVector2D(170.f, 80.f) * Scale, FVector2D(0.5f, 0.5f), false, ScreenAngle, Srgb(255, 225, 120, 0.8f), SE_BLEND_Additive);
			DrawLineQuad(Pos - Way * 42.f * Scale, Pos + Way * 42.f * Scale, 11.f * Scale, Srgb(255, 205, 80));
			DrawLineQuad(Pos - Way * 30.f * Scale, Pos + Way * 40.f * Scale, 5.f * Scale, Gray(1.f));
			DrawLineQuad(Pos - Way * 22.f * Scale - Side * 16.f * Scale, Pos - Way * 22.f * Scale + Side * 16.f * Scale, 7.f * Scale, Srgb(255, 160, 50));
			break;
		}
		case 12:  // piłka z ognistym ogonem
			for (int32 Index = 1; Index <= 3; ++Index)
			{
				const FVector2D Tail = Pos - FVector2D(Shot.VelocityT, -Shot.VelocityY).GetSafeNormal() * Index * 26.f * Scale;
				DrawSprite(Art(TEXT("fx_glow")), Tail, FVector2D(100.f, 100.f) * (1.f - Index * 0.2f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f,
					Shot.bFromPlayer ? Srgb(90, 220, 255, 0.5f) : Srgb(255, 130, 50, 0.5f), SE_BLEND_Additive);
			}
			DrawSprite(Art(TEXT("proj_ball")), Pos, FVector2D(64.f, 64.f) * Scale, FVector2D(0.5f, 0.5f), false, Time * (Shot.VelocityT > 0.f ? 620.f : -620.f));
			break;
		case 4:
			DrawSprite(Art(TEXT("proj_rock")), Pos, FVector2D(86.f, 86.f) * Scale, FVector2D(0.5f, 0.5f), false, Time * 300.f);
			break;
		case 8:
		case 9:
		case 10:
		{
			// granaty i bomba: kręcą się w locie, leżąc migają coraz szybciej
			const bool bIce = Shot.Type == 9;
			const bool bBomb = Shot.Type == 10;
			const float Spin = Shot.bResting ? 0.f : Time * (bBomb ? 420.f : 600.f);
			const float BlinkRate = Shot.Life < 0.6f ? 16.f : 6.f;
			const float Blink = 0.5f + 0.5f * FMath::Sin(Time * BlinkRate);
			const FLinearColor Warn = bIce ? Srgb(130, 210, 255, 0.4f + 0.4f * Blink) : Srgb(255, 90, 40, 0.35f + 0.45f * Blink);
			DrawSprite(Art(TEXT("fx_glow")), Pos, FVector2D(90.f, 90.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Warn, SE_BLEND_Additive);
			DrawSprite(Art(bBomb ? TEXT("proj_bomb") : (bIce ? TEXT("proj_icegrenade") : TEXT("proj_grenade"))), Pos, FVector2D(52.f, 52.f) * Scale,
				FVector2D(0.5f, 0.5f), false, Spin);
			if (!bIce)
			{
				const float Rad = FMath::DegreesToRadians(Spin - 60.f);
				DrawSprite(Art(TEXT("fx_glow")), Pos + FVector2D(FMath::Cos(Rad), FMath::Sin(Rad)) * 24.f * Scale, FVector2D(26.f, 26.f) * (0.7f + 0.5f * Blink) * Scale,
					FVector2D(0.5f, 0.5f), false, 0.f, Srgb(255, 220, 120, 0.95f), SE_BLEND_Additive);
			}
			break;
		}
		case 11:  // iskra
		{
			for (int32 Index = 0; Index < 4; ++Index)
			{
				const FVector2D Tail = Pos - FVector2D(Shot.VelocityT, -Shot.VelocityY).GetSafeNormal() * Index * 16.f * Scale;
				DrawSprite(Art(TEXT("fx_glow")), Tail, FVector2D(60.f, 60.f) * (1.f - Index * 0.2f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f,
					Srgb(150, 200, 255, 0.8f - Index * 0.18f), SE_BLEND_Additive);
			}
			DrawSprite(Art(TEXT("fx_glow")), Pos, FVector2D(26.f, 26.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Gray(1.f), SE_BLEND_Additive);
			break;
		}
		case 16:  // nóż
			DrawSprite(Art(TEXT("proj_knife")), Pos, FVector2D(64.f, 24.f) * Scale, FVector2D(0.5f, 0.5f), false, ScreenAngle);
			break;
		case 17:  // kropla ognia
			DrawSprite(Art(TEXT("fx_glow")), Pos, FVector2D(120.f, 120.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Srgb(255, 110, 30, 0.9f), SE_BLEND_Additive);
			DrawSprite(Art(TEXT("fx_glow")), Pos, FVector2D(48.f, 48.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Srgb(255, 240, 160), SE_BLEND_Additive);
			break;
		case 18:  // kula tajemna
			for (int32 Index = 0; Index < 5; ++Index)
			{
				const float A = Time * 6.f + Index * 1.26f;
				DrawSprite(Art(TEXT("fx_glow")), Pos + FVector2D(FMath::Cos(A), FMath::Sin(A)) * 56.f * Scale, FVector2D(50.f, 50.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Srgb(150, 210, 255, 0.9f), SE_BLEND_Additive);
			}
			DrawSprite(Art(TEXT("fx_glow")), Pos, FVector2D(240.f, 240.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Srgb(120, 90, 255, 0.8f), SE_BLEND_Additive);
			DrawSprite(Art(TEXT("proj_orb")), Pos, FVector2D(104.f, 104.f) * (1.f + 0.06f * FMath::Sin(Time * 12.f)) * Scale, FVector2D(0.5f, 0.5f), false, Time * 120.f);
			break;
		case 19:  // zębatka
			DrawSprite(Art(TEXT("proj_gear")), Pos, FVector2D(60.f, 60.f) * Scale, FVector2D(0.5f, 0.5f), false, Time * 500.f);
			break;
		case 21:  // jajko
			DrawSprite(Art(TEXT("proj_egg")), Pos, FVector2D(36.f, 44.f) * Scale, FVector2D(0.5f, 0.5f), false, Time * 260.f);
			break;
		case 20:  // mleko
			DrawSprite(Art(TEXT("proj_milk")), Pos, FVector2D(56.f, 40.f) * Scale, FVector2D(0.5f, 0.5f), false, ScreenAngle);
			break;
		case 5:
			DrawSprite(Art(TEXT("fx_glow")), Pos, FVector2D(90.f, 90.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f,
				Shot.bFromPlayer ? Srgb(120, 220, 255, 0.9f) : Srgb(190, 110, 255, 0.9f), SE_BLEND_Additive);
			DrawSprite(Art(TEXT("proj_orb")), Pos, FVector2D(44.f, 44.f) * Scale, FVector2D(0.5f, 0.5f));
			break;
		default:
			DrawSprite(Art(TEXT("proj_rock")), Pos, FVector2D(38.f, 38.f) * Scale, FVector2D(0.5f, 0.5f), false, Time * 540.f);
			break;
		}
	}
}

void ATBHUD::DrawParticles(bool bFront)
{
	FTBArt* Blob = Art(TEXT("fx_blob"));
	FTBArt* Glow = Art(TEXT("fx_glow"));
	for (const FTBParticle& P : Game->GetParticles())
	{
		const bool bIsFront = P.Type != 0 && P.Type != 5;
		if (bIsFront != bFront)
		{
			continue;
		}
		const float Phi = ATBTowerGame::AngleDelta(CameraAngle, P.Angle);
		if (FMath::Cos(Phi) < 0.f)
		{
			continue;
		}
		const float T = 1.f - P.Life / FMath::Max(0.01f, P.MaxLife);
		const float Size = FMath::Lerp(P.StartSize, P.EndSize, T) * Scale;
		const FVector2D Pos = Project(P.Radius, Phi, P.Height);
		FLinearColor Color = P.Color;
		Color.A *= 1.f - T;

		switch (P.Type)
		{
		case 0:  // kurz
			DrawSprite(Blob, Pos, FVector2D(Size, Size * 0.8f), FVector2D(0.5f, 0.5f), false, 0.f, Color);
			break;
		case 1:  // gwiazdka
			DrawSprite(Glow, Pos, FVector2D(Size, Size) * 2.f, FVector2D(0.5f, 0.5f), false, 0.f, Color, SE_BLEND_Additive);
			DrawSprite(Glow, Pos, FVector2D(Size, Size) * 0.5f, FVector2D(0.5f, 0.5f), false, 0.f, Gray(1.f, Color.A), SE_BLEND_Additive);
			break;
		case 2:  // moneta (kręci się)
		{
			const float Spin = FMath::Abs(FMath::Cos(P.Life * 14.f + P.Rotation));
			DrawSprite(Art(TEXT("fx_coin")), Pos, FVector2D(Size * FMath::Max(0.15f, Spin), Size), FVector2D(0.5f, 0.5f), false, 0.f,
				Gray(1.f, FMath::Min(1.f, P.Life * 3.f)));
			break;
		}
		case 3:  // cięcie
			DrawSprite(Art(TEXT("fx_slash")), Pos, FVector2D(Size, Size), FVector2D(0.5f, 0.5f), false, P.Rotation, Color, SE_BLEND_Additive);
			break;
		case 5:  // cień uniku
			DrawSprite(KnightArt(TEXT("knight_dash")), Pos, FVector2D(200.f, 200.f) * Scale, FVector2D(0.5f, 238.f / 256.f), P.Rotation < 0.f, 0.f,
				Color, SE_BLEND_Additive);
			break;
		case 6:  // ciało wroga odlatuje, kręcąc się
		{
			static const TCHAR* BodyFrames[TBData::EnemyTypeCount] = { TEXT("enemy_biter_2"), TEXT("enemy_archer_1"), TEXT("enemy_bat_0"), TEXT("enemy_slime_1"), TEXT("enemy_shield_2"), TEXT("enemy_bomber_0"), TEXT("enemy_ghost_2"), TEXT("enemy_spider_2"),
				TEXT("enemy_skeleton_2"), TEXT("enemy_imp_2"), TEXT("enemy_mimic_2"), TEXT("enemy_beetle_2"), TEXT("enemy_hog_3"), TEXT("enemy_mole_1"), TEXT("enemy_pumpkin_1"), TEXT("enemy_shaman_1"), TEXT("enemy_pigeon_0"), TEXT("enemy_gargoyle_2") };
			static const FVector2D BodySizes[TBData::EnemyTypeCount] = { FVector2D(138.f, 115.f), FVector2D(125.f, 150.f), FVector2D(150.f, 100.f), FVector2D(122.f, 100.f), FVector2D(140.f, 152.f), FVector2D(140.f, 152.f), FVector2D(130.f, 143.f), FVector2D(140.f, 94.f),
				FVector2D(130.f, 143.f), FVector2D(120.f, 108.f), FVector2D(125.f, 109.f), FVector2D(150.f, 109.f), FVector2D(140.f, 116.f), FVector2D(144.f, 136.f), FVector2D(136.f, 140.f), FVector2D(144.f, 152.f), FVector2D(148.f, 108.f), FVector2D(152.f, 160.f) };
			if (P.Sprite >= 200)
			{
				DrawSprite(Art(*FString::Printf(TEXT("guard%d_2"), P.Sprite - 200)), Pos, FVector2D(300.f, 300.f) * Scale, FVector2D(0.5f, 0.5f), P.bFlip, P.Rotation,
					FLinearColor(1.f, 0.9f, 0.9f, FMath::Clamp(P.Life / 0.3f, 0.f, 1.f)));
				break;
			}
			if (P.Sprite >= 100)
			{
				const int32 Look = P.Sprite - 100;
				DrawSprite(Art(*NpcArtName(Look, 0)), Pos, (Look >= 20 ? FVector2D(150.f, 175.f) : FVector2D(230.f, 230.f)) * Scale, FVector2D(0.5f, 0.5f), P.bFlip, P.Rotation,
					FLinearColor(1.f, 0.8f, 0.8f, FMath::Clamp(P.Life / 0.3f, 0.f, 1.f)));
				break;
			}
			const int32 Kind = FMath::Min<int32>(P.Sprite, TBData::EnemyTypeCount - 1);
			const float Alpha = FMath::Clamp(P.Life / 0.3f, 0.f, 1.f);
			DrawSprite(Art(BodyFrames[Kind]), Pos, BodySizes[Kind] * P.StartSize * Scale, FVector2D(0.5f, 0.5f), P.bFlip, P.Rotation,
				FLinearColor(1.f, 0.85f, 0.85f, Alpha));
			break;
		}
		case 7:  // piorun z nieba
		{
			FRandomStream Zig(FMath::FloorToInt(P.Rotation * 1000.f));
			FVector2D From = Pos - FVector2D(0.f, 620.f * Scale);
			for (int32 Index = 0; Index < 8; ++Index)
			{
				const FVector2D To = Index == 7 ? Pos : From + FVector2D(Zig.FRandRange(-40.f, 40.f) * Scale, 620.f / 8.f * Scale);
				const FVector2D Mid = (From + To) * 0.5f;
				const FVector2D Delta = To - From;
				const float Angle = FMath::RadiansToDegrees(FMath::Atan2(Delta.Y, Delta.X));
				DrawSprite(Art(TEXT("fx_glow")), Mid, FVector2D(static_cast<float>(Delta.Size()) * 1.4f, 40.f * Scale), FVector2D(0.5f, 0.5f), false, Angle, Color, SE_BLEND_Additive);
				DrawSprite(Art(TEXT("white")), Mid, FVector2D(static_cast<float>(Delta.Size()), 5.f * Scale), FVector2D(0.5f, 0.5f), false, Angle, Gray(1.f, Color.A));
				From = To;
			}
			DrawSprite(Glow, Pos, FVector2D(200.f, 200.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Color, SE_BLEND_Additive);
			break;
		}
		case 11:  // gwiazda trafienia
		case 12:  // piksele po potworze
			DrawImpact(P, Pos, T);
			break;
		case 10:  // animacja umiejętności (arkusz 8 klatek)
			DrawSheet(AnimArt(P.Sprite), T, Pos, FVector2D(P.StartSize, P.StartSize) * Scale, P.Rotation, FLinearColor(1.f, 1.f, 1.f, FMath::Clamp((1.f - T) * 6.f, 0.f, 1.f)));
			break;
		case 9:  // odłamek platformy
			DrawSprite(Art(TEXT("proj_rock")), Pos, FVector2D(Size, Size), FVector2D(0.5f, 0.5f), false, P.Rotation,
				FLinearColor(P.Color.R, P.Color.G, P.Color.B, FMath::Clamp(P.Life / 0.4f, 0.f, 1.f)));
			break;
		case 8:  // iskra ładowania
			DrawSprite(Glow, Pos, FVector2D(Size, Size), FVector2D(0.5f, 0.5f), false, 0.f, Color, SE_BLEND_Additive);
			break;
		default:  // wybuch
			DrawSprite(Glow, Pos, FVector2D(Size, Size), FVector2D(0.5f, 0.5f), false, 0.f, Color, SE_BLEND_Additive);
			DrawSprite(Glow, Pos, FVector2D(Size, Size) * 0.45f, FVector2D(0.5f, 0.5f), false, 0.f, FLinearColor(1.f, 0.95f, 0.7f, Color.A), SE_BLEND_Additive);
			break;
		}
	}
}

void ATBHUD::DrawFloatTexts()
{
	const float WalkR = Game->GetWalkRadius();
	for (const FTBFloatText& Text : Game->GetFloatTexts())
	{
		const float Phi = ATBTowerGame::AngleDelta(CameraAngle, Text.Angle);
		if (FMath::Cos(Phi) < 0.1f)
		{
			continue;
		}
		const FVector2D Pos = Project(WalkR, Phi, Text.Height);
		const float Alpha = FMath::Clamp(Text.Life / 0.4f, 0.f, 1.f);
		const float Pop = 1.f + 0.4f * FMath::Max(0.f, Text.Life - 0.75f) / 0.15f;
		const bool bCombatNumber = Text.Kind == 0 || Text.Kind == 4 || Text.Kind == 5;
		if (bCombatNumber && !Mode->GetSettings().bDamageNumbers)
		{
			continue;
		}
		switch (Text.Kind)
		{
		case 5:
			DrawTextShadowed(FString::Printf(TEXT("%d!"), Text.Value), Pos.X, Pos.Y, 1.6f * Pop, Srgb(255, 200, 40, Alpha), true);
			DrawTextShadowed(TEXT("KRYTYK"), Pos.X, Pos.Y - 30.f * Scale * TextMul, 0.7f, Srgb(255, 140, 40, Alpha), true);
			break;
		case 7:
			DrawTextShadowed(TEXT("EGZEKUCJA!"), Pos.X, Pos.Y, 1.1f * Pop, Srgb(255, 70, 70, Alpha), true);
			break;
		case 8:
			DrawTextShadowed(TEXT("ZRZUCONY!"), Pos.X, Pos.Y, 1.2f * Pop, Srgb(255, 170, 60, Alpha), true);
			break;
		case 9:
			DrawTextShadowed(TEXT("PAROWANIE!"), Pos.X, Pos.Y, 1.5f * Pop, Srgb(255, 235, 120, Alpha), true);
			break;
		case 11:
			DrawTextShadowed(TEXT("ODBITE"), Pos.X, Pos.Y, 0.9f, Srgb(170, 180, 210, Alpha), true);
			break;
		case 10:
			DrawTextShadowed(TEXT("BLOK"), Pos.X, Pos.Y, 0.9f, Srgb(170, 200, 255, Alpha), true);
			break;
		case 0:
			DrawTextShadowed(FString::FromInt(Text.Value), Pos.X, Pos.Y, 1.1f * Pop, Gray(1.f, Alpha), true);
			break;
		case 1:
			DrawTextShadowed(FString::Printf(TEXT("+%d zł"), Text.Value), Pos.X, Pos.Y, 1.1f, Srgb(255, 215, 70, Alpha), true);
			break;
		case 2:
			DrawTextShadowed(FString::Printf(TEXT("-%d"), Text.Value), Pos.X, Pos.Y, 1.3f * Pop, Srgb(255, 80, 70, Alpha), true);
			break;
		case 4:
			DrawTextShadowed(FString::FromInt(Text.Value), Pos.X, Pos.Y, 0.9f, Srgb(170, 170, 190, Alpha), true);
			break;
		default:
			DrawTextShadowed(FString::Printf(TEXT("+%d HP"), Text.Value), Pos.X, Pos.Y, 1.3f, Srgb(120, 255, 140, Alpha), true);
			break;
		}
	}
}

void ATBHUD::DrawVignette()
{
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const FLinearColor Clear(0.f, 0.f, 0.f, 0.f);
	DrawRectColor(0.f, 0.f, W, 180.f * Scale, FLinearColor(0.f, 0.f, 0.f, 0.45f), Clear);
	DrawRectColor(0.f, H - 160.f * Scale, W, 160.f * Scale, Clear, FLinearColor(0.f, 0.f, 0.f, 0.5f));

	if (Mode->IsGameOver())
	{
		return;
	}
	// Czerwona poświata u dołu, gdy mgła jest tuż pod stopami.
	const float Danger = FMath::Clamp(1.f - (Game->GetPlayerHeight() - Game->GetMistHeight()) / 320.f, 0.f, 1.f);
	if (Danger > 0.f)
	{
		const float Pulse = 0.6f + 0.4f * FMath::Sin(Time * 10.f);
		DrawRectColor(0.f, H - 260.f * Scale, W, 260.f * Scale, FLinearColor(1.f, 0.f, 0.f, 0.f),
			FLinearColor(1.f, 0.05f, 0.02f, 0.45f * Danger * Pulse));
	}
	// czerwone brzegi ekranu po trafieniu
	if (Game->GetHurtFlash() > 0.f)
	{
		const float A = Game->GetHurtFlash() / 0.25f * 0.4f;
		DrawRectColor(0.f, 0.f, W, 120.f * Scale, FLinearColor(1.f, 0.f, 0.f, A), FLinearColor(1.f, 0.f, 0.f, 0.f));
		DrawRectColor(0.f, H - 120.f * Scale, W, 120.f * Scale, FLinearColor(1.f, 0.f, 0.f, 0.f), FLinearColor(1.f, 0.f, 0.f, A));
	}
}

// ------------------------------------------------------------------ interfejs

void ATBHUD::DrawStatusPanel()
{
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const float Left = 24.f * Scale;
	const FLinearColor Clear(0.f, 0.f, 0.f, 0.f);

	// ---------- lewy dolny róg: życie i mana, duże cyfry i cienkie paski
	const float Bottom = H - 26.f * Scale;
	const float BarH = 9.f * Scale;
	const float BigH = TextHeight(1.35f);
	const float NumberY = Bottom - BarH - BigH + 2.f * Scale;
	{
		// ciemna smuga gasnąca w prawo zamiast ramki
		const FLinearColor Dark(0.f, 0.f, 0.02f, 0.5f);
		TArray<FCanvasUVTri> Tris;
		const float Top = NumberY - 6.f * Scale;
		AddQuad(Tris, FVector2D(0.f, Top), FVector2D(450.f * Scale, Top), FVector2D(450.f * Scale, H), FVector2D(0.f, H), FVector2D(0, 0), FVector2D(1, 0), FVector2D(1, 1), FVector2D(0, 1), Dark, Clear, Clear, Dark);
		DrawTris(Art(TEXT("white")), Tris);
	}
	const float Ratio = FMath::Clamp(Game->GetHealth() / FMath::Max(1.f, Game->GetMaxHealth()), 0.f, 1.f);
	HealthGhost = Ratio > HealthGhost ? Ratio : FMath::Max(Ratio, HealthGhost - GetWorld()->GetDeltaSeconds() * 0.4f);
	const bool bLow = Ratio < 0.3f;
	const float Beat = bLow ? 1.f + 0.15f * FMath::Abs(FMath::Sin(Time * 6.f)) : 1.f;
	const float HeartSize = 40.f * Scale;
	DrawSprite(Art(TEXT("ui_heart")), FVector2D(Left + HeartSize * 0.5f, NumberY + BigH * 0.45f), FVector2D(HeartSize, HeartSize) * Beat, FVector2D(0.5f, 0.5f));
	DrawTextShadowed(FString::FromInt(FMath::CeilToInt(Game->GetHealth())), Left + HeartSize + 10.f * Scale, NumberY, 1.35f, bLow ? Srgb(255, 80, 70) : Gray(1.f), false);
	DrawPixelBar(Left, Bottom - BarH, 210.f * Scale, BarH, Ratio, HealthGhost, bLow ? Srgb(255, 50, 40) : Srgb(255, 95, 85), Srgb(190, 30, 44));

	const float ManaX = Left + 236.f * Scale;
	const float SmallH = TextHeight(1.f);
	const float ManaRatio = FMath::Clamp(Game->GetMana() / FMath::Max(1.f, Game->GetMaxMana()), 0.f, 1.f);
	DrawSprite(Art(TEXT("icon_spark")), FVector2D(ManaX + 15.f * Scale, Bottom - BarH - SmallH * 0.5f), FVector2D(32.f, 32.f) * Scale, FVector2D(0.5f, 0.5f));
	DrawTextShadowed(FString::FromInt(FMath::FloorToInt(Game->GetMana())), ManaX + 38.f * Scale, Bottom - BarH - SmallH, 1.f, Srgb(170, 205, 255), false);
	DrawPixelBar(ManaX, Bottom - BarH, 140.f * Scale, BarH, ManaRatio, 0.f, Srgb(110, 160, 255), Srgb(50, 80, 220));

	// złoto nad życiem, a obok tylko to, co wymaga reakcji
	float RowY = NumberY - TextHeight(0.9f) - 8.f * Scale;
	DrawSprite(Art(TEXT("fx_coin")), FVector2D(Left + 15.f * Scale, RowY + TextHeight(0.9f) * 0.45f), FVector2D(28.f, 28.f) * Scale, FVector2D(0.5f, 0.5f));
	const FString Gold = FString::FromInt(Game->GetGold());
	DrawTextShadowed(Gold, Left + 38.f * Scale, RowY, 0.9f, Srgb(255, 215, 90), false);
	const float Pulse = 0.7f + 0.3f * FMath::Sin(RealTime * 4.f);
	RowY -= TextHeight(0.7f) + 4.f * Scale;
	if (Game->GetAbilityPoints() > 0)
	{
		DrawTextShadowed(FString::Printf(TEXT("J: +%d moc"), Game->GetAbilityPoints()), Left, RowY, 0.7f, Srgb(140, 255, 170, Pulse), false);
		RowY -= TextHeight(0.7f);
	}
	if (Game->GetSkillPoints() > 0)
	{
		DrawTextShadowed(FString::Printf(TEXT("T: +%d pkt"), Game->GetSkillPoints()), Left, RowY, 0.7f, Srgb(150, 210, 255, Pulse), false);
		RowY -= TextHeight(0.7f);
	}
	if (Game->CanPromote())
	{
		DrawTextShadowed(TEXT("C: awans klasy!"), Left, RowY, 0.7f, Srgb(140, 255, 160, Pulse), false);
	}

	// ---------- doświadczenie: cienka linia przez cały dół ekranu
	const float XpRatio = FMath::Clamp(static_cast<float>(Game->GetXp()) / FMath::Max(1, Game->GetXpToNext()), 0.f, 1.f);
	const float XpH = 7.f * Scale;
	DrawRectColor(0.f, H - XpH, W, XpH, FLinearColor(0.f, 0.f, 0.02f, 0.65f), FLinearColor(0.f, 0.f, 0.02f, 0.65f));
	DrawRectColor(0.f, H - XpH, W * XpRatio, XpH, Srgb(130, 235, 255), Srgb(50, 140, 230));
	{
		const FString LevelText = FString::Printf(TEXT("poz. %d"), Game->GetLevel());
		float GoldW = 0.f;
		float GoldH = 0.f;
		MeasureText(Gold, GoldW, GoldH, 0.9f * Scale * TextMul);
		DrawTextShadowed(LevelText, Left + 38.f * Scale + GoldW + 28.f * Scale, NumberY - TextHeight(0.9f) - 4.f * Scale, 0.75f, Srgb(140, 225, 255), false);
	}

	// ---------- góra pośrodku: piętro jak zegar rundy (przy bossie ustępuje jego paskowi)
	if (!Game->IsBossActive())
	{
		const bool bTale = Game->IsStory() && !Game->IsStoryDone();
		const int32 FloorNow = FMath::FloorToInt(Game->GetPlayerHeight() / Game->FloorSpacing + 0.01f);
		const FString FloorText = bTale ? FString::Printf(TEXT("%d/%d"), FloorNow - Game->GetStoryLevel() * TBData::FloorsPerLevel, TBData::FloorsPerLevel) : FString::FromInt(Mode->GetHighestFloor());
		const FString Below = bTale ? FString::Printf(TEXT("poziom %d"), Game->GetStoryLevel() + 1) : FString::Printf(TEXT("rekord %d"), Mode->GetBestFloor());
		const float PlateW = 150.f * Scale;
		const float PlateH = TextHeight(1.15f) + TextHeight(0.55f) + 6.f * Scale;
		DrawRectColor((W - PlateW) * 0.5f, 0.f, PlateW, PlateH, FLinearColor(0.f, 0.f, 0.02f, 0.5f), FLinearColor(0.f, 0.f, 0.02f, 0.35f));
		DrawTextShadowed(FloorText, W * 0.5f, 2.f * Scale, 1.15f, Gray(1.f), true);
		DrawTextShadowed(Below, W * 0.5f, TextHeight(1.15f), 0.55f, Srgb(200, 196, 220), true);
		const int32 MistFloors = FMath::Max(0, FMath::FloorToInt((Game->GetPlayerHeight() - Game->GetMistHeight()) / Game->FloorSpacing));
		if (Game->GetSealLeft() > 0 && !Game->IsInRoom())
		{
			DrawTextShadowed(FString::Printf(TEXT("pieczęć: %d"), Game->GetSealLeft()), W * 0.5f + 190.f * Scale, 10.f * Scale, 0.75f, Srgb(255, 170, 110), true);
		}
		if (MistFloors <= 3 && !Game->IsMistPaused())
		{
			DrawTextShadowed(FString::Printf(TEXT("%s tuż pod tobą: %d"), Game->GetZone() == TBData::ZoneLava ? TEXT("Lawa") : TEXT("Mgła"), MistFloors), W * 0.5f, PlateH + 4.f * Scale, 0.75f, Srgb(255, 110, 100, Pulse), true);
		}
	}

	// ---------- lewy górny róg: zlecenia jako sam tekst, bez ramki
	float QuestY = 14.f * Scale;
	DrawQuestAndXp(Left, QuestY);
}

void ATBHUD::DrawDetailsPanel()
{
	const FLinearColor White = Gray(1.f);
	const FLinearColor GoldColor = Srgb(255, 210, 80);
	const FLinearColor Soft = Srgb(200, 196, 220);
	const float X = 24.f * Scale;
	const float Y0 = 24.f * Scale;
	const float PanelW = 590.f * Scale;
	const float Pad = 22.f * Scale;

	// wysokość panelu liczymy z góry, żeby tło pasowało do większego tekstu
	const float H1 = TextHeight(1.8f);
	const float HBar = 46.f * Scale * FMath::Max(1.f, TextMul * 0.85f);
	const float H2 = TextHeight(1.3f);
	const float H3 = TextHeight(0.75f);
	float PanelH = Pad + H1 + 10.f * Scale + HBar + 12.f * Scale + HBar * 0.72f + 12.f * Scale + H2 + HBar * 0.8f + 16.f * Scale +
		H3 * (4.f + (Game->IsWanderQuestActive() ? 1.f : 0.f) + (Game->GetSympathy() > 0 ? 1.f : 0.f)) + Pad;
	if (Game->GetFuryTime() > 0.f)
	{
		PanelH += H3;
	}
	DrawRectColor(X, Y0, PanelW, PanelH, FLinearColor(0.02f, 0.01f, 0.05f, 0.66f), FLinearColor(0.02f, 0.01f, 0.05f, 0.42f));
	DrawRectColor(X, Y0, 6.f * Scale, PanelH, GoldColor, Srgb(255, 120, 40));
	float Y = Y0 + Pad;
	const float Left = X + Pad + 4.f * Scale;

	DrawTextShadowed(FString::Printf(TEXT("PIĘTRO %d"), Mode->GetHighestFloor()), Left, Y, 1.8f, White, false);
	Y += H1 + 10.f * Scale;

	// zdrowie
	const float IconSize = HBar * 1.3f;
	const float BarX = Left + IconSize + 8.f * Scale;
	const float BarW = X + PanelW - Pad - BarX;
	const float Ratio = FMath::Clamp(Game->GetHealth() / FMath::Max(1.f, Game->GetMaxHealth()), 0.f, 1.f);
	HealthGhost = Ratio > HealthGhost ? Ratio : FMath::Max(Ratio, HealthGhost - GetWorld()->GetDeltaSeconds() * 0.4f);
	const float Beat = Ratio < 0.3f ? 1.f + 0.12f * FMath::Abs(FMath::Sin(Time * 6.f)) : 1.f;
	DrawSprite(Art(TEXT("ui_heart")), FVector2D(Left + IconSize * 0.5f, Y + HBar * 0.5f), FVector2D(IconSize, IconSize) * Beat, FVector2D(0.5f, 0.5f));
	DrawPixelBar(BarX, Y, BarW, HBar, Ratio, HealthGhost, Ratio > 0.3f ? Srgb(255, 90, 80) : Srgb(255, 50, 40), Srgb(170, 20, 34));
	DrawTextShadowed(FString::Printf(TEXT("%d / %d"), FMath::CeilToInt(Game->GetHealth()), FMath::RoundToInt(Game->GetMaxHealth())),
		BarX + BarW * 0.5f, Y + (HBar - TextHeight(1.05f)) * 0.5f, 1.05f, White, true);
	Y += HBar + 12.f * Scale;

	// mana
	const float ManaH = HBar * 0.72f;
	const float ManaRatio = FMath::Clamp(Game->GetMana() / FMath::Max(1.f, Game->GetMaxMana()), 0.f, 1.f);
	DrawSprite(Art(TEXT("icon_spark")), FVector2D(Left + IconSize * 0.5f, Y + ManaH * 0.5f), FVector2D(IconSize, IconSize) * 0.8f, FVector2D(0.5f, 0.5f));
	DrawPixelBar(BarX, Y, BarW, ManaH, ManaRatio, 0.f, Srgb(110, 160, 255), Srgb(40, 60, 200));
	DrawTextShadowed(FString::Printf(TEXT("%d / %d many"), FMath::FloorToInt(Game->GetMana()), FMath::RoundToInt(Game->GetMaxMana())),
		BarX + BarW * 0.5f, Y + (ManaH - TextHeight(0.8f)) * 0.5f, 0.8f, White, true);
	Y += ManaH + 12.f * Scale;

	// złoto i punkty umiejętności
	DrawSprite(Art(TEXT("fx_coin")), FVector2D(Left + IconSize * 0.5f, Y + H2 * 0.5f), FVector2D(IconSize, IconSize) * 0.9f, FVector2D(0.5f, 0.5f));
	DrawTextShadowed(FString::Printf(TEXT("%d"), Game->GetGold()), BarX, Y, 1.3f, GoldColor, false);
	if (Game->GetSkillPoints() > 0)
	{
		const float Pulse = 0.7f + 0.3f * FMath::Sin(RealTime * 4.f);
		DrawTextShadowed(FString::Printf(TEXT("+%d pkt (T)"), Game->GetSkillPoints()), X + PanelW - Pad - 150.f * Scale * TextMul, Y + 6.f * Scale, 0.85f,
			Srgb(150, 210, 255, Pulse), false);
	}
	Y += H2;

	// poziom (odznaka) i doświadczenie
	const float XpRatio = FMath::Clamp(static_cast<float>(Game->GetXp()) / FMath::Max(1, Game->GetXpToNext()), 0.f, 1.f);
	const float XpH = HBar * 0.8f;
	const float Badge = IconSize * 1.05f;
	DrawRectColor(Left + (IconSize - Badge) * 0.5f, Y + (XpH - Badge) * 0.5f, Badge, Badge, Srgb(10, 4, 16), Srgb(10, 4, 16));
	DrawRectColor(Left + (IconSize - Badge) * 0.5f + 3.f * Scale, Y + (XpH - Badge) * 0.5f + 3.f * Scale, Badge - 6.f * Scale, Badge - 6.f * Scale, Srgb(255, 210, 90), Srgb(200, 120, 40));
	DrawTextShadowed(FString::FromInt(Game->GetLevel()), Left + IconSize * 0.5f, Y + (XpH - TextHeight(1.f)) * 0.5f, 1.f, White, true);
	DrawPixelBar(BarX, Y, BarW, XpH, XpRatio, 0.f, Srgb(120, 230, 255), Srgb(40, 120, 220));
	DrawTextShadowed(FString::Printf(TEXT("POZIOM %d   %d / %d XP"), Game->GetLevel(), Game->GetXp(), Game->GetXpToNext()), BarX + BarW * 0.5f, Y + (XpH - TextHeight(0.75f)) * 0.5f, 0.75f, White, true);
	Y += XpH + 16.f * Scale;

	const int32 CurrentClass = Game->GetCurrentClass();
	DrawTextShadowed(FString::Printf(TEXT("Klasa: %s%s"), TBData::Classes[CurrentClass].Name, Game->CanPromote() ? TEXT("  (C - awans!)") : TEXT("")), Left, Y, 0.65f,
		Game->CanPromote() ? Srgb(140, 255, 160, 0.7f + 0.3f * FMath::Sin(RealTime * 5.f)) : ClassColor(CurrentClass), false);
	Y += H3;
	if (Game->GetSympathy() > 0)
	{
		DrawTextShadowed(FString::Printf(TEXT("Sympatia: %d  (+%d%% złota i XP)"), Game->GetSympathy(), Game->GetSympathy() * 2), Left, Y, 0.65f, Srgb(255, 170, 200), false);
		Y += H3;
	}
	if (Game->IsWanderQuestActive())
	{
		const FString Timer = Game->GetWQType() == 2 ? FString::Printf(TEXT("  %.0f s"), FMath::Max(0.f, Game->GetWQTimer())) : FString();
		DrawTextShadowed(FString::Printf(TEXT("Wędrowiec: %d/%d%s"), FMath::Min(Game->GetWQProgress(), Game->GetWQTarget()), Game->GetWQTarget(), *Timer), Left, Y, 0.65f,
			Srgb(200, 170, 255), false);
		if (IsMouseOver(Left, Y, 400.f * Scale, H3))
		{
			Tooltip.bShow = true;
			Tooltip.Title = TEXT("Zlecenie wędrowca");
			Tooltip.TitleColor = Srgb(200, 170, 255);
			Tooltip.Add(Game->GetWandererQuestText(), Gray(1.f));
			Tooltip.Add(FString::Printf(TEXT("Nagroda: %s"), *Game->GetWandererRewardText()), Srgb(255, 215, 90));
		}
		Y += H3;
	}
	if (Game->IsStory() && !Game->IsStoryDone())
	{
		const int32 FloorNow = FMath::FloorToInt(Game->GetPlayerHeight() / Game->FloorSpacing + 0.01f);
		DrawTextShadowed(FString::Printf(TEXT("Poziom %d/%d   piętro %d/%d   upadki %d"), Game->GetStoryLevel() + 1, TBData::StoryLevelCount, FloorNow - Game->GetStoryLevel() * TBData::FloorsPerLevel, TBData::FloorsPerLevel,
			Game->GetStoryDeaths()), Left, Y, 0.65f, Soft, false);
	}
	else
	{
		DrawTextShadowed(FString::Printf(TEXT("Etap %d   Wynik %d   Rekord %d"), Mode->GetStage(), Mode->GetScore(), Mode->GetBestFloor()), Left, Y, 0.65f, Soft, false);
	}
	Y += H3;
	const int32 MistFloors = FMath::Max(0, FMath::FloorToInt((Game->GetPlayerHeight() - Game->GetMistHeight()) / Game->FloorSpacing));
	DrawTextShadowed(FString::Printf(TEXT("%s: %d pięter niżej%s"), Game->GetZone() == TBData::ZoneLava ? TEXT("Lawa") : TEXT("Mgła"), MistFloors, Game->IsMistPaused() ? TEXT(" (stoi)") : TEXT("")),
		Left, Y, 0.65f, MistFloors <= 2 ? Srgb(255, 120, 110) : Srgb(190, 150, 255), false);
	Y += H3;
	DrawGloryRow(Left, Y, X + PanelW - Pad - Left, H3);
	Y += H3;
	if (Game->GetFuryTime() > 0.f)
	{
		const float Pulse = 0.75f + 0.25f * FMath::Sin(RealTime * 8.f);
		DrawTextShadowed(FString::Printf(TEXT("FURIA %.0f s"), Game->GetFuryTime()), Left, Y, 0.65f, Srgb(255, 110, 60, Pulse), false);
		Y += H3;
	}
}

void ATBHUD::DrawQuestAndXp(float X, float& Y)
{
	DrawTextShadowed(Game->GetGoalText(), X, Y, 0.7f, Srgb(255, 236, 150), false);
	Y += TextHeight(0.7f);
	const FTBQuest& Quest = Game->GetQuest();
	const float DoneAge = Time - Game->GetQuestDoneTime();
	const bool bFlash = DoneAge >= 0.f && DoneAge < 2.5f;
	if (Quest.bActive && (!Quest.bDone || bFlash))
	{
		DrawTextShadowed(Game->GetQuestText(), X, Y, 0.65f, Quest.bDone ? Srgb(140, 255, 140) : Srgb(255, 228, 160, 0.85f), false);
		if (IsMouseOver(X, Y, 420.f * Scale, TextHeight(0.65f)))
		{
			Tooltip.bShow = true;
			Tooltip.Title = TEXT("Zlecenie sprzedawcy");
			Tooltip.TitleColor = Srgb(255, 220, 140);
			Tooltip.Add(FString::Printf(TEXT("Nagroda: %d złota i %d XP"), Quest.RewardGold, Quest.RewardXp), Gray(1.f));
		}
		Y += TextHeight(0.65f);
	}
	if (Game->IsWanderQuestActive())
	{
		const FString Timer = Game->GetWQType() == 2 ? FString::Printf(TEXT("  %.0f s"), FMath::Max(0.f, Game->GetWQTimer())) : FString();
		DrawTextShadowed(FString::Printf(TEXT("Wędrowiec: %d/%d%s"), FMath::Min(Game->GetWQProgress(), Game->GetWQTarget()), Game->GetWQTarget(), *Timer), X, Y, 0.65f, Srgb(205, 175, 255, 0.9f), false);
		if (IsMouseOver(X, Y, 420.f * Scale, TextHeight(0.65f)))
		{
			Tooltip.bShow = true;
			Tooltip.Title = TEXT("Zlecenie wędrowca");
			Tooltip.TitleColor = Srgb(200, 170, 255);
			Tooltip.Add(Game->GetWandererQuestText(), Gray(1.f));
			Tooltip.Add(FString::Printf(TEXT("Nagroda: %s"), *Game->GetWandererRewardText()), Srgb(255, 215, 90));
		}
		Y += TextHeight(0.65f);
	}
}

void ATBHUD::DrawBossBar()
{
	const float W = Canvas->ClipX;
	if (Game->IsBossActive())
	{
		const FTBBoss& Boss = Game->GetBoss();
		const float BarW = 900.f * Scale;
		const float BarX = (W - BarW) * 0.5f;
		const float BarY = 78.f * Scale;
		const float Ratio = FMath::Clamp(Boss.Health / FMath::Max(1.f, Boss.MaxHealth), 0.f, 1.f);
		DrawTextShadowed(Game->GetBossName(), W * 0.5f, 14.f * Scale, 1.25f, Srgb(255, 220, 140), true);
		DrawRectColor(BarX - 4.f * Scale, BarY - 4.f * Scale, BarW + 8.f * Scale, 30.f * Scale, FLinearColor(0, 0, 0, 0.75f), FLinearColor(0, 0, 0, 0.75f));
		DrawRectColor(BarX, BarY, BarW * Ratio, 22.f * Scale, Srgb(230, 60, 50), Srgb(140, 20, 30));
		DrawRectColor(BarX + BarW * 0.5f - 1.f * Scale, BarY - 4.f * Scale, 2.f * Scale, 30.f * Scale, Srgb(255, 230, 160, 0.8f), Srgb(255, 230, 160, 0.8f));

		// podpowiedź taktyczna
		DrawGuardBar(BarX + BarW * 0.15f, BarY + 32.f * Scale, BarW * 0.7f);
		DrawTextShadowed(Game->GetBossTip(), W * 0.5f, BarY + 54.f * Scale, 0.8f, Boss.Exposed > 0.f ? Srgb(255, 230, 110) : Srgb(220, 210, 240, 0.9f), true);

		// baner wejścia bossa
		const float Age = Time - Game->GetBossStartTime();
		if (Age < 2.6f)
		{
			DrawVersus(Age, Boss.Type);
		}
	}
	const float VictoryAge = Time - Game->GetBossVictoryTime();
	if (VictoryAge < 3.2f)
	{
		const float Alpha = FMath::Clamp(FMath::Min(VictoryAge * 4.f, (3.2f - VictoryAge) * 2.f), 0.f, 1.f);
		DrawTextShadowed(TEXT("BOSS POKONANY!"), W * 0.5f, 300.f * Scale, 3.4f, Srgb(255, 215, 90, Alpha), true);
		DrawTextShadowed(TEXT("Otwórz skrzynię ze skarbem. Zbrojmistrz i mistrz klas już czekają."), W * 0.5f, 395.f * Scale, 1.2f, Gray(1.f, Alpha), true);
	}
}

void ATBHUD::DrawWeaponBar()
{
	// środek: broń w ręku, sześć umiejętności, atak F; po prawej granaty, mikstury i reszta
	const float Slot = 70.f * Scale;
	const float Gap = 8.f * Scale;
	const float Small = 56.f * Scale;
	const float Total = Slot * 8.f + Gap * 9.f + 20.f * Scale;
	float X = (Canvas->ClipX - Total) * 0.5f - 40.f * Scale;
	const float Y = Canvas->ClipY - Slot - 24.f * Scale;

	// broń: kółko myszy zmienia
	DrawRectColor(X, Y, Slot, Slot, FLinearColor(0.08f, 0.05f, 0.03f, 0.85f), FLinearColor(0.16f, 0.1f, 0.05f, 0.9f));
	DrawFrame(X, Y, Slot, Slot, 4.f * Scale, Srgb(255, 210, 80));
	DrawSprite(Art(Game->GetActiveDef(Game->GetCurrentWeapon()).Icon), FVector2D(X + Slot * 0.5f, Y + Slot * 0.5f), FVector2D(Slot, Slot) * 0.82f, FVector2D(0.5f, 0.5f));
	if (Game->GetAttackCooldownRatio() > 0.f)
	{
		const float Fill = Slot * Game->GetAttackCooldownRatio();
		DrawRectColor(X, Y + Slot - Fill, Slot, Fill, FLinearColor(0, 0, 0, 0.5f), FLinearColor(0, 0, 0, 0.5f));
	}
	const int32 Plus = Game->GetWeaponPlus(Game->GetHeldModel());
	if (Plus > 0)
	{
		DrawTextShadowed(FString::Printf(TEXT("+%d"), Plus), X + 6.f * Scale, Y + 1.f * Scale, 0.65f, Srgb(255, 200, 110), false);
	}
	if (IsMouseOver(X, Y, Slot, Slot))
	{
		ModelTooltip(Game->GetHeldModel());
		Tooltip.Add(TEXT("Kółko myszy: następna broń. Konkretną wybierzesz w ekwipunku (I)."), Srgb(170, 220, 255));
	}
	X += Slot + Gap + 10.f * Scale;
	DrawSpellBar(X, Y, Slot, Gap);
	X += TBData::ActionSlots * (Slot + Gap) + 10.f * Scale;

	// atak specjalny (F)
	const int32 WeaponNow = Game->GetCurrentWeapon();
	const bool bHasSpecial = Game->HasSpecial(WeaponNow);
	const float SX = X;
	DrawRectColor(SX, Y, Slot, Slot, FLinearColor(0.03f, 0.02f, 0.08f, 0.8f), FLinearColor(0.1f, 0.05f, 0.18f, 0.85f));
	DrawFrame(SX, Y, Slot, Slot, 2.f * Scale, bHasSpecial ? Srgb(170, 120, 255) : Srgb(80, 70, 100));
	DrawSprite(Art(TBData::Skills[TBData::WeaponSkill(WeaponNow, 0)].Icon), FVector2D(SX + Slot * 0.5f, Y + Slot * 0.5f), FVector2D(Slot, Slot) * 0.75f,
		FVector2D(0.5f, 0.5f), false, 0.f, Gray(bHasSpecial ? 1.f : 0.35f, bHasSpecial ? 1.f : 0.6f));
	if (bHasSpecial && Game->GetSpecialCooldown() > 0.f)
	{
		const float Fill = Slot * FMath::Clamp(Game->GetSpecialCooldown() / FMath::Max(0.1f, Game->GetSpecialCooldownMax()), 0.f, 1.f);
		DrawRectColor(SX, Y + Slot - Fill, Slot, Fill, FLinearColor(0, 0, 0, 0.6f), FLinearColor(0, 0, 0, 0.6f));
		DrawTextShadowed(FString::Printf(TEXT("%.0f"), FMath::CeilToFloat(Game->GetSpecialCooldown())), SX + Slot * 0.5f, Y + Slot * 0.27f, 1.f, Gray(1.f), true);
	}
	DrawTextShadowed(TEXT("F"), SX + 5.f * Scale, Y - 4.f * Scale, 0.75f, Gray(1.f), false);
	if (IsMouseOver(SX, Y, Slot, Slot))
	{
		Tooltip.bShow = true;
		Tooltip.Title = FString::Printf(TEXT("Atak specjalny: %s"), TBData::Specials[WeaponNow].Name);
		Tooltip.TitleColor = Srgb(200, 160, 255);
		Tooltip.Add(TBData::Specials[WeaponNow].HowTo, Gray(1.f));
		Tooltip.Add(bHasSpecial ? FString::Printf(TEXT("Odnowienie: %.0f s"), Game->GetSpecialCooldownMax())
			: FString::Printf(TEXT("Zablokowany: znajdź \"%s\" w drzewku (T)."), TBData::Skills[TBData::WeaponSkill(WeaponNow, 0)].Name),
			bHasSpecial ? Srgb(170, 220, 255) : Srgb(255, 140, 120));
	}

	// lina i unik: kółka nad paskiem broni
	const FVector2D DashPos((Canvas->ClipX - Total) * 0.5f - 40.f * Scale - 44.f * Scale, Y + Slot * 0.66f);
	const float Ready = 1.f - FMath::Clamp(Game->GetDashCooldownRatio(), 0.f, 1.f);
	DrawSprite(Art(TEXT("fx_blob")), DashPos, FVector2D(58.f, 58.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FLinearColor(0.03f, 0.02f, 0.08f, 0.8f));
	DrawSprite(Art(TEXT("fx_glow")), DashPos, FVector2D(54.f, 54.f) * Ready * Scale, FVector2D(0.5f, 0.5f), false, 0.f,
		Ready >= 1.f ? Srgb(120, 210, 255, 0.9f) : Srgb(90, 120, 170, 0.6f), SE_BLEND_Additive);
	DrawTextShadowed(TEXT("UNIK"), DashPos.X, DashPos.Y - 11.f * Scale, 0.5f, Gray(Ready >= 1.f ? 1.f : 0.6f), true);
	for (int32 Rope = 0; Rope < Game->GetHookChargesMax(); ++Rope)
	{
		DrawSprite(Art(TEXT("proj_hook")), DashPos + FVector2D((Rope - (Game->GetHookChargesMax() - 1) * 0.5f) * 24.f * Scale, -46.f * Scale), FVector2D(28.f, 28.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Gray(Rope < Game->GetHookCharges() ? 1.f : 0.3f));
	}

	// mikstury (Q)
	const float PX = SX + Slot + Gap + 22.f * Scale + 2.f * (Small + Gap);
	DrawGrenadeBar(SX + Slot + Gap + 22.f * Scale, Y + Slot - Small, Small, Gap);
	const float SY = Y + Slot - Small;
	DrawRectColor(PX, SY, Small, Small, FLinearColor(0.03f, 0.02f, 0.08f, 0.8f), FLinearColor(0.12f, 0.03f, 0.06f, 0.85f));
	DrawFrame(PX, SY, Small, Small, 2.f * Scale, Game->GetPotions() > 0 ? Srgb(255, 110, 130) : Srgb(80, 70, 100));
	DrawSprite(Art(TEXT("icon_potion")), FVector2D(PX + Small * 0.5f, SY + Small * 0.5f), FVector2D(Small, Small) * 0.75f, FVector2D(0.5f, 0.5f), false, 0.f,
		Gray(Game->GetPotions() > 0 ? 1.f : 0.35f));
	DrawTextShadowed(TEXT("Q"), PX + 5.f * Scale, SY + 1.f * Scale, 0.6f, Gray(1.f), false);
	DrawTextShadowed(FString::Printf(TEXT("x%d"), Game->GetPotions()), PX + Small - 13.f * Scale, SY + Small - TextHeight(0.6f), 0.6f, Gray(1.f), true);
	DrawEnergySlot(PX + Small + Gap, SY, Small);
	DrawPowerSlot(PX + 2.f * (Small + Gap), SY, Small);
}

void ATBHUD::DrawInterface()
{
	const float W = Canvas->ClipX;
	const FLinearColor White = Gray(1.f);
	const FLinearColor Gold = Srgb(255, 210, 80);
	const FLinearColor Soft = Srgb(200, 196, 220);

	if (Game->GetOpenMenu() == ETBMenu::Title)
	{
		DrawTitleMenu();
		return;
	}
	if (Game->GetOpenMenu() == ETBMenu::Qte)
	{
		DrawQte();   // walka z syreną zajmuje cały ekran
		return;
	}
	if (Game->GetOpenMenu() == ETBMenu::Scene)
	{
		DrawSceneMenu();
		return;
	}
	if (Game->GetOpenMenu() == ETBMenu::Victory)
	{
		DrawVictoryMenu();
		return;
	}
	DrawStatusPanel();
	DrawBossBar();
	if (!Mode->IsGameOver())
	{
		DrawWeaponBar();
	}

	// baner nowego etapu
	if (Game->IsStory())
	{
		ShownStage = Mode->GetStage();   // w fabule banery poziomów rysuje DrawStoryBanners
	}
	if (Mode->GetStage() != ShownStage)
	{
		ShownStage = Mode->GetStage();
		StageBannerTime = Time;
	}
	if (Time - StageBannerTime < 2.5f)
	{
		const float T = (Time - StageBannerTime) / 2.5f;
		const float Alpha = FMath::Clamp(FMath::Min(T * 6.f, (1.f - T) * 4.f), 0.f, 1.f);
		DrawTextShadowed(FString::Printf(TEXT("ETAP %d"), ShownStage), W * 0.5f, 300.f * Scale, 3.2f, Srgb(255, 220, 120, Alpha), true);
		DrawTextShadowed(TEXT("Wrogowie są silniejsi, mgła szybsza!"), W * 0.5f, 380.f * Scale, 1.2f, Gray(1.f, Alpha), true);
	}

	// punkt kontrolny
	if (Time - Game->GetCheckpointBannerTime() < 3.5f)
	{
		const float T = (Time - Game->GetCheckpointBannerTime()) / 3.5f;
		const float Alpha = FMath::Clamp(FMath::Min(T * 8.f, (1.f - T) * 4.f), 0.f, 1.f);
		DrawTextShadowed(TEXT("PUNKT KONTROLNY"), W * 0.5f, 250.f * Scale, 3.f, Srgb(140, 220, 255, Alpha), true);
		DrawTextShadowed(TEXT("Pełne zdrowie i +1 punkt drzewka (T). Nowe zlecenie i towar na straganach."), W * 0.5f, 330.f * Scale, 1.15f, Gray(1.f, Alpha), true);
	}
	else if (Game->IsResting() && !Game->IsMenuOpen() && !Mode->IsGameOver() && Mode->GetSettings().bShowHints && RealTime - Game->GetMessageTime() > 5.f)
	{
		DrawTextShadowed(TEXT("Odpoczywasz. Dziś rozstawiło się tylko kilka osób. Podejdź i wciśnij E."),
			W * 0.5f, Canvas->ClipY - 200.f * Scale, 0.65f, Srgb(220, 230, 255, 0.9f), true);
	}

	if (!Mode->HasScrollStarted() && !Mode->IsGameOver() && !Game->IsMenuOpen() && Mode->GetSettings().bShowHints && !Game->HasTutorial())
	{
		const float Alpha = 0.7f + 0.3f * FMath::Sin(Time * 3.f);
		float HintY = 150.f * Scale;
		DrawTextShadowed(TEXT("W - skok (klik nisko, przytrzymaj wyżej)   SPACJA (trzymaj) - lina: łapiesz się góry i bujasz, puść = lecisz dalej"), W * 0.5f, HintY, 0.6f, Gray(1.f, Alpha), true);
		HintY += TextHeight(0.6f);
		DrawTextShadowed(TEXT("LPM atak (przytrzymaj = mocny)   PPM blok - wciśnij tuż przed ciosem = parowanie   Shift ślizg / unik"), W * 0.5f, HintY, 0.6f, Srgb(255, 220, 140, Alpha), true);
		HintY += TextHeight(0.6f);
		DrawTextShadowed(TEXT("1 2 3 4 5 R umiejętności   F specjalny   G / V granaty   Q mikstura   J nowe umiejętności   T drzewko   C klasy   I ekwipunek   Esc pauza"), W * 0.5f, HintY, 0.6f, Srgb(200, 170, 255, Alpha), true);
	}

	DrawTutorPanel();

	// znaleziony przedmiot
	const float LootAge = Time - Game->GetLootTime();
	if (LootAge >= 0.f && LootAge < 3.5f && !Game->IsMenuOpen())
	{
		const float Alpha = FMath::Clamp(FMath::Min(LootAge * 5.f, (3.5f - LootAge) * 2.f), 0.f, 1.f);
		const bool bLegend = Game->GetLootRarity() == TBData::Legendary;
		const FLinearColor Color = RarityColor(Game->GetLootRarity());
		const float BY = Canvas->ClipY * 0.30f;
		if (bLegend)
		{
			DrawSprite(Art(TEXT("fx_glow")), FVector2D(W * 0.5f, BY + 40.f * Scale), FVector2D(900.f, 260.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f,
				Srgb(255, 170, 40, 0.45f * Alpha), SE_BLEND_Additive);
			DrawTextShadowed(TEXT("LEGENDARNY PRZEDMIOT!"), W * 0.5f, BY - TextHeight(1.2f), 1.2f, Srgb(255, 230, 150, Alpha), true);
		}
		DrawTextShadowed(Game->GetLootName(), W * 0.5f, BY, bLegend ? 2.2f : 1.5f, FLinearColor(Color.R, Color.G, Color.B, Alpha), true);
		DrawTextShadowed(TEXT("I - otwórz ekwipunek i załóż"), W * 0.5f, BY + TextHeight(bLegend ? 2.2f : 1.5f), 0.9f, Gray(1.f, Alpha), true);
	}

	// combo
	if (!Mode->IsGameOver() && Game->GetComboJumps() > 0)
	{
		const float Pop = 1.f + 0.25f * FMath::Max(0.f, 1.f - (Game->ComboTimeLimit - Game->GetComboTimeLeft()) * 5.f);
		DrawTextShadowed(FString::Printf(TEXT("COMBO %d"), Game->GetCurrentCombo()), W * 0.5f, 200.f * Scale, 2.4f * Pop, Gold, true);  // pod paskiem bossa
		const float BarW = 320.f * Scale;
		const float BarX = (W - BarW) * 0.5f;
		const float Ratio = Game->GetComboTimeLeft() / FMath::Max(0.01f, Game->ComboTimeLimit);
		DrawRectColor(BarX - 3.f * Scale, 268.f * Scale, BarW + 6.f * Scale, 18.f * Scale, FLinearColor(0, 0, 0, 0.6f), FLinearColor(0, 0, 0, 0.6f));
		DrawRectColor(BarX, 271.f * Scale, BarW * Ratio, 12.f * Scale, Srgb(255, 230, 120), Srgb(255, 120, 30));
	}
	if (!Mode->IsGameOver() && Time - Game->GetLastAwardTime() < 1.6f)
	{
		const float T = (Time - Game->GetLastAwardTime()) / 1.6f;
		const int32 Combo = Game->GetLastAwardedCombo();
		const FString Label = Combo >= 40 ? TEXT("NIESAMOWITE!") : (Combo >= 20 ? TEXT("SUPER COMBO!") : TEXT("COMBO!"));
		DrawTextShadowed(Label, W * 0.5f, (330.f - 40.f * T) * Scale, 2.6f, Srgb(255, 200, 70, 1.f - T), true);
		DrawTextShadowed(FString::Printf(TEXT("%d pięter  +%d pkt"), Combo, Combo * Combo), W * 0.5f, (400.f - 40.f * T) * Scale, 1.4f,
			Gray(1.f, 1.f - T), true);
	}

	// komunikat (zakupy, zmiana broni)
	const float MessageAge = RealTime - Game->GetMessageTime();
	const float MessageLife = 2.f + 0.035f * Game->GetMessage().Len();   // dłuższy tekst wisi dłużej
	if (MessageAge < MessageLife && !Game->GetMessage().IsEmpty())
	{
		const float Alpha = FMath::Clamp((MessageLife - MessageAge) * 2.f, 0.f, 1.f);
		const float MessageY = Game->IsMenuOpen() ? Canvas->ClipY - 110.f * Scale : Canvas->ClipY - 250.f * Scale;
		DrawWrapped(Game->GetMessage(), W * 0.5f, MessageY, 1150.f * Scale, 0.85f, Srgb(255, 240, 180, Alpha));
	}

	switch (Game->GetOpenMenu())
	{
	case ETBMenu::Shop: DrawShopMenu(); break;
	case ETBMenu::Wizard: DrawWizardMenu(); break;
	case ETBMenu::Roulette: DrawRouletteMenu(); break;
	case ETBMenu::Inventory: DrawInventoryMenu(); break;
	case ETBMenu::Classes: DrawClassesMenu(); break;
	case ETBMenu::Master: DrawMasterMenu(); break;
	case ETBMenu::CaseOpen: DrawCaseMenu(); break;
	case ETBMenu::WeaponShop: DrawWeaponShopMenu(); break;
	case ETBMenu::ArmorShop: DrawArmorShopMenu(); break;
	case ETBMenu::SpellShop: DrawSpellShopMenu(); break;
	case ETBMenu::Abilities: DrawAbilitiesMenu(false); break;
	case ETBMenu::Haggle: DrawHaggleMenu(); break;
	case ETBMenu::Briefing: DrawBriefing(); break;
	case ETBMenu::Lesson: DrawLessonCard(); break;
	case ETBMenu::Note: DrawNoteMenu(); break;
	case ETBMenu::Wanderer: DrawWandererMenu(); break;
	case ETBMenu::Riddle: DrawRiddleMenu(); break;
	case ETBMenu::Dialog: DrawDialogMenu(); break;
	case ETBMenu::Shelter: DrawShelterMenu(); break;
	case ETBMenu::Villager: DrawVillagerMenu(); break;
	case ETBMenu::Pause: DrawPauseMenu(); break;
	case ETBMenu::Settings: DrawSettingsMenu(); break;
	case ETBMenu::Help: DrawHelpMenu(); break;
	case ETBMenu::Title: DrawTitleMenu(); break;
	default: break;
	}

	// koniec runu
	if (Mode->IsGameOver() || Game->GetOpenMenu() == ETBMenu::Death)
	{
		DrawGameOverScreen();
	}
	else
	{
		DeathShownAt = -1.f;
		bConfirmRestart = false;
	}
}

