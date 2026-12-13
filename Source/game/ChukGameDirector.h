#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukGameDirector.generated.h"

class AChukSisterBase;
class AChukWaterPuddle;
class UAudioComponent;
class UBoxComponent;
class UChukGameOverWidget;
class UExponentialHeightFogComponent;
class USoundBase;

UENUM(BlueprintType)
enum class EChukGamePhase : uint8
{
	Prologue	UMETA(DisplayName = "시작 전 (문을 넘기 전)"),
	Night		UMETA(DisplayName = "밤 (유품 찾기)"),
	FinalChase	UMETA(DisplayName = "최종 추격전"),
	Ended		UMETA(DisplayName = "끝 (게임 오버 / 엔딩)")
};

UENUM(BlueprintType)
enum class EChukGameOverReason : uint8
{
	Caught			UMETA(DisplayName = "자매에게 잡힘"),
	SanityDepleted	UMETA(DisplayName = "정신력 0"),
	FearMaxed		UMETA(DisplayName = "공포 100"),
	Morning			UMETA(DisplayName = "아침이 옴")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FChukGamePhaseChanged, EChukGamePhase, NewPhase);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FChukGameOverEvent, EChukGameOverReason, Reason);

// 접근 간격 표 한 칸: 밤이 FromSeconds 초 지난 뒤부터 MinInterval~MaxInterval 초마다 접근
USTRUCT(BlueprintType)
struct FChukApproachStep
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Algorithm", meta = (ClampMin = "0"))
	float FromSeconds = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Algorithm", meta = (ClampMin = "1"))
	float MinInterval = 12.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Algorithm", meta = (ClampMin = "1"))
	float MaxInterval = 20.f;
};

UCLASS(Blueprintable)
class GAME_API AChukGameDirector : public AActor
{
	GENERATED_BODY()

public:
	AChukGameDirector();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Director")
	TObjectPtr<UBoxComponent> StartTrigger;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Director")
	TObjectPtr<UAudioComponent> BgmAudio;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Time", meta = (ClampMin = "1"))
	float NightDurationSeconds = 900.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Time")
	bool bUseTestNightDuration = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Time", meta = (ClampMin = "1", EditCondition = "bUseTestNightDuration"))
	float TestNightDurationSeconds = 60.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Sister")
	TSubclassOf<AChukSisterBase> JanghwaClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Sister")
	TSubclassOf<AChukSisterBase> HongryeonClass;

	// TODO(기획 확인): 자매 등장 위치와 플레이어 사이 최소 거리 (임시 30m)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Sister", meta = (ClampMin = "0"))
	float MinSpawnDistanceFromPlayer = 3000.f;

	// 켜면 방 그래프의 이동 거리(플로이드 표)로 자매 생성 위치를 거른다. 끄거나 방 그래프가 없으면 직선거리
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Algorithm")
	bool bUseFloydSpawnFilter = true;

	// TODO(기획 확인): 자매 생성 위치와 플레이어 방 사이 최소 이동 거리 (임시 30m, 문을 거쳐 걷는 거리)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Algorithm", meta = (ClampMin = "0"))
	float MinSpawnRoomDistance = 3000.f;

	// 켜면 밤 시작 때 배회 지점을 k-센터(K=2)로 장화 구역·홍련 구역으로 나눠 줌. 끄면 둘 다 전체 지점을 돎. 최종 추격전에는 안 씀
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Algorithm")
	bool bUseKCenterPatrol = true;

	// 켜면 밤 동안 일정 간격마다 자매 한 명이 플레이어에서 K 번째로 가까운 배회 지점으로 다가감 (접근 타이밍)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Algorithm")
	bool bUseNightApproach = true;

	// 켜면 K 번째 지점을 퀵 선택(평균 O(N))으로, 끄면 전체 병합 정렬(O(N log N)) 뒤 K 번째로 고름 (결과는 같음, 비교용)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Algorithm")
	bool bUseQuickSelect = true;

	// TODO(기획 확인): 찾은 유품 수 [0, 1, 2개 이상]별 K. 작을수록 플레이어 가까이 옴
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Algorithm")
	TArray<int32> ApproachKByDifficulty = { 5, 3, 1 };

	// TODO(기획 확인): 접근 간격 (임시 12~20초 무작위)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Algorithm", meta = (ClampMin = "1"))
	float ApproachIntervalMin = 12.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Algorithm", meta = (ClampMin = "1"))
	float ApproachIntervalMax = 20.f;

	// 켜면 밤 경과 시간에 따라 ApproachSteps 표에서 이진 탐색으로 간격을 고름. 끄면 위 Min/Max 고정
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Algorithm")
	bool bUseApproachTable = true;

	// TODO(기획 확인): 밤 경과 시간별 접근 간격. 기본은 지금과 같은 12~20초 한 칸 (예: 300초부터 8~14초 칸을 추가하면 후반에 더 자주 옴)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Algorithm", meta = (EditCondition = "bUseApproachTable"))
	TArray<FChukApproachStep> ApproachSteps = { FChukApproachStep() };

	// 밤이 Seconds 초 지났을 때 쓰는 접근 간격 표 칸 번호 (이진 탐색). 표가 비었으면 -1
	UFUNCTION(BlueprintCallable, Category = "Chuk|Algorithm")
	int32 FindApproachStep(float Seconds);

	// 지금 바로 접근 타이밍 실행. 반환 = 다가간 자매 (없으면 None)
	UFUNCTION(BlueprintCallable, Category = "Chuk|Algorithm")
	AChukSisterBase* DoApproach();

	// 접근 타이밍마다 불림 (발소리·연출 연결용)
	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|Events")
	void OnSisterApproach(AChukSisterBase* Sister, FVector Location);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Debug")
	bool bDrawAlgorithmDebug = false;

	// 배회 지점 사이 거리: 둘 다 방 안이고 이어져 있으면 플로이드 방 거리, 아니면 직선거리
	UFUNCTION(BlueprintCallable, Category = "Chuk|Algorithm")
	float GetPatrolDistance(FVector A, FVector B);

	// 배회 지점을 두 자매에게 나눠 줌 (밤 시작 때 자동 호출)
	UFUNCTION(BlueprintCallable, Category = "Chuk|Algorithm")
	void AssignPatrolClusters();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Sound")
	TObjectPtr<USoundBase> BgmSound = nullptr;

	// 켜면 시작 컷신이 끝나고 조작할 수 있을 때 BGM 시작 (컷신 중에는 BGM 없음)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Sound")
	bool bBgmAfterIntroCutscene = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Sound", meta = (ClampMin = "0", ClampMax = "2"))
	float BgmVolume = 0.7f;

	// 최종 추격전 시작 음악 (Music1-1). 추격전이 시작되면 한 번 재생되고, 끝나면 아래 반복 음악으로 넘어감
	// 비워 두면 바로 반복 음악부터 재생
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Sound")
	TObjectPtr<USoundBase> FinalChaseIntroSound = nullptr;

	// 최종 추격전 반복 음악 (Music1-2). 추격전이 끝날 때까지 계속 반복
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Sound")
	TObjectPtr<USoundBase> FinalChaseBgmSound = nullptr;

	// 추격전이 끝날 때(탈출·게임 오버) 추격전 음악이 서서히 꺼지는 시간(초). 0이면 바로 끔
	// TODO(기획 확인): 추격전이 끝난 뒤 음악을 끌지, 몇 초에 걸쳐 끌지 (임시 2초)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Sound", meta = (ClampMin = "0", Units = "Seconds"))
	float FinalChaseBgmFadeOutSeconds = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Attack")
	TSubclassOf<AChukWaterPuddle> PuddleClass;

	// TODO(기획 확인): 방해 공격 간격 (임시 12~20초, 물웅덩이와 거리 감소를 번갈아)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Attack", meta = (ClampMin = "1"))
	float AttackIntervalMin = 12.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Attack", meta = (ClampMin = "1"))
	float AttackIntervalMax = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Attack", meta = (ClampMin = "0"))
	float PuddleAheadDistance = 250.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Attack", meta = (ClampMin = "1"))
	float DashSpeedMultiplier = 1.5f;

	// TODO(기획 확인): 거리 감소 지속 시간 (임시 3초)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Attack", meta = (ClampMin = "0"))
	float DashDuration = 3.f;

	// TODO(기획 확인): 유품 단계별 안개 짙기
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Fog")
	TArray<float> FogDensityMultipliers = { 1.f, 2.f, 3.5f, 5.f, 7.f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Fog", meta = (ClampMin = "0.01"))
	float FogChangeSeconds = 4.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|UI")
	TSubclassOf<UChukGameOverWidget> GameOverWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|UI")
	FText GameOverTitle = INVTEXT("게임 오버");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|UI")
	FText CaughtMessage = INVTEXT("자매에게 잡혔다");

	// 자매에게 잡혔을 때 점프스케어(자매 얼굴·화면 흔들림)를 보여 줄 시간(초). 이 시간이 지난 뒤 게임오버 화면이 뜬다. 0이면 예전처럼 바로 뜬다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|UI", meta = (ClampMin = "0"))
	float CaughtScareSeconds = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|UI")
	FText SanityMessage = INVTEXT("정신을 잃었다");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|UI")
	FText FearMessage = INVTEXT("공포에 삼켜졌다");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|UI")
	FText MorningMessage = INVTEXT("아침이 밝았다");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|UI")
	FText RestartButtonText = INVTEXT("다시 시작");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|UI")
	bool bHideSistersOnClear = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|UI", meta = (ClampMin = "0"))
	float EndingFadeSeconds = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|UI")
	FText EndingTitle = INVTEXT("탈출 성공");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|UI")
	FText EndingMessage = INVTEXT("유품을 태워 자매를 떠나보냈다");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|UI")
	FText EndingButtonText = INVTEXT("처음으로");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Debug")
	bool bShowDebugText = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Debug")
	bool bTestStartAtFinalRelic = false;

	UPROPERTY(BlueprintAssignable, Category = "Chuk|Events")
	FChukGamePhaseChanged OnPhaseChanged;

	UPROPERTY(BlueprintAssignable, Category = "Chuk|Events")
	FChukGameOverEvent OnGameOver;

	static AChukGameDirector* Find(const UObject* WorldContext);

	UFUNCTION(BlueprintPure, Category = "Chuk|Director")
	EChukGamePhase GetPhase() const { return Phase; }

	UFUNCTION(BlueprintPure, Category = "Chuk|Director")
	float GetRemainingNightTime() const;

	UFUNCTION(BlueprintCallable, Category = "Chuk|Director")
	void StartNight();

	UFUNCTION(BlueprintCallable, Category = "Chuk|Director")
	void StartFinalChase();

	UFUNCTION(BlueprintCallable, Category = "Chuk|Director")
	void TriggerGameOver(EChukGameOverReason Reason);

	UFUNCTION(BlueprintCallable, Category = "Chuk|Director")
	void FinishGame();

	UFUNCTION(BlueprintCallable, Category = "Chuk|Director")
	void RestartGame();

	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|Director")
	void OnNightStarted();

	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|Director")
	void OnFinalChaseStarted();

	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|Director")
	void OnGameCleared();

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	EChukGamePhase Phase = EChukGamePhase::Prologue;
	EChukGamePhase PhaseBeforeEnd = EChukGamePhase::Prologue;
	EChukGameOverReason LastGameOverReason = EChukGameOverReason::Caught;
	bool bVictory = false;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AChukSisterBase>> Sisters;

	struct FFogEntry
	{
		TWeakObjectPtr<UExponentialHeightFogComponent> Fog;
		float BaseDensity = 0.f;
	};
	TArray<FFogEntry> Fogs;
	float FogMultiplier = 1.f;
	float FogTargetMultiplier = 1.f;

	float NextAttackTime = 0.f;
	float NextApproachTime = 0.f;
	int32 ApproachTurn = 0;
	TArray<float> ApproachStepTimes;
	float PickApproachInterval();
	bool bNextAttackIsPuddle = true;

	float GetNightDuration() const { return bUseTestNightDuration ? TestNightDurationSeconds : NightDurationSeconds; }
	void SetPhase(EChukGamePhase NewPhase);
	void SpawnSisters();
	void BindPlayer();
	void DoAttack();
	void ShowEndScreen(const FText& Title, const FText& Message, const FText& ButtonText);
	void ShowEndingScreen();
	FTimerHandle EndingFadeTimer;
	FTimerHandle CaughtScareTimer;

	UFUNCTION()
	void ShowCaughtScreen();
	void PlayBgm(USoundBase* Sound);

	// 배경음 한 곡이 끝났을 때: 추격전 중이면 시작 음악 → 반복 음악, 반복 음악 → 다시 처음부터
	UFUNCTION()
	void HandleBgmFinished();

	UFUNCTION()
	void HandleEndingCutsceneFinished();

	UFUNCTION()
	void HandleIntroCutsceneFinished();

	UFUNCTION()
	void HandleStartTriggerOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void HandleAllRelicsFound();

	UFUNCTION()
	void HandleDifficultyIncreased(int32 Level);

	UFUNCTION()
	void HandleSavePointLoaded();

	UFUNCTION()
	void HandleFearMaxed();

	UFUNCTION()
	void HandleSanityDepleted();

private:
	void TestCollectStep();
	FTimerHandle TestRelicTimer;
	int32 TestSteps = 0;
};
