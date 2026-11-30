// 축영(逐影) - 일기(두루마리) 읽기 화면

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ChukItemTypes.h"
#include "InputCoreTypes.h"
#include "ChukDiaryWidget.generated.h"

class UButton;
class UImage;
class UTextBlock;

/**
 * 일기(두루마리) 내용을 보여 주는 위젯의 C++ 부모.
 * 여는 것·닫는 것(게임 일시정지, 마우스 커서, 입력 전환)은 AChukPlayerController 가 처리한다.
 *
 * ■ 블루프린트에서 쓰는 방법
 *   1. Content Browser 우클릭 → User Interface → Widget Blueprint → 부모 클래스 "ChukDiaryWidget" → 이름 WBP_Diary
 *   2. 디자이너에서 아래 이름으로 위젯을 만들면 자동으로 연결된다 (없는 것은 생략 가능)
 *        TitleText (Text)   : 제목
 *        WriterText (Text)  : 쓴 사람
 *        BodyText (Text)    : 본문 (Auto Wrap Text 켜기, 한글 폰트 지정)
 *        PaperImage (Image) : 두루마리 배경 — 일기마다 그림을 바꾸고 싶을 때만
 *        CloseButton (Button): 닫기 버튼
 *   3. BP_ChukPlayerController 의 Class Defaults → Chuk|Diary 에 Diary Widget Class = WBP_Diary, Diary Data Table = DT_ChukDiary
 *   4. 닫기 키: Close Keys (기본 E, Esc, Tab). 추가 연출은 Event On Diary Opened / On Diary Closed 에서.
 */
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

	/** 이 키를 누르면 닫힘 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Diary")
	TArray<FKey> CloseKeys = { EKeys::E, EKeys::Escape, EKeys::Tab };

	/** 내용을 채운다 (화면에 띄우는 건 컨트롤러가 함) */
	UFUNCTION(BlueprintCallable, Category = "Chuk|Diary")
	void ShowDiary(FName ItemId, const FChukDiaryData& Data);

	/** 닫기 요청 (블루프린트 버튼 등에서 호출). 컨트롤러가 일시정지·입력을 되돌린다 */
	UFUNCTION(BlueprintCallable, Category = "Chuk|Diary")
	void RequestClose();

	/** 지금 보고 있는 일기 ID */
	UFUNCTION(BlueprintPure, Category = "Chuk|Diary")
	FName GetCurrentDiaryId() const { return CurrentDiaryId; }

	/** 일기가 열렸을 때 (소리·애니메이션 연결용) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|Diary")
	void OnDiaryOpened(FName ItemId, const FChukDiaryData& Data);

	/** 일기가 닫혔을 때 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|Diary")
	void OnDiaryClosed();

	/** 컨트롤러가 닫을 때 부름 */
	void NotifyClosed();

protected:
	virtual void NativeOnInitialized() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	FName CurrentDiaryId;

	UFUNCTION()
	void HandleCloseClicked();
};
