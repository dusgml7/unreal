#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "ChukItemTypes.generated.h"

class UTexture2D;
class UStaticMesh;

UENUM(BlueprintType)
enum class EChukItemEffect : uint8
{
	None			UMETA(DisplayName = "효과 없음"),
	RecoverFear		UMETA(DisplayName = "공포 회복 (공포 -효과량)"),
	RecoverSanity	UMETA(DisplayName = "정신력 회복 (정신력 +효과량)"),
	WorsenSanity	UMETA(DisplayName = "정신력 악화 (정신력 -효과량)"),
	RelightLantern	UMETA(DisplayName = "등불 다시 밝히기"),
	Lantern			UMETA(DisplayName = "등불 (시간제, 사용 안 함)"),
	Diary			UMETA(DisplayName = "일기 (읽기)")
};

USTRUCT(BlueprintType)
struct FChukItemData : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	TObjectPtr<UTexture2D> Icon = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	EChukItemEffect Effect = EChukItemEffect::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	float EffectAmount = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item", meta = (ClampMin = "0"))
	int32 MaxUses = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	bool bApplyOnPickup = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Held")
	TObjectPtr<UStaticMesh> HeldMesh = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Held")
	TSubclassOf<AActor> HeldActorClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Held")
	FName HeldUseEventName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Held")
	FTransform HeldOffset = FTransform::Identity;
};

USTRUCT(BlueprintType)
struct FChukInventorySlot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FName ItemId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	int32 RemainingUses = 0;

	// 인벤토리에 처음 들어온 순서 (정렬 기준)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Item")
	int32 PickupOrder = 0;
};

UENUM(BlueprintType)
enum class EChukSlotSortMode : uint8
{
	PickupRule		UMETA(DisplayName = "등불 → 기본 아이템 → 주운 순서"),
	RemainingUses	UMETA(DisplayName = "남은 사용 횟수 많은 순")
};

USTRUCT(BlueprintType)
struct FChukDiaryData : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Diary")
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Diary")
	FText Writer;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Diary")
	FText RelatedRelic;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Diary", meta = (MultiLine = "true"))
	FText Body;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Diary")
	TObjectPtr<UTexture2D> PaperImage = nullptr;
};
