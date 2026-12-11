// 축영(逐影) - 메인 HUD 위젯 (부모 클래스)

#include "ChukHUDWidget.h"

#include "ChukGaugeComponent.h"
#include "ChukGaugeWidget.h"
#include "ChukHideComponent.h"
#include "ChukInventoryComponent.h"
#include "ChukItemWidgets.h"
#include "ChukRelicPanelWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "GameFramework/Pawn.h"

void UChukHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (bOverrideGaugeFillColor)
	{
		for (UProgressBar* Bar : { PB_Fear.Get(), PB_Mental.Get(), PB_Run.Get() })
		{
			if (Bar)
			{
				Bar->SetFillColorAndOpacity(GaugeFillColor);
			}
		}
	}

	// 시작 값: 공포 0 / 정신력 100 / 달리기 100 (게이지 컴포넌트 시작 값과 같게, 연결 전 깜빡임 방지)
	if (PB_Fear)
	{
		PB_Fear->SetPercent(0.f);
	}
	if (PB_Mental)
	{
		PB_Mental->SetPercent(1.f);
	}
	if (PB_Run)
	{
		PB_Run->SetPercent(1.f);
	}

	// 이미 연결돼 있으면 (컨트롤러가 먼저 불렀으면) 다시 할 필요 없음
	if (!BoundGauge.IsValid())
	{
		if (APawn* Pawn = GetOwningPlayerPawn())
		{
			BindToPawn(Pawn);
		}
	}
}

void UChukHUDWidget::BindToPawn(APawn* Pawn)
{
	UChukGaugeComponent* Gauge = Pawn ? Pawn->FindComponentByClass<UChukGaugeComponent>() : nullptr;
	if (ui_gauge)
	{
		ui_gauge->BindToGauge(Gauge);
	}

	// HUD 에 바로 놓은 막대 (PB_Fear / PB_Mental / PB_Run)
	if (UChukGaugeComponent* Old = BoundGauge.Get())
	{
		Old->OnFearChanged.RemoveDynamic(this, &UChukHUDWidget::HandleFearChanged);
		Old->OnSanityChanged.RemoveDynamic(this, &UChukHUDWidget::HandleSanityChanged);
		Old->OnRunStaminaChanged.RemoveDynamic(this, &UChukHUDWidget::HandleRunStaminaChanged);
	}
	BoundGauge = Gauge;
	if (Gauge)
	{
		Gauge->OnFearChanged.AddDynamic(this, &UChukHUDWidget::HandleFearChanged);
		Gauge->OnSanityChanged.AddDynamic(this, &UChukHUDWidget::HandleSanityChanged);
		Gauge->OnRunStaminaChanged.AddDynamic(this, &UChukHUDWidget::HandleRunStaminaChanged);
		HandleFearChanged(Gauge->GetFear());
		HandleSanityChanged(Gauge->GetSanity());
		HandleRunStaminaChanged(Gauge->GetRunStaminaPercent());
	}
	if (ui_itembar)
	{
		ui_itembar->BindToInventory(Pawn ? Pawn->FindComponentByClass<UChukInventoryComponent>() : nullptr);
	}

	if (UChukHideComponent* Old = BoundHide.Get())
	{
		Old->OnHideCountChanged.RemoveDynamic(this, &UChukHUDWidget::HandleHideCountChanged);
	}
	UChukHideComponent* Hide = Pawn ? Pawn->FindComponentByClass<UChukHideComponent>() : nullptr;
	BoundHide = Hide;
	if (Hide)
	{
		Hide->OnHideCountChanged.AddDynamic(this, &UChukHUDWidget::HandleHideCountChanged);
		HandleHideCountChanged(Hide->GetRemainingHides());
	}

	// 유품 창은 서브시스템에 스스로 연결되므로 여기서 할 일 없음
	OnBoundToPawn(Pawn);
}

void UChukHUDWidget::HandleFearChanged(float NewValue)
{
	if (PB_Fear)
	{
		PB_Fear->SetPercent(NewValue / UChukGaugeComponent::MaxGaugeValue);
	}
}

void UChukHUDWidget::HandleSanityChanged(float NewValue)
{
	if (PB_Mental)
	{
		PB_Mental->SetPercent(NewValue / UChukGaugeComponent::MaxGaugeValue);
	}
}

void UChukHUDWidget::HandleRunStaminaChanged(float Percent)
{
	if (PB_Run)
	{
		PB_Run->SetPercent(Percent);
	}
}

void UChukHUDWidget::HandleHideCountChanged(int32 Remaining)
{
	if (ui_hidecount)
	{
		ui_hidecount->SetText(FText::AsNumber(Remaining));
	}
}
