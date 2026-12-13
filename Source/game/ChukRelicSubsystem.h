#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ChukRelicSubsystem.generated.h"

UENUM(BlueprintType)
enum class EChukRelicType : uint8
{
	Kkotsin		UMETA(DisplayName = "꽃신"),
	Norigae		UMETA(DisplayName = "노리개"),
	Daenggi		UMETA(DisplayName = "댕기"),
	Binyeo		UMETA(DisplayName = "비녀")
};

// TODO(기획 확인): 유품 상태가 "미발견 / 발견 / 태움" 3가지인지, 2가지인지
UENUM(BlueprintType)
enum class EChukRelicState : uint8
{
	NotFound	UMETA(DisplayName = "미발견"),
	Found		UMETA(DisplayName = "발견"),
	Burned		UMETA(DisplayName = "태움")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FChukRelicStateChanged, EChukRelicType, Relic, EChukRelicState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FChukDifficultyIncreased, int32, Level);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FChukRelicEvent);

UCLASS()
class GAME_API UChukRelicSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "Chuk|Relic")
	FChukRelicStateChanged OnRelicStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Chuk|Relic")
	FChukDifficultyIncreased OnDifficultyIncreased;

	UPROPERTY(BlueprintAssignable, Category = "Chuk|Relic")
	FChukRelicEvent OnAllRelicsFound;

	UPROPERTY(BlueprintAssignable, Category = "Chuk|Relic")
	FChukRelicEvent OnAllRelicsBurned;

	UFUNCTION(BlueprintCallable, Category = "Chuk|Relic")
	bool FindRelic(EChukRelicType Relic);

	// TODO(기획 확인): 유품을 언제·어디서 태우는지 (찾자마자 / 특정 장소 / 최종 추격전 중)
	UFUNCTION(BlueprintCallable, Category = "Chuk|Relic")
	bool BurnRelic(EChukRelicType Relic);

	UFUNCTION(BlueprintPure, Category = "Chuk|Relic")
	EChukRelicState GetRelicState(EChukRelicType Relic) const;

	UFUNCTION(BlueprintPure, Category = "Chuk|Relic")
	int32 GetFoundCount() const;

	UFUNCTION(BlueprintPure, Category = "Chuk|Relic")
	int32 GetBurnedCount() const;

	UFUNCTION(BlueprintPure, Category = "Chuk|Relic")
	int32 GetDifficultyLevel() const { return GetFoundCount(); }

	UFUNCTION(BlueprintCallable, Category = "Chuk|Relic")
	void SetRelicState(EChukRelicType Relic, EChukRelicState NewState);

	UFUNCTION(BlueprintPure, Category = "Chuk|Relic")
	const TArray<EChukRelicType>& GetFoundOrder() const { return FoundOrder; }

	static constexpr int32 RelicCount = 4;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	EChukRelicState States[RelicCount] = { EChukRelicState::NotFound, EChukRelicState::NotFound, EChukRelicState::NotFound, EChukRelicState::NotFound };

	TArray<EChukRelicType> FoundOrder;

	void UpdateFoundOrder(EChukRelicType Relic, EChukRelicState NewState);
	void ResetPlayerHideCount();
};
