// Tower Brawler – v23: wielkie drzewko (T) z przesuwaniem i przybliżaniem oraz ekran umiejętności (J).
#include "TBHUD.h"

#include "TBData.h"
#include "TBGameMode.h"
#include "TBTowerGame.h"

#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"

namespace
{
	FLinearColor TreeRgb(uint8 R, uint8 G, uint8 B, float Alpha = 1.f)
	{
		FLinearColor Color(FColor(R, G, B));
		Color.A = Alpha;
		return Color;
	}

	FLinearColor TreeGray(float Value, float Alpha = 1.f)
	{
		return FLinearColor(Value, Value, Value, Alpha);
	}

	const TCHAR* NodeName(int32 Node) { return Node < TBData::SkillCount ? TBData::Skills[Node].Name : TBData::TreeNodes[Node].Name; }
	const TCHAR* NodeIcon(int32 Node) { return Node < TBData::SkillCount ? TBData::Skills[Node].Icon : TBData::TreeNodes[Node].Icon; }
}

float ATBHUD::FitScale(const FString& Text, float TextScale, float MaxWidth) const
{
	float Width = 0.f;
	float Height = 0.f;
	MeasureText(Text, Width, Height, TextScale * Scale * TextMul);
	return Width > MaxWidth ? TextScale * MaxWidth / Width : TextScale;
}

void ATBHUD::SplitName(const FString& Name, FString& First, FString& Second)
{
	// podział na dwa podobnie długie wiersze, zawsze na spacji
	int32 Cut = -1;
	for (int32 Char = 0; Char < Name.Len(); ++Char)
	{
		if (Name.Mid(Char, 1) == TEXT(" ") && (Cut < 0 || FMath::Abs(Char * 2 - Name.Len()) < FMath::Abs(Cut * 2 - Name.Len())))
		{
			Cut = Char;
		}
	}
	First = Cut > 0 ? Name.Left(Cut) : Name;
	Second = Cut > 0 ? Name.RightChop(Cut + 1) : FString();
}

// ------------------------------------------------------------------ wielkie drzewko

void ATBHUD::TreeTooltip(int32 Node, int32 PathLen)
{
	const TBData::FTreeNode& Def = TBData::TreeNodes[Node];
	const bool bSkill = Node < TBData::SkillCount;
	Tooltip.bShow = true;
	Tooltip.Title = NodeName(Node);
	Tooltip.TitleColor = Def.Kind == 2 ? TreeRgb(255, 120, 90) : (Def.Kind == 3 ? TreeRgb(255, 220, 120) : (Def.Kind == 1 ? TreeRgb(255, 200, 110) : TreeRgb(190, 215, 255)));
	if (bSkill)
	{
		const TBData::FSkillDef& Skill = TBData::Skills[Node];
		Tooltip.Add(Skill.Description, TreeGray(1.f));
		Tooltip.Add(Skill.HowTo, TreeRgb(170, 220, 255));
		const FString Lock = Game->SkillLockReason(Node);
		if (!Lock.IsEmpty())
		{
			Tooltip.Add(Lock, TreeRgb(255, 170, 120));
		}
	}
	else
	{
		if (Def.Kind == 2)
		{
			Tooltip.Add(TEXT("KAMIEŃ WĘGIELNY: zmienia zasady gry"), TreeRgb(255, 150, 120));
		}
		if (Def.Description[0] != 0)
		{
			Tooltip.Add(Def.Description, TreeGray(1.f));
		}
		if (Def.Stat1 < TBData::StatCount)
		{
			Tooltip.Add(StatLine(Def.Stat1, Def.Value1), TreeRgb(150, 240, 150));
		}
		if (Def.Stat2 < TBData::StatCount)
		{
			Tooltip.Add(StatLine(Def.Stat2, Def.Value2), Def.Value2 < 0.f ? TreeRgb(255, 130, 120) : TreeRgb(150, 240, 150));
		}
	}
	if (Def.Kind == 3)
	{
		return;
	}
	if (Game->HasSkill(Node))
	{
		Tooltip.Add(FString::Printf(TEXT("Masz to. Prawy przycisk: zwrot punktu za %d zł."), Game->GetRefundCost()), TreeRgb(255, 215, 90));
	}
	else if (PathLen > 0)
	{
		Tooltip.Add(PathLen == 1 ? FString(TEXT("Kliknij: 1 punkt.")) : FString::Printf(TEXT("Kliknij: cała droga za %d pkt (masz %d)."), PathLen, Game->GetSkillPoints()),
			PathLen <= Game->GetSkillPoints() ? TreeRgb(140, 240, 140) : TreeRgb(255, 130, 120));
	}
}

void ATBHUD::DrawWizardMenu()
{
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	DrawRectColor(0.f, 0.f, W, H, TreeRgb(16, 11, 30, 0.985f), TreeRgb(8, 6, 18, 0.99f));
	if (TreeZoom <= 0.f)
	{
		// pierwsze otwarcie: początek twojej drogi w kadrze
		TreeZoom = 0.72f;
		const int32 Start = TBData::TreeHub + FMath::Clamp(Game->GetClassFamily(), 0, 4);
		TreePan = FVector2D(TBData::TreeNodes[Start].X * 1.6f, TBData::TreeNodes[Start].Y * 1.6f);
	}
	if (bPanning)
	{
		TreePan = PanStart - (Mouse - PanMouse) / (TreeZoom * Scale);
	}
	TreePan.X = FMath::Clamp(TreePan.X, -1700.0, 1700.0);
	TreePan.Y = FMath::Clamp(TreePan.Y, -1700.0, 1700.0);
	const float Z = TreeZoom * Scale;
	const FVector2D Mid(W * 0.5f, H * 0.52f);
	auto At = [&](int32 Node)
	{
		return Mid + (FVector2D(TBData::TreeNodes[Node].X, TBData::TreeNodes[Node].Y) - TreePan) * Z;
	};
	auto Shown = [&](const FVector2D& P)
	{
		return P.X > -80.f && P.X < W + 80.f && P.Y > -80.f && P.Y < H + 80.f;
	};
	static const float Sizes[4] = { 19.f, 32.f, 42.f, 42.f };
	auto Has = [&](int32 Node) { return Game->HasSkill(Node) || Game->IsTreeRoot(Node); };

	// węzeł pod kursorem i najkrótsza droga do niego
	HoveredSkill = -1;
	const float Top = 84.f * Scale;
	if (Mouse.Y > Top && Mouse.Y < H - 60.f * Scale && !bPanning)
	{
		for (int32 Node = 0; Node < TBData::TreeNodeCount; ++Node)
		{
			const float R = Sizes[TBData::TreeNodes[Node].Kind] * Z + 5.f * Scale;
			const FVector2D P = At(Node) - Mouse;
			if (P.X * P.X + P.Y * P.Y < R * R)
			{
				HoveredSkill = Node;
				break;
			}
		}
	}
	TArray<int32> Path;
	if (HoveredSkill >= 0 && !Has(HoveredSkill))
	{
		Game->FindTreePath(HoveredSkill, Path);
	}

	// tło: poświata czterech dróg
	static const uint8 Quarter[4][5] = { { 90, 130, 240, 0, 0 }, { 80, 190, 120, 0, 0 }, { 180, 100, 240, 0, 0 }, { 190, 190, 80, 0, 0 } };
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const FVector2D P = Mid + (FVector2D(TBData::TreeNodes[TBData::TreeHub + 1 + Index].X * 4.6f, TBData::TreeNodes[TBData::TreeHub + 1 + Index].Y * 4.6f) - TreePan) * Z;
		DrawSprite(Art(TEXT("fx_glow")), P, FVector2D(2300.f, 2300.f) * Z, FVector2D(0.5f, 0.5f), false, 0.f, TreeRgb(Quarter[Index][0], Quarter[Index][1], Quarter[Index][2], 0.16f), SE_BLEND_Additive);
	}

	// połączenia
	for (int32 Edge = 0; Edge < TBData::TreeEdgeCount; ++Edge)
	{
		const int32 A = TBData::TreeEdges[Edge][0];
		const int32 B = TBData::TreeEdges[Edge][1];
		const FVector2D PA = At(A);
		const FVector2D PB = At(B);
		if (!Shown(PA) && !Shown(PB))
		{
			continue;
		}
		const bool bLit = Has(A) && Has(B);
		const bool bPath = (Path.Contains(A) || Has(A)) && (Path.Contains(B) || Has(B)) && Path.Num() > 0 && !bLit;
		const bool bNear = Has(A) || Has(B);
		DrawLineQuad(PA, PB, (bLit ? 7.f : (bPath ? 6.f : 3.5f)) * FMath::Max(0.6f, TreeZoom) * Scale,
			bLit ? TreeRgb(255, 205, 80) : (bPath ? TreeRgb(140, 230, 255) : (bNear ? TreeRgb(130, 118, 170) : TreeRgb(62, 54, 90))));
	}

	// koła węzłów (jedna strona atlasu), potem ikony (druga) - tak rysuje się najszybciej
	for (int32 Node = 0; Node < TBData::TreeNodeCount; ++Node)
	{
		const FVector2D P = At(Node);
		if (!Shown(P))
		{
			continue;
		}
		const TBData::FTreeNode& Def = TBData::TreeNodes[Node];
		const bool bHas = Has(Node);
		const bool bHover = Node == HoveredSkill;
		const float R = Sizes[Def.Kind] * Z * (bHover ? 1.15f : 1.f);
		FLinearColor Ring = bHas ? TreeRgb(255, 210, 80) : (Path.Contains(Node) ? TreeRgb(140, 230, 255) : (Def.Kind == 2 ? TreeRgb(170, 70, 60) : (Def.Kind == 1 ? TreeRgb(130, 110, 80) : TreeRgb(84, 74, 118))));
		if (Def.Kind == 2 || (Def.Kind == 1 && bHas))
		{
			DrawSprite(Art(TEXT("fx_glow")), P, FVector2D(R, R) * 4.4f, FVector2D(0.5f, 0.5f), false, 0.f, Def.Kind == 2 ? TreeRgb(255, 80, 50, bHas ? 0.6f : 0.22f) : TreeRgb(255, 200, 80, 0.4f), SE_BLEND_Additive);
		}
		DrawSprite(Art(TEXT("ui_node")), P, FVector2D(R, R) * 2.45f, FVector2D(0.5f, 0.5f), false, 0.f, TreeRgb(6, 4, 14));
		DrawSprite(Art(TEXT("ui_node")), P, FVector2D(R, R) * 2.2f, FVector2D(0.5f, 0.5f), false, 0.f, Ring);
		DrawSprite(Art(TEXT("ui_node")), P, FVector2D(R, R) * 1.8f, FVector2D(0.5f, 0.5f), false, 0.f, bHas ? TreeRgb(74, 56, 34) : (bHover ? TreeRgb(64, 54, 110) : TreeRgb(26, 20, 48)));
	}
	for (int32 Node = 0; Node < TBData::TreeNodeCount; ++Node)
	{
		const FVector2D P = At(Node);
		if (!Shown(P) || (TBData::TreeNodes[Node].Kind == 0 && TreeZoom < 0.42f))
		{
			continue;
		}
		const float R = Sizes[TBData::TreeNodes[Node].Kind] * Z;
		const bool bBright = Has(Node) || Path.Contains(Node) || Node == HoveredSkill;
		const int32 Family = TBData::SkillFamily(Node);
		const bool bForeign = Family > 0 && Family != Game->GetClassFamily();
		DrawSprite(Art(NodeIcon(Node)), P, FVector2D(R, R) * 1.55f, FVector2D(0.5f, 0.5f), false, 0.f, TreeGray(bBright ? 1.f : (bForeign ? 0.3f : 0.62f)));
	}
	// nazwy: najpierw początki dróg i kamienie węgielne, potem reszta; napis, który wszedłby na inny, znika
	if (TreeZoom > 0.45f)
	{
		TArray<FVector2D> Taken;   // pary: lewy górny i prawy dolny róg
		const float TextSize = 0.62f;
		const float TextH = TextHeight(TextSize);
		static const uint8 Order[3] = { 3, 2, 1 };
		for (const uint8 Kind : Order)
		{
			for (int32 Node = 0; Node < TBData::TreeNodeCount; ++Node)
			{
				const FVector2D P = At(Node);
				if (TBData::TreeNodes[Node].Kind != Kind || !Shown(P))
				{
					continue;
				}
				float TextW = 0.f;
				float Unused = 0.f;
				MeasureText(NodeName(Node), TextW, Unused, TextSize * Scale * TextMul);
				const float TextY = P.Y + Sizes[Kind] * Z * 1.25f;
				const FVector2D Min(P.X - TextW * 0.5f - 6.f * Scale, TextY);
				const FVector2D Max(P.X + TextW * 0.5f + 6.f * Scale, TextY + TextH);
				bool bFree = true;
				for (int32 Index = 0; Index + 1 < Taken.Num() && bFree; Index += 2)
				{
					bFree = Max.X < Taken[Index].X || Min.X > Taken[Index + 1].X || Max.Y < Taken[Index].Y || Min.Y > Taken[Index + 1].Y;
				}
				if (!bFree)
				{
					continue;
				}
				Taken.Add(Min);
				Taken.Add(Max);
				DrawTextShadowed(NodeName(Node), P.X, TextY, TextSize, Has(Node) ? TreeRgb(255, 220, 130) : TreeGray(0.86f), true);
			}
		}
	}
	if (HoveredSkill >= 0)
	{
		Buttons.Add({ Mouse - FVector2D(4.f, 4.f), Mouse + FVector2D(4.f, 4.f), ETBUiAction::Skill, HoveredSkill });
		TreeTooltip(HoveredSkill, Path.Num());
	}

	// góra i dół
	DrawRectColor(0.f, 0.f, W, Top, TreeRgb(40, 28, 70, 0.96f), TreeRgb(24, 16, 44, 0.96f));
	DrawRectColor(0.f, Top, W, 4.f * Scale, TreeRgb(220, 170, 70), TreeRgb(150, 100, 40));
	DrawTextShadowed(TEXT("DRZEWKO"), W * 0.5f, 14.f * Scale, 1.5f, TreeRgb(255, 220, 120), true);
	DrawTextShadowed(FString::Printf(TEXT("Punkty: %d"), Game->GetSkillPoints()), 40.f * Scale, 22.f * Scale, 1.1f, TreeRgb(150, 220, 255), false);
	DrawTextShadowed(FString::Printf(TEXT("Rozdane: %d z %d"), Game->GetTreeCount(), TBData::TreeNodeCount - 5), 40.f * Scale + 280.f * Scale, 32.f * Scale, 0.7f, TreeGray(0.7f), false);
	const float BW = 270.f * Scale;
	const float BH = 54.f * Scale;
	MenuButton(TEXT("UMIEJĘTNOŚCI (J)"), W - 2.f * BW - 60.f * Scale, 14.f * Scale, BW, BH, ETBUiAction::OpenAbilities, 0, TreeRgb(70, 110, 190));
	MenuButton(TEXT("ZAMKNIJ"), W - BW - 40.f * Scale, 14.f * Scale, BW, BH, ETBUiAction::Close, 0, TreeRgb(150, 60, 60));
	DrawRectColor(0.f, H - 52.f * Scale, W, 52.f * Scale, TreeRgb(24, 16, 44, 0.94f), TreeRgb(16, 10, 30, 0.96f));
	DrawTextShadowed(TEXT("Przeciągnij tło, żeby przesunąć.  Kółko: przybliżenie.  Klik w daleki punkt kupuje całą drogę.  Punkty: poziom +1, punkt kontrolny +1, boss +2, wielki boss +3"),
		W * 0.5f, H - 40.f * Scale, 0.6f, TreeRgb(200, 190, 230), true);
}

// ------------------------------------------------------------------ umiejętności (J) i zwoje u mistrza czarów

void ATBHUD::DrawAbilityCard(int32 Spell, float X, float Y, float Size, bool bSmall)
{
	const TBData::FSpellDef& Def = TBData::Spells[Spell];
	const bool bKnown = Game->IsSpellKnown(Spell);
	const bool bPicked = PickedAbility == Spell;
	const bool bHover = IsMouseOver(X, Y, Size, Size);
	const int32 Family = TBData::SpellFamily[Spell];
	const FLinearColor Edge = bPicked ? TreeGray(1.f) : (bKnown ? TreeRgb(255, 210, 80) : (Family > 0 ? ClassColor(Family) : TreeRgb(110, 150, 220)));
	DrawRectColor(X, Y, Size, Size, bKnown ? TreeRgb(70, 56, 110) : TreeRgb(30, 25, 50), bKnown ? TreeRgb(36, 28, 64) : TreeRgb(16, 13, 30));
	DrawFrame(X, Y, Size, Size, (bPicked ? 5.f : (bHover ? 4.f : 2.f)) * Scale, Edge);
	const FString Lock = Game->AbilityLockReason(Spell);
	DrawSprite(Art(Def.Icon), FVector2D(X + Size * 0.5f, Y + Size * 0.5f), FVector2D(Size, Size) * 0.76f, FVector2D(0.5f, 0.5f), false, 0.f, TreeGray(bKnown || Lock.IsEmpty() ? 1.f : 0.4f));
	if (bKnown && !bSmall)
	{
		// rangi jako kropki
		for (int32 Rank = 0; Rank <= TBData::MaxSpellRank; ++Rank)
		{
			const float Dot = Size * 0.09f;
			DrawRectColor(X + Size * 0.12f + Rank * Dot * 1.45f, Y + Size - Dot * 1.7f, Dot, Dot, Rank <= Game->GetSpellRank(Spell) ? TreeRgb(255, 215, 90) : TreeRgb(50, 44, 70),
				Rank <= Game->GetSpellRank(Spell) ? TreeRgb(220, 150, 40) : TreeRgb(40, 34, 60));
		}
	}
	if (!bKnown && !Lock.IsEmpty() && !bSmall && Game->PathLevel(Spell) > 0)
	{
		DrawTextShadowed(FString::Printf(TEXT("poz. %d"), Game->PathLevel(Spell)), X + Size * 0.5f, Y + Size * 0.62f, 0.6f, TreeRgb(255, 190, 140), true);
	}
	if (!bKnown && Lock.IsEmpty() && Game->GetAbilityPoints() > 0)
	{
		DrawSprite(Art(TEXT("fx_glow")), FVector2D(X + Size * 0.5f, Y + Size * 0.5f), FVector2D(Size, Size) * 1.5f, FVector2D(0.5f, 0.5f), false, 0.f, TreeRgb(110, 255, 140, 0.2f + 0.12f * FMath::Sin(RealTime * 5.f)), SE_BLEND_Additive);
	}
	Buttons.Add({ FVector2D(X, Y), FVector2D(X + Size, Y + Size), ETBUiAction::AbilityPick, Spell });
	if (bHover)
	{
		AbilityTooltip(Spell);
	}
}

void ATBHUD::AbilityTooltip(int32 Spell)
{
	const TBData::FSpellDef& Def = TBData::Spells[Spell];
	Tooltip.bShow = true;
	Tooltip.Title = Def.Name;
	Tooltip.TitleColor = TreeRgb(150, 205, 255);
	Tooltip.Add(Def.Description, TreeGray(1.f));
	Tooltip.Add(FString::Printf(TEXT("%.0f many, odnowienie %.1f s"), Game->GetSkillCost(Spell), Game->GetCooldownMax(Spell)), TreeRgb(170, 220, 255));
	if (Def.Stagger > 0.f)
	{
		Tooltip.Add(FString::Printf(TEXT("Łamie gardę bossa: %.0f ze 100"), Def.Stagger), TreeRgb(255, 200, 120));
	}
	const FString Lock = Game->AbilityLockReason(Spell);
	if (!Lock.IsEmpty())
	{
		Tooltip.Add(Lock, TreeRgb(255, 160, 130));
	}
}

void ATBHUD::DrawAbilitiesMenu(bool bShop)
{
	float PX, PY, PW, PH;
	DrawMenuPanel(bShop ? TEXT("MISTRZ CZARÓW") : TEXT("UMIEJĘTNOŚCI"), PX, PY, PW, PH, 1840.f, 1020.f);
	if (bShop)
	{
		DrawGoldLine(PX, PY);
	}
	DrawTextShadowed(FString::Printf(TEXT("Punkty mocy: %d"), Game->GetAbilityPoints()), PX + PW - 420.f * Scale, PY + 34.f * Scale, 1.f, TreeRgb(140, 255, 170), false);
	const float RightW = 520.f * Scale;
	const float Left = PX + 40.f * Scale;
	const float LeftW = PW - RightW - 90.f * Scale;
	const float Gap = 12.f * Scale;
	const float Card = FMath::Min(118.f * Scale, (LeftW - 8.f * Gap) / 9.f);
	const int32 Family = Game->GetClassFamily();
	float Y = PY + 104.f * Scale;

	// ścieżka klasy i ścieżka wspólna: karty połączone linią
	for (int32 Row = 0; Row < 2; ++Row)
	{
		const int32 PathIndex = Row == 0 ? Family : 0;
		if (Row == 0 && Family == 0)
		{
			DrawTextShadowed(TEXT("Wybierz klasę (C), a otworzy się jej ścieżka: 9 umiejętności."), Left, Y, 0.8f, TreeRgb(255, 200, 140), false);
			Y += TextHeight(0.8f) + 12.f * Scale;
			continue;
		}
		DrawTextShadowed(PathIndex > 0 ? FString::Printf(TEXT("ŚCIEŻKA KLASY: %s"), TBData::Classes[PathIndex].Name) : FString(TEXT("DLA KAŻDEGO")), Left, Y, 0.8f,
			PathIndex > 0 ? ClassColor(PathIndex) : TreeRgb(200, 200, 230), false);
		Y += TextHeight(0.8f) + 4.f * Scale;
		for (int32 Step = 0; Step < TBData::PathLength; ++Step)
		{
			const int32 Spell = TBData::SkillPaths[PathIndex][Step].Spell;
			if (Spell < 0)
			{
				break;
			}
			const float X = Left + Step * (Card + Gap);
			if (Step > 0)
			{
				DrawRectColor(X - Gap, Y + Card * 0.5f - 3.f * Scale, Gap, 6.f * Scale, TreeRgb(150, 130, 190), TreeRgb(110, 96, 150));
			}
			DrawAbilityCard(Spell, X, Y, Card, false);
			const FString Name = TBData::Spells[Spell].Name;
			// długa nazwa łamie się na dwa wiersze, zamiast się kurczyć
			FString Rows[2];
			SplitName(Name, Rows[0], Rows[1]);
			for (int32 Part = 0; Part < 2 && !Rows[Part].IsEmpty(); ++Part)
			{
				DrawTextShadowed(Rows[Part], X + Card * 0.5f, Y + Card + 4.f * Scale + Part * TextHeight(0.56f) * 0.86f, FitScale(Rows[Part], 0.56f, Card + Gap * 0.6f),
					Game->IsSpellKnown(Spell) ? TreeRgb(255, 225, 150) : TreeGray(0.78f), true);
			}
		}
		Y += Card + TextHeight(0.56f) * 1.8f + 14.f * Scale;
	}
	// umiejętności spoza ścieżki
	DrawTextShadowed(bShop ? TEXT("ZWOJE INNYCH KLAS (za złoto, każdy następny droższy)") : TEXT("SPOZA ŚCIEŻKI (zwoje u mistrza czarów, umiejętności specjalizacji)"), Left, Y, 0.7f, TreeRgb(200, 180, 240), false);
	Y += TextHeight(0.7f) + 6.f * Scale;
	const float Small = 74.f * Scale;
	const int32 PerRow = FMath::Max(1, FMath::FloorToInt(LeftW / (Small + 8.f * Scale)));
	int32 Slot = 0;
	for (int32 Spell = 0; Spell < TBData::SpellCount; ++Spell)
	{
		if (Game->PathLevel(Spell) > 0 || (!bShop && !Game->IsSpellKnown(Spell)))
		{
			continue;
		}
		DrawAbilityCard(Spell, Left + (Slot % PerRow) * (Small + 8.f * Scale), Y + (Slot / PerRow) * (Small + 8.f * Scale), Small, true);
		++Slot;
	}

	// pasek: 6 miejsc
	const float BarCell = 104.f * Scale;
	const float BarY = PY + PH - BarCell - 70.f * Scale;
	DrawTextShadowed(TEXT("TWÓJ PASEK  (zaznacz umiejętność, potem kliknij miejsce)"), Left, BarY - TextHeight(0.7f) - 8.f * Scale, 0.7f, TreeRgb(255, 220, 140), false);
	for (int32 Index = 0; Index < TBData::ActionSlots; ++Index)
	{
		const float X = Left + Index * (BarCell + 14.f * Scale);
		const int32 Spell = Game->GetSkillInSlot(Index);
		const bool bHover = IsMouseOver(X, BarY, BarCell, BarCell);
		DrawRectColor(X, BarY, BarCell, BarCell, TreeRgb(46, 36, 80), TreeRgb(24, 18, 44));
		DrawFrame(X, BarY, BarCell, BarCell, (bHover ? 5.f : 3.f) * Scale, bHover ? TreeGray(1.f) : TreeRgb(110, 170, 255));
		if (Spell >= 0)
		{
			DrawSprite(Art(TBData::Spells[Spell].Icon), FVector2D(X + BarCell * 0.5f, BarY + BarCell * 0.5f), FVector2D(BarCell, BarCell) * 0.78f, FVector2D(0.5f, 0.5f));
			if (bHover)
			{
				AbilityTooltip(Spell);
			}
		}
		DrawTextShadowed(TBData::ActionKeys[Index], X + 8.f * Scale, BarY + 2.f * Scale, 0.8f, TreeGray(1.f), false);
		Buttons.Add({ FVector2D(X, BarY), FVector2D(X + BarCell, BarY + BarCell), ETBUiAction::AbilitySlot, Index });
	}
	MenuButton(TEXT("DRZEWKO (T)"), Left + 6.f * (BarCell + 14.f * Scale) + 20.f * Scale, BarY + BarCell * 0.24f, 260.f * Scale, 56.f * Scale, ETBUiAction::Command, ETBUiCommand::Skills, TreeRgb(120, 90, 190));

	// prawa strona: zaznaczona umiejętność
	const float RX = PX + PW - RightW - 30.f * Scale;
	const float RTop = PY + 104.f * Scale;
	const float RH = bShop ? 520.f * Scale : PH - 180.f * Scale;
	DrawRectColor(RX, RTop, RightW, RH, TreeRgb(34, 26, 60, 0.95f), TreeRgb(18, 13, 34, 0.95f));
	DrawFrame(RX, RTop, RightW, RH, 2.f * Scale, TreeRgb(110, 96, 160));
	if (PickedAbility < 0)
	{
		PickedAbility = FMath::Max(0, Game->GetSkillInSlot(0));
	}
	{
		const TBData::FSpellDef& Def = TBData::Spells[PickedAbility];
		const bool bKnown = Game->IsSpellKnown(PickedAbility);
		const float CX = RX + RightW * 0.5f;
		float TY = RTop + 16.f * Scale;
		DrawSprite(Art(Def.Icon), FVector2D(CX, TY + 60.f * Scale), FVector2D(120.f, 120.f) * Scale, FVector2D(0.5f, 0.5f));
		TY += 126.f * Scale;
		DrawTextShadowed(Def.Name, CX, TY, FitScale(Def.Name, 1.1f, RightW - 40.f * Scale), TreeRgb(255, 225, 140), true);
		TY += TextHeight(1.1f) + 4.f * Scale;
		TY += DrawWrapped(Def.Description, CX, TY, RightW - 50.f * Scale, 0.72f, TreeGray(1.f)) + 8.f * Scale;
		DrawTextShadowed(FString::Printf(TEXT("%.0f many   co %.1f s"), Game->GetSkillCost(PickedAbility), Game->GetCooldownMax(PickedAbility)), CX, TY, 0.7f, TreeRgb(160, 210, 255), true);
		TY += TextHeight(0.7f);
		if (Def.Stagger > 0.f)
		{
			DrawTextShadowed(FString::Printf(TEXT("Łamanie gardy: %.0f"), Def.Stagger), CX, TY, 0.7f, TreeRgb(255, 200, 120), true);
			TY += TextHeight(0.7f);
		}
		if (bKnown)
		{
			DrawTextShadowed(FString::Printf(TEXT("Ranga %d z %d"), Game->GetSpellRank(PickedAbility) + 1, TBData::MaxSpellRank + 1), CX, TY, 0.7f, TreeRgb(255, 215, 90), true);
			TY += TextHeight(0.7f);
		}
		const FString Lock = Game->AbilityLockReason(PickedAbility);
		if (!Lock.IsEmpty())
		{
			TY += DrawWrapped(Lock, CX, TY + 4.f * Scale, RightW - 50.f * Scale, 0.65f, TreeRgb(255, 170, 130)) + 4.f * Scale;
		}
		const float BH = 60.f * Scale;
		const float BW = RightW - 60.f * Scale;
		float BY = RTop + RH - BH - 18.f * Scale;
		if (Lock.IsEmpty())
		{
			MenuButton(bKnown ? TEXT("RANGA WYŻEJ (1 pkt mocy)") : TEXT("NAUCZ SIĘ (1 pkt mocy)"), RX + 30.f * Scale, BY, BW, BH, ETBUiAction::AbilityLearn, PickedAbility,
				Game->GetAbilityPoints() > 0 ? TreeRgb(70, 170, 80) : TreeRgb(90, 80, 100));
			BY -= BH + 10.f * Scale;
		}
		if (bShop)
		{
			if (!bKnown && Game->PathLevel(PickedAbility) == 0)
			{
				const int32 Price = Game->GetSpellBuyPrice(PickedAbility);
				MenuButton(FString::Printf(TEXT("KUP ZWÓJ  %d zł"), Price), RX + 30.f * Scale, BY, BW, BH, ETBUiAction::SpellAction, PickedAbility, Game->GetGold() >= Price ? TreeRgb(70, 170, 80) : TreeRgb(150, 60, 60));
			}
			else if (bKnown && Game->GetSpellRank(PickedAbility) < TBData::MaxSpellRank)
			{
				const int32 Price = Game->GetSpellUpgradePrice(PickedAbility);
				MenuButton(FString::Printf(TEXT("RANGA ZA ZŁOTO  %d zł"), Price), RX + 30.f * Scale, BY, BW, BH, ETBUiAction::SpellAction, 100 + PickedAbility, Game->GetGold() >= Price ? TreeRgb(150, 110, 50) : TreeRgb(120, 60, 60));
			}
		}
	}
	if (bShop)
	{
		// ulepszenia many jako trzy przyciski
		static const uint8 ManaGoods[3] = { TBData::ManaCrystal, TBData::SpellTome, TBData::RuneStone };
		float BY = RTop + RH + 16.f * Scale;
		for (const uint8 Good : ManaGoods)
		{
			const TBData::FItemDef& Item = TBData::Items[Good];
			const bool bMaxed = Game->IsItemMaxed(Good);
			const int32 Price = Game->GetItemPrice(Good);
			const bool bHover = MenuButton(bMaxed ? FString::Printf(TEXT("%s  MAKS."), Item.Name) : FString::Printf(TEXT("%s  %d/%d   %d zł"), Item.Name, Game->GetItemLevel(Good), Item.MaxLevel, Price),
				RX, BY, RightW, 62.f * Scale, ETBUiAction::Item, Good, bMaxed ? TreeRgb(80, 80, 90) : (Game->GetGold() >= Price ? TreeRgb(60, 100, 180) : TreeRgb(120, 60, 60)));
			if (bHover)
			{
				Tooltip.bShow = true;
				Tooltip.Title = Item.Name;
				Tooltip.TitleColor = TreeRgb(255, 220, 120);
				Tooltip.Add(Item.Description, TreeGray(1.f));
			}
			BY += 72.f * Scale;
		}
		DrawHaggleButton(7, RX, BY + 6.f * Scale, RightW, 60.f * Scale);
	}
}

void ATBHUD::DrawSpellShopMenu()
{
	DrawAbilitiesMenu(true);
}
