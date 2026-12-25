// Tower Brawler – pionek gracza: tylko sterowanie. Postać żyje w ATBTowerGame.
#include "TBPlayerPawn.h"

#include "TBGameMode.h"
#include "TBHUD.h"
#include "TBTowerGame.h"

#include "Components/SceneComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

ATBPlayerPawn::ATBPlayerPawn()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

UInputAction* ATBPlayerPawn::MakeAction(const TCHAR* Name, bool bAxis)
{
	UInputAction* Action = NewObject<UInputAction>(this, Name);
	Action->ValueType = bAxis ? EInputActionValueType::Axis1D : EInputActionValueType::Boolean;
	return Action;
}

void ATBPlayerPawn::CreateInput()
{
	if (MappingContext)
	{
		return;
	}

	// Akcje i klawisze tworzone w kodzie: nie trzeba niczego klikać w edytorze.
	MappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Tower"));
	MoveAction = MakeAction(TEXT("IA_TowerMove"), true);
	JumpAction = MakeAction(TEXT("IA_TowerJump"), false);
	AttackAction = MakeAction(TEXT("IA_TowerAttack"), false);
	DashAction = MakeAction(TEXT("IA_TowerDash"), false);
	InteractAction = MakeAction(TEXT("IA_TowerInteract"), false);
	WeaponSlotAction = MakeAction(TEXT("IA_TowerWeaponSlot"), true);
	WeaponCycleAction = MakeAction(TEXT("IA_TowerWeaponCycle"), true);
	RestartAction = MakeAction(TEXT("IA_TowerRestart"), false);
	EscapeAction = MakeAction(TEXT("IA_TowerEscape"), false);
	PotionAction = MakeAction(TEXT("IA_TowerPotion"), false);
	EnergyAction = MakeAction(TEXT("IA_TowerEnergy"), false);
	EnergyNextAction = MakeAction(TEXT("IA_TowerEnergyNext"), false);
	PowerAction = MakeAction(TEXT("IA_TowerPower"), false);
	PowerNextAction = MakeAction(TEXT("IA_TowerPowerNext"), false);
	DownAction = MakeAction(TEXT("IA_TowerDown"), false);
	SlideAction = MakeAction(TEXT("IA_TowerSlide"), false);
	HookAction = MakeAction(TEXT("IA_TowerHook"), false);
	SpellAction = MakeAction(TEXT("IA_TowerSpell"), true);
	GrenadeAction = MakeAction(TEXT("IA_TowerGrenade"), false);
	IceGrenadeAction = MakeAction(TEXT("IA_TowerIceGrenade"), false);
	ClassesAction = MakeAction(TEXT("IA_TowerClasses"), false);
	BlockAction = MakeAction(TEXT("IA_TowerBlock"), false);
	SpecialAction = MakeAction(TEXT("IA_TowerSpecial"), false);
	InventoryAction = MakeAction(TEXT("IA_TowerInventory"), false);
	SkillsAction = MakeAction(TEXT("IA_TowerSkills"), false);
	AbilitiesAction = MakeAction(TEXT("IA_TowerAbilities"), false);

	// bieg
	MappingContext->MapKey(MoveAction, EKeys::D);
	MappingContext->MapKey(MoveAction, EKeys::Right);
	MappingContext->MapKey(MoveAction, EKeys::Gamepad_LeftX);
	MappingContext->MapKey(MoveAction, EKeys::Gamepad_DPad_Right);
	for (const FKey& Key : { EKeys::A, EKeys::Left, EKeys::Gamepad_DPad_Left })
	{
		FEnhancedActionKeyMapping& Mapping = MappingContext->MapKey(MoveAction, Key);
		Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(MappingContext));
	}

	// skok
	MappingContext->MapKey(JumpAction, EKeys::W);
	MappingContext->MapKey(JumpAction, EKeys::Up);
	MappingContext->MapKey(JumpAction, EKeys::Gamepad_FaceButton_Bottom);

	// atak myszką (celowanie: kursor)
	MappingContext->MapKey(AttackAction, EKeys::LeftMouseButton);
	MappingContext->MapKey(AttackAction, EKeys::Gamepad_RightTrigger);

	// unik (prawy przycisk myszy albo Shift)
	MappingContext->MapKey(DashAction, EKeys::Gamepad_FaceButton_Right);

	// rozmowa ze sprzedawcą / czarodziejem
	MappingContext->MapKey(InteractAction, EKeys::E);
	MappingContext->MapKey(InteractAction, EKeys::Gamepad_FaceButton_Top);

	// klawisze 1-5: każdy daje inną wartość osi = numer slotu
	const FKey SlotKeys[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four };
	for (int32 Index = 0; Index < 4; ++Index)
	{
		FEnhancedActionKeyMapping& Mapping = MappingContext->MapKey(WeaponSlotAction, SlotKeys[Index]);
		UInputModifierScalar* SlotValue = NewObject<UInputModifierScalar>(MappingContext);
		SlotValue->Scalar = FVector(Index + 1.f);
		Mapping.Modifiers.Add(SlotValue);
	}

	// kółko myszy i bumpery pada zmieniają broń
	MappingContext->MapKey(WeaponCycleAction, EKeys::MouseWheelAxis);
	MappingContext->MapKey(WeaponCycleAction, EKeys::Gamepad_RightShoulder);
	{
		FEnhancedActionKeyMapping& Mapping = MappingContext->MapKey(WeaponCycleAction, EKeys::Gamepad_LeftShoulder);
		Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(MappingContext));
	}

	MappingContext->MapKey(RestartAction, EKeys::Enter);
	MappingContext->MapKey(RestartAction, EKeys::Gamepad_Special_Right);

	MappingContext->MapKey(EscapeAction, EKeys::Escape);
	MappingContext->MapKey(EscapeAction, EKeys::P);
	MappingContext->MapKey(SlideAction, EKeys::LeftShift);
	MappingContext->MapKey(HookAction, EKeys::SpaceBar);
	// piąta i szósta umiejętność: 5 i R
	{
		FEnhancedActionKeyMapping& First = MappingContext->MapKey(SpellAction, EKeys::Five);
		UInputModifierScalar* FirstValue = NewObject<UInputModifierScalar>(MappingContext);
		FirstValue->Scalar = FVector(1.f);
		First.Modifiers.Add(FirstValue);
		FEnhancedActionKeyMapping& Second = MappingContext->MapKey(SpellAction, EKeys::R);
		UInputModifierScalar* SecondValue = NewObject<UInputModifierScalar>(MappingContext);
		SecondValue->Scalar = FVector(2.f);
		Second.Modifiers.Add(SecondValue);
	}
	MappingContext->MapKey(GrenadeAction, EKeys::G);
	MappingContext->MapKey(IceGrenadeAction, EKeys::V);
	MappingContext->MapKey(ClassesAction, EKeys::C);
	MappingContext->MapKey(HookAction, EKeys::Gamepad_RightThumbstick);
	MappingContext->MapKey(BlockAction, EKeys::RightMouseButton);
	MappingContext->MapKey(BlockAction, EKeys::Gamepad_LeftTrigger);
	MappingContext->MapKey(SlideAction, EKeys::LeftControl);
	MappingContext->MapKey(SlideAction, EKeys::Gamepad_LeftThumbstick);
	MappingContext->MapKey(EscapeAction, EKeys::Gamepad_Special_Left);

	// mikstura, atak specjalny, ekwipunek, drzewko umiejętności
	MappingContext->MapKey(PotionAction, EKeys::Q);
	MappingContext->MapKey(EnergyAction, EKeys::X);
	MappingContext->MapKey(EnergyNextAction, EKeys::Z);
	MappingContext->MapKey(PowerAction, EKeys::B);
	MappingContext->MapKey(PowerNextAction, EKeys::N);
	MappingContext->MapKey(PotionAction, EKeys::Gamepad_DPad_Up);
	MappingContext->MapKey(DownAction, EKeys::S);
	MappingContext->MapKey(DownAction, EKeys::Down);
	MappingContext->MapKey(DownAction, EKeys::Gamepad_DPad_Down);
	MappingContext->MapKey(SpecialAction, EKeys::F);
	MappingContext->MapKey(SpecialAction, EKeys::MiddleMouseButton);
	MappingContext->MapKey(SpecialAction, EKeys::Gamepad_FaceButton_Left);
	MappingContext->MapKey(InventoryAction, EKeys::I);
	MappingContext->MapKey(InventoryAction, EKeys::Tab);
	MappingContext->MapKey(SkillsAction, EKeys::T);
	MappingContext->MapKey(SkillsAction, EKeys::K);
	MappingContext->MapKey(AbilitiesAction, EKeys::J);
}

void ATBPlayerPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	CreateInput();

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(MappingContext, 1);
		}

		// Widoczny kursor-celownik, mysz zamknięta w oknie gry.
		PC->bShowMouseCursor = true;
		PC->DefaultMouseCursor = EMouseCursor::Crosshairs;
		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);
		PC->SetInputMode(InputMode);
	}

	if (UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ATBPlayerPawn::Move);
		Input->BindAction(MoveAction, ETriggerEvent::Completed, this, &ATBPlayerPawn::StopMove);
		Input->BindAction(JumpAction, ETriggerEvent::Started, this, &ATBPlayerPawn::PressJump);
		Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &ATBPlayerPawn::ReleaseJump);
		Input->BindAction(AttackAction, ETriggerEvent::Started, this, &ATBPlayerPawn::AttackPressed);
		Input->BindAction(AttackAction, ETriggerEvent::Completed, this, &ATBPlayerPawn::AttackReleased);
		Input->BindAction(DashAction, ETriggerEvent::Started, this, &ATBPlayerPawn::DashPressed);
		Input->BindAction(InteractAction, ETriggerEvent::Started, this, &ATBPlayerPawn::Interact);
		Input->BindAction(WeaponSlotAction, ETriggerEvent::Started, this, &ATBPlayerPawn::SelectWeaponSlot);
		Input->BindAction(WeaponCycleAction, ETriggerEvent::Started, this, &ATBPlayerPawn::CycleWeapon);
		Input->BindAction(RestartAction, ETriggerEvent::Started, this, &ATBPlayerPawn::RequestRestart);
		Input->BindAction(EscapeAction, ETriggerEvent::Started, this, &ATBPlayerPawn::EscapePressed);
		Input->BindAction(PotionAction, ETriggerEvent::Started, this, &ATBPlayerPawn::PotionPressed);
		Input->BindAction(EnergyAction, ETriggerEvent::Started, this, &ATBPlayerPawn::EnergyPressed);
		Input->BindAction(PowerAction, ETriggerEvent::Started, this, &ATBPlayerPawn::PowerPressed);
		Input->BindAction(PowerNextAction, ETriggerEvent::Started, this, &ATBPlayerPawn::PowerNextPressed);
		Input->BindAction(EnergyNextAction, ETriggerEvent::Started, this, &ATBPlayerPawn::EnergyNextPressed);
		Input->BindAction(DownAction, ETriggerEvent::Started, this, &ATBPlayerPawn::DownPressed);
		Input->BindAction(SlideAction, ETriggerEvent::Started, this, &ATBPlayerPawn::SlidePressed);
		Input->BindAction(HookAction, ETriggerEvent::Started, this, &ATBPlayerPawn::HookPressed);
		Input->BindAction(HookAction, ETriggerEvent::Completed, this, &ATBPlayerPawn::HookReleased);
		Input->BindAction(AbilitiesAction, ETriggerEvent::Started, this, &ATBPlayerPawn::AbilitiesPressed);
		Input->BindAction(SpellAction, ETriggerEvent::Started, this, &ATBPlayerPawn::SpellPressed);
		Input->BindAction(GrenadeAction, ETriggerEvent::Started, this, &ATBPlayerPawn::GrenadePressed);
		Input->BindAction(IceGrenadeAction, ETriggerEvent::Started, this, &ATBPlayerPawn::IceGrenadePressed);
		Input->BindAction(ClassesAction, ETriggerEvent::Started, this, &ATBPlayerPawn::ClassesPressed);
		Input->BindAction(BlockAction, ETriggerEvent::Started, this, &ATBPlayerPawn::BlockPressed);
		Input->BindAction(BlockAction, ETriggerEvent::Completed, this, &ATBPlayerPawn::BlockReleased);
		Input->BindAction(SpecialAction, ETriggerEvent::Started, this, &ATBPlayerPawn::SpecialPressed);
		Input->BindAction(InventoryAction, ETriggerEvent::Started, this, &ATBPlayerPawn::InventoryPressed);
		Input->BindAction(SkillsAction, ETriggerEvent::Started, this, &ATBPlayerPawn::SkillsPressed);
		Input->BindAction(WeaponCycleAction, ETriggerEvent::Started, this, &ATBPlayerPawn::MenuScroll);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("TowerBrawler: projekt nie uzywa Enhanced Input."));
	}
}

ATBTowerGame* ATBPlayerPawn::GetTowerGame() const
{
	const ATBGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<ATBGameMode>() : nullptr;
	return GameMode ? GameMode->GetTowerGame() : nullptr;
}

ATBHUD* ATBPlayerPawn::GetGameHUD() const
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	return PC ? Cast<ATBHUD>(PC->GetHUD()) : nullptr;
}

void ATBPlayerPawn::Move(const FInputActionValue& Value)
{
	ATBTowerGame* Game = GetTowerGame();
	if (Game && Game->GetOpenMenu() == ETBMenu::Qte)
	{
		Game->QteAxis(Value.Get<float>());   // walka z syreną: A i D to klawisze sekwencji
	}
	else if (Game && !Game->IsMenuOpen())
	{
		Game->SetMoveInput(Value.Get<float>());
	}
}

void ATBPlayerPawn::StopMove(const FInputActionValue& Value)
{
	if (ATBTowerGame* Game = GetTowerGame())
	{
		Game->SetMoveInput(0.f);
		Game->QteAxis(0.f);
	}
}

void ATBPlayerPawn::PressJump()
{
	ATBGameMode* GameMode = GetWorld()->GetAuthGameMode<ATBGameMode>();
	if (GameMode && GameMode->IsGameOver())
	{
		return;   // o tym, co dalej, decyduje okno śmierci
	}
	if (ATBTowerGame* Game = GetTowerGame())
	{
		Game->PressJump();
	}
}

void ATBPlayerPawn::ReleaseJump()
{
	if (ATBTowerGame* Game = GetTowerGame())
	{
		Game->ReleaseJump();
	}
}

void ATBPlayerPawn::AttackPressed()
{
	ATBTowerGame* Game = GetTowerGame();
	if (!Game)
	{
		return;
	}
	// Przy otwartym menu kliknięcie obsługuje sklep albo drzewko, nie atak.
	if (Game->IsMenuOpen())
	{
		bClickWasForMenu = true;
		const APlayerController* PC = Cast<APlayerController>(GetController());
		float MouseX = 0.f;
		float MouseY = 0.f;
		ATBHUD* HUD = GetGameHUD();
		if (PC && HUD && PC->GetMousePosition(MouseX, MouseY))
		{
			HUD->HandleClick(FVector2D(MouseX, MouseY));
		}
		return;
	}
	bClickWasForMenu = false;
	Game->PressAttack();
}

void ATBPlayerPawn::HookReleased()
{
	if (ATBTowerGame* Game = GetTowerGame())
	{
		Game->ReleaseHook();
	}
}

void ATBPlayerPawn::AbilitiesPressed()
{
	if (ATBTowerGame* Game = GetTowerGame())
	{
		Game->ToggleScreen(ETBMenu::Abilities);
	}
}

void ATBPlayerPawn::AttackReleased()
{
	bClickWasForMenu = false;
	if (ATBHUD* HUD = GetGameHUD())
	{
		HUD->HandleRelease();
	}
	if (ATBTowerGame* Game = GetTowerGame())
	{
		Game->ReleaseAttack();
	}
}

void ATBPlayerPawn::DashPressed()
{
	if (ATBTowerGame* Game = GetTowerGame())
	{
		Game->PressDash();
	}
}

void ATBPlayerPawn::Interact()
{
	if (DeathKey(0))
	{
		return;
	}
	if (ATBTowerGame* Game = GetTowerGame())
	{
		Game->Interact();
	}
}

void ATBPlayerPawn::SelectWeaponSlot(const FInputActionValue& Value)
{
	ATBTowerGame* Game = GetTowerGame();
	const int32 Slot = FMath::RoundToInt(Value.Get<float>()) - 1;
	if (Game && Slot >= 0)
	{
		Game->PressSlot(Slot);
	}
}

void ATBPlayerPawn::CycleWeapon(const FInputActionValue& Value)
{
	ATBTowerGame* Game = GetTowerGame();
	const float Direction = Value.Get<float>();
	if (Game && !Game->IsMenuOpen() && !FMath::IsNearlyZero(Direction))
	{
		Game->CycleWeapon(Direction > 0.f ? 1 : -1);
	}
}

void ATBPlayerPawn::RequestRestart()
{
	ATBTowerGame* Game = GetTowerGame();
	if (Game && Game->GetOpenMenu() == ETBMenu::Scene)
	{
		Game->SceneAdvance();
		return;
	}
	if (Game && Game->GetOpenMenu() == ETBMenu::Lesson)
	{
		Game->CloseLesson();
		return;
	}
	DeathKey(0);
}

bool ATBPlayerPawn::DeathKey(int32 Pick)
{
	const ATBTowerGame* Game = GetTowerGame();
	ATBHUD* HUD = GetGameHUD();
	if (!Game || !HUD || Game->GetOpenMenu() != ETBMenu::Death)
	{
		return false;
	}
	HUD->PickDeath(Pick, true);
	return true;
}

void ATBPlayerPawn::EscapePressed()
{
	ATBGameMode* GameMode = GetWorld()->GetAuthGameMode<ATBGameMode>();
	ATBTowerGame* Game = GetTowerGame();
	if (!Game || !GameMode)
	{
		return;
	}
	// Esc nigdy nie wyłącza gry: zamyka okienka, a w grze otwiera pauzę.
	if (DeathKey(2) || GameMode->IsGameOver())
	{
		return;
	}
	if (ATBHUD* HUD = GetGameHUD())
	{
		if (HUD->CancelTutorialAsk())
		{
			return;
		}
	}
	Game->HandleEscape();
	if (ATBHUD* HUD = GetGameHUD())
	{
		HUD->PlayUiSound(TEXT("ui_click"));
	}
}

void ATBPlayerPawn::PotionPressed()
{
	if (ATBTowerGame* Game = GetTowerGame())
	{
		Game->DrinkPotion();
	}
}

void ATBPlayerPawn::EnergyPressed()
{
	if (ATBTowerGame* Game = GetTowerGame())
	{
		Game->DrinkEnergy();
	}
}

void ATBPlayerPawn::PowerPressed()
{
	if (ATBTowerGame* Game = GetTowerGame())
	{
		Game->UsePower();
	}
}

void ATBPlayerPawn::PowerNextPressed()
{
	if (ATBTowerGame* Game = GetTowerGame())
	{
		Game->CyclePower();
	}
}

void ATBPlayerPawn::EnergyNextPressed()
{
	if (ATBTowerGame* Game = GetTowerGame())
	{
		Game->CycleEnergy();
	}
}

void ATBPlayerPawn::DownPressed()
{
	if (ATBTowerGame* Game = GetTowerGame())
	{
		Game->PressDown();
	}
}

void ATBPlayerPawn::SlidePressed()
{
	if (ATBTowerGame* Game = GetTowerGame())
	{
		Game->PressSlide();
	}
}

void ATBPlayerPawn::HookPressed()
{
	ATBGameMode* GameMode = GetWorld()->GetAuthGameMode<ATBGameMode>();
	if (GameMode && GameMode->IsGameOver())
	{
		return;
	}
	if (ATBTowerGame* Game = GetTowerGame())
	{
		Game->PressHook();
	}
}

void ATBPlayerPawn::SpellPressed(const FInputActionValue& Value)
{
	const int32 Which = FMath::RoundToInt(Value.Get<float>());
	if (Which == 2 && DeathKey(1))
	{
		return;   // R w oknie śmierci = od nowa
	}
	if (ATBTowerGame* Game = GetTowerGame())
	{
		Game->CastSpell(Which + 3);   // 5 i R to piąte i szóste miejsce na pasku
	}
}

void ATBPlayerPawn::GrenadePressed()
{
	if (ATBTowerGame* Game = GetTowerGame())
	{
		Game->ThrowGrenade(false);
	}
}

void ATBPlayerPawn::IceGrenadePressed()
{
	if (ATBTowerGame* Game = GetTowerGame())
	{
		Game->ThrowGrenade(true);
	}
}

void ATBPlayerPawn::ClassesPressed()
{
	ATBGameMode* GameMode = GetWorld()->GetAuthGameMode<ATBGameMode>();
	ATBTowerGame* Game = GetTowerGame();
	if (Game && GameMode && !GameMode->IsGameOver())
	{
		Game->ToggleScreen(ETBMenu::Classes);
	}
}

void ATBPlayerPawn::BlockPressed()
{
	if (ATBHUD* HUD = GetGameHUD())
	{
		HUD->HandleRightClick();   // w drzewku prawy przycisk zwraca punkt
	}
	if (ATBTowerGame* Game = GetTowerGame())
	{
		Game->PressBlock();
	}
}

void ATBPlayerPawn::BlockReleased()
{
	if (ATBTowerGame* Game = GetTowerGame())
	{
		Game->ReleaseBlock();
	}
}

void ATBPlayerPawn::SpecialPressed()
{
	if (ATBTowerGame* Game = GetTowerGame())
	{
		Game->PressSpecial();
	}
}

void ATBPlayerPawn::InventoryPressed()
{
	ATBGameMode* GameMode = GetWorld()->GetAuthGameMode<ATBGameMode>();
	ATBTowerGame* Game = GetTowerGame();
	if (Game && GameMode && !GameMode->IsGameOver())
	{
		Game->ToggleScreen(ETBMenu::Inventory);
	}
}

void ATBPlayerPawn::SkillsPressed()
{
	ATBGameMode* GameMode = GetWorld()->GetAuthGameMode<ATBGameMode>();
	ATBTowerGame* Game = GetTowerGame();
	if (Game && GameMode && !GameMode->IsGameOver())
	{
		Game->ToggleScreen(ETBMenu::Wizard);
	}
}

void ATBPlayerPawn::MenuScroll(const FInputActionValue& Value)
{
	ATBTowerGame* Game = GetTowerGame();
	ATBHUD* HUD = GetGameHUD();
	if (Game && HUD && Game->IsMenuOpen())
	{
		HUD->HandleScroll(Value.Get<float>());
	}
}
