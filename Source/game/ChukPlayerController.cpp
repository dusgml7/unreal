#include "ChukPlayerController.h"

#include "Blueprint/UserWidget.h"
#include "ChukDiaryWidget.h"
#include "ChukGaugeComponent.h"
#include "ChukHUDWidget.h"
#include "ChukInventoryComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Engine/DataTable.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"

void AChukPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (IsLocalController())
	{
		SetInputMode(FInputModeGameOnly());
		SetShowMouseCursor(false);
		SetPause(false);
	}

	BindDiaryEvents(GetPawn());

	if (!IsLocalController() || !HUDWidgetClass) return;

	HUDWidget = CreateWidget<UChukHUDWidget>(this, HUDWidgetClass);
	if (HUDWidget)
	{
		HUDWidget->AddToViewport();
		HUDWidget->BindToPawn(GetPawn());
	}
}

void AChukPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (HUDWidget) HUDWidget->BindToPawn(InPawn);
	BindDiaryEvents(InPawn);
}

void AChukPlayerController::BindDiaryEvents(APawn* InPawn)
{
	if (UChukInventoryComponent* Inventory = InPawn ? InPawn->FindComponentByClass<UChukInventoryComponent>() : nullptr)
	{
		Inventory->OnDiaryRead.AddUniqueDynamic(this, &AChukPlayerController::HandleDiaryRead);
	}
}

void AChukPlayerController::HandleDiaryRead(FName ItemId)
{
	OpenDiary(ItemId);
}

void AChukPlayerController::OpenDiary(FName DiaryId)
{
	if (!IsLocalController() || !DiaryWidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("[ChukPlayerController] Diary Widget Class 가 비어 있어 일기 화면을 띄울 수 없습니다"));
		return;
	}

	FChukDiaryData Data;
	const FChukDiaryData* Row = DiaryDataTable ? DiaryDataTable->FindRow<FChukDiaryData>(DiaryId, TEXT("ChukDiary")) : nullptr;
	if (Row) Data = *Row;
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[ChukPlayerController] Diary Data Table 에 %s 줄이 없습니다"), *DiaryId.ToString());
		Data.Title = FText::FromName(DiaryId);
		Data.Body = FText::FromString(TEXT("(DT_ChukDiary 에 이 일기의 내용이 없습니다)"));
	}

	if (!DiaryWidget)
	{
		DiaryWidget = CreateWidget<UChukDiaryWidget>(this, DiaryWidgetClass);
		if (!DiaryWidget) return;
		DiaryWidget->AddToViewport(100);
	}

	DiaryWidget->SetVisibility(ESlateVisibility::Visible);
	DiaryWidget->ShowDiary(DiaryId, Data);
	bDiaryOpen = true;

	if (bPauseWhileReadingDiary) SetPause(true);
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(DiaryWidget->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
	SetShowMouseCursor(true);

	if (UChukGaugeComponent* Gauge = GetPawnGauge()) Gauge->SetRunning(false);
}

void AChukPlayerController::CloseDiary()
{
	if (!bDiaryOpen) return;
	bDiaryOpen = false;

	if (DiaryWidget)
	{
		DiaryWidget->SetVisibility(ESlateVisibility::Collapsed);
		DiaryWidget->NotifyClosed();
	}

	if (bPauseWhileReadingDiary) SetPause(false);
	SetInputMode(FInputModeGameOnly());
	SetShowMouseCursor(false);
}

void AChukPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	if (!InputComponent) return;

	BindChukKey(UseItemKey, IE_Pressed, [this]()
	{
		if (UChukInventoryComponent* Inventory = GetPawnInventory()) Inventory->UseHeldItem();
	});

	BindChukKey(NextItemKey, IE_Pressed, [this]()
	{
		if (UChukInventoryComponent* Inventory = GetPawnInventory()) Inventory->CycleHeldItem(1);
	});

	BindChukKey(PreviousItemKey, IE_Pressed, [this]()
	{
		if (UChukInventoryComponent* Inventory = GetPawnInventory()) Inventory->CycleHeldItem(-1);
	});

	for (int32 Index = 0; Index < ItemSlotKeys.Num(); ++Index)
	{
		BindChukKey(ItemSlotKeys[Index], IE_Pressed, [this, Index]()
		{
			if (UChukInventoryComponent* Inventory = GetPawnInventory()) Inventory->SelectHeldItemByIndex(Index);
		});
	}

	BindChukKey(RunKey, IE_Pressed, [this]()
	{
		if (UChukGaugeComponent* Gauge = GetPawnGauge()) Gauge->SetRunning(true);
	});

	BindChukKey(RunKey, IE_Released, [this]()
	{
		if (UChukGaugeComponent* Gauge = GetPawnGauge()) Gauge->SetRunning(false);
	});

	BindChukKey(CrouchKey, IE_Pressed, [this]()
	{
		const ACharacter* PawnCharacter = Cast<ACharacter>(GetPawn());
		SetPawnCrouched(bToggleCrouch ? !(PawnCharacter && PawnCharacter->bIsCrouched) : true);
	});

	BindChukKey(CrouchKey, IE_Released, [this]()
	{
		if (!bToggleCrouch) SetPawnCrouched(false);
	});
}

void AChukPlayerController::SetPawnCrouched(bool bCrouch)
{
	ACharacter* PawnCharacter = Cast<ACharacter>(GetPawn());
	UCharacterMovementComponent* Move = PawnCharacter ? PawnCharacter->GetCharacterMovement() : nullptr;
	if (!Move) return;

	if (!bCrouch)
	{
		PawnCharacter->UnCrouch();
		return;
	}

	if (Move->MovementMode == MOVE_None) return;
	Move->GetNavAgentPropertiesRef().bCanCrouch = true;
	PawnCharacter->Crouch();
}

void AChukPlayerController::BindChukKey(const FKey& Key, EInputEvent Event, TFunction<void()> Action)
{
	if (!Key.IsValid()) return;
	FInputKeyBinding Binding(FInputChord(Key), Event);
	Binding.bConsumeInput = false;
	Binding.KeyDelegate.GetDelegateForManualSet().BindLambda(MoveTemp(Action));
	InputComponent->KeyBindings.Add(Binding);
}

UChukInventoryComponent* AChukPlayerController::GetPawnInventory() const
{
	return GetPawn() ? GetPawn()->FindComponentByClass<UChukInventoryComponent>() : nullptr;
}

UChukGaugeComponent* AChukPlayerController::GetPawnGauge() const
{
	return GetPawn() ? GetPawn()->FindComponentByClass<UChukGaugeComponent>() : nullptr;
}

void AChukPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	UpdateCrouchCamera(DeltaTime);
}

void AChukPlayerController::UpdateCrouchCamera(float DeltaTime)
{
	ACharacter* PawnCharacter = Cast<ACharacter>(GetPawn());
	UCameraComponent* Camera = PawnCharacter ? PawnCharacter->FindComponentByClass<UCameraComponent>() : nullptr;
	if (!bLowerCameraWhenCrouched || !Camera || !PawnCharacter->GetCapsuleComponent()) return;

	const float FeetZ = PawnCharacter->GetActorLocation().Z - PawnCharacter->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const float CurrentHeight = Camera->GetComponentLocation().Z - FeetZ;
	if (StandingCameraHeight < 0.f)
	{
		if (PawnCharacter->bIsCrouched) return;
		StandingCameraHeight = CurrentHeight;
	}

	const float Target = PawnCharacter->bIsCrouched ? StandingCameraHeight * CrouchCameraHeightRatio : StandingCameraHeight;
	const float NewHeight = FMath::FInterpTo(CurrentHeight, Target, DeltaTime, CrouchCameraSpeed);
	const float Delta = NewHeight - CurrentHeight;
	if (!FMath::IsNearlyZero(Delta, 0.01f)) Camera->AddWorldOffset(FVector(0.f, 0.f, Delta));
}
