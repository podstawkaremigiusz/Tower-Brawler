// Tower Brawler – grafiki z folderu GameArt sklejone w atlasy i rysowanie w paczkach.
// Atlas powstaje raz na uruchomienie, więc kolejne gry startują bez wczytywania plików od nowa.
#include "TBHUD.h"

#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "InputCoreTypes.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
	constexpr int32 AtlasSide = 4096;
	constexpr int32 AtlasGap = 2;               // brzeg grafiki powielony dookoła: sąsiad nigdy nie prześwituje

	struct FArtPixels
	{
		FTBArt* Art = nullptr;
		TArray<FColor> Pixels;
		int32 W = 0;
		int32 H = 0;
		int32 X = 0;
		int32 Y = 0;
	};

	// pamięć wspólna dla całego uruchomienia
	TMap<FName, FTBArt*> ArtByName;
	TMap<UTexture2D*, FVector2D> WhiteByPage;   // biały punkt na każdej stronie: prostokąty nie przerywają paczki

	UTexture2D* MakePage(const TArray<FColor>& Pixels, int32 W, int32 H, bool bSmooth, bool bWrap)
	{
		const TConstArrayView64<uint8> Bytes(reinterpret_cast<const uint8*>(Pixels.GetData()), static_cast<int64>(W) * H * 4);
		UTexture2D* Page = UTexture2D::CreateTransient(W, H, PF_B8G8R8A8, NAME_None, Bytes);
		if (!Page)
		{
			return nullptr;
		}
		Page->AddressX = bWrap ? TA_Wrap : TA_Clamp;
		Page->AddressY = bWrap ? TA_Wrap : TA_Clamp;
		Page->Filter = bSmooth ? TF_Bilinear : TF_Nearest;
		Page->SRGB = true;
		Page->NeverStream = true;
		Page->UpdateResource();
		Page->AddToRoot();   // zostaje w pamięci między kolejnymi grami
		return Page;
	}

	/** Nasze rysunki są zapisane w powiększeniu 4x (animacje 3x). Jeden punkt zamiast całego kwadratu wygląda tak samo, a zajmuje kilkanaście razy mniej. */
	bool ShrinkPixelArt(FArtPixels& Item, int32 Factor)
	{
		if (Item.W % Factor != 0 || Item.H % Factor != 0)
		{
			return false;
		}
		const int32 W = Item.W / Factor;
		const int32 H = Item.H / Factor;
		TArray<FColor> Small;
		Small.SetNumUninitialized(W * H);
		for (int32 Y = 0; Y < H; ++Y)
		{
			for (int32 X = 0; X < W; ++X)
			{
				const FColor First = Item.Pixels[Y * Factor * Item.W + X * Factor];
				for (int32 Part = 1; Part < Factor * Factor; ++Part)
				{
					if (Item.Pixels[(Y * Factor + Part / Factor) * Item.W + X * Factor + Part % Factor] != First)
					{
						return false;   // to nie jest równa siatka
					}
				}
				Small[Y * W + X] = First;
			}
		}
		Item.Pixels = MoveTemp(Small);
		Item.W = W;
		Item.H = H;
		return true;
	}

	void PackAtlas(TArray<FArtPixels>& Items, bool bSmooth)
	{
		Items.Sort([](const FArtPixels& L, const FArtPixels& R) { return L.H > R.H; });
		int32 Next = 0;
		while (Next < Items.Num())
		{
			// układanie w półki, od najwyższych grafik; na początku strony biały kwadrat
			const int32 Start = Next;
			int32 X = 8;
			int32 Y = 0;
			int32 RowH = 8;
			for (; Next < Items.Num(); ++Next)
			{
				FArtPixels& Item = Items[Next];
				const int32 W = Item.W + AtlasGap * 2;
				const int32 H = Item.H + AtlasGap * 2;
				if (X + W > AtlasSide)
				{
					X = 0;
					Y += RowH;
					RowH = 0;
				}
				if (Y + H > AtlasSide)
				{
					break;
				}
				Item.X = X + AtlasGap;
				Item.Y = Y + AtlasGap;
				X += W;
				RowH = FMath::Max(RowH, H);
			}
			const int32 Used = FMath::Min(AtlasSide, (Y + RowH + 3) / 4 * 4);
			TArray<FColor> Sheet;
			Sheet.SetNumZeroed(AtlasSide * Used);
			for (int32 Dot = 0; Dot < 64; ++Dot)
			{
				Sheet[(Dot / 8) * AtlasSide + Dot % 8] = FColor(255, 255, 255, 255);
			}
			for (int32 Index = Start; Index < Next; ++Index)
			{
				const FArtPixels& Item = Items[Index];
				for (int32 Row = -AtlasGap; Row < Item.H + AtlasGap; ++Row)
				{
					const int32 FromRow = FMath::Clamp(Row, 0, Item.H - 1) * Item.W;
					const int32 ToRow = (Item.Y + Row) * AtlasSide + Item.X;
					for (int32 Col = -AtlasGap; Col < Item.W + AtlasGap; ++Col)
					{
						Sheet[ToRow + Col] = Item.Pixels[FromRow + FMath::Clamp(Col, 0, Item.W - 1)];
					}
				}
			}
			UTexture2D* Page = MakePage(Sheet, AtlasSide, Used, bSmooth, false);
			if (Page)
			{
				WhiteByPage.Add(Page, FVector2D(4.0 / AtlasSide, 4.0 / Used));
			}
			for (int32 Index = Start; Index < Next; ++Index)
			{
				const FArtPixels& Item = Items[Index];
				Item.Art->Page = Page;
				Item.Art->UvMin = FVector2D(static_cast<double>(Item.X) / AtlasSide, static_cast<double>(Item.Y) / Used);
				Item.Art->UvSize = FVector2D(static_cast<double>(Item.W) / AtlasSide, static_cast<double>(Item.H) / Used);
			}
			if (Next == Start)
			{
				++Next;   // za duża grafika (nie powinno się zdarzyć): pomijamy zamiast kręcić się w kółko
			}
		}
	}

	bool LoadPixels(const FString& Path, FImage& Image)
	{
		if (!FImageUtils::LoadImage(*Path, Image) || Image.SizeX < 1 || Image.SizeY < 1)
		{
			UE_LOG(LogTemp, Warning, TEXT("TowerBrawler: brak grafiki %s"), *Path);
			return false;
		}
		if (Image.Format != ERawImageFormat::BGRA8 || Image.GammaSpace != EGammaSpace::sRGB)
		{
			Image.ChangeFormat(ERawImageFormat::BGRA8, EGammaSpace::sRGB);
		}
		return true;
	}

	/** Gotowe arkusze (GameArt/Arkusze): kilka dużych obrazków zamiast tysięcy małych plików. Spis mówi, gdzie co leży. */
	void LoadSheets(const FString& Folder)
	{
		TArray<FString> Lines;
		if (!FFileHelper::LoadFileToStringArray(Lines, *(Folder / TEXT("spis.txt"))))
		{
			return;
		}
		UTexture2D* Page = nullptr;
		double PageW = 1.0;
		double PageH = 1.0;
		for (const FString& Line : Lines)
		{
			TArray<FString> Parts;
			Line.ParseIntoArray(Parts, TEXT(" "));
			if (Parts.Num() == 3 && Parts[0] == TEXT("#"))
			{
				Page = nullptr;
				FImage Image;
				if (LoadPixels(Folder / Parts[1], Image))
				{
					TArray<FColor> Pixels;
					Pixels.Append(reinterpret_cast<const FColor*>(Image.RawData.GetData()), static_cast<int32>(Image.SizeX * Image.SizeY));
					Page = MakePage(Pixels, static_cast<int32>(Image.SizeX), static_cast<int32>(Image.SizeY), FCString::Atoi(*Parts[2]) != 0, false);
					PageW = static_cast<double>(Image.SizeX);
					PageH = static_cast<double>(Image.SizeY);
				}
				if (Page)
				{
					WhiteByPage.Add(Page, FVector2D(4.0 / PageW, 4.0 / PageH));
				}
			}
			else if (Parts.Num() == 7 && Page)
			{
				// nazwa, rozmiar rysowania, miejsce na arkuszu, rozmiar na arkuszu
				FTBArt* Made = new FTBArt();
				Made->Width = FCString::Atoi(*Parts[1]);
				Made->Height = FCString::Atoi(*Parts[2]);
				Made->Page = Page;
				Made->UvMin = FVector2D(FCString::Atoi(*Parts[3]) / PageW, FCString::Atoi(*Parts[4]) / PageH);
				Made->UvSize = FVector2D(FCString::Atoi(*Parts[5]) / PageW, FCString::Atoi(*Parts[6]) / PageH);
				ArtByName.Add(FName(*Parts[0]), Made);
			}
		}
	}
}

void ATBHUD::LoadArt()
{
	if (ArtByName.Num() == 0)
	{
		[[maybe_unused]] const double Began = FPlatformTime::Seconds();
		const FString Folder = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("GameArt"));
		LoadSheets(Folder / TEXT("Arkusze"));
		TArray<FString> Files;
		IFileManager::Get().FindFiles(Files, *(Folder / TEXT("*.png")), true, false);
		TArray<FString> Photos;   // zdjęcia (np. prawdziwy kot do zbliżenia) mogą być w JPG
		IFileManager::Get().FindFiles(Photos, *(Folder / TEXT("*.jpg")), true, false);
		Files.Append(Photos);
		TArray<FArtPixels> Sharp;
		TArray<FArtPixels> Smooth;
		for (const FString& FileName : Files)
		{
			const FString Name = FPaths::GetBaseFilename(FileName);
			FImage Image;
			if (ArtByName.Contains(FName(*Name)) || !LoadPixels(Folder / FileName, Image))
			{
				continue;   // jest już na arkuszu
			}
			FArtPixels Item;
			Item.W = static_cast<int32>(Image.SizeX);
			Item.H = static_cast<int32>(Image.SizeY);
			Item.Pixels.Append(reinterpret_cast<const FColor*>(Image.RawData.GetData()), Item.W * Item.H);
			FTBArt* Made = new FTBArt();
			Made->Width = Item.W;
			Made->Height = Item.H;
			Item.Art = Made;
			ArtByName.Add(FName(*Name), Made);
			// gładkie zostają tylko zdjęcie kota, ikony i czcionka (rysowane w nierównych skalach)
			const bool bSmooth = Name.StartsWith(TEXT("cat_real")) || Name.StartsWith(TEXT("icon_")) || Name.StartsWith(TEXT("ui_"));
			const bool bWrap = Name.StartsWith(TEXT("tower_")) || Name.StartsWith(TEXT("ledge_")) || Name.StartsWith(TEXT("ground_")) || Name.StartsWith(TEXT("fx_mist"))
				|| Name.StartsWith(TEXT("bg_"));
			if (!bSmooth && !ShrinkPixelArt(Item, 4))
			{
				ShrinkPixelArt(Item, 3);
			}
			if (bWrap || Item.W > 1500 || Item.H > 1500)
			{
				Made->Page = MakePage(Item.Pixels, Item.W, Item.H, bSmooth, bWrap);   // powtarzane wzory muszą mieć własną teksturę
			}
			else if (Name == TEXT("white"))
			{
				Made->bWhite = true;
			}
			else
			{
				(bSmooth ? Smooth : Sharp).Add(MoveTemp(Item));
			}
		}
		PackAtlas(Sharp, false);
		PackAtlas(Smooth, true);
		for (const TPair<FName, FTBArt*>& Pair : ArtByName)
		{
			const FString Name = Pair.Key.ToString();
			if (Name.EndsWith(TEXT("_add")))
			{
				continue;
			}
			// Mieszanie addytywne w UE (One/One) ignoruje przezroczystość grafiki, stąd wersje _add z kolorem już przemnożonym.
			if (FTBArt* const* Additive = ArtByName.Find(FName(*(Name + TEXT("_add")))))
			{
				Pair.Value->Additive = *Additive;
			}
		}
		UE_LOG(LogTemp, Display, TEXT("TowerBrawler: %d grafik w %d atlasach, wczytane w %.1f s"), ArtByName.Num(), WhiteByPage.Num(), FPlatformTime::Seconds() - Began);
	}
	if (FTBArt* White = Art(TEXT("white")))
	{
		for (const TPair<UTexture2D*, FVector2D>& Pair : WhiteByPage)
		{
			White->Page = Pair.Key;
			White->UvMin = Pair.Value;
			White->UvSize = FVector2D(0.0, 0.0);
			break;
		}
	}
	FontTexture = Art(TEXT("ui_font"));
	InkTexture = Art(TEXT("ui_fontink"));
	if (InkTexture && FontTexture && InkTexture->Page != FontTexture->Page)
	{
		InkTexture = nullptr;   // różne strony atlasu: obwódki w świecie wrócą do zwykłego rysowania
	}
	RetroTextArt = FTBArt();
	RetroTextArt.Page = FontTexture ? FontTexture->Page : nullptr;
	GlowTexture = Art(TEXT("fx_glow"));
	GlowPixels = Art(TEXT("fx_glow_px"));
}

FTBArt* ATBHUD::Art(const TCHAR* Name) const
{
	FTBArt* const* Found = ArtByName.Find(FName(Name));
	return Found ? *Found : nullptr;
}

void ATBHUD::DrawTris(FTBArt* Texture, const TArray<FCanvasUVTri>& Tris, ESimpleElementBlendMode Blend)
{
	if (!Canvas || Tris.Num() == 0 || !Texture)
	{
		return;
	}
	if (bLowRes)
	{
		if (Texture == FontTexture || Texture == InkTexture)
		{
			// napisy czekają i trafiają na ekran w pełnej ostrości (EndRetro)
			// (obie grafiki leżą na tej samej stronie atlasu, więc od razu zapisujemy współrzędne atlasu)
			for (FCanvasUVTri Tri : Tris)
			{
				Tri.V0_Pos *= RetroUp;
				Tri.V1_Pos *= RetroUp;
				Tri.V2_Pos *= RetroUp;
				Tri.V0_UV = Texture->UvMin + Tri.V0_UV * Texture->UvSize;
				Tri.V1_UV = Texture->UvMin + Tri.V1_UV * Texture->UvSize;
				Tri.V2_UV = Texture->UvMin + Tri.V2_UV * Texture->UvSize;
				RetroText.Add(Tri);
			}
			return;
		}
		if (Texture == GlowTexture && GlowPixels)
		{
			Texture = GlowPixels;
		}
	}
	const bool bAdd = Blend == SE_BLEND_Additive;
	if (bAdd && Texture->Additive)
	{
		Texture = Texture->Additive;
	}
	UTexture2D* Page = Texture->Page;
	FVector2D UvMin = Texture->UvMin;
	if (Texture->bWhite && PendingPage)
	{
		// prostokąt dołącza do bieżącej paczki, każda strona ma swój biały punkt
		if (const FVector2D* Spot = WhiteByPage.Find(PendingPage))
		{
			Page = PendingPage;
			UvMin = *Spot;
		}
	}
	if (!Page)
	{
		return;
	}
	if (Page != PendingPage || Blend != PendingBlend || PendingTris.Num() > 6000)
	{
		FlushTris();
		PendingPage = Page;
		PendingBlend = Blend;
	}
	const FVector2D UvSize = Texture->UvSize;
	PendingTris.Reserve(PendingTris.Num() + Tris.Num());
	for (FCanvasUVTri Tri : Tris)
	{
		Tri.V0_UV = UvMin + Tri.V0_UV * UvSize;
		Tri.V1_UV = UvMin + Tri.V1_UV * UvSize;
		Tri.V2_UV = UvMin + Tri.V2_UV * UvSize;
		if (bAdd)
		{
			// kolor wierzchołków też przemnażamy przez alfę, bo One/One jej nie użyje
			FLinearColor* Colors[3] = { &Tri.V0_Color, &Tri.V1_Color, &Tri.V2_Color };
			for (FLinearColor* Color : Colors)
			{
				Color->R *= Color->A;
				Color->G *= Color->A;
				Color->B *= Color->A;
				Color->A = 1.f;
			}
		}
		PendingTris.Add(Tri);
	}
}

void ATBHUD::FlushTris()
{
	if (Canvas && PendingPage && PendingTris.Num() > 0)
	{
		if (const FTexture* Resource = PendingPage->GetResource())
		{
			FCanvasTriangleItem Item(PendingTris, Resource);
			Item.BlendMode = PendingBlend;
			Canvas->DrawItem(Item);
			++DrawCalls;
		}
	}
	PendingTris.Reset();
	PendingPage = nullptr;
}

void ATBHUD::DrawPerf(double DrawSeconds)
{
	APlayerController* PC = GetOwningPlayerController();
	if (PC && PC->WasInputKeyJustPressed(EKeys::F3))
	{
		bShowPerf = !bShowPerf;
	}
	const float Frame = GetWorld()->GetDeltaSeconds();
	SmoothFrame += (Frame - SmoothFrame) * 0.05f;
	if (Frame > WorstFrame || RealTime > WorstUntil)
	{
		WorstFrame = Frame;
		WorstUntil = RealTime + 2.f;
	}
	if (!bShowPerf)
	{
		return;
	}
	DrawTextShadowed(FString::Printf(TEXT("%d klatek/s   najgorsza %.0f ms   rysowanie %.1f ms   paczki %d"), FMath::RoundToInt(1.f / FMath::Max(0.001f, SmoothFrame)), WorstFrame * 1000.f,
		static_cast<float>(DrawSeconds * 1000.0), DrawCalls), Canvas->ClipX * 0.5f, Canvas->ClipY * 0.13f, 0.8f, FLinearColor(0.4f, 1.f, 0.5f, 1.f), true);
}
