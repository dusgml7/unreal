// 축영(逐影) - 게임 중에만 레벨을 손보는 액터

#include "ChukLevelTweaks.h"

#include "ChukHideSpot.h"
#include "ChukPlayArea.h"
#include "RelicActor.h"
#include "RelicManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Character.h"
#include "Engine/StaticMeshActor.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/OverlapResult.h"
#include "TimerManager.h"

AChukLevelTweaks::AChukLevelTweaks()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

bool AChukLevelTweaks::NameMatches(const FString& Name, const TArray<FString>& Keywords)
{
	for (const FString& Keyword : Keywords)
	{
		if (!Keyword.IsEmpty() && Name.Contains(Keyword))
		{
			return true;
		}
	}
	return false;
}

void AChukLevelTweaks::AddLamp(const FBox& Bounds)
{
	UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetupAttachment(GetRootComponent());
	Light->RegisterComponent();
	const FVector Location = Bounds.GetCenter() + FVector(0.f, 0.f, Bounds.GetExtent().Z * LampHeightOffset);
	Light->SetWorldLocation(Location);
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(LampIntensity);
	Light->SetLightColor(LampColor);
	Light->SetAttenuationRadius(LampRadius);
	Light->SetCastShadows(bLampCastShadows);
}

void AChukLevelTweaks::BeginPlay()
{
	Super::BeginPlay();

	// 팀원 BP 의 빈 Reader 변수 채우기: 바로 한 번 + 캐릭터가 바뀔 때(부활 등)를 위해 1초마다
	FillEmptyReaders();
	ClearPassages();
	if (bFallRescue)
	{
		GetWorldTimerManager().SetTimer(FallRescueTimer, this, &AChukLevelTweaks::CheckFallRescue, 0.25f, true);
	}
	GetWorldTimerManager().SetTimer(ReaderFixTimer, this, &AChukLevelTweaks::FillEmptyReaders, 1.f, true);

	int32 LampCount = 0;
	int32 PassCount = 0;
	TArray<FBox> GateBoxes;
	TArray<UStaticMeshComponent*> NeighborCandidates;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		TArray<UStaticMeshComponent*> Meshes;
		It->GetComponents<UStaticMeshComponent>(Meshes);
		for (UStaticMeshComponent* Mesh : Meshes)
		{
			const UStaticMesh* StaticMesh = Mesh ? Mesh->GetStaticMesh() : nullptr;
			if (!StaticMesh)
			{
				continue;
			}
			const FString MeshName = StaticMesh->GetName();

			if (NameMatches(MeshName, LampMeshKeywords))
			{
				if (const UInstancedStaticMeshComponent* Ism = Cast<UInstancedStaticMeshComponent>(Mesh))
				{
					for (int32 Index = 0; Index < Ism->GetInstanceCount(); ++Index)
					{
						FTransform Xform;
						if (Ism->GetInstanceTransform(Index, Xform, true))
						{
							AddLamp(StaticMesh->GetBounds().GetBox().TransformBy(Xform));
							++LampCount;
						}
					}
				}
				else
				{
					AddLamp(Mesh->Bounds.GetBox());
					++LampCount;
				}
			}

			if (NameMatches(MeshName, PassThroughMeshKeywords))
			{
				// 플레이 구역 경계에 있는 문(밖으로 나가는 문)은 그대로 막아 둔다
				if (const AChukPlayArea* Area = AChukPlayArea::Find(this))
				{
					if (Area->bLockExitDoors && Area->CrossesBoundary(Mesh->Bounds.GetBox()))
					{
						UE_LOG(LogTemp, Log, TEXT("[ChukLevelTweaks] 구역 경계라 막아 둔 문틀: %s"), *It->GetActorNameOrLabel());
						continue;
					}
				}
				Mesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
				Mesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
				Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
				Mesh->SetCanEverAffectNavigation(false);
				GateBoxes.Add(Mesh->Bounds.GetBox());
				++PassCount;
			}
			else if (NameMatches(MeshName, PassThroughNeighborKeywords) && !Mesh->IsA<UInstancedStaticMeshComponent>())
			{
				NeighborCandidates.Add(Mesh);
			}
		}
	}
	// 문틀 가운데를 감싸는 지붕 조각도 통과 (지붕 충돌 상자가 문 구멍까지 내려와 막는 경우)
	int32 NeighborCount = 0;
	for (UStaticMeshComponent* Mesh : NeighborCandidates)
	{
		const FBox MeshBox = Mesh->Bounds.GetBox();
		for (const FBox& Gate : GateBoxes)
		{
			const FVector Center = Gate.GetCenter();
			if (MeshBox.ExpandBy(10.f).IsInsideXY(Center) && MeshBox.Min.Z < Gate.Max.Z)
			{
				Mesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
				Mesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
				Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
				++NeighborCount;
				break;
			}
		}
	}
	UE_LOG(LogTemp, Log, TEXT("[ChukLevelTweaks] 등 불빛 %d 개, 통과 문틀 %d 개, 문 지붕 %d 개"), LampCount, PassCount, NeighborCount);

	if (DefaultHideViewMaterial)
	{
		for (TActorIterator<AChukHideSpot> HideIt(GetWorld()); HideIt; ++HideIt)
		{
			if (!HideIt->HiddenViewMaterial)
			{
				HideIt->HiddenViewMaterial = DefaultHideViewMaterial;
			}
		}
	}

	if (bClearDoorwayBlockers)
	{
		// 문 BP 가 다 불러와진 뒤에 (레벨 인스턴스 포함)
		GetWorldTimerManager().SetTimer(DoorwayTimer, this, &AChukLevelTweaks::ClearDoorwayBlockers, 0.3f, false);
	}
}

bool AChukLevelTweaks::IsDoorActor(const AActor* Actor) const
{
	if (!Actor)
	{
		return false;
	}
	if (Actor->ActorHasTag(TEXT("ChukDoor")))
	{
		return true;
	}
	const FString ClassName = Actor->GetClass()->GetName();
	return NameMatches(ClassName, DoorClassKeywords) || ClassName.Contains(TEXT("ChukSwingPanel"));
}

void AChukLevelTweaks::ClearDoorwayBlockers()
{
	int32 Doors = 0;
	int32 Cleared = 0;
	TSet<UPrimitiveComponent*> Done;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* Door = *It;
		const FString ClassName = Door->GetClass()->GetName();
		if (!NameMatches(ClassName, DoorClassKeywords))
		{
			continue;
		}
		++Doors;

		// 문은 자매 길찾기를 막지 않음 (자매는 문을 통과)
		TArray<UPrimitiveComponent*> DoorPrims;
		Door->GetComponents<UPrimitiveComponent>(DoorPrims);
		for (UPrimitiveComponent* Prim : DoorPrims)
		{
			Prim->SetCanEverAffectNavigation(false);
		}

		// 문짝 모형 가운데 (상자 트리거 등은 빼고 실제 모형만)
		FBox DoorBox(ForceInit);
		TArray<UStaticMeshComponent*> DoorMeshes;
		Door->GetComponents<UStaticMeshComponent>(DoorMeshes);
		for (const UStaticMeshComponent* M : DoorMeshes)
		{
			if (M->GetStaticMesh())
			{
				DoorBox += M->Bounds.GetBox();
			}
		}
		if (!DoorBox.IsValid)
		{
			continue;
		}

		// 닫힌 문짝 안쪽(가장자리 빼고 60%)과 겹치면서 몸을 막는 다른 조각 = 문 구멍을 막는 조각
		TArray<FOverlapResult> Overlaps;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(ChukDoorway), false, Door);
		const FVector Half = DoorBox.GetExtent() * 0.6f;
		GetWorld()->OverlapMultiByChannel(Overlaps, DoorBox.GetCenter(), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeBox(FVector(FMath::Max(Half.X, 10.f), FMath::Max(Half.Y, 10.f), Half.Z)), Params);
		for (const FOverlapResult& Overlap : Overlaps)
		{
			UStaticMeshComponent* Blocker = Cast<UStaticMeshComponent>(Overlap.GetComponent());
			AActor* BlockerOwner = Blocker ? Blocker->GetOwner() : nullptr;
			if (!Blocker || Done.Contains(Blocker) || Blocker->IsA<UInstancedStaticMeshComponent>() || !BlockerOwner || IsDoorActor(BlockerOwner)
				|| Blocker->GetCollisionResponseToChannel(ECC_Pawn) != ECR_Block)
			{
				continue;
			}
			// 붙어 있는 부모가 문이면(문짝 조각) 건너뜀
			if (BlockerOwner->GetAttachParentActor() && IsDoorActor(BlockerOwner->GetAttachParentActor()))
			{
				continue;
			}
			// 바닥·지붕·인방(문 위 가로대)은 건드리지 않음: 문 가운데 높이를 위아래로 걸쳐 있는 조각(문틀·벽)만
			const FBox BlockerBox = Blocker->Bounds.GetBox();
			const float DoorMidZ = DoorBox.GetCenter().Z;
			if (BlockerBox.Min.Z > DoorBox.Min.Z + 40.f || BlockerBox.Max.Z < DoorMidZ + 30.f)
			{
				continue;
			}
			const FVector Ext = Blocker->Bounds.BoxExtent;
			if (FMath::Max(Ext.X, Ext.Y) > MaxBlockerHalfSize)
			{
				UE_LOG(LogTemp, Warning, TEXT("[ChukLevelTweaks] 문 %s 를 막는 %s 가 너무 커서 그대로 둠"), *Door->GetActorNameOrLabel(), *BlockerOwner->GetActorNameOrLabel());
				continue;
			}
			Blocker->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
			Blocker->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
			Blocker->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
			Blocker->SetCanEverAffectNavigation(false);
			Done.Add(Blocker);
			++Cleared;
		}
	}
	UE_LOG(LogTemp, Log, TEXT("[ChukLevelTweaks] 문 BP %d 개 검사, 문 자리를 막던 조각 %d 개 통과시킴"), Doors, Cleared);
}

void AChukLevelTweaks::CheckFallRescue()
{
	for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
	{
		ACharacter* Character = *It;
		const UCharacterMovementComponent* Move = Character->GetCharacterMovement();
		if (!Move)
		{
			continue;
		}
		const FVector Location = Character->GetActorLocation();
		if (Location.Z < FallRescueZ)
		{
			if (const FVector* Safe = SafeLocations.Find(Character))
			{
				Character->GetCharacterMovement()->StopMovementImmediately();
				Character->SetActorLocation(*Safe, false, nullptr, ETeleportType::TeleportPhysics);
				UE_LOG(LogTemp, Warning, TEXT("[ChukLevelTweaks] %s 이(가) 맵 아래로 떨어져 (%.0f, %.0f) 로 되돌림"),
					*Character->GetActorNameOrLabel(), Safe->X, Safe->Y);
			}
			continue;
		}
		if (Move->IsMovingOnGround())
		{
			SafeLocations.Add(Character, Location + FVector(0.f, 0.f, 20.f));
		}
	}
}

void AChukLevelTweaks::ClearPassages()
{
	if (bPassagesCleared || PassageBoxes.Num() == 0)
	{
		return;
	}
	int32 Cleared = 0;
	for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
	{
		UStaticMeshComponent* Comp = It->GetStaticMeshComponent();
		if (!Comp)
		{
			continue;
		}
		const FString Names = It->GetName() + TEXT(" ") + GetNameSafe(Comp->GetStaticMesh());
		if (!NameMatches(Names, PassageClearKeywords))
		{
			continue;
		}
		const FBox Bounds = Comp->Bounds.GetBox();
		const bool bInBox = PassageBoxes.ContainsByPredicate([&Bounds](const FBox& Box) { return Box.IsValid && Box.Intersect(Bounds); });
		if (!bInBox)
		{
			continue;
		}
		Comp->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		Comp->SetCanEverAffectNavigation(false);
		++Cleared;
	}
	if (Cleared > 0)
	{
		bPassagesCleared = true; // 레벨 인스턴스가 늦게 뜰 수 있어 찾을 때까지 1초마다 다시 시도
		UE_LOG(LogTemp, Log, TEXT("[ChukLevelTweaks] 통로를 막던 난간 충돌 %d 개 끔"), Cleared);
	}
}

void AChukLevelTweaks::FixRelicManagers()
{
	if (bRelicsFixed || FallbackFirstRelicClasses.Num() == 0)
	{
		return;
	}
	for (TActorIterator<ARelicManager> It(GetWorld()); It; ++It)
	{
		bRelicsFixed = true;
		const bool bEmpty = !It->FirstRelicClasses.ContainsByPredicate([](const TSubclassOf<ARelicActor>& C) { return C.Get() != nullptr; });
		if (bEmpty)
		{
			It->FirstRelicClasses = FallbackFirstRelicClasses;
			It->AssignRelics();
			UE_LOG(LogTemp, Log, TEXT("[ChukLevelTweaks] 유물 관리자 처음 유물 목록이 비어 있어 %d 종류로 채우고 다시 숨김"), FallbackFirstRelicClasses.Num());
		}
	}
}

void AChukLevelTweaks::FillEmptyReaders()
{
	// 1초마다 불리므로 늦게 로드되는 레벨 인스턴스 속 유물 관리자도 여기서 고친다
	FixRelicManagers();
	ClearPassages();

	if (ReaderFixClassKeywords.Num() == 0 || ReaderFixPropertyNames.Num() == 0)
	{
		return;
	}
	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Player)
	{
		return;
	}
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* Actor = *It;
		if (!NameMatches(Actor->GetClass()->GetName(), ReaderFixClassKeywords))
		{
			continue;
		}
		for (const FName& PropName : ReaderFixPropertyNames)
		{
			FObjectPropertyBase* Prop = FindFProperty<FObjectPropertyBase>(Actor->GetClass(), PropName);
			if (!Prop || !Player->IsA(Prop->PropertyClass))
			{
				continue;
			}
			UObject* Current = Prop->GetObjectPropertyValue_InContainer(Actor);
			if (!IsValid(Current))
			{
				Prop->SetObjectPropertyValue_InContainer(Actor, Player);
			}
		}
	}
}
