// 축영(逐影) - 일기(두루마리) 읽기 화면

#include "ChukDiaryWidget.h"

#include "ChukPlayerController.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"

void UChukDiaryWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true); // 키 입력(닫기 키)을 받기 위해
	if (CloseButton)
	{
		CloseButton->OnClicked.AddUniqueDynamic(this, &UChukDiaryWidget::HandleCloseClicked);
	}
}

void UChukDiaryWidget::ShowDiary(FName ItemId, const FChukDiaryData& Data)
{
	CurrentDiaryId = ItemId;

	if (TitleText)
	{
		TitleText->SetText(Data.Title);
	}
	if (WriterText)
	{
		WriterText->SetText(Data.Writer);
	}
	if (BodyText)
	{
		BodyText->SetText(Data.Body);
	}
	if (PaperImage && Data.PaperImage)
	{
		PaperImage->SetBrushFromTexture(Data.PaperImage);
	}

	OnDiaryOpened(ItemId, Data);
}

void UChukDiaryWidget::RequestClose()
{
	if (AChukPlayerController* PC = Cast<AChukPlayerController>(GetOwningPlayer()))
	{
		PC->CloseDiary();
	}
	else
	{
		// Chuk 컨트롤러가 아니면 위젯만 숨김
		SetVisibility(ESlateVisibility::Collapsed);
		NotifyClosed();
	}
}

void UChukDiaryWidget::NotifyClosed()
{
	OnDiaryClosed();
	CurrentDiaryId = NAME_None;
}

FReply UChukDiaryWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	// 키를 누르고 있어서 생기는 반복 입력은 무시 (E 로 열자마자 닫히지 않게)
	if (!InKeyEvent.IsRepeat() && CloseKeys.Contains(InKeyEvent.GetKey()))
	{
		RequestClose();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UChukDiaryWidget::HandleCloseClicked()
{
	RequestClose();
}
