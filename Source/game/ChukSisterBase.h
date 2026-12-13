#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ChukSisterBase.generated.h"

class UAnimationAsset;
class UAudioComponent;
class USoundAttenuation;
class USoundBase;

UENUM(BlueprintType)
enum class EChukSisterType : uint8
{
	Janghwa		UMETA(DisplayName = "장화"),
	Hongryeon	UMETA(DisplayName = "홍련")
};

UCLASS(Blueprintable)
class GAME_API AChukSisterBase : public ACharacter
{
	GENERATED_BODY()

public:
	AChukSisterBase();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister")
	EChukSisterType SisterType = EChukSisterType::Janghwa;

	// TODO(기획 확인): 청취 반경 (기획 요청으로 15m → 9m 로 줄임, 장화·홍련이 같은지)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister", meta = (ClampMin = "0"))
	float HearingRadius = 900.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister")
	bool bAffectsPlayerGauges = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|Sound")
	TArray<TObjectPtr<USoundBase>> LoopSounds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|Sound")
	TObjectPtr<USoundAttenuation> SoundAttenuation = nullptr;

	// TODO(기획 확인): 자매 소리 재생 간격
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|Sound", meta = (ClampMin = "0"))
	float SoundIntervalMin = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|Sound", meta = (ClampMin = "0"))
	float SoundIntervalMax = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|Sound")
	bool bAutoStartSounds = true;

	UFUNCTION(BlueprintCallable, Category = "Chuk|Sister")
	void StartSisterSounds();

	UFUNCTION(BlueprintCallable, Category = "Chuk|Sister")
	void StopSisterSounds();

	UFUNCTION(BlueprintPure, Category = "Chuk|Sister")
	bool CanAffectPlayer() const;

	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|Sister")
	void OnSisterSoundPlayed(USoundBase* PlayedSound);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI")
	bool bAIActive = true;

	// TODO(기획 확인): 평소 이동 속도 (기획 요청으로 150 → 100 = 플레이어 걷기의 0.5배)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "0"))
	float ApproachSpeed = 100.f;

	// TODO(기획 확인): 추격 속도 (임시 400 = 걷기의 2배, 달리기보다 느림)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "0"))
	float ChaseSpeed = 400.f;

	// TODO(기획 확인): 발견 범위 (기획 요청으로 10m → 6m → 4m 로 줄임)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "0"))
	float DetectRadius = 400.f;

	// TODO(기획 확인): 추격 중단 거리 (임시 20m)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "0"))
	float LoseRadius = 2000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI")
	bool bDetectNeedsLineOfSight = true;

	// TODO(기획 확인): 어그로 풀리는 시간 (임시 3초)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "0"))
	float LoseSightTime = 3.f;

	// TODO(기획 확인): 문 닫았을 때 어그로 풀리는 시간 (임시 0.5초)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "0"))
	float LoseSightTimeByDoor = 0.5f;

	// TODO(기획 확인): 어그로 풀린 뒤 다시 찾기까지 쉬는 시간 (임시 3초)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "0"))
	float RedetectCooldown = 3.f;

	// TODO(기획 확인): 잡는 거리 (임시 1.2m)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "0"))
	float CatchRadius = 120.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "0"))
	float CatchMaxHeightDiff = 150.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI")
	bool bCatchNeedsLineOfSight = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|Look")
	bool bOverrideMeshRotation = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|Look", meta = (EditCondition = "bOverrideMeshRotation"))
	FRotator MeshRotation = FRotator(0.f, -90.f, 0.f);

	// TODO(기획 확인): 자매 크기 (기획 요청 1.3배)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|Look", meta = (ClampMin = "0"))
	float SizeVsPlayer = 1.3f;

	// TODO(기획 확인): 은신처에서 나온 직후 안 잡히는 시간
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "0"))
	float CatchGraceAfterHide = 2.f;

	// TODO(기획 확인): 숨어 있을 때 자매가 은신처에 얼마나 가까이 오는지
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "0"))
	float HiddenKeepDistance = 400.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "0"))
	float HiddenWanderRadius = 1500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "0.05"))
	float RepathInterval = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "0"))
	float StuckBlinkSeconds = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "0"))
	float StuckBlinkDistance = 400.f;

	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|Sister")
	void OnStuckBlink(FVector From, FVector To);

	// 최종 추격전(무조건 추격)인데 길이 없어 못 다가가면, 플레이어 근처(안 보이는 곳)로 순간이동해서 계속 쫓아옴
	// 순간이동할 때도 위의 On Stuck Blink 이벤트가 불림 (효과음·연출 연결용)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI")
	bool bWarpNearPlayerInForceChase = true;

	// 순간이동할 때 플레이어와 떨어지는 거리 (cm)
	// TODO(기획 확인): 최종 추격전에서 길이 막혔을 때 플레이어 몇 m 뒤에 나타날지
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "300", EditCondition = "bWarpNearPlayerInForceChase"))
	float ForceChaseWarpDistance = 1200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI")
	FName PassThroughTag = TEXT("ChukDoor");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI")
	TArray<FString> PassThroughClassKeywords = { TEXT("BP_Door") };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "0.5"))
	float PassThroughRefreshInterval = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI")
	TObjectPtr<UAnimationAsset> RunAnimation = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "1"))
	float RunAnimReferenceSpeed = 400.f;

	// TODO(기획 확인): 자매 소리가 들리는 거리 (기획 요청으로 30m → 15m 로 줄임)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|Sound", meta = (ClampMin = "0"))
	float SoundFalloffDistance = 1500.f;

	// 추격하지 않을 때 배회 지점을 돈다. 끄면 예전처럼 플레이어 쪽으로 천천히 다가옴
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|Patrol")
	bool bPatrolWhenNotChasing = true;

	// TODO(기획 확인): 순찰 속도 (임시 150)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|Patrol", meta = (ClampMin = "0"))
	float PatrolSpeed = 150.f;

	// TODO(기획 확인): 배회 지점에서 머무는 시간 (임시 1.5초)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|Patrol", meta = (ClampMin = "0"))
	float PatrolWaitSeconds = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|Patrol", meta = (ClampMin = "10"))
	float PatrolAcceptRadius = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|Patrol", meta = (ClampMin = "1"))
	float PatrolMaxMoveSeconds = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Debug")
	bool bDrawAlgorithmDebug = false;

	// 켜면 플레이어를 놓친 방에서 다익스트라로 가까운 방 순서대로 수색한 뒤 순찰로 돌아감. 끄거나 방 그래프가 없으면 예전 방식
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Algorithm")
	bool bUseDijkstraSearch = true;

	// TODO(기획 확인): 수색할 방 개수 [유품 0개, 1개, 2개, 3개 이상] (난이도가 오를수록 많이)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Algorithm")
	TArray<int32> SearchRoomCounts = { 2, 3, 4, 5 };

	// TODO(기획 확인): 수색 속도 (임시 250), 방마다 머무는 시간 (임시 2초)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Algorithm", meta = (ClampMin = "0"))
	float SearchSpeed = 250.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Algorithm", meta = (ClampMin = "0"))
	float SearchWaitSeconds = 2.f;

	// 지금 수색 중인 방 위치 순서 (디버그·블루프린트 확인용)
	UFUNCTION(BlueprintPure, Category = "Chuk|Algorithm")
	TArray<FVector> GetSearchRoute() const { return SearchRoute; }

	// 이 위치에서 놓친 것으로 보고 수색 시작 (테스트용으로도 씀)
	UFUNCTION(BlueprintCallable, Category = "Chuk|Algorithm")
	bool StartSearchFrom(FVector LostLocation);

	// 이 위치로 살피러 감 (밤 접근 타이밍에서 씀). 도착해서 잠시 머문 뒤 순찰로 돌아감. 추격 중이면 무시
	UFUNCTION(BlueprintCallable, Category = "Chuk|Algorithm")
	bool GoInvestigate(FVector Location);

	// 순찰 경로(순서대로 도는 위치 목록)를 바꾼다
	UFUNCTION(BlueprintCallable, Category = "Chuk|Sister|Patrol")
	void SetPatrolRoute(const TArray<FVector>& Route);

	// 켜면 순찰 지점 순서를 TSP 근사(프림 MST + 전위 순회)로 다시 정해 이동 거리를 줄임. 끄면 받은 순서 그대로
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Algorithm")
	bool bUseTSPRoute = true;

	// 디버그: 순찰 경로를 정할 때 분기 한정 정확한 답과 비교해 로그로 비율 출력 (지점 수가 이 값 이하일 때만)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Debug")
	bool bCompareTSPWithOptimal = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Debug", meta = (ClampMin = "2", ClampMax = "10"))
	int32 MaxExactTSPPoints = 8;

	// 지금 순찰 경로를 분기 한정 최적 답과 비교. 반환 = 근사 길이 / 최적 길이 (1.0 이면 최적). 지점이 너무 많으면 -1
	UFUNCTION(BlueprintCallable, Category = "Chuk|Algorithm")
	float CompareTourWithOptimal();

	UFUNCTION(BlueprintPure, Category = "Chuk|Sister|Patrol")
	TArray<FVector> GetPatrolRoute() const { return PatrolRoute; }

	UFUNCTION(BlueprintCallable, Category = "Chuk|Sister|AI")
	void SetAIActive(bool bActive);

	UFUNCTION(BlueprintCallable, Category = "Chuk|Sister|AI")
	void SetForceChase(bool bForce);

	UFUNCTION(BlueprintCallable, Category = "Chuk|Sister|AI")
	void StartDash(float Multiplier, float Duration);

	UFUNCTION(BlueprintPure, Category = "Chuk|Sister|AI")
	bool IsChasing() const { return bChasing; }

	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|Sister")
	void OnChaseStarted();

	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|Sister")
	void OnChaseEnded();

	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|Sister")
	void OnCaughtPlayer(AActor* Player);

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Chuk|Sister|Sound")
	TObjectPtr<UAudioComponent> SisterAudio;

	bool bChasing = false;
	bool bForceChase = false;
	float RepathTimer = 0.f;
	float DashMultiplier = 1.f;
	float DashRemaining = 0.f;
	bool bWandering = false;
	bool bWasPlayerHidden = false;
	float CatchGraceRemaining = 0.f;
	float UnseenTime = 0.f;
	float RedetectRemaining = 0.f;
	bool HasLineOfSightTo(const APawn* Player, bool* bOutBlockedByDoor = nullptr) const;
	float DirectMoveProbeDistance = 100.f;

	FVector ProgressAnchor = FVector::ZeroVector;
	float NoProgressTime = 0.f;
	bool TryStuckBlink(APawn* Player);
	bool TryWarpNearPlayer(APawn* Player);
	// 순간이동했는데 바닥이 없어 떨어진 자리는 다시 고르지 않도록 기억
	TArray<FVector> FailedWarpSpots;
	FVector LastWarpDest = FVector::ZeroVector;
	FVector LastWarpFrom = FVector::ZeroVector;
	TArray<FVector> PlayerTrail;

	float StuckTime = 0.f;
	bool bDirectMove = false;

	void SetChasing(bool bNewChasing);
	bool CanCatch(const APawn* Player) const;
	void ApplyLook();
	void MoveTowards(APawn* Player, bool bPlayerHidden, float DeltaSeconds);

	FTimerHandle NextSoundTimer;
	FTimerHandle PassThroughTimer;
	float PassThroughScanUntil = 0.f;

	void RefreshPassThroughActors();
	bool IsPassThroughActor(const AActor* Actor) const;
	bool bSoundsRunning = false;
	TArray<FVector> PatrolRoute;
	TArray<FVector> SearchRoute;
	int32 SearchIndex = 0;
	bool bSearchMoveIssued = false;
	float SearchWaitRemaining = 0.f;
	float SearchMoveTime = 0.f;
	float SearchMoveLimit = 20.f;
	bool bRoamWhileHidden = false;
	FVector LastSeenPlayerLocation = FVector::ZeroVector;
	bool UpdateSearch(class AAIController* AI, float DeltaSeconds);
	int32 PatrolIndex = 0;
	bool bPatrolling = false;
	bool bPatrolMoveIssued = false;
	float PatrolWaitRemaining = 0.f;
	float PatrolMoveTime = 0.f;
	bool UpdatePatrol(class AAIController* AI, float DeltaSeconds);
	void AdvancePatrol();
	void DrawPatrolDebug() const;

	void PlayNextSound();

	UFUNCTION()
	void HandleSoundFinished();
};
