#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ChukRelicSubsystem.h"
#include "ChukHUDWidget.generated.h"

class APawn;
class UChukGaugeComponent;
class UProgressBar;
class UChukHideComponent;
class UChukInventoryComponent;
class UImage;
class UPanelWidget;
class UTextBlock;
class UTexture2D;

UCLASS(Abstract)
class GAME_API UChukHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// TODO(기획 확인): UI 에 남은 숨기 횟수를 표시하는지
	UPROPERTY(BlueprintReadOnly, Category = "Chuk|UI", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ui_hidecount;

	UPROPERTY(BlueprintReadOnly, Category = "Chuk|UI", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ui_hidestatus;

	UPROPERTY(BlueprintReadOnly, Category = "Chuk|UI", meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> PB_Fear;

	UPROPERTY(BlueprintReadOnly, Category = "Chuk|UI", meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> PB_Mental;

	UPROPERTY(BlueprintReadOnly, Category = "Chuk|UI", meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> PB_Run;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI")
	bool bOverrideGaugeFillColor = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI", meta = (EditCondition = "bOverrideGaugeFillColor"))
	FLinearColor GaugeFillColor = FLinearColor(0.35f, 0.35f, 0.35f, 1.f);

	UPROPERTY(BlueprintReadOnly, Category = "Chuk|UI", meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> item_slots;

	UPROPERTY(BlueprintReadOnly, Category = "Chuk|UI", meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> relic_slots;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Slots", meta = (ClampMin = "1"))
	int32 ItemSlotCount = 8;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Slots", meta = (ClampMin = "1"))
	int32 RelicSlotCount = 4;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Slots")
	FMargin ItemSlotPadding = FMargin(6.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Slots")
	FMargin RelicSlotPadding = FMargin(6.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Slots", meta = (ClampMin = "4"))
	int32 SlotCountFontSize = 12;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Slots")
	FLinearColor SlotCountColor = FLinearColor::White;

	// TODO(기획 확인): 다 쓴 아이템을 칸에 남길지, 흐리게 할지, 빼 버릴지
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Slots", meta = (ClampMin = "0", ClampMax = "1"))
	float EmptyItemOpacity = 0.35f;

	// TODO(기획 확인): 손에 든 아이템 칸을 어떻게 강조할지
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Slots", meta = (ClampMin = "0", ClampMax = "1"))
	float NotHeldItemOpacity = 0.7f;

	// TODO(기획 확인): 유품 아이콘 그림
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Slots")
	TMap<EChukRelicType, TObjectPtr<UTexture2D>> RelicIcons;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Slots", meta = (ClampMin = "0", ClampMax = "1"))
	float UnfoundRelicOpacity = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Slots", meta = (ClampMin = "0.1", ClampMax = "1"))
	float SlotIconFill = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI")
	bool bAutoCreateHideCount = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI")
	FText HideCountFormat = INVTEXT("숨기 {0}/{1}");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Hide")
	bool bAutoCreateHideStatus = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Hide")
	FText HidePromptFormat = INVTEXT("E : 숨기 ({0})");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Hide")
	FText PickupPromptFormat = INVTEXT("E : 줍기 ({0})");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Hide")
	FText InteractPromptText = INVTEXT("E");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Hide")
	FText NoHidesLeftText = INVTEXT("더 이상 숨을 수 없다");

	// TODO(기획 확인): 숨어 있는 동안 화면 표시 (지금은 글자만)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Hide")
	FText HidingFormat = INVTEXT("숨는 중 ({0})   E : 나오기");

	// TODO(기획 확인): 태운 유품을 칸에서 어떻게 표시할지
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Slots", meta = (ClampMin = "0", ClampMax = "1"))
	float BurnedRelicOpacity = 0.4f;

	UFUNCTION(BlueprintCallable, Category = "Chuk|UI")
	void RefreshItemSlots();

	UFUNCTION(BlueprintCallable, Category = "Chuk|UI")
	void RefreshRelicSlots();

	// 켜면 HUD의 모든 글씨를 게임 글씨체(컷신 액터에 지정한 덕온공주체)로 바꿈
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI")
	bool bUseGameFont = true;

	UFUNCTION(BlueprintCallable, Category = "Chuk|UI")
	void BindToPawn(APawn* Pawn);

	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|UI")
	void OnBoundToPawn(APawn* Pawn);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	TWeakObjectPtr<UChukHideComponent> BoundHide;
	TWeakObjectPtr<UChukGaugeComponent> BoundGauge;
	TWeakObjectPtr<UChukInventoryComponent> BoundInventory;

	struct FSlotView
	{
		TObjectPtr<UImage> Icon;
		TObjectPtr<UTextBlock> Count;
		FVector2D CellSize = FVector2D::ZeroVector;
	};
	TArray<FSlotView> ItemSlotViews;
	TArray<FSlotView> RelicSlotViews;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UWidget>> CreatedSlotWidgets;

	void BuildSlots(UPanelWidget* Panel, int32 Count, const FMargin& CellPadding, TArray<FSlotView>& OutViews);
	void UpdateHideStatus();
	void SetSlotView(const FSlotView& View, UTexture2D* Icon, const FText& CountText, float Opacity);

	UFUNCTION()
	void HandleItemChanged(FName ItemId);

	UFUNCTION()
	void HandleItemUsesChanged(FName ItemId, int32 Remaining);

	UFUNCTION()
	void HandleRelicStateChanged(EChukRelicType Relic, EChukRelicState NewState);

	UFUNCTION()
	void HandleHideCountChanged(int32 Remaining);

	UFUNCTION()
	void HandleFearChanged(float NewValue);

	UFUNCTION()
	void HandleSanityChanged(float NewValue);

	UFUNCTION()
	void HandleRunStaminaChanged(float Percent);
};
