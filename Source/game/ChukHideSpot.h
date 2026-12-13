#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukInteractable.h"
#include "ChukHideSpot.generated.h"

class UAnimationAsset;
class UArrowComponent;
class USkeletalMeshComponent;
class USoundBase;
class UStaticMeshComponent;
class UMaterialInterface;
class UMeshComponent;

UENUM(BlueprintType)
enum class EChukHideSpotType : uint8
{
	FoldingScreen	UMETA(DisplayName = "병풍 뒤"),
	Wardrobe		UMETA(DisplayName = "장롱"),
	UnderFloor		UMETA(DisplayName = "마루 밑"),
	RiceChest		UMETA(DisplayName = "뒤주"),
	Jar				UMETA(DisplayName = "항아리")
};

UCLASS(Blueprintable)
class GAME_API AChukHideSpot : public AActor, public IChukInteractable
{
	GENERATED_BODY()

public:
	AChukHideSpot();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Hide")
	EChukHideSpotType HideSpotType = EChukHideSpotType::Wardrobe;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Hide")
	bool bOverrideTypeDefaults = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Hide", meta = (EditCondition = "bOverrideTypeDefaults"))
	bool bCustomBlocksSight = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Hide", meta = (EditCondition = "bOverrideTypeDefaults"))
	bool bCustomBlocksSound = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Hide")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Hide")
	TObjectPtr<USkeletalMeshComponent> SkeletalMesh;

	// TODO(기획 확인): 들어갈 때·나올 때 문 연출 (지금은 들어가면 닫힘, 나오면 열림)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Hide|Effect")
	TObjectPtr<UAnimationAsset> EnterAnimation = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Hide|Effect")
	TObjectPtr<UAnimationAsset> ExitAnimation = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Hide|Effect")
	TObjectPtr<USoundBase> EnterSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Hide|Effect")
	TObjectPtr<USoundBase> ExitSound = nullptr;

	// TODO(기획 확인): 숨었을 때 은신처가 얼마나 투명해 보일지 (재질의 Opacity 로 조절)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Hide|Effect")
	TObjectPtr<UMaterialInterface> HiddenViewMaterial = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Hide|Effect")
	bool bHideModelWhenNoMaterial = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Hide")
	TObjectPtr<UArrowComponent> HidePoint;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Hide")
	TObjectPtr<UArrowComponent> ExitPoint;

	UFUNCTION(BlueprintPure, Category = "Chuk|Hide")
	bool BlocksSight() const;

	UFUNCTION(BlueprintPure, Category = "Chuk|Hide")
	bool BlocksSound() const;

	UFUNCTION(BlueprintPure, Category = "Chuk|Hide")
	static void GetTypeDefaults(EChukHideSpotType Type, bool& bOutBlocksSight, bool& bOutBlocksSound);

	FVector GetHideLocation() const;
	FVector GetExitLocation() const;

	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|Hide")
	void OnPlayerEntered(AActor* Player);

	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|Hide")
	void OnPlayerExited(AActor* Player);

	void NotifyPlayerEntered(AActor* Player);
	void NotifyPlayerExited(AActor* Player);

	virtual void Interact_Implementation(AActor* InteractingActor) override;

private:
	TMap<TWeakObjectPtr<UMeshComponent>, TArray<TObjectPtr<UMaterialInterface>>> SavedMaterials;

	void SetHiddenView(bool bHide);
};
