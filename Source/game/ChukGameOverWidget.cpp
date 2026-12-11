// 축영(逐影) - 게임 오버 / 엔딩 화면

#include "ChukGameOverWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

namespace
{
	UTextBlock* MakeText(UWidgetTree* Tree, FName Name, int32 Size)
	{
		UTextBlock* Text = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
		FSlateFontInfo Font = Text->GetFont();
		Font.Size = Size;
		Text->SetFont(Font);
		Text->SetJustification(ETextJustify::Center);
		Text->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		return Text;
	}
}

TSharedRef<SWidget> UChukGameOverWidget::RebuildWidget()
{
	// 위젯 BP 로 디자인하지 않았으면 기본 화면을 만든다
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}
	return Super::RebuildWidget();
}

void UChukGameOverWidget::BuildDefaultLayout()
{
	UBorder* Background = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Background"));
	Background->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.8f));
	Background->SetHorizontalAlignment(HAlign_Center);
	Background->SetVerticalAlignment(VAlign_Center);
	WidgetTree->RootWidget = Background;

	UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Box"));
	Background->SetContent(Box);

	txt_title = MakeText(WidgetTree, TEXT("txt_title"), 56);
	txt_message = MakeText(WidgetTree, TEXT("txt_message"), 22);
	btn_restart = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("btn_restart"));
	txt_button = MakeText(WidgetTree, TEXT("txt_button"), 22);
	txt_button->SetColorAndOpacity(FSlateColor(FLinearColor::Black));
	btn_restart->AddChild(txt_button);

	auto AddRow = [Box](UWidget* Widget, float Bottom)
	{
		UVerticalBoxSlot* Slot = Box->AddChildToVerticalBox(Widget);
		Slot->SetHorizontalAlignment(HAlign_Center);
		Slot->SetPadding(FMargin(0.f, 0.f, 0.f, Bottom));
	};
	AddRow(txt_title, 16.f);
	AddRow(txt_message, 40.f);
	AddRow(btn_restart, 0.f);
}

void UChukGameOverWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (btn_restart)
	{
		btn_restart->OnClicked.AddUniqueDynamic(this, &UChukGameOverWidget::HandleRestartClicked);
	}
	ApplyContent();
}

void UChukGameOverWidget::SetContent(const FText& Title, const FText& Message, const FText& ButtonText)
{
	PendingTitle = Title;
	PendingMessage = Message;
	PendingButton = ButtonText;
	ApplyContent();
	OnContentSet(Title, Message);
}

void UChukGameOverWidget::ApplyContent()
{
	if (txt_title)
	{
		txt_title->SetText(PendingTitle);
	}
	if (txt_message)
	{
		txt_message->SetText(PendingMessage);
	}
	if (txt_button)
	{
		txt_button->SetText(PendingButton);
	}
}

void UChukGameOverWidget::HandleRestartClicked()
{
	OnRestartRequested.Broadcast();
}
