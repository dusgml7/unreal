// 축영(逐影) - 게임 오버 / 엔딩 화면

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ChukGameOverWidget.generated.h"

class UButton;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FChukRestartRequested);

/**
 * 게임 오버 / 엔딩 화면 (Chuk Game Director 가 자동으로 띄움)
 *
 * - 위젯 BP 없이 이 클래스만 써도 기본 화면(제목·설명·버튼)이 만들어진다.
 * - 디자인을 바꾸려면: 위젯 블루프린트를 만들고 부모를 ChukGameOverWidget 으로 바꾼 뒤
 *   아래 이름으로 위젯을 놓는다 (모두 선택). 그 BP 를 Director 의 Game Over Widget Class 에 지정.
 *     txt_title (Text) / txt_message (Text) / btn_restart (Button) / txt_button (Text, 버튼 안)
 */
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

	/** 버튼을 눌렀을 때 */
	UPROPERTY(BlueprintAssignable, Category = "Chuk|UI")
	FChukRestartRequested OnRestartRequested;

	UFUNCTION(BlueprintCallable, Category = "Chuk|UI")
	void SetContent(const FText& Title, const FText& Message, const FText& ButtonText);

	/** 화면이 뜰 때 (연출 연결용) */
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
