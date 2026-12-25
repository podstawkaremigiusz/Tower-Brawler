// Tower Brawler – pikselowa czcionka (atlas GameArt/ui_font.png) z obwódką i napisy 3D.
#include "TBHUD.h"

#include "TBFontData.h"

#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"

namespace
{
	const TBFont::FGlyph* FindGlyph(TCHAR Char)
	{
		const int32 Code = static_cast<int32>(Char);
		if (Code >= 32 && Code <= 126)
		{
			return &TBFont::Glyphs[Code - 32];   // ASCII leży w atlasie po kolei
		}
		for (int32 Index = 95; Index < TBFont::GlyphCount; ++Index)
		{
			if (TBFont::Glyphs[Index].Code == Code)
			{
				return &TBFont::Glyphs[Index];
			}
		}
		if (Code == 0x2014 || Code == 0x2212)
		{
			return &TBFont::Glyphs['-' - 32];
		}
		return &TBFont::Glyphs['?' - 32];
	}

	FLinearColor FontDarker(const FLinearColor& Color, float Amount)
	{
		return FLinearColor(Color.R * Amount, Color.G * Amount, Color.B * Amount, Color.A);
	}
}

float ATBHUD::FontPixel(float FinalScale) const
{
	return 2.4f * FinalScale;   // jeden piksel czcionki na ekranie
}

void ATBHUD::MeasureText(const FString& Text, float& OutW, float& OutH, float FinalScale) const
{
	const float Px = FontPixel(FinalScale);
	int32 Units = 0;
	for (const TCHAR Char : Text)
	{
		Units += FindGlyph(Char)->Advance;
	}
	OutW = Units * Px;
	OutH = TBFont::CellH * Px;
}

void ATBHUD::AddTextTris(TArray<FCanvasUVTri>& Tris, const FString& Text, float X, float Y, float Px, const FLinearColor& Top, const FLinearColor& Bottom) const
{
	const float CellW = TBFont::CellW * Px;
	const float CellH = TBFont::CellH * Px;
	for (const TCHAR Char : Text)
	{
		const TBFont::FGlyph* Glyph = FindGlyph(Char);
		if (Char != TEXT(' '))
		{
			const float U0 = static_cast<float>(Glyph->X) / TBFont::AtlasW;
			const float V0 = static_cast<float>(Glyph->Y) / TBFont::AtlasH;
			const float U1 = static_cast<float>(Glyph->X + TBFont::CellW) / TBFont::AtlasW;
			const float V1 = static_cast<float>(Glyph->Y + TBFont::CellH) / TBFont::AtlasH;
			AddQuad(Tris, FVector2D(X, Y), FVector2D(X + CellW, Y), FVector2D(X + CellW, Y + CellH), FVector2D(X, Y + CellH),
				FVector2D(U0, V0), FVector2D(U1, V0), FVector2D(U1, V1), FVector2D(U0, V1), Top, Top, Bottom, Bottom);
		}
		X += Glyph->Advance * Px;
	}
}

void ATBHUD::DrawPixelText(const FString& Text, float X, float Y, float FinalScale, const FLinearColor& Color, bool bOutline)
{
	FTBArt* FontArt = Art(TEXT("ui_font"));
	if (!FontArt || Text.IsEmpty())
	{
		return;
	}
	const float Px = FontPixel(FinalScale);
	TArray<FCanvasUVTri> Tris;
	if (bOutline)
	{
		// gruba pikselowa obwódka + cień: wypieczone w osobnym obrazku, więc litera to dwa prostokąty zamiast jedenastu
		const FLinearColor Ink(0.05f, 0.02f, 0.08f, Color.A);
		if (FTBArt* InkArt = Art(TEXT("ui_fontink")))
		{
			TArray<FCanvasUVTri> InkTris;
			float PenX = X - Px;
			for (const TCHAR Char : Text)
			{
				const TBFont::FGlyph* Glyph = FindGlyph(Char);
				if (Char != TEXT(' '))
				{
					const float Col = static_cast<float>(Glyph->X / TBFont::CellW);
					const float Row = static_cast<float>(Glyph->Y / TBFont::CellH);
					const float U0 = Col / 16.f;
					const float U1 = (Col + 1.f) / 16.f;
					const float V0 = Row / 8.f;
					const float V1 = (Row + 1.f) / 8.f;
					const float InkW = (TBFont::CellW + 4) * Px;
					const float InkH = (TBFont::CellH + 4) * Px;
					AddQuad(InkTris, FVector2D(PenX, Y - Px), FVector2D(PenX + InkW, Y - Px), FVector2D(PenX + InkW, Y - Px + InkH), FVector2D(PenX, Y - Px + InkH),
						FVector2D(U0, V0), FVector2D(U1, V0), FVector2D(U1, V1), FVector2D(U0, V1), Ink, Ink, Ink, Ink);
				}
				PenX += Glyph->Advance * Px;
			}
			DrawTris(InkArt, InkTris);
		}
	}
	AddTextTris(Tris, Text, X, Y, Px, Color, FontDarker(Color, 0.86f));
	DrawTris(FontArt, Tris);
}

void ATBHUD::DrawPixelText3D(const FString& Text, float CenterX, float Y, float FinalScale, const FLinearColor& FaceTop, const FLinearColor& FaceBottom,
	const FLinearColor& Side, int32 Depth)
{
	FTBArt* FontArt = Art(TEXT("ui_font"));
	if (!FontArt || Text.IsEmpty())
	{
		return;
	}
	const float Px = FontPixel(FinalScale);
	float Width = 0.f;
	float Height = 0.f;
	MeasureText(Text, Width, Height, FinalScale);
	const float X = CenterX - Width * 0.5f;
	TArray<FCanvasUVTri> Tris;
	const FLinearColor Ink(0.04f, 0.01f, 0.06f, FaceTop.A);
	const float Step = bLowRes ? Px * 0.5f : FMath::Max(1.f, Px * 0.5f);
	// wyciągnięcie w głąb: warstwy coraz ciemniejsze, z obwódką na samym dnie
	for (int32 Layer = Depth; Layer >= 1; --Layer)
	{
		const float D = Layer * Step;
		if (Layer == Depth)
		{
			for (const FVector2D& Offset : { FVector2D(-Px, 0.f), FVector2D(Px, 0.f), FVector2D(0.f, -Px), FVector2D(0.f, Px) })
			{
				AddTextTris(Tris, Text, X + D + Offset.X, Y + D + Offset.Y, Px, Ink, Ink);
			}
		}
		const float Shade = 0.45f + 0.55f * (1.f - static_cast<float>(Layer) / Depth);
		AddTextTris(Tris, Text, X + D, Y + D, Px, FontDarker(Side, Shade), FontDarker(Side, Shade * 0.8f));
	}
	for (const FVector2D& Offset : { FVector2D(-Px, 0.f), FVector2D(Px, 0.f), FVector2D(0.f, -Px), FVector2D(0.f, Px) })
	{
		AddTextTris(Tris, Text, X + Offset.X, Y + Offset.Y, Px, Ink, Ink);
	}
	AddTextTris(Tris, Text, X, Y, Px, FaceTop, FaceBottom);
	// błysk na górnej krawędzi liter
	AddTextTris(Tris, Text, X, Y - Px * 0.5f, Px, FLinearColor(1.f, 1.f, 1.f, 0.25f * FaceTop.A), FLinearColor(1.f, 1.f, 1.f, 0.f));
	DrawTris(FontArt, Tris);
}
