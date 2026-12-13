#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ChukItemTypes.h"
#include "InputCoreTypes.h"
#include "ChukDiaryWidget.generated.h"

class UButton;
class UImage;
class UTextBlock;

UCLASS(Abstract)
class GAME_API UChukDiaryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, Category = "Chuk|Diary", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(BlueprintReadOnly, Category = "Chuk|Diary", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> WriterText;

	UPROPERTY(BlueprintReadOnly, Category = "Chuk|Diary", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> BodyText;

	UPROPERTY(BlueprintReadOnly, Category = "Chuk|Diary", meta = (BindWidgetOptional))
	TObjectPtr<UImage> PaperImage;

	UPROPERTY(BlueprintReadOnly, Category = "Chuk|Diary", meta = (BindWidgetOptional))
	TObjectPtr<UButton> CloseButton;

	// 일기 글씨체 (폰트 에셋). 비우면 컷신 대사 글씨체(덕온공주체)를 같이 씀. 글씨 크기는 위젯에 정한 크기 그대로
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Diary")
	TObjectPtr<class UFont> DiaryFont;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Diary")
	TArray<FKey> CloseKeys = { EKeys::E, EKeys::Escape, EKeys::Tab };

	UFUNCTION(BlueprintCallable, Category = "Chuk|Diary")
	void ShowDiary(FName ItemId, const FChukDiaryData& Data);

	UFUNCTION(BlueprintCallable, Category = "Chuk|Diary")
	void RequestClose();

	UFUNCTION(BlueprintPure, Category = "Chuk|Diary")
	FName GetCurrentDiaryId() const { return CurrentDiaryId; }

	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|Diary")
	void OnDiaryOpened(FName ItemId, const FChukDiaryData& Data);

	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|Diary")
	void OnDiaryClosed();

	void NotifyClosed();

protected:
	virtual void NativeOnInitialized() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	FName CurrentDiaryId;
	void ApplyDiaryFont();

	UFUNCTION()
	void HandleCloseClicked();
};
