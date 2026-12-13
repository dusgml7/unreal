// 축영(逐影) - 카메라 컷신(레벨 시퀀스) 재생기 : 왕의 명령(오프닝), 왕의 포상(엔딩) 등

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

/** 컷신 자막 한 줄 */
USTRUCT(BlueprintType)
struct FChukCutsceneLine
{
	GENERATED_BODY()

	/** 컷신 시작 후 몇 초에 나올지 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene", meta = (ClampMin = "0"))
	float StartTime = 0.f;

	/** 화면에 떠 있는 시간 (초) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene", meta = (ClampMin = "0.1"))
	float Duration = 3.f;

	/** 말하는 사람 (예: 왕). 비워도 됨 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene")
	FText Speaker;

	/** 대사 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene", meta = (MultiLine = true))
	FText Text;

	/** 같이 재생할 음성 (없으면 비워 둠) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene")
	TObjectPtr<USoundBase> Voice;
};

/**
 * 컷신 자막 위젯의 부모 클래스.
 * ■ 만드는 법: 위젯 블루프린트(예: UI_컷신자막)를 만들고 부모 클래스를 ChukCutsceneWidget 으로 바꾼다.
 *   - 텍스트 블록 이름을 ui_speaker (말하는 사람), ui_subtitle (대사), ui_skiphint (건너뛰기 안내) 로 지으면 자동 연결된다. 모두 없어도 됨.
 *   - 레터박스(위아래 검은 띠) 같은 디자인은 위젯에서 자유롭게.
 */
UCLASS(Abstract, Blueprintable)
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

	/** 자막 바꾸기 (빈 글자면 자막 숨김) */
	void SetLine(const FText& Speaker, const FText& Text);
	void SetSkipHint(const FText& Hint);

	/** 자막이 바뀔 때 (글자 하나씩 나오는 연출 등을 블루프린트에서) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|UI")
	void OnLineChanged(const FText& Speaker, const FText& Text);
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FChukCutsceneEvent);

/**
 * 레벨 시퀀스(카메라 컷신)를 재생하는 액터.
 *
 * ■ 오프닝 (왕의 명령)
 *   1. 콘텐츠 브라우저 → 우클릭 → 시네마틱 → 레벨 시퀀스 로 컷신을 만든다 (예: LS_왕의명령).
 *      카메라·왕 캐릭터·애니메이션은 시퀀서에서 배치한다. 카메라 컷 트랙을 꼭 넣는다.
 *   2. 레벨에 "Chuk Cutscene Player" 를 놓고 Sequence 에 LS_왕의명령 을 넣는다.
 *   3. Play On Begin Play 를 켠다 → 게임 시작하자마자 컷신 → 끝나면 플레이어 시점으로 돌아옴.
 *   4. 자막은 Lines 에 시간·대사를 넣고, Subtitle Widget Class 에 자막 위젯을 넣는다.
 *
 * ■ 엔딩 (왕의 포상)
 *   - 하나 더 놓고 Play On Begin Play 는 끄고, Play On Game Cleared 를 켠다.
 *     (유품을 다 태우면 컷신이 먼저 나오고, 끝난 뒤 엔딩 화면이 뜬다)
 *
 * ■ 컷신 중에는 플레이어 이동·시점이 막히고 화면 UI 가 숨는다. 컷신은 낮(아침)이고, Night After Cutscene 을 켜 두면 컷신이 끝나는 순간 밤(달빛)으로 바뀐다. Skip Key(기본 스페이스)로 건너뛸 수 있다.
 * ■ 끝날 때 On Cutscene Finished 이벤트 → 블루프린트에서 다음 연출 연결.
 */
UCLASS(Blueprintable)
class GAME_API AChukCutscenePlayer : public AActor
{
	GENERATED_BODY()

public:
	AChukCutscenePlayer();

	/** 재생할 레벨 시퀀스 (에디터에서 지정) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene")
	TObjectPtr<ULevelSequence> Sequence;

	/** 켜면 게임 시작하자마자 재생 (오프닝) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene")
	bool bPlayOnBeginPlay = true;

	/** 켜면 엔딩(유품을 다 태움) 때 재생 (왕의 포상) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene")
	bool bPlayOnGameCleared = false;

	/** 시작 전에 기다릴 시간 (초). 맵 로딩 직후 끊김 방지 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene", meta = (ClampMin = "0"))
	float StartDelay = 0.2f;

	/** 켜면 게임 오버 뒤 "다시 시작"·세이브에서 다시 시작할 때는 컷신을 보여 주지 않고 바로 끝난 상태(밤)로 시작한다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene")
	bool bSkipOnRestart = true;

	/** 건너뛰기 허용 */
	// TODO(기획 확인): 컷신 건너뛰기 허용 여부와 키
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene")
	bool bSkippable = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene", meta = (EditCondition = "bSkippable"))
	FKey SkipKey = EKeys::SpaceBar;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene", meta = (EditCondition = "bSkippable"))
	FText SkipHintText = NSLOCTEXT("Chuk", "CutsceneSkip", "Space : 건너뛰기");

	/**
	 * 컷신 중 화면의 UI 를 전부 숨기기 (게이지·아이템칸·E 아이콘 등, 블루프린트에서 띄운 위젯 포함).
	 * 자막 위젯만 남고, 컷신이 끝나면 원래대로 다시 보인다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene")
	bool bHideHUD = true;

	/** 컷신 중 플레이어 캐릭터 숨기기 (컷신에 플레이어 대역을 따로 넣을 때) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene")
	bool bHidePlayer = false;

	// ===================== 밤 조명 =====================

	/** 컷신(아침)이 끝나면 맵을 밤으로 바꾸기 (해 → 달빛, 하늘·안개 어둡게). 이후 게임은 계속 밤 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene|Night")
	bool bNightAfterCutscene = true;

	/** 달빛 밝기 (맵의 Directional Light 밝기를 이 값으로, lux) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene|Night", meta = (EditCondition = "bNightAfterCutscene", ClampMin = "0"))
	float NightMoonIntensity = 0.3f;

	/** 달빛 색 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene|Night", meta = (EditCondition = "bNightAfterCutscene"))
	FLinearColor NightMoonColor = FLinearColor(0.45f, 0.55f, 1.f);

	/** 하늘빛(Sky Light) 밝기 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene|Night", meta = (EditCondition = "bNightAfterCutscene", ClampMin = "0"))
	float NightSkyLightIntensity = 0.1f;

	/** 안개 색 (낮의 밝은 안개 → 어두운 남색) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene|Night", meta = (EditCondition = "bNightAfterCutscene"))
	FLinearColor NightFogColor = FLinearColor(0.004f, 0.006f, 0.015f);

	/**
	 * 밤에 화면 밝기(노출) 고정. 꺼 두면 눈이 어둠에 적응하듯 자동 노출이 화면을 다시 밝게 만들어 밤 같지 않다.
	 * Night Exposure EV100 이 작을수록 화면이 밝고, 클수록 어둡다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene|Night", meta = (EditCondition = "bNightAfterCutscene"))
	bool bLockNightExposure = true;

	// TODO(기획 확인): 밤 화면 밝기 (지금 값은 임시)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene|Night", meta = (EditCondition = "bLockNightExposure"))
	float NightExposureEV100 = -0.5f;

	/** 지금 밤 조명인지 */
	UFUNCTION(BlueprintPure, Category = "Chuk|Cutscene|Night")
	bool IsNightLighting() const { return bNightApplied; }

	/** 밤 조명 켜기/끄기 (블루프린트에서 직접 불러도 됨) */
	UFUNCTION(BlueprintCallable, Category = "Chuk|Cutscene|Night")
	void SetNightLighting(bool bNight);

	/** 자막 */
	// TODO(기획 확인): 왕의 대사 내용
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene|Subtitle")
	TArray<FChukCutsceneLine> Lines;

	/** 자막 위젯 (부모 클래스 = ChukCutsceneWidget) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene|Subtitle")
	TSubclassOf<UChukCutsceneWidget> SubtitleWidgetClass;

	/** 컷신이 끝난 뒤 추가로 줄 아이템 (아이템 데이터 테이블의 행 이름). 기본 지급품은 인벤토리 Starting Items 에 있음 */
	// TODO(기획 확인): 왕이 내리는 무구·등불을 컷신 뒤에 줄지, 처음부터 갖고 있을지
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene")
	TArray<FName> GiveItemsOnFinish;

	/**
	 * 컷신이 끝나면 (건너뛰어도) 사라지게 할 액터. 예: 왕 (Chuk_King)
	 * 레벨에 놓인 컷신 액터의 Details 에서 + 를 눌러 고른다
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Cutscene")
	TArray<TObjectPtr<AActor>> HideActorsOnFinish;

	/** 컷신 재생 (블루프린트에서 직접 불러도 됨) */
	UFUNCTION(BlueprintCallable, Category = "Chuk|Cutscene")
	void PlayCutscene();

	/** 건너뛰기 */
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
	/** 컷신 동안 숨겨 둔 위젯과 원래 보이기 상태 */
	TArray<TPair<TWeakObjectPtr<UUserWidget>, ESlateVisibility>> HiddenWidgets;

	/** 밤으로 바꾸기 전 낮 조명 값 (끝나면 되돌리기용) */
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

	/** 지금 화면에 보이는 위젯을 숨기고 HiddenWidgets 에 기억 (컷신 도중 새로 뜬 위젯도 매 프레임 숨김) */
	void HideVisibleWidgets();
	void UpdateSubtitle();
};
