// 축영(逐影) - 메인 HUD 위젯 (부모 클래스)

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ChukHUDWidget.generated.h"

class APawn;
class UChukGaugeComponent;
class UChukGaugeWidget;
class UProgressBar;
class UChukHideComponent;
class UChukItemBarWidget;
class UChukRelicPanelWidget;
class UTextBlock;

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

	/** 플레이어 캐릭터의 게이지·인벤토리·숨기 컴포넌트와 연결 (플레이어 컨트롤러가 자동 호출) */
	UFUNCTION(BlueprintCallable, Category = "Chuk|UI")
	void BindToPawn(APawn* Pawn);

	/** 연결이 끝났을 때 (블루프린트에서 추가 연결용) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|UI")
	void OnBoundToPawn(APawn* Pawn);

protected:
	/** 위젯이 화면에 만들어질 때, 주인 플레이어의 캐릭터와 자동 연결 (캐릭터 BP 에서 Create Widget 으로 만들어도 동작) */
	virtual void NativeConstruct() override;

private:
	TWeakObjectPtr<UChukHideComponent> BoundHide;
	TWeakObjectPtr<UChukGaugeComponent> BoundGauge;

	UFUNCTION()
	void HandleHideCountChanged(int32 Remaining);

	UFUNCTION()
	void HandleFearChanged(float NewValue);

	UFUNCTION()
	void HandleSanityChanged(float NewValue);

	UFUNCTION()
	void HandleRunStaminaChanged(float Percent);
};
