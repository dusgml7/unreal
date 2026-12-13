// 축영(逐影) - 장화 / 홍련 몬스터 부모 클래스

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ChukSisterBase.generated.h"

class UAnimationAsset;
class UAudioComponent;
class USoundAttenuation;
class USoundBase;

/** 자매 종류 */
UENUM(BlueprintType)
enum class EChukSisterType : uint8
{
	Janghwa		UMETA(DisplayName = "장화"),
	Hongryeon	UMETA(DisplayName = "홍련")
};

/**
 * 장화 / 홍련이 상속하는 부모 클래스 (Character 기반)
 *
 * - 플레이어의 Chuk Gauge 컴포넌트가 레벨에 있는 이 클래스(와 자식 블루프린트)를 자동으로 찾아서
 *   직시(공포 상승) / 청취(정신력 감소) 판정을 한다. 따로 연결할 필요 없음.
 * - 청취 판정: 플레이어가 이 자매의 HearingRadius 안에 있으면 "소리를 듣는 중".
 * - 반복 소리: LoopSounds 배열에서 하나를 랜덤으로 골라 재생 → 끝나면 잠깐 쉬고 → 다음 소리.
 *   (장화: 물 발자국·물 떨어지는 소리 / 홍련: 통곡·비명)
 *
 * ■ 블루프린트에서 쓰는 방법
 *   1. Content Browser 에서 우클릭 → Blueprint Class → All Classes 에서 "ChukSisterBase" 선택
 *      → 이름 예: BP_Janghwa, BP_Hongryeon
 *   2. 열어서 Mesh 컴포넌트에 스켈레탈 메시·애니메이션 지정
 *   3. Class Defaults 의 Chuk|Sister 카테고리에서 Sister Type, Hearing Radius, Loop Sounds 지정
 *   4. 레벨에 끌어다 놓으면 끝
 *
 * ■ AI (이 클래스에 들어 있음 — Behavior Tree 필요 없음)
 *   - 평소: 플레이어 쪽으로 천천히 다가온다 (Approach Speed)
 *   - 플레이어가 Detect Radius 안에 들어오면 추격 시작 (Chase Speed)
 *   - 플레이어가 Lose Radius 밖으로 벗어나거나, 숨기 횟수가 남은 상태로 숨으면 추격 중단
 *     (숨어 있는 동안에는 플레이어 근처를 돌아다닌다)
 *   - Catch Radius 안까지 오면 잡힘 → Chuk Game Director 가 게임 오버 처리
 *   - 길찾기는 레벨의 Nav Mesh Bounds Volume 을 사용 (없으면 플레이어 쪽으로 직진)
 *   - 문: 태그가 "ChukDoor" 인 액터, 또는 BP 이름에 Pass Through Class Keywords(기본 "BP_Door")가
 *          들어간 액터는 자매가 통과한다. 문 BP 를 고칠 필요 없음. 새로 불러온 문도 2초마다 다시 찾는다.
 *   - 애니메이션: Run Animation 하나를 계속 반복하고, 이동 속도에 맞춰 재생 속도만 바꾼다
 */
UCLASS(Blueprintable)
class GAME_API AChukSisterBase : public ACharacter
{
	GENERATED_BODY()

public:
	AChukSisterBase();

	/** 장화 / 홍련 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister")
	EChukSisterType SisterType = EChukSisterType::Janghwa;

	/** 청취 반경(cm). 플레이어가 이 거리 안에 있으면 소리를 듣는 것으로 보고 정신력이 내려감 */
	// TODO(기획 확인): 청취 반경 (기획 요청으로 15m → 9m 로 줄임, 장화·홍련이 같은지)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister", meta = (ClampMin = "0"))
	float HearingRadius = 900.f;

	/** 꺼 두면 플레이어 게이지에 영향을 주지 않음 (등장 전·연출 중 등). 액터가 숨김(Hidden) 상태여도 영향 없음 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister")
	bool bAffectsPlayerGauges = true;

	/** 반복해서 재생할 소리 목록. 매번 이 중 하나를 랜덤으로 재생 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|Sound")
	TArray<TObjectPtr<USoundBase>> LoopSounds;

	/** 소리가 퍼지는 거리 설정(Sound Attenuation 에셋). Falloff 거리를 Hearing Radius 와 비슷하게 맞추는 것을 추천 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|Sound")
	TObjectPtr<USoundAttenuation> SoundAttenuation = nullptr;

	/** 소리 하나가 끝난 뒤 다음 소리까지 쉬는 시간(초) 최소값 */
	// TODO(기획 확인): 자매 소리 재생 간격
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|Sound", meta = (ClampMin = "0"))
	float SoundIntervalMin = 1.f;

	/** 소리 하나가 끝난 뒤 다음 소리까지 쉬는 시간(초) 최대값 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|Sound", meta = (ClampMin = "0"))
	float SoundIntervalMax = 3.f;

	/** 켜 두면 게임 시작 시 자동으로 소리 재생 시작 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|Sound")
	bool bAutoStartSounds = true;

	/** 반복 소리 재생 시작 */
	UFUNCTION(BlueprintCallable, Category = "Chuk|Sister")
	void StartSisterSounds();

	/** 반복 소리 재생 멈춤 */
	UFUNCTION(BlueprintCallable, Category = "Chuk|Sister")
	void StopSisterSounds();

	/** 지금 플레이어 게이지에 영향을 줄 수 있는 상태인지 */
	UFUNCTION(BlueprintPure, Category = "Chuk|Sister")
	bool CanAffectPlayer() const;

	/** 소리 하나가 재생될 때마다 호출 (자막·이펙트 연결용) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|Sister")
	void OnSisterSoundPlayed(USoundBase* PlayedSound);

	// ===================== AI =====================

	/** 꺼 두면 움직이지 않는다 (Chuk Game Director 가 켜고 끔) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI")
	bool bAIActive = true;

	/** 평소(플레이어를 못 찾았을 때) 다가오는 속도 (cm/s). 플레이어 걷기 = 200 */
	// TODO(기획 확인): 평소 이동 속도 (기획 요청으로 150 → 100 = 플레이어 걷기의 0.5배)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "0"))
	float ApproachSpeed = 100.f;

	/** 추격 속도 (cm/s). 플레이어 달리기 = 500 */
	// TODO(기획 확인): 추격 속도 (임시 400 = 걷기의 2배, 달리기보다 느림)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "0"))
	float ChaseSpeed = 400.f;

	/** 발견 범위 (cm). 자매 주위 원형. 이 안에 숨지 않은 플레이어가 들어오면 추격 시작 */
	// TODO(기획 확인): 발견 범위 (기획 요청으로 10m → 6m → 4m 로 줄임)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "0"))
	float DetectRadius = 400.f;

	/** 추격 중 플레이어가 이 거리(cm)보다 멀어지면 추격 중단 */
	// TODO(기획 확인): 추격 중단 거리 (임시 20m)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "0"))
	float LoseRadius = 2000.f;

	/** 켜면 벽·닫힌 문 너머의 플레이어는 발견하지 못함 (눈에 보여야 추격 시작) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI")
	bool bDetectNeedsLineOfSight = true;

	/** 추격 중 플레이어가 이 시간(초) 동안 계속 안 보이면 추격을 포기 (0 = 안 씀) */
	// TODO(기획 확인): 어그로 풀리는 시간 (임시 3초)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "0"))
	float LoseSightTime = 3.f;

	/**
	 * 플레이어가 문을 닫아서 안 보이게 된 경우엔 이 시간(초)만에 추격 포기 (LoseSightTime 보다 짧게).
	 * 길면 자매가 닫힌 문을 통과해 와서 다시 플레이어를 보게 된다.
	 */
	// TODO(기획 확인): 문 닫았을 때 어그로 풀리는 시간 (임시 0.5초)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "0"))
	float LoseSightTimeByDoor = 0.5f;

	/** 추격을 포기한 뒤 이 시간(초) 동안은 다시 발견하지 않음 */
	// TODO(기획 확인): 어그로 풀린 뒤 다시 찾기까지 쉬는 시간 (임시 3초)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "0"))
	float RedetectCooldown = 3.f;

	/** 이 거리(cm) 안까지 오면 잡힘 → 게임 오버 */
	// TODO(기획 확인): 잡는 거리 (임시 1.2m)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "0"))
	float CatchRadius = 120.f;

	/** 잡기 판정 높이 차이(cm). 위·아래층에 있으면 잡지 않는다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "0"))
	float CatchMaxHeightDiff = 150.f;

	/** 켜면 자매와 플레이어 사이에 벽·닫힌 문이 있을 때 잡지 않는다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI")
	bool bCatchNeedsLineOfSight = true;

	// ===================== 모습 =====================

	/** 켜면 게임 시작 때 메시 회전을 아래 값으로 바꾼다 (BP 의 Mesh 회전이 틀어져 누워 보일 때) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|Look")
	bool bOverrideMeshRotation = true;

	/** 메시 회전. 서 있고 앞(이동 방향)을 보게 하는 값 = Pitch 0, Yaw -90 (뒤로 뛰면 Yaw 를 180 바꾼다) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|Look", meta = (EditCondition = "bOverrideMeshRotation"))
	FRotator MeshRotation = FRotator(0.f, -90.f, 0.f);

	/** 플레이어 키의 몇 배로 보일지. 0 이면 크기를 건드리지 않음 */
	// TODO(기획 확인): 자매 크기 (기획 요청 1.3배)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|Look", meta = (ClampMin = "0"))
	float SizeVsPlayer = 1.3f;

	/** 플레이어가 은신처에서 나온 뒤 이 시간(초) 동안은 잡지 않는다 (나오자마자 잡히는 것 방지) */
	// TODO(기획 확인): 은신처에서 나온 직후 안 잡히는 시간
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "0"))
	float CatchGraceAfterHide = 2.f;

	/** 플레이어가 숨어 있을 때 은신처에서 이 거리(cm) 안으로는 다가가지 않는다 */
	// TODO(기획 확인): 숨어 있을 때 자매가 은신처에 얼마나 가까이 오는지
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "0"))
	float HiddenKeepDistance = 400.f;

	/** 플레이어가 숨어 있을 때 그 주변을 돌아다니는 반경 (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "0"))
	float HiddenWanderRadius = 1500.f;

	/** 이동 목표를 다시 계산하는 간격 (초) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "0.05"))
	float RepathInterval = 0.5f;

	/**
	 * 쫓는 중에 이 시간(초) 동안 거의 못 나아가면 (턱·문틀 등에 걸림) 길을 따라 앞쪽으로 순간이동.
	 * 귀신이 "스르륵" 나타나는 느낌. 0 이면 끔
	 */
	// 기획 확정(2026-12-13, 사용자 위임): 3초 못 나아가면 4m 앞으로
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "0"))
	float StuckBlinkSeconds = 3.f;

	/** 걸렸을 때 길을 따라 이만큼(cm) 앞으로 순간이동 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "0"))
	float StuckBlinkDistance = 400.f;

	/** 걸려서 순간이동했을 때 (연출·소리 연결용) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|Sister")
	void OnStuckBlink(FVector From, FVector To);

	/** 이 태그가 붙은 액터(문)는 통과한다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI")
	FName PassThroughTag = TEXT("ChukDoor");

	/** BP 이름에 이 글자가 들어간 액터(문)도 통과한다. 예: BP_Door1, BP_DoorB */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI")
	TArray<FString> PassThroughClassKeywords = { TEXT("BP_Door") };

	/** 통과할 문을 다시 찾는 간격 (초). 맵 일부가 나중에 불러와져도 문을 놓치지 않게 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "0.5"))
	float PassThroughRefreshInterval = 2.f;

	/** 계속 반복할 애니메이션 (지금은 달리기 하나) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI")
	TObjectPtr<UAnimationAsset> RunAnimation = nullptr;

	/** Run Animation 이 원래 속도(1배)로 보일 때의 이동 속도 (cm/s). 느리게 걸으면 애니메이션도 느려진다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|AI", meta = (ClampMin = "1"))
	float RunAnimReferenceSpeed = 400.f;

	/** Sound Attenuation 을 비워 두면 이 거리(cm)까지 소리가 들린다 (가까울수록 크게) */
	// TODO(기획 확인): 자매 소리가 들리는 거리 (기획 요청으로 30m → 15m 로 줄임)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sister|Sound", meta = (ClampMin = "0"))
	float SoundFalloffDistance = 1500.f;

	/** AI 켜기/끄기 */
	UFUNCTION(BlueprintCallable, Category = "Chuk|Sister|AI")
	void SetAIActive(bool bActive);

	/** 켜면 거리·숨기와 상관없이 항상 추격 (최종 추격전) */
	UFUNCTION(BlueprintCallable, Category = "Chuk|Sister|AI")
	void SetForceChase(bool bForce);

	/** Duration 초 동안 속도를 Multiplier 배로 (방해 공격 "거리 감소") */
	UFUNCTION(BlueprintCallable, Category = "Chuk|Sister|AI")
	void StartDash(float Multiplier, float Duration);

	UFUNCTION(BlueprintPure, Category = "Chuk|Sister|AI")
	bool IsChasing() const { return bChasing; }

	/** 추격 시작 (소리·연출 연결용) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|Sister")
	void OnChaseStarted();

	/** 추격 끝 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|Sister")
	void OnChaseEnded();

	/** 플레이어를 잡았을 때 (게임 오버 직전) */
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
	/** bOutBlockedByDoor: 시야를 막은 게 닫힌 문(자매가 통과하는 문)이면 true */
	bool HasLineOfSightTo(const APawn* Player, bool* bOutBlockedByDoor = nullptr) const;
	/** 길을 못 찾아 직진할 때, 이만큼(cm) 앞에 걸을 수 있는 땅이 있는지 확인 */
	float DirectMoveProbeDistance = 100.f;

	FVector ProgressAnchor = FVector::ZeroVector;
	float NoProgressTime = 0.f;
	bool TryStuckBlink(APawn* Player);

	float StuckTime = 0.f;
	bool bDirectMove = false;

	void SetChasing(bool bNewChasing);
	bool CanCatch(const APawn* Player) const;
	void ApplyLook();
	void MoveTowards(APawn* Player, bool bPlayerHidden, float DeltaSeconds);

	FTimerHandle NextSoundTimer;
	FTimerHandle PassThroughTimer;

	/** 통과할 문을 찾아 캡슐 충돌에서 뺀다 */
	void RefreshPassThroughActors();
	bool IsPassThroughActor(const AActor* Actor) const;
	bool bSoundsRunning = false;

	void PlayNextSound();

	UFUNCTION()
	void HandleSoundFinished();
};
