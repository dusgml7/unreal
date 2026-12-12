// 축영(逐影) - 메인 HUD 위젯 (부모 클래스)

#include "ChukHUDWidget.h"

#include "ChukGaugeComponent.h"
#include "ChukGaugeWidget.h"
#include "ChukHideComponent.h"
#include "ChukHideSpot.h"
#include "ChukItemPickup.h"
#include "ChukInteractComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "ChukInventoryComponent.h"
#include "ChukItemWidgets.h"
#include "ChukRelicPanelWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/PanelWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Pawn.h"

void UChukHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// 숨기 횟수 글자(ui_hidecount)를 디자인하지 않았으면 화면 오른쪽 위에 자동으로 만든다
	if (!ui_hidecount && bAutoCreateHideCount)
	{
		if (UCanvasPanel* Canvas = Cast<UCanvasPanel>(GetRootWidget()))
		{
			ui_hidecount = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ui_hidecount"));
			FSlateFontInfo Font = ui_hidecount->GetFont();
			Font.Size = 22;
			ui_hidecount->SetFont(Font);
			ui_hidecount->SetJustification(ETextJustify::Right);
			if (UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(ui_hidecount))
			{
				CanvasSlot->SetAnchors(FAnchors(1.f, 0.f));
				CanvasSlot->SetAlignment(FVector2D(1.f, 0.f));
				CanvasSlot->SetPosition(FVector2D(-40.f, 30.f));
				CanvasSlot->SetAutoSize(true);
			}
		}
	}

	// 숨기 안내 글자(ui_hidestatus)를 디자인하지 않았으면 화면 아래 가운데(아이템 칸 위)에 자동으로 만든다
	if (!ui_hidestatus && bAutoCreateHideStatus)
	{
		if (UCanvasPanel* Canvas = Cast<UCanvasPanel>(GetRootWidget()))
		{
			ui_hidestatus = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ui_hidestatus"));
			FSlateFontInfo Font = ui_hidestatus->GetFont();
			Font.Size = 24;
			ui_hidestatus->SetFont(Font);
			ui_hidestatus->SetJustification(ETextJustify::Center);
			ui_hidestatus->SetShadowOffset(FVector2D(1.f, 1.f));
			ui_hidestatus->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.8f));
			if (UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(ui_hidestatus))
			{
				CanvasSlot->SetAnchors(FAnchors(0.5f, 1.f));
				CanvasSlot->SetAlignment(FVector2D(0.5f, 1.f));
				CanvasSlot->SetPosition(FVector2D(0.f, -170.f));
				CanvasSlot->SetAutoSize(true);
			}
		}
	}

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

	// 아이템 칸 / 유품 칸 만들기 (배경 그림 위 빈 상자에 아이콘+숫자 칸을 채움)
	BuildSlots(item_slots, ItemSlotCount, ItemSlotPadding, ItemSlotViews);
	BuildSlots(relic_slots, RelicSlotCount, RelicSlotPadding, RelicSlotViews);
	if (UWorld* World = GetWorld())
	{
		if (UChukRelicSubsystem* Relics = World->GetSubsystem<UChukRelicSubsystem>())
		{
			Relics->OnRelicStateChanged.AddUniqueDynamic(this, &UChukHUDWidget::HandleRelicStateChanged);
		}
	}
	RefreshRelicSlots();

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
	UChukInventoryComponent* Inventory = Pawn ? Pawn->FindComponentByClass<UChukInventoryComponent>() : nullptr;
	if (ui_itembar)
	{
		ui_itembar->BindToInventory(Inventory);
	}

	// 아이템 칸 (item_slots)
	if (UChukInventoryComponent* Old = BoundInventory.Get())
	{
		Old->OnItemAdded.RemoveDynamic(this, &UChukHUDWidget::HandleItemChanged);
		Old->OnHeldItemChanged.RemoveDynamic(this, &UChukHUDWidget::HandleItemChanged);
		Old->OnItemUsesChanged.RemoveDynamic(this, &UChukHUDWidget::HandleItemUsesChanged);
	}
	BoundInventory = Inventory;
	if (Inventory)
	{
		Inventory->OnItemAdded.AddDynamic(this, &UChukHUDWidget::HandleItemChanged);
		Inventory->OnHeldItemChanged.AddDynamic(this, &UChukHUDWidget::HandleItemChanged);
		Inventory->OnItemUsesChanged.AddDynamic(this, &UChukHUDWidget::HandleItemUsesChanged);
	}
	RefreshItemSlots();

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
		const UChukHideComponent* Hide = BoundHide.Get();
		ui_hidecount->SetText(FText::Format(HideCountFormat, FText::AsNumber(Remaining), FText::AsNumber(Hide ? Hide->MaxHideCount : 0)));
	}
}

void UChukHUDWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		if (UChukRelicSubsystem* Relics = World->GetSubsystem<UChukRelicSubsystem>())
		{
			Relics->OnRelicStateChanged.RemoveDynamic(this, &UChukHUDWidget::HandleRelicStateChanged);
		}
	}
	Super::NativeDestruct();
}

// ===================== 아이템 칸 / 유품 칸 =====================

void UChukHUDWidget::BuildSlots(UPanelWidget* Panel, int32 Count, const FMargin& CellPadding, TArray<FSlotView>& OutViews)
{
	OutViews.Reset();
	if (!Panel || !WidgetTree)
	{
		return;
	}

	// Designer 에서 상자 안에 칸을 직접 놓았으면 그걸 그대로 쓴다 (칸마다 위치·크기를 따로 조절 가능).
	// 칸 하나 = 아무 위젯(Overlay, Size Box 등) 안에 Image 1개 + (선택) Text 1개. 순서 = Hierarchy 위에서부터
	if (Panel->GetChildrenCount() > 0)
	{
		for (int32 Index = 0; Index < Panel->GetChildrenCount(); ++Index)
		{
			FSlotView View{ nullptr, nullptr };
			UWidget* Child = Panel->GetChildAt(Index);
			auto Visit = [&View](UWidget* Widget)
			{
				if (!View.Icon)
				{
					if (UImage* AsImage = Cast<UImage>(Widget)) { View.Icon = AsImage; }
				}
				if (!View.Count)
				{
					if (UTextBlock* AsText = Cast<UTextBlock>(Widget)) { View.Count = AsText; }
				}
			};
			Visit(Child);
			if (UPanelWidget* ChildPanel = Cast<UPanelWidget>(Child))
			{
				UWidgetTree::ForWidgetAndChildren(ChildPanel, Visit);
			}
			if (UCanvasPanelSlot* CellSlot = Cast<UCanvasPanelSlot>(Child->Slot))
			{
				View.CellSize = CellSlot->GetSize();
			}
			if (View.Icon || View.Count)
			{
				OutViews.Add(View);
				SetSlotView(View, nullptr, FText::GetEmpty(), 1.f);
			}
		}
		return;
	}

	// 상자가 비어 있으면 칸을 자동으로 만든다

	for (int32 Index = 0; Index < Count; ++Index)
	{
		// 칸 하나 = Overlay( 아이콘 Image + 오른쪽 아래 숫자 Text )
		UOverlay* Cell = WidgetTree->ConstructWidget<UOverlay>();
		UImage* Icon = WidgetTree->ConstructWidget<UImage>();
		UTextBlock* CountText = WidgetTree->ConstructWidget<UTextBlock>();

		if (UOverlaySlot* IconSlot = Cell->AddChildToOverlay(Icon))
		{
			IconSlot->SetHorizontalAlignment(HAlign_Fill);
			IconSlot->SetVerticalAlignment(VAlign_Fill);
		}
		if (UOverlaySlot* TextSlot = Cell->AddChildToOverlay(CountText))
		{
			TextSlot->SetHorizontalAlignment(HAlign_Right);
			TextSlot->SetVerticalAlignment(VAlign_Bottom);
		}
		FSlateFontInfo Font = CountText->GetFont();
		Font.Size = SlotCountFontSize;
		CountText->SetFont(Font);
		CountText->SetColorAndOpacity(FSlateColor(SlotCountColor));
		CountText->SetShadowOffset(FVector2D(1.f, 1.f));
		CountText->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.8f));

		// 상자 안에서 칸들이 같은 너비/높이로 나눠 갖도록
		UPanelSlot* PanelSlot = Panel->AddChild(Cell);
		if (UHorizontalBoxSlot* HSlot = Cast<UHorizontalBoxSlot>(PanelSlot))
		{
			HSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			HSlot->SetPadding(CellPadding);
		}
		else if (UVerticalBoxSlot* VSlot = Cast<UVerticalBoxSlot>(PanelSlot))
		{
			VSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			VSlot->SetPadding(CellPadding);
		}

		CreatedSlotWidgets.Add(Cell);
		OutViews.Add({ Icon, CountText });
		SetSlotView(OutViews.Last(), nullptr, FText::GetEmpty(), 1.f);
	}
}

void UChukHUDWidget::SetSlotView(const FSlotView& View, UTexture2D* Icon, const FText& CountText, float Opacity)
{
	if (View.Icon)
	{
		if (Icon)
		{
			View.Icon->SetBrushFromTexture(Icon);
			// 칸 크기에 맞춰 그림 비율을 유지한 채 가운데에 놓는다 (세로로 긴 비녀·댕기도 찌그러지지 않게)
			const FVector2D TexSize(Icon->GetSizeX(), Icon->GetSizeY());
			if (View.CellSize.X > 0.f && View.CellSize.Y > 0.f && TexSize.X > 0.f && TexSize.Y > 0.f)
			{
				const float Scale = FMath::Min(View.CellSize.X / TexSize.X, View.CellSize.Y / TexSize.Y) * SlotIconFill;
				View.Icon->SetDesiredSizeOverride(TexSize * Scale);
				if (UOverlaySlot* IconSlot = Cast<UOverlaySlot>(View.Icon->Slot))
				{
					IconSlot->SetHorizontalAlignment(HAlign_Center);
					IconSlot->SetVerticalAlignment(VAlign_Center);
					IconSlot->SetPadding(FMargin(0.f));
				}
			}
			View.Icon->SetRenderOpacity(Opacity);
			View.Icon->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			View.Icon->SetVisibility(ESlateVisibility::Hidden);
		}
	}
	if (View.Count)
	{
		View.Count->SetText(CountText);
		View.Count->SetVisibility(CountText.IsEmpty() ? ESlateVisibility::Hidden : ESlateVisibility::HitTestInvisible);
	}
}

void UChukHUDWidget::RefreshItemSlots()
{
	UChukInventoryComponent* Inventory = BoundInventory.Get();

	// 인벤토리 순서 = Starting Items 순서(숫자 키 1~4) → 주운 순서. 즉시 적용 아이템(쥐 사체·제웅)은 칸 없음
	int32 ViewIndex = 0;
	if (Inventory)
	{
		// 일기(두루마리)는 여러 권이어도 한 칸에 모으고 몇 권 가졌는지 숫자로 보여 준다
		int32 DiaryCount = 0;
		for (const FChukInventorySlot& Owned : Inventory->GetSlots())
		{
			FChukItemData Data;
			DiaryCount += (Inventory->GetItemData(Owned.ItemId, Data) && Data.Effect == EChukItemEffect::Diary) ? 1 : 0;
		}
		bool bDiaryShown = false;

		for (const FChukInventorySlot& Owned : Inventory->GetSlots())
		{
			if (ViewIndex >= ItemSlotViews.Num())
			{
				break;
			}
			FChukItemData Data;
			if (!Inventory->GetItemData(Owned.ItemId, Data) || Data.bApplyOnPickup)
			{
				continue;
			}
			if (Data.Effect == EChukItemEffect::Diary)
			{
				if (!bDiaryShown)
				{
					bDiaryShown = true;
					SetSlotView(ItemSlotViews[ViewIndex++], Data.Icon, FText::AsNumber(DiaryCount), NotHeldItemOpacity);
				}
				continue;
			}

			// 숫자: 횟수 제한 있는 아이템만 (남은 횟수 또는 개수). 등불처럼 무제한은 표시 안 함
			const FText CountText = Data.MaxUses > 0 ? FText::AsNumber(Inventory->GetRemainingUses(Owned.ItemId)) : FText::GetEmpty();
			const float Opacity = !Inventory->IsItemUsable(Owned.ItemId) ? EmptyItemOpacity
				: (Inventory->GetHeldItem() == Owned.ItemId ? 1.f : NotHeldItemOpacity);
			SetSlotView(ItemSlotViews[ViewIndex++], Data.Icon, CountText, Opacity);
		}
	}
	for (; ViewIndex < ItemSlotViews.Num(); ++ViewIndex)
	{
		SetSlotView(ItemSlotViews[ViewIndex], nullptr, FText::GetEmpty(), 1.f);
	}
}

void UChukHUDWidget::RefreshRelicSlots()
{
	const UWorld* World = GetWorld();
	const UChukRelicSubsystem* Relics = World ? World->GetSubsystem<UChukRelicSubsystem>() : nullptr;

	// 4칸 고정 (위에서부터 꽃신 / 노리개 / 댕기 / 비녀). 못 찾은 유품은 흐리게
	for (int32 i = 0; i < RelicSlotViews.Num(); ++i)
	{
		if (i >= UChukRelicSubsystem::RelicCount)
		{
			SetSlotView(RelicSlotViews[i], nullptr, FText::GetEmpty(), 1.f);
			continue;
		}
		const EChukRelicType Relic = static_cast<EChukRelicType>(i);
		const TObjectPtr<UTexture2D>* Icon = RelicIcons.Find(Relic);
		const EChukRelicState State = Relics ? Relics->GetRelicState(Relic) : EChukRelicState::NotFound;
		const float Opacity = State == EChukRelicState::NotFound ? UnfoundRelicOpacity
			: (State == EChukRelicState::Burned ? BurnedRelicOpacity : 1.f);
		SetSlotView(RelicSlotViews[i], Icon ? Icon->Get() : nullptr, FText::GetEmpty(), Opacity);
	}
}

void UChukHUDWidget::HandleItemChanged(FName ItemId)
{
	RefreshItemSlots();
}

void UChukHUDWidget::HandleItemUsesChanged(FName ItemId, int32 Remaining)
{
	RefreshItemSlots();
}

void UChukHUDWidget::HandleRelicStateChanged(EChukRelicType Relic, EChukRelicState NewState)
{
	RefreshRelicSlots();
}

void UChukHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	UpdateHideStatus();
}

void UChukHUDWidget::UpdateHideStatus()
{
	if (!ui_hidestatus)
	{
		return;
	}
	FText Text = FText::GetEmpty();
	const APawn* Pawn = GetOwningPlayerPawn();
	const UChukHideComponent* Hide = Pawn ? Pawn->FindComponentByClass<UChukHideComponent>() : nullptr;
	if (Hide && Hide->IsHiding())
	{
		const AChukHideSpot* Spot = Hide->GetCurrentHideSpot();
		Text = FText::Format(HidingFormat, Spot ? UEnum::GetDisplayValueAsText(Spot->HideSpotType) : FText::GetEmpty());
	}
	else if (const UChukInteractComponent* Interact = Pawn ? Pawn->FindComponentByClass<UChukInteractComponent>() : nullptr)
	{
		AActor* Target = Interact->GetInteractTarget();
		if (const AChukHideSpot* Spot = Cast<AChukHideSpot>(Target))
		{
			Text = (Hide && Hide->GetRemainingHides() <= 0 && Hide->bBlockWhenNoHidesLeft)
				? NoHidesLeftText
				: FText::Format(HidePromptFormat, UEnum::GetDisplayValueAsText(Spot->HideSpotType));
		}
		else if (const AChukItemPickup* Pickup = Cast<AChukItemPickup>(Target))
		{
			FChukItemData Data;
			const UChukInventoryComponent* Inventory = BoundInventory.Get();
			const FText Name = (Inventory && Inventory->GetItemData(Pickup->ItemId, Data) && !Data.DisplayName.IsEmpty())
				? Data.DisplayName : FText::FromName(Pickup->ItemId);
			Text = FText::Format(PickupPromptFormat, Name);
		}
		else if (Target)
		{
			Text = InteractPromptText;
		}
	}
	ui_hidestatus->SetText(Text);
	ui_hidestatus->SetVisibility(Text.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
}
