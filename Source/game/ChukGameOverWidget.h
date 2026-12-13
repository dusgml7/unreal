#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ChukGameOverWidget.generated.h"

class UButton;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FChukRestartRequested);

UCLASS()
class GAME_API UChukGameOverWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, Category = "Chuk|UI", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> txt_title;

	UPROPERTY(BlueprintReadOnly, Category = "Chuk|UI", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> txt_message;

	UPROPERTY(BlueprintReadOnly, Category = "Chuk|UI", meta = (BindWidgetOptional))
	TObjectPtr<UButton> btn_restart;

	UPROPERTY(BlueprintReadOnly, Category = "Chuk|UI", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> txt_button;

	UPROPERTY(BlueprintAssignable, Category = "Chuk|UI")
	FChukRestartRequested OnRestartRequested;

	UFUNCTION(BlueprintCallable, Category = "Chuk|UI")
	void SetContent(const FText& Title, const FText& Message, const FText& ButtonText);

	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|UI")
	void OnContentSet(const FText& Title, const FText& Message);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;

private:
	FText PendingTitle;
	FText PendingMessage;
	FText PendingButton;

	void BuildDefaultLayout();
	void ApplyContent();

	UFUNCTION()
	void HandleRestartClicked();
};
