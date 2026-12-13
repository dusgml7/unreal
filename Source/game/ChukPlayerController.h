#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "ChukPlayerController.generated.h"

class UChukHUDWidget;
class UChukInventoryComponent;
class UChukGaugeComponent;
class UChukDiaryWidget;
class UDataTable;

UCLASS(Blueprintable)
class GAME_API AChukPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI")
	TSubclassOf<UChukHUDWidget> HUDWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chuk|Keys")
	FKey UseItemKey = EKeys::R;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chuk|Keys")
	FKey NextItemKey = EKeys::MouseScrollDown;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chuk|Keys")
	FKey PreviousItemKey = EKeys::MouseScrollUp;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chuk|Keys")
	TArray<FKey> ItemSlotKeys = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six };

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chuk|Keys")
	FKey RunKey = EKeys::LeftShift;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chuk|Keys")
	FKey CrouchKey = EKeys::LeftControl;

	// TODO(기획 확인): 웅크리기를 누르는 동안만 할지, 눌러서 켜고 끌지
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chuk|Keys")
	bool bToggleCrouch = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Crouch")
	bool bLowerCameraWhenCrouched = true;

	// TODO(기획 확인): 웅크렸을 때 시야 높이 (지금 선 키의 60%)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Crouch", meta = (ClampMin = "0.1", ClampMax = "1"))
	float CrouchCameraHeightRatio = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Crouch", meta = (ClampMin = "0.1"))
	float CrouchCameraSpeed = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Diary")
	TObjectPtr<UDataTable> DiaryDataTable;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Diary")
	TSubclassOf<UChukDiaryWidget> DiaryWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Diary")
	bool bPauseWhileReadingDiary = true;

	UFUNCTION(BlueprintCallable, Category = "Chuk|Diary")
	void OpenDiary(FName DiaryId);

	UFUNCTION(BlueprintCallable, Category = "Chuk|Diary")
	void CloseDiary();

	UFUNCTION(BlueprintPure, Category = "Chuk|Diary")
	bool IsDiaryOpen() const { return bDiaryOpen; }

	UFUNCTION(BlueprintPure, Category = "Chuk|UI")
	UChukHUDWidget* GetHUDWidget() const { return HUDWidget; }

protected:
	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;

private:
	float StandingCameraHeight = -1.f;
	void UpdateCrouchCamera(float DeltaTime);

	UPROPERTY()
	TObjectPtr<UChukHUDWidget> HUDWidget;

	UPROPERTY()
	TObjectPtr<UChukDiaryWidget> DiaryWidget;

	bool bDiaryOpen = false;

	void BindDiaryEvents(APawn* InPawn);

	UFUNCTION()
	void HandleDiaryRead(FName ItemId);

	UChukInventoryComponent* GetPawnInventory() const;
	UChukGaugeComponent* GetPawnGauge() const;

	void BindChukKey(const FKey& Key, EInputEvent Event, TFunction<void()> Action);

	void SetPawnCrouched(bool bCrouch);
};
