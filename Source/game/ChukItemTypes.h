// 축영(逐影) - 아이템 데이터 정의

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "ChukItemTypes.generated.h"

class UTexture2D;
class UStaticMesh;

/** 아이템 효과 종류 */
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

/**
 * 아이템 한 종류의 데이터. DataTable 의 한 줄(Row)이 된다.
 * Row Name = 아이템 ID (예: item_lantern, item_fan, item_bell, item_talisman, item_oillamp, item_diary, item_deadmouse, item_strawdoll)
 *
 * ■ DataTable 만드는 법
 *   docs/data/DT_ChukItems.csv 를 Content Browser 에 끌어다 놓고 Row Type 으로 "ChukItemData" 선택.
 */
USTRUCT(BlueprintType)
struct FChukItemData : public FTableRowBase
{
	GENERATED_BODY()

	/** 화면에 보이는 이름 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FText DisplayName;

	/** 아이템 창에 보이는 아이콘 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	TObjectPtr<UTexture2D> Icon = nullptr;

	/** 효과 종류 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	EChukItemEffect Effect = EChukItemEffect::None;

	/** 효과량 (게이지를 얼마나 회복/악화시키는지) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	float EffectAmount = 0.f;

	/** 최대 사용 횟수. 0 = 횟수 제한 없음 (등불, 일기) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item", meta = (ClampMin = "0"))
	int32 MaxUses = 1;

	/** 켜면 인벤토리에 넣지 않고 바로 효과 적용 (쥐 사체, 제웅 — ChukSightHazard 로 보는 순간 적용) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	bool bApplyOnPickup = false;

	/** 손에 들었을 때 보이는 3D 모델 (캐릭터의 Chuk Held Item 컴포넌트에 표시). 비워 두면 손에 아무것도 안 보임 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Held")
	TObjectPtr<UStaticMesh> HeldMesh = nullptr;

	/**
	 * 손에 들었을 때 붙일 블루프린트 (여러 부품으로 조립된 모델, 예: BP_Bell).
	 * 지정하면 Held Mesh 대신 이것을 손에 붙인다. 붙은 블루프린트는 충돌·물리가 꺼진다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Held")
	TSubclassOf<AActor> HeldActorClass;

	/**
	 * 아이템을 사용(R)할 때 손에 든 블루프린트(Held Actor Class)에서 실행할 이벤트 이름.
	 * 예: BP_Bell 의 DropBell → 쓸 때마다 방울이 하나씩 떨어짐. 비워 두면 아무것도 안 부름.
	 * 그 블루프린트 안에 이 이름의 Custom Event(입력값 없음)가 있어야 한다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Held")
	FName HeldUseEventName;

	/** 손 안에서의 위치·회전·크기 조절값 (Chuk Held Item 컴포넌트 기준) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Held")
	FTransform HeldOffset = FTransform::Identity;
};

/** 인벤토리 안의 아이템 한 칸 (게임 중 바뀌는 값) */
USTRUCT(BlueprintType)
struct FChukInventorySlot
{
	GENERATED_BODY()

	/** 아이템 ID (DataTable 의 Row Name) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FName ItemId;

	/** 남은 사용 횟수. 최대 횟수가 0(무제한)인 아이템은 의미 없음 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	int32 RemainingUses = 0;
};

/**
 * 일기(두루마리) 한 권의 내용. DataTable DT_ChukDiary 의 한 줄(Row)이 된다.
 * Row Name = 일기 아이템 ID (DT_ChukItems 의 Row Name 과 같게: Diary01, Diary02, Diary03, Diary04)
 *
 * ■ DataTable 만드는 법
 *   docs/data/DT_ChukDiary.csv 를 Content Browser 에 끌어다 놓고 Row Type 으로 "ChukDiaryData" 선택.
 *   본문은 DataTable 창에서 직접 고쳐도 된다 (줄바꿈 = Shift+Enter).
 * ■ 화면에 띄우는 것은 AChukPlayerController 가 자동으로 한다 (Diary Data Table / Diary Widget Class 지정).
 */
USTRUCT(BlueprintType)
struct FChukDiaryData : public FTableRowBase
{
	GENERATED_BODY()

	/** 제목 (예: 장화의 일기 1) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Diary")
	FText Title;

	/** 쓴 사람 (장화 / 홍련) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Diary")
	FText Writer;

	/** 관련 유품 (꽃신 / 노리개 / 댕기 / 비녀) — 표시용 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Diary")
	FText RelatedRelic;

	/** 본문 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Diary", meta = (MultiLine = "true"))
	FText Body;

	/** 두루마리 배경 그림 (비워 두면 위젯에 지정한 기본 그림 사용) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Diary")
	TObjectPtr<UTexture2D> PaperImage = nullptr;
};
