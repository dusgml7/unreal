// 축영(逐影) - 그냥 놓인 문·창살 모형을 E 로 여닫게 만드는 구역 (여닫이·미닫이)

#include "ChukSwingDoorArea.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "ChukInteractable.h"

// ===================== 문 한 짝 =====================

AChukSwingPanel::AChukSwingPanel()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Hinge")));
	GetRootComponent()->SetMobility(EComponentMobility::Movable);
}

void AChukSwingPanel::SetOpen(bool bOpen)
{
	if (!bInit)
	{
		ClosedRotation = GetActorRotation();
		ClosedLocation = GetActorLocation();
		bInit = true;
	}
	if (bTargetOpen == bOpen)
	{
		return;
	}
	bTargetOpen = bOpen;
	if (USoundBase* Sound = bOpen ? OpenSound.Get() : CloseSound.Get())
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorLocation());
	}
	SetActorTickEnabled(true);
}

void AChukSwingPanel::Interact_Implementation(AActor* InteractingActor)
{
	const bool bOpen = !bTargetOpen;
	SetOpen(bOpen);
	for (AChukSwingPanel* Other : Linked)
	{
		if (Other)
		{
			Other->SetOpen(bOpen);
		}
	}
}

void AChukSwingPanel::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Step = DeltaSeconds / FMath::Max(0.05f, OpenTime);
	Alpha = FMath::Clamp(Alpha + (bTargetOpen ? Step : -Step), 0.f, 1.f);
	const float Eased = FMath::InterpEaseInOut(0.f, 1.f, Alpha, 2.f);
	if (bSlide)
	{
		SetActorLocation(ClosedLocation + SlideOffset * Eased);
	}
	else
	{
		SetActorRotation(ClosedRotation + FRotator(0.f, OpenYaw * Eased, 0.f));
	}
	if ((bTargetOpen && Alpha >= 1.f) || (!bTargetOpen && Alpha <= 0.f))
	{
		SetActorTickEnabled(false);
	}
}

// ===================== 구역 =====================

AChukSwingDoorArea::AChukSwingDoorArea()
{
	PrimaryActorTick.bCanEverTick = false;
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	SetRootComponent(Box);
	Box->SetBoxExtent(FVector(500.f, 500.f, 300.f));
	Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Box->SetGenerateOverlapEvents(false);
	Box->SetCanEverAffectNavigation(false);
	Box->ShapeColor = FColor(255, 140, 0);
	Box->SetHiddenInGame(true);
}

bool AChukSwingDoorArea::IsInside(const FVector& Point) const
{
	const FVector Local = Box->GetComponentTransform().InverseTransformPosition(Point);
	const FVector Ext = Box->GetUnscaledBoxExtent();
	return FMath::Abs(Local.X) <= Ext.X && FMath::Abs(Local.Y) <= Ext.Y && FMath::Abs(Local.Z) <= Ext.Z;
}

void AChukSwingDoorArea::BeginPlay()
{
	Super::BeginPlay();

	// 0) 건물 묶음 BP 안의 조각(인스턴스) 문·벽을 따로 떼어 냄
	if (bIncludeInstancedMeshes)
	{
		DetachInstances(MeshKeywords);
		if (bClearWallsAtDoors)
		{
			DetachInstances(WallMeshKeywords);
		}
	}

	// 1) 대상 모형 모으기
	struct FPanelInfo
	{
		AStaticMeshActor* Actor = nullptr;
		FVector Center;
		FVector Axis;   // 문짝 너비 방향 (가로)
		float HalfWidth = 0.f;
	};
	TArray<FPanelInfo> Panels;
	for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
	{
		AStaticMeshActor* Actor = *It;
		UStaticMeshComponent* Mesh = Actor->GetStaticMeshComponent();
		if (!Mesh || !Mesh->GetStaticMesh())
		{
			continue;
		}
		const FString MeshName = Mesh->GetStaticMesh()->GetName();
		bool bMatch = false;
		for (const FString& Keyword : MeshKeywords)
		{
			bMatch |= !Keyword.IsEmpty() && MeshName.Contains(Keyword);
		}
		if (!bMatch || !IsInside(Mesh->Bounds.Origin))
		{
			continue;
		}
		FPanelInfo Info;
		Info.Actor = Actor;
		Info.Center = Mesh->Bounds.Origin;
		const FVector Ext = Mesh->Bounds.BoxExtent;
		Info.Axis = Ext.X >= Ext.Y ? FVector::XAxisVector : FVector::YAxisVector;
		Info.HalfWidth = FMath::Max(Ext.X, Ext.Y);
		Panels.Add(Info);
	}

	// 2) 짝 찾기 (같은 벽에서 옆에 붙은 문짝끼리, 가까운 것부터)
	TArray<int32> Partner;
	Partner.Init(INDEX_NONE, Panels.Num());
	TArray<bool> Skip; // 열지 않고 그대로 둘 문짝
	Skip.Init(false, Panels.Num());
	{
		struct FCand { int32 A; int32 B; float Dist; };
		TArray<FCand> Cands;
		for (int32 i = 0; i < Panels.Num(); ++i)
		{
			for (int32 j = i + 1; j < Panels.Num(); ++j)
			{
				if (!Panels[i].Axis.Equals(Panels[j].Axis))
				{
					continue;
				}
				const FVector D = Panels[j].Center - Panels[i].Center;
				const float Along = FMath::Abs(FVector::DotProduct(D, Panels[i].Axis));
				const FVector Off = D - FVector::DotProduct(D, Panels[i].Axis) * Panels[i].Axis;
				if (Off.Size() < 20.f && Along <= Panels[i].HalfWidth + Panels[j].HalfWidth + 15.f)
				{
					Cands.Add({ i, j, Along });
				}
			}
		}
		// 가운데 두 짝만: 옆으로 붙은 문짝끼리 한 줄로 묶어, 3짝 이상이면 가운데 두 짝만 짝짓고 나머지는 건너뜀
		if (bOnlyCenterPairInRow)
		{
			TArray<int32> Group;
			Group.Init(INDEX_NONE, Panels.Num());
			int32 NumGroups = 0;
			for (int32 Start = 0; Start < Panels.Num(); ++Start)
			{
				if (Group[Start] != INDEX_NONE)
				{
					continue;
				}
				TArray<int32> Stack = { Start };
				Group[Start] = NumGroups;
				while (Stack.Num() > 0)
				{
					const int32 Cur = Stack.Pop();
					for (const FCand& C : Cands)
					{
						const int32 Other = C.A == Cur ? C.B : (C.B == Cur ? C.A : INDEX_NONE);
						if (Other != INDEX_NONE && Group[Other] == INDEX_NONE)
						{
							Group[Other] = NumGroups;
							Stack.Add(Other);
						}
					}
				}
				++NumGroups;
			}
			for (int32 G = 0; G < NumGroups; ++G)
			{
				TArray<int32> Row;
				for (int32 i = 0; i < Panels.Num(); ++i)
				{
					if (Group[i] == G)
					{
						Row.Add(i);
					}
				}
				if (Row.Num() < 3)
				{
					continue;
				}
				const FVector Axis = Panels[Row[0]].Axis;
				Row.Sort([&Panels, &Axis](int32 L, int32 R) { return FVector::DotProduct(Panels[L].Center, Axis) < FVector::DotProduct(Panels[R].Center, Axis); });
				const int32 Mid = Row.Num() / 2;
				for (int32 k = 0; k < Row.Num(); ++k)
				{
					Skip[Row[k]] = true;
				}
				if (Row.Num() % 2 == 0)
				{
					Skip[Row[Mid - 1]] = Skip[Row[Mid]] = false;
					Partner[Row[Mid - 1]] = Row[Mid];
					Partner[Row[Mid]] = Row[Mid - 1];
				}
				else
				{
					Skip[Row[Mid]] = false; // 홀수면 가운데 한 짝만
				}
			}
			Cands.RemoveAll([&Skip, &Partner](const FCand& C) { return Skip[C.A] || Skip[C.B] || Partner[C.A] != INDEX_NONE || Partner[C.B] != INDEX_NONE; });
		}
		Cands.Sort([](const FCand& L, const FCand& R) { return L.Dist < R.Dist; });
		for (const FCand& C : Cands)
		{
			if (Partner[C.A] == INDEX_NONE && Partner[C.B] == INDEX_NONE)
			{
				Partner[C.A] = C.B;
				Partner[C.B] = C.A;
			}
		}
	}

	// 3) 돌쩌귀 만들고 모형을 붙이기
	const FVector AreaCenter = Box->GetComponentLocation();
	TArray<AChukSwingPanel*> Spawned;
	Spawned.Init(nullptr, Panels.Num());
	for (int32 i = 0; i < Panels.Num(); ++i)
	{
		if (Skip[i])
		{
			continue;
		}
		const FPanelInfo& P = Panels[i];
		// 짝이 있으면 짝 반대쪽(바깥) 끝이 돌쩌귀, 없으면 - 쪽 끝
		float Side = -1.f;
		if (Partner[i] != INDEX_NONE)
		{
			Side = FVector::DotProduct(Panels[Partner[i]].Center - P.Center, P.Axis) > 0.f ? -1.f : 1.f;
		}
		FVector Hinge = P.Center + P.Axis * (Side * P.HalfWidth);
		Hinge.Z = P.Actor->GetActorLocation().Z;

		// 문짝 자유 끝 방향을 돌렸을 때 원하는 쪽(안/밖)으로 가도록 각도 부호 결정
		const FVector Free = -Side * P.Axis;
		const FVector Rotated(-Free.Y, Free.X, 0.f); // +90도 돌린 방향
		FVector ToCenter = AreaCenter - Hinge;
		ToCenter.Z = 0.f;
		float Sign = FVector::DotProduct(Rotated, ToCenter) >= 0.f ? 1.f : -1.f;
		if (!bOpenInward)
		{
			Sign = -Sign;
		}

		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AChukSwingPanel* Panel = GetWorld()->SpawnActor<AChukSwingPanel>(AChukSwingPanel::StaticClass(), Hinge, FRotator::ZeroRotator, Params);
		if (!Panel)
		{
			continue;
		}
		Panel->OpenYaw = OpenAngle * Sign;
		// 미닫이: 짝 반대쪽(바깥)으로 문짝 너비만큼 밀고, 옆 문짝과 겹치지 않게 앞뒤로 살짝 비켜남
		Panel->bSlide = bSlideOpen;
		Panel->SlideOffset = -Free * (2.f * P.HalfWidth * SlideWidthRatio) + Rotated * (Sign * SlideDepthOffset);
		Panel->OpenTime = OpenTime;
		Panel->OpenSound = OpenSound;
		Panel->CloseSound = CloseSound;
		P.Actor->GetRootComponent()->SetMobility(EComponentMobility::Movable);
		P.Actor->AttachToActor(Panel, FAttachmentTransformRules::KeepWorldTransform);
		// 자매는 문을 통과 (Chuk Sister 의 Pass Through Tag), 문은 자매 길찾기를 막지 않음
		Panel->Tags.AddUnique(TEXT("ChukDoor"));
		P.Actor->Tags.AddUnique(TEXT("ChukDoor"));
		P.Actor->GetStaticMeshComponent()->SetCanEverAffectNavigation(false);
		Spawned[i] = Panel;
	}
	for (int32 i = 0; i < Panels.Num(); ++i)
	{
		if (Spawned[i] && Partner[i] != INDEX_NONE && Spawned[Partner[i]])
		{
			Spawned[i]->Linked.Add(Spawned[Partner[i]]);
		}
	}
	int32 NumSkipped = 0;
	for (bool b : Skip)
	{
		NumSkipped += b ? 1 : 0;
	}
	UE_LOG(LogTemp, Log, TEXT("[ChukSwingDoorArea] %s: 문 %d 개를 여닫을 수 있게 만듦 (가운데가 아니라 그대로 둔 문짝 %d 개)"), *GetName(), Panels.Num() - NumSkipped, NumSkipped);

	if (bClearWallsAtDoors)
	{
		// 문 자리 모으기: 위에서 만든 격자문 + 상자 안 팀원 문 BP
		TArray<FBox> DoorBoxes;
		for (const FPanelInfo& P : Panels)
		{
			DoorBoxes.Add(P.Actor->GetStaticMeshComponent()->Bounds.GetBox());
		}
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
			AActor* Actor = *It;
			if (DoorClassKeyword.IsEmpty() || !Actor->GetClass()->GetName().Contains(DoorClassKeyword)
				|| !Actor->GetClass()->ImplementsInterface(UChukInteractable::StaticClass()))
			{
				continue;
			}
			TArray<UStaticMeshComponent*> Meshes;
			Actor->GetComponents<UStaticMeshComponent>(Meshes);
			for (UStaticMeshComponent* Mesh : Meshes)
			{
				if (Mesh->GetStaticMesh() && IsInside(Mesh->Bounds.Origin))
				{
					DoorBoxes.Add(Mesh->Bounds.GetBox());
				}
			}
		}
		ClearWallsAtDoors(DoorBoxes);
	}
}

void AChukSwingDoorArea::ClearWallsAtDoors(const TArray<FBox>& DoorBoxes)
{
	int32 Count = 0;
	for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
	{
		UStaticMeshComponent* Mesh = It->GetStaticMeshComponent();
		if (!Mesh || !Mesh->GetStaticMesh() || !IsInside(Mesh->Bounds.Origin))
		{
			continue;
		}
		const FString MeshName = Mesh->GetStaticMesh()->GetName();
		bool bWall = false;
		for (const FString& Keyword : WallMeshKeywords)
		{
			bWall |= !Keyword.IsEmpty() && MeshName.Contains(Keyword);
		}
		if (!bWall)
		{
			continue;
		}
		const FBox WallBox = Mesh->Bounds.GetBox();
		bool bHasDoor = false;
		for (const FBox& Door : DoorBoxes)
		{
			// 문짝 가운데가 벽 상자 안(두께 방향은 조금 여유)에 있으면 그 벽은 문 구멍이 있는 벽
			bHasDoor |= WallBox.ExpandBy(15.f).IsInside(Door.GetCenter());
		}
		if (bHasDoor)
		{
			Mesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
			Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
			Mesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
			Mesh->SetCanEverAffectNavigation(false);
			++Count;
		}
	}
	UE_LOG(LogTemp, Log, TEXT("[ChukSwingDoorArea] %s: 문 자리 벽 %d 개가 길을 막지 않게 함"), *GetName(), Count);
}

void AChukSwingDoorArea::DetachInstances(const TArray<FString>& Keywords)
{
	int32 Count = 0;
	TArray<UInstancedStaticMeshComponent*> Components;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		TArray<UInstancedStaticMeshComponent*> Found;
		It->GetComponents<UInstancedStaticMeshComponent>(Found);
		Components.Append(Found);
	}

	for (UInstancedStaticMeshComponent* Ism : Components)
	{
		UStaticMesh* StaticMesh = Ism ? Ism->GetStaticMesh() : nullptr;
		if (!StaticMesh)
		{
			continue;
		}
		const FString MeshName = StaticMesh->GetName();
		bool bMatch = false;
		for (const FString& Keyword : Keywords)
		{
			bMatch |= !Keyword.IsEmpty() && MeshName.Contains(Keyword);
		}
		if (!bMatch)
		{
			continue;
		}

		TArray<int32> ToRemove;
		for (int32 Index = 0; Index < Ism->GetInstanceCount(); ++Index)
		{
			FTransform Xform;
			if (!Ism->GetInstanceTransform(Index, Xform, true))
			{
				continue;
			}
			const FVector Center = StaticMesh->GetBounds().GetBox().TransformBy(Xform).GetCenter();
			if (!IsInside(Center))
			{
				continue;
			}

			// 같은 모양·재질·충돌의 움직일 수 있는 모형을 그 자리에 만든다
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			AStaticMeshActor* Proxy = GetWorld()->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), Xform, Params);
			if (!Proxy)
			{
				continue;
			}
			UStaticMeshComponent* Mesh = Proxy->GetStaticMeshComponent();
			Mesh->SetMobility(EComponentMobility::Movable);
			Mesh->SetStaticMesh(StaticMesh);
			for (int32 Slot = 0; Slot < Ism->GetNumMaterials(); ++Slot)
			{
				Mesh->SetMaterial(Slot, Ism->GetMaterial(Slot));
			}
			Mesh->SetCollisionProfileName(Ism->GetCollisionProfileName());
			Mesh->SetCollisionEnabled(Ism->GetCollisionEnabled());
			Mesh->SetCollisionResponseToChannels(Ism->GetCollisionResponseToChannels());
			Proxy->SetActorTransform(Xform);
			ToRemove.Add(Index);
			++Count;
		}
		if (ToRemove.Num() > 0)
		{
			Ism->RemoveInstances(ToRemove);
		}
	}
	if (Count > 0)
	{
		UE_LOG(LogTemp, Log, TEXT("[ChukSwingDoorArea] %s: 건물 조각 %d 개를 따로 떼어 냄"), *GetName(), Count);
	}
}
