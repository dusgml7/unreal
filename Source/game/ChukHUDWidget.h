// 축영(逐影) - 메인 HUD 위젯 (부모 클래스)

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ChukRelicSubsystem.h"
#include "ChukHUDWidget.generated.h"

class APawn;
class UChukGaugeComponent;
class UChukGaugeWidget;
class UProgressBar;
class UChukHideComponent;
class UChukItemBarWidget;
class UChukRelicPanelWidget;
class UChukInventoryComponent;
class UImage;
class UPanelWidget;
class UTextBlock;
class UTexture2D;

/**
 * 게이지 창 / 아이템 창 / 유품 창을 모은 메인 HUD.
 * AChukPlayerController 가 게임 시작 시 만들어 화면에 띄우고, 플레이어 캐릭터의 컴포넌트와 자동 연결한다.
 *
 * ■ 위젯 블루프린트 만드는 법 (예: UI_HUD)
 *   1. Widget Blueprint 생성 → 부모 클래스 "ChukHUDWidget"
 *   2. Designer 에 Canvas Panel 을 놓고, Palette 의 User Created 에서 아래 위젯을 끌어다 놓은 뒤 이름 지정
 *        UI_게이지     → 이름 "ui_gauge"
 *        UI_아이템창   → 이름 "ui_itembar"
 *        UI_유품창 → 이름 "ui_relic" (앵커: 오른쪽 가운데)
 *      (셋 다 선택 사항 — 없는 것은 건너뜀)
 *   3. 남은 숨기 횟수를 보여 주려면 Text 를 놓고 이름 "ui_hidecount" (선택)
 *
 * ■ 이미 만든 WBP_PlayerHUD 를 쓰는 경우 (Progress Bar 를 HUD 에 바로 놓은 디자인)
 *   1. WBP_PlayerHUD → Graph → Class Settings → Parent Class 를 "ChukHUDWidget" 으로 변경
 *   2. 막대 이름을 PB_Fear / PB_Mental / PB_Run 으로 (이미 이 이름이면 그대로)
 *   3. 각 막대의 Percent 바인딩 제거 (Percent 옆 Bind ▼ → Remove Binding)
 *   4. 캐릭터 BP 에서 SetPercent 로 막대를 직접 바꾸던 노드도 지운다 (C++ 가 대신 함)
 *   → 위젯이 만들어지는 순간(캐릭터 BP 의 Create Widget 이든 컨트롤러든) 캐릭터와 자동 연결된다.
 *
 * ■ 아이템 칸 / 유품 칸 (WBP_PlayerHUD 처럼 칸이 그려진 배경 이미지 위에 아이콘을 얹는 방식)
 *   1. 아이템 칸 배경 이미지 위에 Horizontal Box 를 놓고 이름 "item_slots" — 그려진 칸 8개를 딱 덮는 크기로
 *   2. 유품 칸 배경 이미지 위에 Vertical Box 를 놓고 이름 "relic_slots" — 그려진 칸 4개를 딱 덮는 크기로
 *   3. 칸을 하나씩 조절하려면: 상자 안에 Overlay 를 칸 수만큼 넣고, 각 Overlay 안에 Image(아이콘) 1개 + Text(숫자) 1개.
 *      Text 는 오른쪽 아래 정렬. 칸 순서 = Hierarchy 위에서부터. 각 칸의 Padding·Size 를 따로 바꿀 수 있다.
 *      상자를 비워 두면 C++ 가 Item Slot Count 만큼 칸을 자동으로 만든다.
 *      · 아이템 칸: 왼쪽부터 Starting Items 순서(숫자 키 1~4) → 그다음 주운 순서
 *      · 칸 오른쪽 아래 숫자 = 남은 사용 횟수 또는 개수 (등불처럼 횟수 제한 없는 아이템은 표시 안 함)
 *      · 유품 칸: 찾은 순서대로 위에서부터
 *   4. 아이콘 그림: 아이템은 DT_ChukItems 의 Icon, 유품은 Class Defaults 의 Relic Icons
 *   5. 칸 사이 간격이 그림과 안 맞으면 Class Defaults 의 Item Slot Padding / Relic Slot Padding 으로 맞춘다
 */
UCLASS(Abstract)
class GAME_API UChukHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, Category = "Chuk|UI", meta = (BindWidgetOptional))
	TObjectPtr<UChukGaugeWidget> ui_gauge;

	UPROPERTY(BlueprintReadOnly, Category = "Chuk|UI", meta = (BindWidgetOptional))
	TObjectPtr<UChukItemBarWidget> ui_itembar;

	UPROPERTY(BlueprintReadOnly, Category = "Chuk|UI", meta = (BindWidgetOptional))
	TObjectPtr<UChukRelicPanelWidget> ui_relic;

	/** 남은 숨기 횟수 글자 (선택) */
	// TODO(기획 확인): UI 에 남은 숨기 횟수를 표시하는지
	UPROPERTY(BlueprintReadOnly, Category = "Chuk|UI", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ui_hidecount;

	/** 숨기 안내 글자 (선택). 은신처를 보면 "E: 숨기", 숨어 있으면 "숨는 중 — E: 나오기". 없으면 화면 아래 가운데에 자동으로 만든다 */
	UPROPERTY(BlueprintReadOnly, Category = "Chuk|UI", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ui_hidestatus;

	// ----- HUD 에 바로 놓은 게이지 막대 (WBP_PlayerHUD 처럼 ui_gauge 없이 Progress Bar 를 직접 놓은 경우) -----
	// 이름만 맞으면 C++ 가 값을 넣어 준다. 이 막대들의 Percent 에 "Bind"(바인딩)가 걸려 있으면 그게 우선이라
	// C++ 값이 덮어써지므로, Designer 에서 Percent 옆 Bind ▼ → Remove Binding 으로 바인딩을 지워야 한다.

	/** 공포 막대 (이름 "PB_Fear", 선택) — 공포 0~100 → 0~1 */
	UPROPERTY(BlueprintReadOnly, Category = "Chuk|UI", meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> PB_Fear;

	/** 정신력 막대 (이름 "PB_Mental", 선택) — 정신력 0~100 → 0~1 */
	UPROPERTY(BlueprintReadOnly, Category = "Chuk|UI", meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> PB_Mental;

	/** 달리기 막대 (이름 "PB_Run", 선택) — 달리기 게이지 0~1 */
	UPROPERTY(BlueprintReadOnly, Category = "Chuk|UI", meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> PB_Run;

	/** 켜면 PB_Fear / PB_Mental / PB_Run 의 채워지는 색을 아래 Gauge Fill Color 로 맞춘다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI")
	bool bOverrideGaugeFillColor = true;

	/** 게이지가 채워지는 부분 색 (기본 회색) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI", meta = (EditCondition = "bOverrideGaugeFillColor"))
	FLinearColor GaugeFillColor = FLinearColor(0.35f, 0.35f, 0.35f, 1.f);

	// ----- 아이템 칸 / 유품 칸 (배경 그림 위에 아이콘을 얹는 방식) -----

	/** 아이템 칸 상자 (이름 "item_slots", Horizontal Box, 선택) */
	UPROPERTY(BlueprintReadOnly, Category = "Chuk|UI", meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> item_slots;

	/** 유품 칸 상자 (이름 "relic_slots", Vertical Box, 선택) */
	UPROPERTY(BlueprintReadOnly, Category = "Chuk|UI", meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> relic_slots;

	/** 아이템 칸 수 (배경 그림에 그려진 칸 수). item_slots 안에 칸을 직접 놓았으면 무시하고 놓은 칸 수를 씀 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Slots", meta = (ClampMin = "1"))
	int32 ItemSlotCount = 8;

	/** 유품 칸 수 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Slots", meta = (ClampMin = "1"))
	int32 RelicSlotCount = 4;

	/** 아이템 칸 하나의 안쪽 여백 (아이콘이 칸 테두리에 닿지 않게) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Slots")
	FMargin ItemSlotPadding = FMargin(6.f);

	/** 유품 칸 하나의 안쪽 여백 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Slots")
	FMargin RelicSlotPadding = FMargin(6.f);

	/** 칸 오른쪽 아래 숫자 글자 크기 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Slots", meta = (ClampMin = "4"))
	int32 SlotCountFontSize = 12;

	/** 칸 오른쪽 아래 숫자 색 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Slots")
	FLinearColor SlotCountColor = FLinearColor::White;

	/** 다 써서 쓸 수 없는 아이템의 아이콘 투명도 */
	// TODO(기획 확인): 다 쓴 아이템을 칸에 남길지, 흐리게 할지, 빼 버릴지
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Slots", meta = (ClampMin = "0", ClampMax = "1"))
	float EmptyItemOpacity = 0.35f;

	/** 손에 들지 않은 아이템의 아이콘 투명도 (1 이면 강조 없음) */
	// TODO(기획 확인): 손에 든 아이템 칸을 어떻게 강조할지
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Slots", meta = (ClampMin = "0", ClampMax = "1"))
	float NotHeldItemOpacity = 0.7f;

	/** 유품 아이콘 (꽃신 / 노리개 / 댕기 / 비녀) */
	// TODO(기획 확인): 유품 아이콘 그림
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Slots")
	TMap<EChukRelicType, TObjectPtr<UTexture2D>> RelicIcons;

	/** 아직 못 찾은 유품 아이콘 투명도 (4칸 항상 표시, 못 찾은 건 흐리게) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Slots", meta = (ClampMin = "0", ClampMax = "1"))
	float UnfoundRelicOpacity = 0.25f;

	/** 아이콘이 칸을 채우는 비율 (1 = 칸에 꽉 맞춤, 0.8 = 가장자리 10%씩 여백). 그림 비율은 그대로 유지 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Slots", meta = (ClampMin = "0.1", ClampMax = "1"))
	float SlotIconFill = 0.8f;

	/** ui_hidecount 를 놓지 않았으면 화면 오른쪽 위에 자동으로 만든다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI")
	bool bAutoCreateHideCount = true;

	/** 남은 숨기 횟수 글자 형식. {0} = 남은 횟수, {1} = 최대 횟수 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI")
	FText HideCountFormat = INVTEXT("숨기 {0}/{1}");

	/** ui_hidestatus 를 놓지 않았으면 화면 아래 가운데에 자동으로 만든다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Hide")
	bool bAutoCreateHideStatus = true;

	/** 은신처를 바라볼 때 안내. {0} = 은신처 종류 (뒤주 등) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Hide")
	FText HidePromptFormat = INVTEXT("E : 숨기 ({0})");

	/** 줍는 아이템을 바라볼 때 안내. {0} = 아이템 이름 (DataTable 의 Display Name) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Hide")
	FText PickupPromptFormat = INVTEXT("E : 줍기 ({0})");

	/** 그 밖에 E 로 쓸 수 있는 것(문 등)을 바라볼 때 안내. 비우면 표시 안 함 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Hide")
	FText InteractPromptText = INVTEXT("E");

	/** 숨기 횟수를 다 썼을 때 은신처를 바라보면 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Hide")
	FText NoHidesLeftText = INVTEXT("더 이상 숨을 수 없다");

	/** 숨어 있는 동안. {0} = 은신처 종류 */
	// TODO(기획 확인): 숨어 있는 동안 화면 표시 (지금은 글자만)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Hide")
	FText HidingFormat = INVTEXT("숨는 중 ({0})   E : 나오기");

	/** 태운 유품 아이콘 투명도 */
	// TODO(기획 확인): 태운 유품을 칸에서 어떻게 표시할지
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|UI|Slots", meta = (ClampMin = "0", ClampMax = "1"))
	float BurnedRelicOpacity = 0.4f;

	/** 아이템 칸 다시 그리기 (보통 자동) */
	UFUNCTION(BlueprintCallable, Category = "Chuk|UI")
	void RefreshItemSlots();

	/** 유품 칸 다시 그리기 (보통 자동) */
	UFUNCTION(BlueprintCallable, Category = "Chuk|UI")
	void RefreshRelicSlots();

	/** 플레이어 캐릭터의 게이지·인벤토리·숨기 컴포넌트와 연결 (플레이어 컨트롤러가 자동 호출) */
	UFUNCTION(BlueprintCallable, Category = "Chuk|UI")
	void BindToPawn(APawn* Pawn);

	/** 연결이 끝났을 때 (블루프린트에서 추가 연결용) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|UI")
	void OnBoundToPawn(APawn* Pawn);

protected:
	/** 위젯이 화면에 만들어질 때, 주인 플레이어의 캐릭터와 자동 연결 (캐릭터 BP 에서 Create Widget 으로 만들어도 동작) */
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	TWeakObjectPtr<UChukHideComponent> BoundHide;
	TWeakObjectPtr<UChukGaugeComponent> BoundGauge;
	TWeakObjectPtr<UChukInventoryComponent> BoundInventory;

	/** 칸 하나 = 아이콘 + 오른쪽 아래 숫자 */
	struct FSlotView
	{
		TObjectPtr<UImage> Icon;
		TObjectPtr<UTextBlock> Count;
		/** 칸 크기 (디자이너에서 정한 Size). 0 이면 모름 → 아이콘 크기를 건드리지 않음 */
		FVector2D CellSize = FVector2D::ZeroVector;
	};
	TArray<FSlotView> ItemSlotViews;
	TArray<FSlotView> RelicSlotViews;

	/** C++ 가 만든 칸 위젯 (GC 보호용) */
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
