#include "ChukDiaryWidget.h"

#include "ChukPlayerController.h"
#include "ChukCutscenePlayer.h"
#include "Engine/Font.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"

void UChukDiaryWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	if (CloseButton) CloseButton->OnClicked.AddUniqueDynamic(this, &UChukDiaryWidget::HandleCloseClicked);
}

void UChukDiaryWidget::ApplyDiaryFont()
{
	UFont* Font = DiaryFont ? DiaryFont.Get() : AChukCutscenePlayer::FindGameFont(this);
	if (!Font) return;
	for (UTextBlock* Text : { TitleText.Get(), WriterText.Get(), BodyText.Get() })
	{
		if (!Text) continue;
		FSlateFontInfo Info = Text->GetFont();
		Info.FontObject = Font;
		Info.TypefaceFontName = NAME_None;
		Text->SetFont(Info);
	}
}

void UChukDiaryWidget::ShowDiary(FName ItemId, const FChukDiaryData& Data)
{
	CurrentDiaryId = ItemId;
	ApplyDiaryFont();

	if (TitleText) TitleText->SetText(Data.Title);
	if (WriterText) WriterText->SetText(Data.Writer);
	if (BodyText) BodyText->SetText(Data.Body);
	if (PaperImage && Data.PaperImage) PaperImage->SetBrushFromTexture(Data.PaperImage);

	OnDiaryOpened(ItemId, Data);
}

void UChukDiaryWidget::RequestClose()
{
	if (AChukPlayerController* PC = Cast<AChukPlayerController>(GetOwningPlayer())) PC->CloseDiary();
	else
	{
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
