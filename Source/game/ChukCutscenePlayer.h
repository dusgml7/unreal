#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Blueprint/UserWidget.h"
#include "ChukCutscenePlayer.generated.h"

class ULevelSequence;
class ULevelSequencePlayer;
class ALevelSequenceActor;
class USoundBase;
class UTextBlock;
class UFont;

USTRUCT(BlueprintType)
struct FChukCutsceneLine
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene", meta = (ClampMin = "0"))
	float StartTime = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene", meta = (ClampMin = "0.1"))
	float Duration = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene")
	FText Speaker;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene", meta = (MultiLine = true))
	FText Text;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene")
	TObjectPtr<USoundBase> Voice;

	// 좌클릭 넘김 모드: 이 대사가 나오는 동안 시퀀스를 이 시간(초)까지 재생하고 그 화면에서 멈춤. -1 = 앞 대사 화면 그대로
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene")
	float SequenceHoldTime = -1.f;
};

// 위젯 블루프린트를 지정하지 않으면 C++이 화면 아래 대사 상자를 직접 만들어 씀
UCLASS(Blueprintable)
class GAME_API UChukCutsceneWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, Category = "Chuk|UI", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ui_speaker;

	UPROPERTY(BlueprintReadOnly, Category = "Chuk|UI", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ui_subtitle;

	UPROPERTY(BlueprintReadOnly, Category = "Chuk|UI", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ui_skiphint;

	void SetLine(const FText& Speaker, const FText& Text);
	void SetSkipHint(const FText& Hint);
	void ApplyFont(const FSlateFontInfo& Speaker, const FSlateFontInfo& Text, const FSlateFontInfo& Hint);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
public:

	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|UI")
	void OnLineChanged(const FText& Speaker, const FText& Text);
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FChukCutsceneEvent);

UCLASS(Blueprintable)
class GAME_API AChukCutscenePlayer : public AActor
{
	GENERATED_BODY()

public:
	AChukCutscenePlayer();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene")
	TObjectPtr<ULevelSequence> Sequence;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene")
	bool bPlayOnBeginPlay = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene")
	bool bPlayOnGameCleared = false;

	// 켜면 유품을 다 못 태우고 아침이 왔을 때(시간 초과) 이 컷신을 재생 (처형 엔딩)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene")
	bool bPlayOnMorning = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene", meta = (ClampMin = "0"))
	float StartDelay = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene")
	bool bSkipOnRestart = true;

	// TODO(기획 확인): 컷신 건너뛰기 허용 여부와 키
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene")
	bool bSkippable = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene", meta = (EditCondition = "bSkippable"))
	FKey SkipKey = EKeys::SpaceBar;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene", meta = (EditCondition = "bSkippable"))
	FText SkipHintText = NSLOCTEXT("Chuk", "CutsceneSkip", "Space : 건너뛰기");

	// 켜면 대사를 한 줄씩 보여 주고 AdvanceKey(좌클릭)로 넘김. 끄면 대사마다 StartTime·Duration 으로 자동 표시
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene|Subtitle")
	bool bClickToAdvance = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene|Subtitle", meta = (EditCondition = "bClickToAdvance"))
	FKey AdvanceKey = EKeys::LeftMouseButton;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene|Subtitle", meta = (EditCondition = "bClickToAdvance"))
	FText AdvanceHintText = NSLOCTEXT("Chuk", "CutsceneAdvance", "좌클릭 : 다음");

	// 마지막 대사를 넘긴 뒤 나는 소리 (예: 멀리서 들리는 여인의 웃음소리). 시퀀스 남은 부분은 이어서 재생됨
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene|Subtitle")
	TObjectPtr<USoundBase> AfterLinesSound;

	// 대사 글씨체. 폰트(Font) 또는 폰트 페이스(Font Face) 에셋을 넣으면 됨. 비우면 기본 글씨체
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene|Subtitle")
	TObjectPtr<UObject> SubtitleFont;

	// TODO(기획 확인): 글씨 크기 (이름 / 대사 / 안내)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene|Subtitle", meta = (ClampMin = "8"))
	int32 SpeakerFontSize = 30;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene|Subtitle", meta = (ClampMin = "8"))
	int32 SubtitleFontSize = 26;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene|Subtitle", meta = (ClampMin = "8"))
	int32 HintFontSize = 16;

	// 대사 글씨체를 폰트로 돌려줌 (폰트 페이스면 실행 중에 폰트로 만듦). 일기 화면도 이 글씨체를 같이 씀
	UFUNCTION(BlueprintCallable, Category = "Chuk|Cutscene|Subtitle")
	UFont* GetSubtitleFontObject();

	// 레벨에 있는 컷신 액터 중 글씨체가 지정된 첫 번째의 글씨체
	static UFont* FindGameFont(const UObject* WorldContext);

	// 위젯 안의 모든 글씨(TextBlock)를 게임 글씨체(덕온공주체)로 바꿈. 글씨 크기·색은 그대로 둠
	// 안에 들어 있는 다른 위젯 블루프린트의 글씨까지 모두 바꿈
	// 블루프린트에서 쓰는 법: 위젯의 Event Construct 끝에서 "Apply Game Font To Widget" 노드에 Self 연결
	UFUNCTION(BlueprintCallable, Category = "Chuk|UI", meta = (DisplayName = "Apply Game Font To Widget"))
	static void ApplyGameFontToWidget(class UUserWidget* Widget);

	// 대사를 다음 줄로 넘김 (좌클릭 모드). 블루프린트에서 버튼 등에 연결해도 됨
	UFUNCTION(BlueprintCallable, Category = "Chuk|Cutscene")
	void AdvanceLine();

	UFUNCTION(BlueprintPure, Category = "Chuk|Cutscene")
	int32 GetCurrentLineIndex() const { return CurrentLine; }

	UFUNCTION(BlueprintPure, Category = "Chuk|Cutscene")
	bool HasFinished() const { return bHasPlayed && !bPlaying; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene")
	bool bHideHUD = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene")
	bool bHidePlayer = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene|Night")
	bool bNightAfterCutscene = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene|Night", meta = (EditCondition = "bNightAfterCutscene", ClampMin = "0"))
	float NightMoonIntensity = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene|Night", meta = (EditCondition = "bNightAfterCutscene"))
	FLinearColor NightMoonColor = FLinearColor(0.45f, 0.55f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene|Night", meta = (EditCondition = "bNightAfterCutscene", ClampMin = "0"))
	float NightSkyLightIntensity = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene|Night", meta = (EditCondition = "bNightAfterCutscene"))
	FLinearColor NightFogColor = FLinearColor(0.004f, 0.006f, 0.015f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene|Night", meta = (EditCondition = "bNightAfterCutscene"))
	bool bLockNightExposure = true;

	// TODO(기획 확인): 밤 화면 밝기 (지금 값은 임시)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene|Night", meta = (EditCondition = "bLockNightExposure"))
	float NightExposureEV100 = -0.5f;

	UFUNCTION(BlueprintPure, Category = "Chuk|Cutscene|Night")
	bool IsNightLighting() const { return bNightApplied; }

	UFUNCTION(BlueprintCallable, Category = "Chuk|Cutscene|Night")
	void SetNightLighting(bool bNight);

	// TODO(기획 확인): 왕의 대사 내용
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene|Subtitle")
	TArray<FChukCutsceneLine> Lines;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene|Subtitle")
	TSubclassOf<UChukCutsceneWidget> SubtitleWidgetClass;

	// TODO(기획 확인): 왕이 내리는 무구·등불을 컷신 뒤에 줄지, 처음부터 갖고 있을지
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene")
	TArray<FName> GiveItemsOnFinish;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene")
	TArray<TObjectPtr<AActor>> HideActorsOnFinish;

	// 컷신이 시작될 때 다시 보이게 할 액터 (예: 첫 컷신 뒤에 숨겨 둔 왕을 엔딩 컷신에서 다시 보이게)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene")
	TArray<TObjectPtr<AActor>> ShowActorsOnStart;

	// 켜면 컷신이 시작될 때 다른 컷신이 바꿔 둔 밤 조명을 원래(낮)대로 돌림. 엔딩 컷신에 씀
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene|Night")
	bool bRestoreDayLightingOnStart = false;

	// 0보다 크면 마지막 대사 뒤 시퀀스가 끝나기 이 시간(초) 전부터 화면을 검게 어둡게 함 (엔딩 컷신용)
	// 컷신이 끝난 뒤에도 검은 화면이 유지됨
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene", meta = (ClampMin = "0"))
	float FadeOutAtEndSeconds = 0.f;

	UFUNCTION(BlueprintCallable, Category = "Chuk|Cutscene")
	void PlayCutscene();

	UFUNCTION(BlueprintCallable, Category = "Chuk|Cutscene")
	void SkipCutscene();

	UFUNCTION(BlueprintPure, Category = "Chuk|Cutscene")
	bool IsPlaying() const { return bPlaying; }

	UPROPERTY(BlueprintAssignable, Category = "Chuk|Events")
	FChukCutsceneEvent OnCutsceneStarted;

	UPROPERTY(BlueprintAssignable, Category = "Chuk|Events")
	FChukCutsceneEvent OnCutsceneFinished;

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY()
	TObjectPtr<ULevelSequencePlayer> SequencePlayer;

	UPROPERTY()
	TObjectPtr<ALevelSequenceActor> SequenceActor;

	UPROPERTY()
	TObjectPtr<UChukCutsceneWidget> SubtitleWidget;

	bool bPlaying = false;
	bool bHasPlayed = false;
	float Elapsed = 0.f;
	int32 CurrentLine = INDEX_NONE;
	TSet<int32> PlayedVoices;
	float HoldTime = -1.f;
	bool bLinesDone = false;
	bool bEndFadeStarted = false;
	UPROPERTY()
	TObjectPtr<class UFont> RuntimeFont;
	void ShowLine(int32 Index);
	void ApplyHold();
	float GetSequenceTime() const;
	float GetSequenceLength() const;
	TArray<TPair<TWeakObjectPtr<UUserWidget>, ESlateVisibility>> HiddenWidgets;

	struct FSavedLight
	{
		TWeakObjectPtr<UActorComponent> Comp;
		float Intensity = 0.f;
		FLinearColor Color = FLinearColor::White;
	};
	TArray<FSavedLight> SavedLights;
	bool bNightApplied = false;

	UPROPERTY()
	TObjectPtr<class APostProcessVolume> NightExposureVolume;
	FTimerHandle StartTimer;

	UFUNCTION()
	void HandleSequenceFinished();

	void SetPlayerLocked(bool bLocked);

	void HideVisibleWidgets();
	void UpdateSubtitle();
};
