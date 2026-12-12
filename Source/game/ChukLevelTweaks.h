// 축영(逐影) - 구매 에셋·팀원 레벨을 고치지 않고 게임 중에만 손보는 액터 (등 불빛, 막힌 문틀 통과)

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukLevelTweaks.generated.h"

/**
 * 레벨에 하나만 놓으면 게임 시작 때 아래 두 가지를 해 준다.
 *
 * 1) 등(조명 모형)에 불빛 넣기
 *    - Lamp Mesh Keywords 에 들어간 이름의 모형(건물 묶음 BP 안 조각 포함) 가운데에 Point Light 를 만든다.
 *    - 밝기·색·범위는 Chuk|Lamp 에서 바꾼다.
 *
 * 2) 막힌 문틀 통과
 *    - Pass Through Mesh Keywords 에 들어간 이름의 모형(예: 담장 일각문 SM_GNGS_DoorF)은
 *      몸(Pawn)·카메라를 막지 않게 한다. 문틀 충돌이 문 구멍까지 통으로 막고 있을 때 쓴다.
 *
 * ■ 사용법: 레벨에 "Chuk Level Tweaks" 하나를 아무 데나 놓는다. (위치 상관없음)
 */
UCLASS(Blueprintable)
class GAME_API AChukLevelTweaks : public AActor
{
	GENERATED_BODY()

public:
	AChukLevelTweaks();

	// ===================== 등 불빛 =====================

	/** 이 글자가 이름에 들어간 모형에 불빛을 넣는다 */
	// TODO(기획 확인): 불을 켤 등 종류 (지금은 근정전 상자 모양 등 Lamp04 만)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Lamp")
	TArray<FString> LampMeshKeywords = { TEXT("SM_GJJ_Prop_Lamp04") };

	/** 밝기 (cd) */
	// TODO(기획 확인): 등 밝기·색·범위
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Lamp", meta = (ClampMin = "0"))
	float LampIntensity = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Lamp")
	FLinearColor LampColor = FLinearColor(1.f, 0.38f, 0.08f);

	/** 빛이 닿는 거리 (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Lamp", meta = (ClampMin = "10"))
	float LampRadius = 700.f;

	/** 그림자 (켜면 무거움) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Lamp")
	bool bLampCastShadows = false;

	/** 등 모형 가운데에서 위로 올릴 높이 비율 (0 = 가운데, 0.5 = 위쪽 끝과 가운데의 중간) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Lamp", meta = (ClampMin = "-1", ClampMax = "1"))
	float LampHeightOffset = 0.3f;

	// ===================== 막힌 문틀 통과 =====================

	/** 이 글자가 이름에 들어간 모형은 몸·카메라를 막지 않는다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|PassThrough")
	TArray<FString> PassThroughMeshKeywords = { TEXT("SM_GNGS_DoorF") };

	/** 위 문틀과 겹치는 모형 가운데 이 글자가 이름에 들어간 것(문 지붕 등)도 같이 통과시킨다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|PassThrough")
	TArray<FString> PassThroughNeighborKeywords = { TEXT("SM_GNGS_HG_Roof") };

	// ===================== 은신처 반투명 =====================

	/** 숨는 동안 은신처에 씌울 반투명 재질. 은신처(Chuk Hide Spot)에 따로 지정한 게 없으면 이걸 쓴다 (예: M_Chuk_HideGhost) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Hide")
	TObjectPtr<UMaterialInterface> DefaultHideViewMaterial;

	// ===================== 문 자리 막힘 풀기 =====================

	/** 켜면 문 BP 가운데를 막고 있는 문틀·벽 조각을 몸이 통과하게 한다 (문을 열어도 못 지나가는 문 고치기) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Doorway")
	bool bClearDoorwayBlockers = true;

	/** 이 글자가 클래스 이름에 들어간 액터를 문으로 본다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Doorway")
	TArray<FString> DoorClassKeywords = { TEXT("BP_Door") };

	/** 이보다 큰 조각(가로 반지름 cm)은 건물 전체 벽일 수 있어서 건드리지 않는다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Doorway", meta = (ClampMin = "50"))
	float MaxBlockerHalfSize = 450.f;

	// ===================== 팀원 블루프린트 빈 변수 채우기 =====================

	/**
	 * 이 글자가 클래스 이름에 들어간 액터(예: 두루마리 BP_Scroll)의 Reader 같은 "읽는 사람" 변수가
	 * 비어 있으면 플레이어 캐릭터로 채운다.
	 * (BP_Scroll 이 게임 시작 직후 비어 있는 Reader 를 읽어서 "Accessed None" 오류가 나던 것 해결)
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|BlueprintFix")
	TArray<FString> ReaderFixClassKeywords = { TEXT("BP_Scroll") };

	/** 채울 변수 이름 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|BlueprintFix")
	TArray<FName> ReaderFixPropertyNames = { TEXT("Reader") };

	/**
	 * 유물 관리자(RelicManager)의 "처음 유물 목록(First Relic Classes)"이 비어 있으면 이 목록으로 채우고 유물을 다시 숨긴다.
	 * (RelicManager 가 팀원 레벨 인스턴스 궐내각사 안에 있어 목록이 비면, 유물 3개가 모두 같은 종류로 나와
	 *  4개를 다 찾아도 최종 추격전이 시작되지 않던 문제 해결)
	 * 맵에서 꽃신·노리개·댕기 BP 를 넣어 두세요. 비녀는 RelicManager 의 Final Relic Class 가 맡는다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|BlueprintFix")
	TArray<TSubclassOf<class ARelicActor>> FallbackFirstRelicClasses;

	/**
	 * 이 상자(월드 좌표 Min~Max) 안에 걸친 낮은 난간 등은 캐릭터·자매가 지나갈 수 있게 충돌을 끈다 (게임 중에만, 원본 에셋은 그대로).
	 * 기본값: 경회루에서 화로 쪽 다리로 내려가는 입구 (돌난간 충돌이 입구를 막고 있었음)
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Passage")
	TArray<FBox> PassageBoxes = { FBox(FVector(15180.f, -36600.f, 80.f), FVector(15800.f, -36400.f, 220.f)) };

	/** 위 상자 안에서 이 글자가 이름(액터·메시)에 들어간 것만 충돌을 끈다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Passage")
	TArray<FString> PassageClearKeywords = { TEXT("Stonerailing") };

	/** 켜면 플레이어·자매가 맵 아래로 떨어졌을 때 마지막으로 서 있던 곳으로 되돌린다 (연못 바닥 구멍 등) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|FallRescue")
	bool bFallRescue = true;

	/** 이 높이(Z)보다 아래로 떨어지면 되돌린다 */
	// 기획 확정(2026-12-13, 기본값으로 위임): 높이 -1000 아래로 떨어지면 되돌림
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
	void FixRelicManagers();
	void ClearPassages();
	bool bPassagesCleared = false;
	void CheckFallRescue();
	FTimerHandle FallRescueTimer;
	TMap<TWeakObjectPtr<class ACharacter>, FVector> SafeLocations;
	bool bRelicsFixed = false;
};
