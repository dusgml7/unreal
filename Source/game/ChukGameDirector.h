// 축영(逐影) - 게임 진행 담당 (밤 시작, 자매 등장, 제한 시간, 게임 오버, 최종 추격전, 엔딩, 안개)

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

/** 게임 진행 단계 */
UENUM(BlueprintType)
enum class EChukGamePhase : uint8
{
	Prologue	UMETA(DisplayName = "시작 전 (문을 넘기 전)"),
	Night		UMETA(DisplayName = "밤 (유품 찾기)"),
	FinalChase	UMETA(DisplayName = "최종 추격전"),
	Ended		UMETA(DisplayName = "끝 (게임 오버 / 엔딩)")
};

/** 게임 오버 이유 */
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

/**
 * 게임 진행 담당. 맵에 "하나만" 놓는다.
 *
 * ■ 흐름
 *   1. 시작 전: 플레이어가 Start Trigger 상자(이 액터의 노란 상자)에 들어가면 밤 시작
 *      → 제한 시간 시작 + 자매(장화·홍련)가 Chuk Sister Spawn Point 중 랜덤 위치에 등장
 *   2. 밤: 유품을 찾을 때마다 안개가 짙어짐. 유품 4개를 다 찾으면 → 세이브 → 최종 추격전
 *   3. 최종 추격전: 두 자매가 항상 추격, 숨기 불가, 방해 공격(물웅덩이·거리 감소) 발생.
 *      Chuk Burn Spot 에서 유품을 태우면 엔딩
 *   4. 게임 오버: 자매에게 잡힘 / 정신력 0 / 공포 100 / 아침이 옴
 *      - 최종 추격전 전: "다시 시작" → 맵을 처음부터 (유품·아이템 위치 다시 랜덤, 모든 값 초기화)
 *      - 최종 추격전 중: "다시 시작" → 추격전 직전 세이브에서
 *
 * ■ 블루프린트에서 쓰는 방법
 *   1. 맵에 Chuk Game Director 를 하나 놓고, Start Trigger 상자를 "게임이 시작되는 문" 에 맞춘다
 *   2. Details → Chuk|Director 에서 Janghwa Class / Hongryeon Class (자매 BP), BGM 지정
 *   3. 맵 곳곳에 Chuk Sister Spawn Point 를 놓는다 (자매가 나타날 수 있는 위치)
 *   4. 게임 오버·엔딩 화면은 기본 화면이 자동으로 뜬다. 디자인을 바꾸려면
 *      ChukGameOverWidget 을 부모로 위젯 BP 를 만들어 Game Over Widget Class 에 지정
 */
UCLASS(Blueprintable)
class GAME_API AChukGameDirector : public AActor
{
	GENERATED_BODY()

public:
	AChukGameDirector();

	/** 플레이어가 들어가면 밤(게임)이 시작되는 상자 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Director")
	TObjectPtr<UBoxComponent> StartTrigger;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Director")
	TObjectPtr<UAudioComponent> BgmAudio;

	// ===================== 시간 =====================

	/** 아침이 올 때까지의 시간 (초). 15분 = 900 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Time", meta = (ClampMin = "1"))
	float NightDurationSeconds = 900.f;

	/** 켜면 아래 Test Night Duration 을 쓴다 (아침 확인 테스트용) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Time")
	bool bUseTestNightDuration = false;

	/** 테스트용 짧은 밤 시간 (초) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Time", meta = (ClampMin = "1", EditCondition = "bUseTestNightDuration"))
	float TestNightDurationSeconds = 60.f;

	// ===================== 자매 =====================

	/** 장화 BP (ChukSisterBase 자식) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Sister")
	TSubclassOf<AChukSisterBase> JanghwaClass;

	/** 홍련 BP (ChukSisterBase 자식) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Sister")
	TSubclassOf<AChukSisterBase> HongryeonClass;

	/** 자매가 나타날 위치는 플레이어에게서 최소 이 거리(cm) 이상 떨어진 곳 중에서 고른다 */
	// TODO(기획 확인): 자매 등장 위치와 플레이어 사이 최소 거리 (임시 30m)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Sister", meta = (ClampMin = "0"))
	float MinSpawnDistanceFromPlayer = 3000.f;

	// ===================== 소리 =====================

	/** 처음부터 계속 깔리는 배경 음악 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Sound")
	TObjectPtr<USoundBase> BgmSound = nullptr;

	/** 배경 음악 크기 (1 = 원래 크기). 기획 요청으로 0.7 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Sound", meta = (ClampMin = "0", ClampMax = "2"))
	float BgmVolume = 0.7f;

	/** 최종 추격전 배경 음악. 비우면 BGM 그대로 */
	// TODO(기획 확인): 최종 추격전 음악 (아직 없음)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Sound")
	TObjectPtr<USoundBase> FinalChaseBgmSound = nullptr;

	// ===================== 방해 공격 (최종 추격전) =====================

	/** 물웅덩이 BP (ChukWaterPuddle 자식). 비우면 기본 클래스 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Attack")
	TSubclassOf<AChukWaterPuddle> PuddleClass;

	/** 방해 공격 간격 최소 (초) */
	// TODO(기획 확인): 방해 공격 간격 (임시 12~20초, 물웅덩이와 거리 감소를 번갈아)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Attack", meta = (ClampMin = "1"))
	float AttackIntervalMin = 12.f;

	/** 방해 공격 간격 최대 (초) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Attack", meta = (ClampMin = "1"))
	float AttackIntervalMax = 20.f;

	/** 물웅덩이를 플레이어 진행 방향 앞 몇 cm 에 만들지 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Attack", meta = (ClampMin = "0"))
	float PuddleAheadDistance = 250.f;

	/** 거리 감소: 자매 속도 배율 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Attack", meta = (ClampMin = "1"))
	float DashSpeedMultiplier = 1.5f;

	/** 거리 감소: 빨라지는 시간 (초) */
	// TODO(기획 확인): 거리 감소 지속 시간 (임시 3초)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Attack", meta = (ClampMin = "0"))
	float DashDuration = 3.f;

	// ===================== 안개 (난이도 연출) =====================

	/** 찾은 유품 수(0~4)별 안개 짙기 배율. 맵에 있는 Exponential Height Fog 의 원래 짙기에 곱한다 */
	// TODO(기획 확인): 유품 단계별 안개 짙기
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Fog")
	TArray<float> FogDensityMultipliers = { 1.f, 2.f, 3.5f, 5.f, 7.f };

	/** 안개가 바뀌는 데 걸리는 시간 (초) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Fog", meta = (ClampMin = "0.01"))
	float FogChangeSeconds = 4.f;

	// ===================== 화면 =====================

	/** 게임 오버 / 엔딩 화면. 비우면 기본 화면 (ChukGameOverWidget) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|UI")
	TSubclassOf<UChukGameOverWidget> GameOverWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|UI")
	FText GameOverTitle = INVTEXT("게임 오버");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|UI")
	FText CaughtMessage = INVTEXT("자매에게 잡혔다");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|UI")
	FText SanityMessage = INVTEXT("정신을 잃었다");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|UI")
	FText FearMessage = INVTEXT("공포에 삼켜졌다");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|UI")
	FText MorningMessage = INVTEXT("아침이 밝았다");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|UI")
	FText RestartButtonText = INVTEXT("다시 시작");

	/** 유품을 태우면 자매 둘을 사라지게 함 (엔딩 연출) */
	// 기획 확정(2026-12-13, 사용자 위임): 엔딩 = 자매 사라짐 → 화면이 서서히 검게 → 엔딩 화면
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|UI")
	bool bHideSistersOnClear = true;

	/** 엔딩 화면이 뜨기 전 화면이 검게 변하는 시간(초). 0 이면 바로 엔딩 화면 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|UI", meta = (ClampMin = "0"))
	float EndingFadeSeconds = 2.f;

	/** 엔딩 화면 제목 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|UI")
	FText EndingTitle = INVTEXT("탈출 성공");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|UI")
	FText EndingMessage = INVTEXT("유품을 태워 자매를 떠나보냈다");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|UI")
	FText EndingButtonText = INVTEXT("처음으로");

	/** 켜면 화면 왼쪽 위에 단계·남은 시간 표시 (테스트용) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Debug")
	bool bShowDebugText = false;

	/**
	 * [테스트용] 켜면 게임 시작 1초 뒤 밤이 바로 시작되고, 처음 유물 3개를 자동으로 주운 상태가 된다.
	 * 마지막 유물 찾기 → 최종 추격 → 태우기 → 엔딩만 빠르게 확인할 때 쓴다. 다 쓰면 꼭 끈다!
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Director|Debug")
	bool bTestStartAtFinalRelic = false;

	// ===================== 이벤트 =====================

	UPROPERTY(BlueprintAssignable, Category = "Chuk|Events")
	FChukGamePhaseChanged OnPhaseChanged;

	UPROPERTY(BlueprintAssignable, Category = "Chuk|Events")
	FChukGameOverEvent OnGameOver;

	// ===================== 함수 =====================

	/** 맵에 놓인 Director 찾기 */
	static AChukGameDirector* Find(const UObject* WorldContext);

	UFUNCTION(BlueprintPure, Category = "Chuk|Director")
	EChukGamePhase GetPhase() const { return Phase; }

	/** 남은 밤 시간 (초) */
	UFUNCTION(BlueprintPure, Category = "Chuk|Director")
	float GetRemainingNightTime() const;

	/** 밤 시작 (보통 Start Trigger 가 자동 호출) */
	UFUNCTION(BlueprintCallable, Category = "Chuk|Director")
	void StartNight();

	/** 최종 추격전 시작 (보통 유품 4개를 찾으면 자동 호출) */
	UFUNCTION(BlueprintCallable, Category = "Chuk|Director")
	void StartFinalChase();

	UFUNCTION(BlueprintCallable, Category = "Chuk|Director")
	void TriggerGameOver(EChukGameOverReason Reason);

	/** 엔딩 (유품을 다 태웠을 때 Chuk Burn Spot 이 호출) */
	UFUNCTION(BlueprintCallable, Category = "Chuk|Director")
	void FinishGame();

	/** 게임 오버·엔딩 화면의 버튼이 호출 */
	UFUNCTION(BlueprintCallable, Category = "Chuk|Director")
	void RestartGame();

	/** 연출 연결용 */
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
	bool bNextAttackIsPuddle = true;

	float GetNightDuration() const { return bUseTestNightDuration ? TestNightDurationSeconds : NightDurationSeconds; }
	void SetPhase(EChukGamePhase NewPhase);
	void SpawnSisters();
	void BindPlayer();
	void DoAttack();
	void ShowEndScreen(const FText& Title, const FText& Message, const FText& ButtonText);
	void ShowEndingScreen();
	FTimerHandle EndingFadeTimer;
	void PlayBgm(USoundBase* Sound);

	UFUNCTION()
	void HandleEndingCutsceneFinished();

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
	/** 테스트: 처음 유물 자동 줍기 (0.5초마다 한 번씩 열기/줍기) */
	void TestCollectStep();
	FTimerHandle TestRelicTimer;
	int32 TestSteps = 0;
};
