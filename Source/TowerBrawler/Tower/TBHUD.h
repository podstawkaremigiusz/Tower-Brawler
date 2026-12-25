// Tower Brawler – renderer 2.5D: rysuje niebo, obracającą się wieżę, platformy,
// postać, wrogów, efekty, sklep, drzewko umiejętności i interfejs.
// Grafiki to pliki PNG z folderu GameArt projektu.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Engine/Canvas.h"
#include "SceneTypes.h"
#include "TBTowerGame.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "TBHUD.generated.h"

class ATBTowerGame;
class ATBGameMode;
class UTexture2D;

/** Grafika: kawałek wspólnego atlasu. Rozmiar jest taki jak w pliku PNG. */
struct FTBArt
{
	UTexture2D* Page = nullptr;
	FTBArt* Additive = nullptr;      // wersja do świecenia (kolor już przemnożony przez przezroczystość)
	FVector2D UvMin = FVector2D(0.0, 0.0);
	FVector2D UvSize = FVector2D(1.0, 1.0);
	int32 Width = 1;
	int32 Height = 1;
	bool bWhite = false;

	int32 GetSizeX() const { return Width; }
	int32 GetSizeY() const { return Height; }
};
struct FTBLedge;
struct FTBSceneActor;
struct FTBEnemy;
struct FTBBoss;

/** Klikalny prostokąt w menu (sklep, drzewko). */
struct FTBUIButton
{
	FVector2D Min;
	FVector2D Max;
	uint8 Action = 0;          // patrz ETBUiAction
	int32 Index = 0;
};

/** Co robi kliknięty przycisk. */
namespace ETBUiAction
{
	enum Type : uint8
	{
		Close, Weapon, Item, Skill, Command, Setting, RouletteBet, RouletteStake,
		BagItem, EquippedSlot, InventoryAction, ShopOffer, SkillTab,
		ClassPick, MasterAction, CaseClaim, GambleTab, Blackjack, DiceBet,
		WeaponModel, SpellAction, Reroll, WandererAction, RiddleAnswer,
		DialogChoice, DialogNext, CompanionBuy, CompanionToggle, EnergyBuy, ShopTab, DifficultyPick, HelpPage,
		SceneNext, SceneChoice, VillagerChoice, StoryEnd, RunMode,
		OpenAbilities, AbilityPick, AbilityLearn, AbilitySlot, ForgeTab, ForgeAction, WeaponGroup, HaggleStart, HaggleHit, CageMark,
		CupStart, CupPick, SlotSpin, SnailBet, DeathPick, TutorPick, LessonOff
	};
}

/** Komendy menu (przycisk z akcją Command). */
namespace ETBUiCommand
{
	enum Type : int32 { Play, Resume, Settings, Help, MainMenu, Quit, Back, Restart, Inventory, Skills };
}

/** Dymek z opisem po najechaniu myszką. */
struct FTBTooltip
{
	bool bShow = false;
	FString Title;
	FLinearColor TitleColor = FLinearColor::White;
	TArray<FString> Lines;
	TArray<FLinearColor> Colors;

	void Reset() { bShow = false; Lines.Reset(); Colors.Reset(); }
	void Add(const FString& Line, const FLinearColor& Color) { Lines.Add(Line); Colors.Add(Color); }
};

UCLASS()
class ATBHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void DrawHUD() override;

	/** Kliknięcie lewym przyciskiem. Zwraca true, jeśli trafiło w menu (wtedy nie ma ataku). */
	bool HandleClick(const FVector2D& ScreenPosition);
	void HandleScroll(float Direction);
	void HandleRelease() { bPanning = false; }
	void HandleRightClick();
	void PickDeath(int32 Pick, bool bFromKey);
	bool CancelTutorialAsk();
	void PlayUiSound(const TCHAR* Name) const;

private:
	// ---------- grafiki
	void LoadArt();
	FTBArt* Art(const TCHAR* Name) const;

	// ---------- podstawowe rysowanie
	FVector2D Project(float Radius, float Phi, float Height) const;
	void FlushTris();                                 // wysyła uzbierane trójkąty jednym poleceniem
	void DrawPerf(double DrawSeconds);                // F3: licznik klatek
	void DrawTris(FTBArt* Texture, const TArray<FCanvasUVTri>& Tris, ESimpleElementBlendMode Blend = SE_BLEND_Translucent);
	static void AddQuad(TArray<FCanvasUVTri>& Tris,
		const FVector2D& P0, const FVector2D& P1, const FVector2D& P2, const FVector2D& P3,
		const FVector2D& UV0, const FVector2D& UV1, const FVector2D& UV2, const FVector2D& UV3,
		const FLinearColor& C0, const FLinearColor& C1, const FLinearColor& C2, const FLinearColor& C3);
	void DrawSprite(FTBArt* Texture, const FVector2D& Position, const FVector2D& Size, const FVector2D& Pivot,
		bool bFlipX = false, float RotationDegrees = 0.f, const FLinearColor& Color = FLinearColor::White,
		ESimpleElementBlendMode Blend = SE_BLEND_Translucent);
	void DrawRectColor(float X, float Y, float W, float H, const FLinearColor& Top, const FLinearColor& Bottom);
	void DrawFrame(float X, float Y, float W, float H, float Thickness, const FLinearColor& Color);
	void DrawTiledLayer(FTBArt* Texture, float Top, float Height, float OffsetPixels, const FLinearColor& Color);
	void DrawTextShadowed(const FString& Text, float X, float Y, float Scale, const FLinearColor& Color, bool bCenter);
	float DrawWrapped(const FString& Text, float CenterX, float Y, float MaxWidth, float Scale, const FLinearColor& Color);
	bool IsMouseOver(float X, float Y, float W, float H) const;

	// ---------- warstwy sceny
	void UpdateAimAndCursor();
	void DrawBackground();
	void DrawTower();
	void DrawDecorations();
	void DrawLedges(bool bBackHalf);
	void DrawLedgeSegment(const FTBLedge& Ledge, float PhiA, float PhiB, bool bCapStart, bool bCapEnd);
	void DrawCheckpointLabels();
	void DrawTraps();
	void DrawNewTrap(const FTBTrap& Trap, float Phi, float Top, float Facing);
	void DrawGround();
	void DrawNpcs();
	void DrawEnemies();
	void DrawPlayer();
	void DrawHook();
	void DrawCharacterExtras(const FVector2D& Feet, const FVector2D& BodySize);
	void DrawBoss();
	void DrawBossEffects();
	void DrawChests();
	void DrawMist();
	void DrawBossBar();
	void DrawAim();
	void DrawProjectiles();
	void DrawParticles(bool bFront);
	void DrawFloatTexts();
	void DrawVignette();

	// ---------- interfejs
	void DrawInterface();
	void DrawStatusPanel();     // mały HUD w rogach, jak w CS-ie
	void DrawDetailsPanel();    // pełne statystyki, tylko w pauzie
	void DrawWeaponBar();
	void DrawShopMenu();
	void DrawWizardMenu();
	void DrawMenuPanel(const FString& Title, float& OutX, float& OutY, float& OutW, float& OutH, float Width = 1520.f, float Height = 820.f);
	void DrawTitleMenu();
	void DrawPauseMenu();
	void DrawSettingsMenu();
	void DrawHelpMenu();
	void DrawRouletteMenu();
	void DrawInventoryMenu();
	void DrawTooltip();
	void DrawPickups();
	void DrawQuestAndXp(float X, float& Y);
	bool MenuButton(const FString& Label, float X, float Y, float W, float H, uint8 Action, int32 Index, const FLinearColor& Base, bool bEnabled = true);
	void ItemTooltip(const FTBItem& Item, bool bEquipped, int32 Price = -1);
	void DrawItemIcon(const FTBItem& Item, float X, float Y, float Size, bool bHover, bool bSelected);
	float TextHeight(float TextScale) const;
	static FLinearColor RarityColor(uint8 Rarity);
	static FString StatLine(uint8 Stat, float Value);
	void ApplySettingChange(int32 Setting, int32 Delta);

	// ---------- v9: klasy, mistrz, skrzynia, blackjack, kości, czary, rycerz z warstw
	FString KnightLayerName(const TCHAR* Frame, bool bCape) const;
	FTBArt* KnightArt(const TCHAR* Frame) const;
	static FLinearColor ClassColor(int32 Class);
	// Face: mina bohatera (a - okrzyk przy ciosie, u/d - patrzy w górę/dół, b - mrugnięcie, x - nokaut); pusty = sam mruga
	void DrawKnightLayers(const TCHAR* Frame, const FVector2D& Feet, const FVector2D& BodySize, bool bFlip, float Rotation, const FLinearColor& Tint, const TCHAR* Face = nullptr);
	void DrawSpeechBubble(const FString& Text, float Age, const FVector2D& Tail);
	void DrawMobSpeech();
	// retro kamera: świat rysuje się w 480x270 i jest powiększany bez wygładzania; napisy zostają ostre
	bool BeginRetro();
	void EndRetro();
	UTextureRenderTarget2D* MakeRetroTarget(int32 Width, ETextureRenderTargetFormat Format, float Gamma);
	void DrawBlit(UTextureRenderTarget2D* Source, float Width, float Height);
	bool DrawBoot();                                  // żartobliwy start starego komputera (raz na uruchomienie)
	void DrawVersus(float Age, int32 BossType);       // plansza TY vs BOSS
	void DrawTowerRise(const FVector2D& BackPos, const FVector2D& BackSize, bool bNarrator);
	static const TCHAR* HeroIdleFrame(float Seconds);
	static const TCHAR* HeroRunFrame(float Cycle);
	static FVector2D HeroShoulder(const TCHAR* Frame);   // bark względem stóp, w pikselach obrazka 256x256
	void DrawLineQuad(const FVector2D& A, const FVector2D& B, float Thickness, const FLinearColor& Color);
	void ClassTooltip(int32 Class);
	void DrawClassesMenu();
	void DrawMasterMenu();
	void DrawCaseMenu();
	float DrawStakeChips(float X, float Y, float W, bool bEnabled);
	bool IsGambling() const;
	void DrawGambleTabs(float PX, float PY, float PW);
	void DrawCard(int32 Card, const FVector2D& Pos, float CardH, bool bBack, float WidthScale);
	void DrawBlackjackTab(float PX, float PY, float PW, float PH);
	void DrawDie(int32 Face, const FVector2D& Pos, float DieSize, float Rotation);
	void DrawDiceTab(float PX, float PY, float PW, float PH);
	void DrawSpellBar(float LeftX, float Y, float Slot, float Gap);
	void DrawGrenadeBar(float LeftX, float Y, float Slot, float Gap);

	// ---------- v10: sklepy
	void DrawGoldLine(float PX, float PY);
	void DrawItemCard(int32 Index, float CX, float CY, float CardW, float CardH);
	void ModelTooltip(int32 Model);
	void DrawWeaponShopMenu();
	void DrawArmorShopMenu();
	void DrawSpellShopMenu();

	// ---------- v11: pikselowa czcionka, wędrowiec, ekran śmierci
	float FontPixel(float FinalScale) const;
	void MeasureText(const FString& Text, float& OutW, float& OutH, float FinalScale) const;
	void AddTextTris(TArray<FCanvasUVTri>& Tris, const FString& Text, float X, float Y, float Px, const FLinearColor& Top, const FLinearColor& Bottom) const;
	void DrawPixelText(const FString& Text, float X, float Y, float FinalScale, const FLinearColor& Color, bool bOutline);
	void DrawPixelText3D(const FString& Text, float CenterX, float Y, float FinalScale, const FLinearColor& FaceTop, const FLinearColor& FaceBottom,
		const FLinearColor& Side, int32 Depth);
	void DrawWanderer();
	void DrawWandererMenu();
	void DrawGameOverScreen();
	// płynny ruch i światło (v24)
	struct FTBBend
	{
		float Lean = 0.f;       // o ile czubek wychyla się w bok (piksele rysunku)
		float Wave = 0.f;       // falowanie wzdłuż postaci
		float Phase = 0.f;
		float Lift = 0.f;       // o ile góra unosi się przy oddechu
	};
	void DrawSpriteBent(FTBArt* Texture, const FVector2D& Position, const FVector2D& Size, const FVector2D& Pivot, bool bFlipX, float RotationDegrees,
		const FLinearColor& Color, const FTBBend& Bend, ESimpleElementBlendMode Blend = SE_BLEND_Translucent);
	FTBBend BossBend(const FTBBoss& Boss, FVector2D& Size) const;
	void DrawShade();                                   // ciemniejsza ściana dalej od gracza
	void DrawWallDeco(const FTBDecoration& Deco, const FVector2D& Pos, float Facing, int32 Zone);
	void DrawEmbers(const FVector2D& Pos, float Seed, const FLinearColor& Color, float Facing);
	void DrawAir();                                     // kurz w świetle i pasma mgły przed kamerą
	void DrawImpact(const FTBParticle& P, const FVector2D& Pos, float T);
	void DrawStreak(const FVector2D& Head, const FVector2D& Way, float Length, float Width, const FLinearColor& Color);
	void DrawCape(const FVector2D& Neck, float Side, const FLinearColor& Color, bool bLong, float K);
	static constexpr int32 CapeJoints = 8;
	FVector2D CapePoints[CapeJoints];
	FVector2D CapeOld[CapeJoints];
	float CapeAngle = 0.f;
	float CapeHeight = 0.f;
	float CapeSide = 1.f;
	bool bCapeReady = false;
	bool bOwnCape = false;       // peleryna narysowana jako tkanina, warstwy ciała ją pomijają

	// ręce postaci (v24)
	struct FTBArmView
	{
		FVector2D Feet = FVector2D::ZeroVector;
		FVector2D BodySize = FVector2D::ZeroVector;
		const TCHAR* Frame = TEXT("knight_idle_0");
		bool bRight = true;
		float Aim = 0.f;         // kąt celowania w układzie postaci, dodatni w dół
		float Attack = 1.f;      // 0 początek ciosu, 1 spoczynek
		float Charge = 0.f;
		float Reload = 0.f;      // 1 tuż po strzale, 0 gotowe
		float Power = 0.f;
		float Spin = 0.f;
		FLinearColor Tint = FLinearColor::White;
	};
	bool bOwnBackArm = false;    // dalsza ręka narysowana osobno, warstwa ciała ją pomija
	uint8 ArmMove() const;
	float ArmLunge(const FTBArmView& View) const;
	FVector2D ArmPoint(const FTBArmView& View, const FVector2D& From, float Angle, float Units) const;
	FVector2D ArmShoulder(const FTBArmView& View, bool bFar) const;
	void DrawArmBones(const FTBArmView& View, const FVector2D& Shoulder, const FVector2D& Hand, bool bFar);
	void DrawHeld(const FTBArmView& View, const TCHAR* Name, const FVector2D& Hand, float Angle, const FLinearColor& Tint);
	void DrawBladeTrail(const FTBArmView& View, const FVector2D& Shoulder, float T, float Reach, bool bUp);
	void DrawBackArm(const FTBArmView& View);
	void DrawFrontArm(const FTBArmView& View);
	void DrawAmmoGlow(uint8 Ammo, const FVector2D& Pos, float Alpha);
	void DrawBlockBlades(const FVector2D& Feet, const FVector2D& BodySize, bool bRight, const FLinearColor& Tint);
	int32 EquippedLook(uint8 Slot) const;
	FString ItemIconName(const FTBItem& Item) const;
	void DrawPixelBar(float X, float Y, float W, float H, float Ratio, float Ghost, const FLinearColor& Top, const FLinearColor& Bottom);
	void DrawRoomBackground();
	void DrawRooms();
	void DrawRoomWorld();
	void DrawRoomFront();
	void DrawRoomFade();
	float RoomScreenX(float X) const;
	void DrawRoomBanner();
	void DrawRiddleMenu();
	void DrawGearGlow(const TCHAR* Layer, uint8 Slot, const FVector2D& Feet, const FVector2D& BodySize, bool bFlip, float Rotation);
	float HealthGhost = 1.f;

	// ---------- v14: strefy, syreny, towarzysze, rozmowy, zdarzenia, stary monitor
	FString ZoneArt(const TCHAR* Prefix, int32 Zone, const TCHAR* Suffix) const;
	void UpdateZoneColors();
	void DrawZoneAmbient();
	void DrawFunWorld();
	void DrawTalkMark(const FVector2D& Feet);
	void DrawCompanions();
	void DrawFunBanners();
	void DrawBuffColumn();
	void DrawEnergySlot(float X, float Y, float Slot);
	void DrawQte();
	void DrawQteKind();
	void DrawKeyCap(const TCHAR* Letter, float X, float Y, float KeySize, bool bDown, const FLinearColor& Face);
	void DrawSpeedLines(const FVector2D& Focus, const FLinearColor& Color, float Power);
	void DrawParchment(float X, float Y, float SheetW, float SheetH);
	void DrawBriefing();
	void DrawLessonCard();
	void DrawTutorPanel();
	void DrawTutorialAsk();
	float DrawWideKey(const TCHAR* Letter, float X, float Y, float KeySize, const FLinearColor& Face);
	int32 AskRunMode = -1;       // tryb, który ruszy po odpowiedzi na pytanie o samouczek
	bool bConfirmRestart = false;
	float DeathShownAt = -1.f;
	void DrawNoteMenu();
	float DrawParagraph(const FString& Text, float X, float Y, float MaxWidth, float TextScale, const FLinearColor& Color);
	void DrawNoteDrops();
	void DrawGameTable(float PX, float PY, float PW, float PH, const FLinearColor& Top, const FLinearColor& Bottom, float& OutX, float& OutY, float& OutW, float& OutH);
	void DrawGameNet(float X, float Y);
	void DrawCupsTab(float PX, float PY, float PW, float PH);
	void DrawSlotsTab(float PX, float PY, float PW, float PH);
	void DrawSnailsTab(float PX, float PY, float PW, float PH);
	float QteHeroX = 0.f;
	float CupRevealAt = 0.f;
	void DrawRelationBar(float X, float Y, float W, int32 Value);
	FString RelationPerk(int32 Npc) const;
	void DrawDialogMenu();
	void DrawShelterMenu();
	void DrawEnergyShop(float PX, float PY, float PW, float PH);
	float DrawDifficultyPicker(float CenterX, float Y);
	void DrawCrt();
	FLinearColor SkyTopNow = FLinearColor::Black;
	FLinearColor SkyBottomNow = FLinearColor::Black;
	bool bZoneColorsReady = false;
	int32 ShownZone = 0;
	float ZoneBannerTime = -100.f;
	int32 TypedDialogKey = -1;
	float TypedDialogStart = 0.f;
	int32 ShopTab = 0;          // 0 towary, 1 energetyki
	int32 HelpPage = 0;
	float MenuOpenedAt = -100.f;

	// ---------- v15: fabuła, moralność, animacje umiejętności
	void DrawSheet(FTBArt* Texture, float Progress, const FVector2D& Position, const FVector2D& Size, float RotationDegrees, const FLinearColor& Color);
	FTBArt* AnimArt(int32 Anim) const;
	FString NpcArtName(int32 Look, int32 Frame) const;
	void DrawMoralAura(const FVector2D& Feet, const FVector2D& BodySize);
	void DrawMoralMarks(const FVector2D& Feet, const FVector2D& BodySize);
	bool DrawBeastForm(const FVector2D& Feet, const FVector2D& BodySize);
	void DrawStoryWorld();
	void DrawDrain();
	void DrawGloryRow(float X, float Y, float W, float H);
	void DrawPowerSlot(float X, float Y, float Slot);
	void DrawStoryBanners();
	void DrawVillagerMenu();
	void DrawActor(int32 Who, const FVector2D& Feet, float Height, bool bTalking, const FTBSceneActor& Stage);
	void DrawSceneMenu();
	void DrawVictoryMenu();
	float DrawModeButtons(float CenterX, float Y);
	int32 ShownStoryLevel = -1;
	float StoryBannerTime = -100.f;
	bool bConfirmNewStory = false;

	// ---------- v23: wielkie drzewko, umiejętności, kuźnia, targi, zagadki, bossowie z gardą
	static void SplitName(const FString& Name, FString& First, FString& Second);
	float FitScale(const FString& Text, float TextScale, float MaxWidth) const;
	void TreeTooltip(int32 Node, int32 PathLen);
	void DrawAbilitiesMenu(bool bShop);
	void DrawAbilityCard(int32 Spell, float X, float Y, float Size, bool bSmall);
	void AbilityTooltip(int32 Spell);
	void DrawForge(float PX, float PY, float PW, float PH);
	void DrawHaggleMenu();
	void DrawHaggleButton(int32 Npc, float X, float Y, float W, float H);
	void DrawWeaponRack(float X, float Y, float W, float H);
	void DrawZones();
	void DrawArena();
	void DrawTotem(const FTBEnemy& Enemy, const FVector2D& Pos, float Facing);
	bool GreatBossFrame(const FTBBoss& Boss, FString& OutFrame, FVector2D& OutSize, FVector2D& OutPivot) const;
	void DrawBossMarks(const FTBBoss& Boss, const FVector2D& Pos, const FVector2D& FloorPos, const FVector2D& Size);
	void DrawGuardBar(float X, float Y, float W);
	FVector2D TreePan = FVector2D::ZeroVector;
	FVector2D PanStart = FVector2D::ZeroVector;
	FVector2D PanMouse = FVector2D::ZeroVector;
	float TreeZoom = 0.f;
	bool bPanning = false;
	int32 PickedAbility = -1;
	int32 ForgeTab = 0;
	int32 WeaponGroupTab = 1;
	int32 RackPage = 0;

	// ---------- kot
	void DrawCat(float Top, float WalkR);
	void DrawPetHand();
	void DrawCatCloseup();

	// ---------- stan klatki
	TWeakObjectPtr<ATBTowerGame> Game;
	TWeakObjectPtr<ATBGameMode> Mode;
	TArray<FTBUIButton> Buttons;
	FVector2D Mouse = FVector2D::ZeroVector;
	float Scale = 1.f;          // piksele ekranu na piksel wirtualny (ekran 1080 px wysokości)
	FVector2D Center = FVector2D::ZeroVector;
	float CameraAngle = 0.f;
	float CameraHeight = 0.f;
	float Time = 0.f;
	float RealTime = 0.f;

	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> RetroTarget;
	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> RetroLinear;
	UPROPERTY(Transient)
	TObjectPtr<UCanvas> FullCanvas;
	FDrawToRenderTargetContext RetroContext;
	TArray<FCanvasUVTri> RetroText;
	TArray<FCanvasUVTri> PendingTris;                 // trójkąty czekające na wysłanie (wspólna strona atlasu)
	UTexture2D* PendingPage = nullptr;
	ESimpleElementBlendMode PendingBlend = SE_BLEND_Translucent;
	TMap<FTBArt*, TArray<FCanvasUVTri>> LedgeFronts;
	TMap<FTBArt*, TArray<FCanvasUVTri>> LedgeTops;
	int32 DrawCalls = 0;
	float SmoothFrame = 0.016f;
	float WorstFrame = 0.f;
	float WorstUntil = 0.f;
	bool bShowPerf = false;
	FTBArt* FontTexture = nullptr;
	FTBArt* InkTexture = nullptr;
	FTBArt RetroTextArt;                              // napisy świata z gotowymi współrzędnymi atlasu
	FTBArt* GlowTexture = nullptr;
	FTBArt* GlowPixels = nullptr;
	FVector2D FullMouse = FVector2D::ZeroVector;
	float RetroUp = 4.f;
	bool bLowRes = false;
	float BootStart = -1.f;
	int32 BootLine = -1;
	int32 ShownStage = 1;
	float StageBannerTime = -100.f;
	int32 HoveredSkill = -1;
	float TextMul = 1.25f;      // rozmiar tekstu z ustawień
	FTBTooltip Tooltip;
	int32 LastHoverAction = -1;
	int32 LastHoverIndex = -1;
	int32 SkillTab = 0;         // 0 drzewka ogólne, 1 gałęzie broni
	int32 SelectedBag = -1;     // zaznaczony przedmiot w plecaku
	int32 SelectedSlot = -1;    // zaznaczony założony przedmiot
	int32 LastRoulettePocket = -1;
	ETBMenu LastMenu = ETBMenu::None;
	int32 GambleTab = 0;        // 0 ruletka, 1 blackjack, 2 kości
	int32 LastCaseCell = -1;
	int32 LastBJLanded = 0;
};
