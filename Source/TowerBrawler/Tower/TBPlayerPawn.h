// Tower Brawler – pionek gracza: tylko sterowanie. Postać żyje w ATBTowerGame.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "TBPlayerPawn.generated.h"

class UInputAction;
class UInputMappingContext;
class ATBTowerGame;
class ATBHUD;
struct FInputActionValue;

UCLASS()
class ATBPlayerPawn : public APawn
{
	GENERATED_BODY()

public:
	ATBPlayerPawn();

	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

private:
	void CreateInput();
	UInputAction* MakeAction(const TCHAR* Name, bool bAxis);
	ATBTowerGame* GetTowerGame() const;
	ATBHUD* GetGameHUD() const;

	void Move(const FInputActionValue& Value);
	void StopMove(const FInputActionValue& Value);
	void PressJump();
	void ReleaseJump();
	void AttackPressed();
	void DashPressed();
	void AttackReleased();
	void Interact();
	void SelectWeaponSlot(const FInputActionValue& Value);
	void CycleWeapon(const FInputActionValue& Value);
	void RequestRestart();
	bool DeathKey(int32 Pick);   // 0 wróć, 1 od nowa, 2 menu; false, gdy okno śmierci jest zamknięte
	void EscapePressed();
	void PotionPressed();
	void EnergyPressed();
	void EnergyNextPressed();
	void PowerPressed();
	void PowerNextPressed();
	void DownPressed();
	void SlidePressed();
	void HookPressed();
	void HookReleased();
	void AbilitiesPressed();
	void SpellPressed(const FInputActionValue& Value);
	void GrenadePressed();
	void IceGrenadePressed();
	void ClassesPressed();
	void BlockPressed();
	void BlockReleased();
	void SpecialPressed();
	void InventoryPressed();
	void SkillsPressed();
	void MenuScroll(const FInputActionValue& Value);

	UPROPERTY()
	TObjectPtr<UInputMappingContext> MappingContext;

	UPROPERTY() TObjectPtr<UInputAction> MoveAction;
	UPROPERTY() TObjectPtr<UInputAction> JumpAction;
	UPROPERTY() TObjectPtr<UInputAction> AttackAction;
	UPROPERTY() TObjectPtr<UInputAction> DashAction;
	UPROPERTY() TObjectPtr<UInputAction> InteractAction;
	UPROPERTY() TObjectPtr<UInputAction> WeaponSlotAction;
	UPROPERTY() TObjectPtr<UInputAction> WeaponCycleAction;
	UPROPERTY() TObjectPtr<UInputAction> RestartAction;
	UPROPERTY() TObjectPtr<UInputAction> EscapeAction;
	UPROPERTY() TObjectPtr<UInputAction> PotionAction;
	UPROPERTY() TObjectPtr<UInputAction> EnergyAction;
	UPROPERTY() TObjectPtr<UInputAction> EnergyNextAction;
	UPROPERTY() TObjectPtr<UInputAction> PowerAction;
	UPROPERTY() TObjectPtr<UInputAction> PowerNextAction;
	UPROPERTY() TObjectPtr<UInputAction> DownAction;
	UPROPERTY() TObjectPtr<UInputAction> SlideAction;
	UPROPERTY() TObjectPtr<UInputAction> HookAction;
	UPROPERTY() TObjectPtr<UInputAction> SpellAction;
	UPROPERTY() TObjectPtr<UInputAction> GrenadeAction;
	UPROPERTY() TObjectPtr<UInputAction> IceGrenadeAction;
	UPROPERTY() TObjectPtr<UInputAction> ClassesAction;
	UPROPERTY() TObjectPtr<UInputAction> BlockAction;
	UPROPERTY() TObjectPtr<UInputAction> SpecialAction;
	UPROPERTY() TObjectPtr<UInputAction> InventoryAction;
	UPROPERTY() TObjectPtr<UInputAction> SkillsAction;
	UPROPERTY() TObjectPtr<UInputAction> AbilitiesAction;

	bool bClickWasForMenu = false;
};
