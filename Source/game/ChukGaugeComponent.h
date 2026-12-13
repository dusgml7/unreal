#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/EngineTypes.h"
#include "ChukGaugeComponent.generated.h"

class AChukSisterBase;
class UAudioComponent;
class USoundBase;

UENUM(BlueprintType)
enum class EChukGaugeType : uint8
{
	None	UMETA(DisplayName = "없음 (재생 안 함)"),
	Fear	UMETA(DisplayName = "공포"),
	Sanity	UMETA(DisplayName = "정신력")
};

USTRUCT(BlueprintType)
struct FChukGaugeSoundSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	TObjectPtr<USoundBase> Sound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	EChukGaugeType LinkedGauge = EChukGaugeType::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	float StartValue = -1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	TArray<float> VolumeByStage = { 0.f, 0.4f, 0.7f, 1.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	TArray<float> PitchByStage = { 1.0f, 1.0f, 1.2f, 1.5f };
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FChukGaugeValueChanged, float, NewValue);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FChukGaugeStageChanged, int32, Stage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FChukGaugeEvent);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FChukRunExhaustedChanged, bool, bExhausted);

UCLASS(ClassGroup = (Chuk), meta = (BlueprintSpawnableComponent, DisplayName = "Chuk Gauge"))
class GAME_API UChukGaugeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UChukGaugeComponent();

	// TODO(기획 확인): 공포 상승 속도
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Fear", meta = (ClampMin = "0"))
	float FearRisePerSecond = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Fear", meta = (ClampMin = "1"))
	float DarkFearRiseMultiplier = 1.5f;

	// TODO(기획 확인): "일정 시간 직시" 의 일정 시간
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Fear", meta = (ClampMin = "0"))
	float GazeTimeBeforeFearRise = 0.f;

	// TODO(기획 확인): 공포 게이지가 시간이 지나면 저절로 회복되는지
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Fear", meta = (ClampMin = "0"))
	float FearRecoveryPerSecond = 0.f;

	// TODO(기획 확인): 직시 판정 각도
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Fear", meta = (ClampMin = "1", ClampMax = "90"))
	float GazeHalfAngleDegrees = 30.f;

	// TODO(기획 확인): 직시 판정 최대 거리
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Fear", meta = (ClampMin = "0"))
	float GazeMaxDistance = 3000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Fear")
	TEnumAsByte<ECollisionChannel> GazeTraceChannel = ECC_Visibility;

	// TODO(기획 확인): 공포 단계 경계값
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Fear")
	TArray<float> FearStageThresholds = { 33.f, 66.f, 100.f };

	// TODO(기획 확인): 정신력 감소 속도
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sanity", meta = (ClampMin = "0"))
	float SanityDrainPerSecond = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sanity", meta = (ClampMin = "1"))
	float DarkSanityDrainMultiplier = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Darkness", meta = (ClampMin = "0.1"))
	float DarknessTickInterval = 3.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Darkness", meta = (ClampMin = "0"))
	float DarknessSanityLoss = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Darkness", meta = (ClampMin = "0"))
	float DarknessFearGain = 1.f;

	// TODO(기획 확인): "일정 시간 들으면" 의 일정 시간
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sanity", meta = (ClampMin = "0"))
	float HearTimeBeforeSanityDrain = 0.f;

	// TODO(기획 확인): 정신력 게이지가 시간이 지나면 저절로 회복되는지
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sanity", meta = (ClampMin = "0"))
	float SanityRecoveryPerSecond = 0.f;

	// TODO(기획 확인): 기본 감소 속도 (지금은 임시로 1초에 0.2 → 약 8분 20초면 0. 공포 상승과 같은 속도)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sanity", meta = (ClampMin = "0"))
	float PassiveSanityDrainPerSecond = 0.2f;

	// TODO(기획 확인): 공포 기본 상승 속도 (지금은 임시로 정신력 감소와 같은 1초에 0.2)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Fear", meta = (ClampMin = "0"))
	float PassiveFearRisePerSecond = 0.2f;

	// TODO(기획 확인): 정신력 단계 경계값
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sanity")
	TArray<float> SanityStageThresholds = { 66.f, 33.f, 0.f };

	// TODO(기획 확인): 단계별 속도 감소량
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sanity")
	TArray<float> SanitySpeedMultipliers = { 1.0f, 0.85f, 0.7f, 0.5f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sanity")
	bool bApplySpeedToCharacter = true;

	// TODO(기획 확인): 달리기 속도
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Run", meta = (ClampMin = "1"))
	float RunSpeedMultiplier = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Run", meta = (ClampMin = "0", ClampMax = "100"))
	float RunDisabledSanityThreshold = 0.f;
	// TODO(기획 확인): 달리기에 스태미나 제한이 있는지, 달리면 자매가 소리를 듣는지

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Run", meta = (ClampMin = "1"))
	float MaxRunStamina = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Run", meta = (ClampMin = "0"))
	float RunStaminaDrainPerSecond = 10.f;

	// 켜면 최종 추격전(유물을 다 모은 뒤)부터는 달려도 달리기 게이지가 줄지 않음 (가득 찬 채로 유지)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Run")
	bool bUnlimitedRunInFinalChase = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Run", meta = (ClampMin = "0"))
	float RunStaminaRecoveryPerSecond = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Run", meta = (ClampMin = "0"))
	float RunExhaustRecoverThreshold = 50.f;

	// TODO(기획 확인): 웅크리기 이동 속도, 웅크리면 자매에게 덜 들키는지
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Crouch", meta = (ClampMin = "0"))
	float CrouchSpeedMultiplier = 0.5f;

	// TODO(기획 확인): 심장 소리를 어느 게이지에 붙일지, 단계별 볼륨·빠르기
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sound")
	FChukGaugeSoundSettings HeartbeatSound;

	// TODO(기획 확인): 숨소리를 어느 게이지에 붙일지, 단계별 볼륨·빠르기
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sound")
	FChukGaugeSoundSettings BreathSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Target", meta = (ClampMin = "0.1"))
	float TargetRefreshInterval = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Gauge")
	bool bFreezeBeforeTimerStarts = true;

	UFUNCTION(BlueprintPure, Category = "Chuk|Gauge")
	bool AreGaugesFrozen() const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Debug")
	bool bShowDebugText = false;

	// 켜면 방 그래프 BFS 칸 수로 소리 크기(정신력 감소 배율)를 정한다. 끄거나 방 그래프가 없으면 직선거리만
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Algorithm")
	bool bUseRoomBFSHearing = true;

	// TODO(기획 확인): 칸 수별 정신력 감소 배율 [0칸, 1칸, 2칸 ...], 목록보다 멀면 0 (못 들음)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Algorithm")
	TArray<float> HearingHopMultipliers = { 1.f, 0.6f, 0.3f };

	// 이 칸 수 이하(같은 방·이웃 방)에서는 직선거리(자매 Hearing Radius)도 함께 본다
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Algorithm", meta = (ClampMin = "0"))
	int32 HearingDistanceCheckMaxHops = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Debug")
	bool bDrawAlgorithmDebug = false;

	// 이 자매 소리의 정신력 감소 배율 (0 = 못 들음). 숨는 곳 소리 차단은 따로 적용
	UFUNCTION(BlueprintCallable, Category = "Chuk|Algorithm")
	float GetHearingFactor(const AChukSisterBase* Sister, int32& OutHops) const;

	UFUNCTION(BlueprintPure, Category = "Chuk|Algorithm")
	float GetHearingMultiplier() const { return HearingMultiplier; }

	UPROPERTY(BlueprintAssignable, Category = "Chuk|Events")
	FChukGaugeValueChanged OnFearChanged;

	UPROPERTY(BlueprintAssignable, Category = "Chuk|Events")
	FChukGaugeValueChanged OnSanityChanged;

	UPROPERTY(BlueprintAssignable, Category = "Chuk|Events")
	FChukGaugeValueChanged OnRunStaminaChanged;

	UPROPERTY(BlueprintAssignable, Category = "Chuk|Events")
	FChukRunExhaustedChanged OnRunExhaustedChanged;

	// TODO(기획 확인): 공포 단계별 효과(화면 효과 등)
	UPROPERTY(BlueprintAssignable, Category = "Chuk|Events")
	FChukGaugeStageChanged OnFearStageChanged;

	UPROPERTY(BlueprintAssignable, Category = "Chuk|Events")
	FChukGaugeStageChanged OnSanityStageChanged;

	UPROPERTY(BlueprintAssignable, Category = "Chuk|Events")
	FChukGaugeEvent OnFearMaxed;

	UPROPERTY(BlueprintAssignable, Category = "Chuk|Events")
	FChukGaugeEvent OnSanityDepleted;

	UFUNCTION(BlueprintCallable, Category = "Chuk|Gauge")
	void AddFear(float Amount);

	UFUNCTION(BlueprintCallable, Category = "Chuk|Gauge")
	void AddSanity(float Amount);

	UFUNCTION(BlueprintCallable, Category = "Chuk|Gauge")
	void SetFear(float NewFear) { SetFearInternal(NewFear); }

	UFUNCTION(BlueprintCallable, Category = "Chuk|Gauge")
	void SetSanity(float NewSanity) { SetSanityInternal(NewSanity); }

	UFUNCTION(BlueprintPure, Category = "Chuk|Gauge")
	float GetFear() const { return Fear; }

	UFUNCTION(BlueprintPure, Category = "Chuk|Gauge")
	float GetSanity() const { return Sanity; }

	UFUNCTION(BlueprintPure, Category = "Chuk|Gauge")
	int32 GetFearStage() const { return FearStage; }

	UFUNCTION(BlueprintPure, Category = "Chuk|Gauge")
	int32 GetSanityStage() const { return SanityStage; }

	UFUNCTION(BlueprintPure, Category = "Chuk|Gauge")
	float GetSpeedMultiplier() const;

	UFUNCTION(BlueprintCallable, Category = "Chuk|Run")
	void SetRunning(bool bRun);

	UFUNCTION(BlueprintPure, Category = "Chuk|Run")
	bool IsRunning() const { return bRunning && CanRun(); }

	UFUNCTION(BlueprintPure, Category = "Chuk|Run")
	bool CanRun() const
	{
		const bool bSanityOk = RunDisabledSanityThreshold <= 0.f || Sanity >= RunDisabledSanityThreshold;
		return bSanityOk && !bRunExhausted && RunBlockedRemaining <= 0.f;
	}

	UFUNCTION(BlueprintCallable, Category = "Chuk|Run")
	void BlockRunFor(float Seconds) { RunBlockedRemaining = FMath::Max(RunBlockedRemaining, Seconds); }

	UFUNCTION(BlueprintPure, Category = "Chuk|Run")
	float GetRunStaminaPercent() const { return MaxRunStamina > 0.f ? RunStamina / MaxRunStamina : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Chuk|Run")
	bool IsRunExhausted() const { return bRunExhausted; }

	UFUNCTION(BlueprintPure, Category = "Chuk|Gauge")
	bool IsInDarkness() const;

	UFUNCTION(BlueprintPure, Category = "Chuk|Gauge")
	bool IsLookingAtSister() const { return bLookingAtSister; }

	UFUNCTION(BlueprintPure, Category = "Chuk|Gauge")
	bool IsHearingSister() const { return bHearingSister; }

	UFUNCTION(BlueprintCallable, Category = "Chuk|Gauge")
	void SetSightBlocked(bool bBlocked) { bSightBlocked = bBlocked; }

	UFUNCTION(BlueprintCallable, Category = "Chuk|Gauge")
	void SetSoundBlocked(bool bBlocked) { bSoundBlocked = bBlocked; }

	static constexpr float MaxGaugeValue = 100.f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	float Fear = 0.f;
	float Sanity = MaxGaugeValue;
	int32 FearStage = 0;
	int32 SanityStage = 0;

	bool bFearMaxedFired = false;
	bool bSanityDepletedFired = false;

	bool bLookingAtSister = false;
	bool bHearingSister = false;
	float HearingMultiplier = 0.f;
	bool bSightBlocked = false;
	bool bSoundBlocked = false;

	float LookTime = 0.f;
	float HearTime = 0.f;

	TArray<TWeakObjectPtr<AChukSisterBase>> CachedSisters;
	float TimeSinceTargetRefresh = 0.f;

	float BaseWalkSpeed = -1.f;

	bool bRunning = false;
	float RunStamina = 100.f;
	bool bRunExhausted = false;
	float RunBlockedRemaining = 0.f;

	float DarknessTime = 0.f;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> HeartbeatAudio;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> BreathAudio;

	void RefreshSisters();
	bool CanSee(const AChukSisterBase* Sister) const;
	bool CanHear(const AChukSisterBase* Sister) const;

	void SetFearInternal(float NewFear);
	void SetSanityInternal(float NewSanity);
	void UpdateStages();
	void ApplySpeed();

	int32 GetStageOf(EChukGaugeType Gauge) const;
	UAudioComponent* CreateGaugeAudio(const FChukGaugeSoundSettings& Settings);
	void UpdateGaugeSound(UAudioComponent* Audio, const FChukGaugeSoundSettings& Settings);

	UFUNCTION()
	void HandleHeartbeatFinished();

	UFUNCTION()
	void HandleBreathFinished();

	void DrawDebugText() const;
};
