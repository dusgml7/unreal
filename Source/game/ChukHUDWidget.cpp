#include "ChukHUDWidget.h"

#include "ChukCutscenePlayer.h"
#include "ChukGaugeComponent.h"
#include "ChukHideComponent.h"
#include "ChukHideSpot.h"
#include "ChukItemPickup.h"
#include "ChukInteractComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "ChukInventoryComponent.h"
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
			if (Bar) Bar->SetFillColorAndOpacity(GaugeFillColor);
		}
	}

	if (PB_Fear) PB_Fear->SetPercent(0.f);
	if (PB_Mental) PB_Mental->SetPercent(1.f);
	if (PB_Run) PB_Run->SetPercent(1.f);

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

	if (!BoundGauge.IsValid())
	{
		if (APawn* Pawn = GetOwningPlayerPawn()) BindToPawn(Pawn);
	}

	// 화면의 모든 글씨(상호작용 안내, 숨기 횟수, 게이지 이름, 아이템 개수 등)를 덕온공주체로
	if (bUseGameFont) AChukCutscenePlayer::ApplyGameFontToWidget(this);
}

void UChukHUDWidget::BindToPawn(APawn* Pawn)
{
	UChukGaugeComponent* Gauge = Pawn ? Pawn->FindComponentByClass<UChukGaugeComponent>() : nullptr;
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

	if (UChukHideComponent* Old = BoundHide.Get()) Old->OnHideCountChanged.RemoveDynamic(this, &UChukHUDWidget::HandleHideCountChanged);
	UChukHideComponent* Hide = Pawn ? Pawn->FindComponentByClass<UChukHideComponent>() : nullptr;
	BoundHide = Hide;
	if (Hide)
	{
		Hide->OnHideCountChanged.AddDynamic(this, &UChukHUDWidget::HandleHideCountChanged);
		HandleHideCountChanged(Hide->GetRemainingHides());
	}

	OnBoundToPawn(Pawn);
}

void UChukHUDWidget::HandleFearChanged(float NewValue)
{
	if (PB_Fear) PB_Fear->SetPercent(NewValue / UChukGaugeComponent::MaxGaugeValue);
}

void UChukHUDWidget::HandleSanityChanged(float NewValue)
{
	if (PB_Mental) PB_Mental->SetPercent(NewValue / UChukGaugeComponent::MaxGaugeValue);
}

void UChukHUDWidget::HandleRunStaminaChanged(float Percent)
{
	if (PB_Run) PB_Run->SetPercent(Percent);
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

void UChukHUDWidget::BuildSlots(UPanelWidget* Panel, int32 Count, const FMargin& CellPadding, TArray<FSlotView>& OutViews)
{
	OutViews.Reset();
	if (!Panel || !WidgetTree) return;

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
			if (UPanelWidget* ChildPanel = Cast<UPanelWidget>(Child)) UWidgetTree::ForWidgetAndChildren(ChildPanel, Visit);
			if (UCanvasPanelSlot* CellSlot = Cast<UCanvasPanelSlot>(Child->Slot)) View.CellSize = CellSlot->GetSize();
			if (View.Icon || View.Count)
			{
				OutViews.Add(View);
				SetSlotView(View, nullptr, FText::GetEmpty(), 1.f);
			}
		}
		return;
	}

	for (int32 Index = 0; Index < Count; ++Index)
	{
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
		else View.Icon->SetVisibility(ESlateVisibility::Hidden);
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

	int32 ViewIndex = 0;
	if (Inventory)
	{
		int32 DiaryCount = 0;
		for (const FChukInventorySlot& Owned : Inventory->GetSlots())
		{
			FChukItemData Data;
			DiaryCount += (Inventory->GetItemData(Owned.ItemId, Data) && Data.Effect == EChukItemEffect::Diary) ? 1 : 0;
		}
		bool bDiaryShown = false;

		for (const FChukInventorySlot& Owned : Inventory->GetSlots())
		{
			if (ViewIndex >= ItemSlotViews.Num()) break;
			FChukItemData Data;
			if (!Inventory->GetItemData(Owned.ItemId, Data) || Data.bApplyOnPickup) continue;
			if (Data.Effect == EChukItemEffect::Diary)
			{
				if (!bDiaryShown)
				{
					bDiaryShown = true;
					SetSlotView(ItemSlotViews[ViewIndex++], Data.Icon, FText::AsNumber(DiaryCount), NotHeldItemOpacity);
				}
				continue;
			}

			const FText CountText = Data.MaxUses > 0 ? FText::AsNumber(Inventory->GetRemainingUses(Owned.ItemId)) : FText::GetEmpty();
			const float Opacity = !Inventory->IsItemUsable(Owned.ItemId) ? EmptyItemOpacity
				: (Inventory->GetHeldItem() == Owned.ItemId ? 1.f : NotHeldItemOpacity);
			SetSlotView(ItemSlotViews[ViewIndex++], Data.Icon, CountText, Opacity);
		}
	}
	for (; ViewIndex < ItemSlotViews.Num(); ++ViewIndex) SetSlotView(ItemSlotViews[ViewIndex], nullptr, FText::GetEmpty(), 1.f);
}

void UChukHUDWidget::RefreshRelicSlots()
{
	const UWorld* World = GetWorld();
	const UChukRelicSubsystem* Relics = World ? World->GetSubsystem<UChukRelicSubsystem>() : nullptr;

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
	if (!ui_hidestatus) return;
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
			// 아이템 이름이 없는 줍기 물건은 안내하지 않음
			if (Pickup->ItemId.IsNone()) Target = nullptr;
			else
			{
			FChukItemData Data;
			const UChukInventoryComponent* Inventory = BoundInventory.Get();
			const FText Name = (Inventory && Inventory->GetItemData(Pickup->ItemId, Data) && !Data.DisplayName.IsEmpty())
				? Data.DisplayName : FText::FromName(Pickup->ItemId);
			Text = FText::Format(PickupPromptFormat, Name);
			}
		}
		else if (Target) Text = InteractPromptText;
	}
	ui_hidestatus->SetText(Text);
	ui_hidestatus->SetVisibility(Text.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
}
