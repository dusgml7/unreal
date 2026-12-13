#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukLevelTweaks.generated.h"

UCLASS(Blueprintable)
class GAME_API AChukLevelTweaks : public AActor
{
	GENERATED_BODY()

public:
	AChukLevelTweaks();

	// TODO(기획 확인): 불을 켤 등 종류 (지금은 근정전 상자 모양 등 Lamp04 만)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Lamp")
	TArray<FString> LampMeshKeywords = { TEXT("SM_GJJ_Prop_Lamp04") };

	// TODO(기획 확인): 등 밝기·색·범위
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Lamp", meta = (ClampMin = "0"))
	float LampIntensity = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Lamp")
	FLinearColor LampColor = FLinearColor(1.f, 0.38f, 0.08f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Lamp", meta = (ClampMin = "10"))
	float LampRadius = 700.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Lamp")
	bool bLampCastShadows = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Lamp", meta = (ClampMin = "-1", ClampMax = "1"))
	float LampHeightOffset = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|PassThrough")
	TArray<FString> PassThroughMeshKeywords = { TEXT("SM_GNGS_DoorF") };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|PassThrough")
	TArray<FString> PassThroughNeighborKeywords = { TEXT("SM_GNGS_HG_Roof") };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Hide")
	TObjectPtr<UMaterialInterface> DefaultHideViewMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Doorway")
	bool bClearDoorwayBlockers = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Doorway")
	TArray<FString> DoorClassKeywords = { TEXT("BP_Door") };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Doorway", meta = (ClampMin = "50"))
	float MaxBlockerHalfSize = 450.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|BlueprintFix")
	TArray<FString> ReaderFixClassKeywords = { TEXT("BP_Scroll") };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|BlueprintFix")
	TArray<FName> ReaderFixPropertyNames = { TEXT("Reader") };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Passage")
	TArray<FBox> PassageBoxes = { FBox(FVector(15180.f, -36600.f, 80.f), FVector(15800.f, -36400.f, 220.f)) };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Passage")
	TArray<FString> PassageClearKeywords = { TEXT("Stonerailing") };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|FallRescue")
	bool bFallRescue = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|FallRescue")
	float FallRescueZ = -1000.f;

protected:
	virtual void BeginPlay() override;

private:
	static bool NameMatches(const FString& Name, const TArray<FString>& Keywords);
	void AddLamp(const FBox& Bounds);
	void ClearDoorwayBlockers();
	bool IsDoorActor(const AActor* Actor) const;
	FTimerHandle DoorwayTimer;
	FTimerHandle ReaderFixTimer;
	void FillEmptyReaders();
	TArray<TWeakObjectPtr<AActor>> ReaderActors;
	float FullScanUntil = 0.f;
	void ClearPassages();
	bool bPassagesCleared = false;
	void CheckFallRescue();
	FTimerHandle FallRescueTimer;
	TMap<TWeakObjectPtr<class ACharacter>, FVector> SafeLocations;
};
