// 축영(逐影) - 소품을 줍는 아이템으로 바꾸는 구역

#include "ChukPropPickupArea.h"

#include "ChukItemPickup.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "TimerManager.h"

AChukPropPickupArea::AChukPropPickupArea()
{
	PrimaryActorTick.bCanEverTick = false;
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	SetRootComponent(Box);
	Box->SetBoxExtent(FVector(500.f, 500.f, 300.f));
	Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Box->SetGenerateOverlapEvents(false);
	Box->SetCanEverAffectNavigation(false);
	Box->ShapeColor = FColor(60, 220, 60);
	Box->SetHiddenInGame(true);
}

void AChukPropPickupArea::BeginPlay()
{
	Super::BeginPlay();
	if (!PickupClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("[ChukPropPickupArea] %s: Pickup Class 가 비어 있습니다"), *GetName());
		return;
	}

	ConvertProps();
	if (RescanSeconds > 0.f)
	{
		GetWorldTimerManager().SetTimer(RescanTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			RescanElapsed += 1.f;
			ConvertProps();
			if (RescanElapsed >= RescanSeconds)
			{
				if (ConvertedProps.Num() == 0)
				{
					UE_LOG(LogTemp, Warning, TEXT("[ChukPropPickupArea] %s: 바꾼 소품이 없습니다. 이름이 맞는 소품 %d 개가 초록 상자 밖에 있습니다 (상자 크기·위치 확인)"),
						*GetName(), LastOutsideCount);
				}
				GetWorldTimerManager().ClearTimer(RescanTimer);
			}
		}), 1.f, true);
	}
}

void AChukPropPickupArea::ConvertProps()
{
	const FTransform BoxXform = Box->GetComponentTransform();
	const FVector Ext = Box->GetUnscaledBoxExtent();
	TArray<AActor*> Props;
	LastOutsideCount = 0;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* Actor = *It;
		if (Actor->IsA<AChukItemPickup>() || ConvertedProps.Contains(Actor))
		{
			continue;
		}
		const FString ClassName = Actor->GetClass()->GetName();
		bool bMatch = false;
		for (const FString& Keyword : PropClassKeywords)
		{
			bMatch |= !Keyword.IsEmpty() && ClassName.Contains(Keyword);
		}
		const FVector Local = BoxXform.InverseTransformPosition(Actor->GetActorLocation());
		if (bMatch && FMath::Abs(Local.X) <= Ext.X && FMath::Abs(Local.Y) <= Ext.Y && FMath::Abs(Local.Z) <= Ext.Z)
		{
			Props.Add(Actor);
		}
		else if (bMatch)
		{
			++LastOutsideCount;
		}
	}

	for (AActor* Prop : Props)
	{
		FVector Origin, Extent;
		Prop->GetActorBounds(false, Origin, Extent);
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AChukItemPickup* Pickup = GetWorld()->SpawnActor<AChukItemPickup>(PickupClass, Origin, FRotator::ZeroRotator, Params);
		if (!Pickup)
		{
			continue;
		}
		// 소품을 덮는 크기로 상호작용 캡슐을 맞춘다
		if (Pickup->InteractCollision)
		{
			Pickup->InteractCollision->SetCapsuleSize(FMath::Max(15.f, FMath::Min(Extent.X, Extent.Y)), FMath::Max(20.f, Extent.Z));
		}
		if (bHidePickupMesh)
		{
			TArray<UStaticMeshComponent*> Meshes;
			Pickup->GetComponents<UStaticMeshComponent>(Meshes);
			for (UStaticMeshComponent* Mesh : Meshes)
			{
				Mesh->SetVisibility(false);
				Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			}
		}
		// 소품에 맞아도 아이템이 대상이 되도록 소품을 아이템에 붙인다 (Chuk Interact 가 부모를 찾아 줌)
		if (USceneComponent* PropRoot = Prop->GetRootComponent())
		{
			PropRoot->SetMobility(EComponentMobility::Movable);
			Prop->AttachToActor(Pickup, FAttachmentTransformRules::KeepWorldTransform);
		}
		PickupToProp.Add(Pickup, Prop);
		ConvertedProps.Add(Prop);
		Pickup->OnDestroyed.AddDynamic(this, &AChukPropPickupArea::HandlePickupDestroyed);
	}
	if (Props.Num() > 0)
	{
		UE_LOG(LogTemp, Log, TEXT("[ChukPropPickupArea] %s: 소품 %d 개를 아이템으로 바꿈 (지금까지 %d 개)"), *GetName(), Props.Num(), ConvertedProps.Num());
	}
}

void AChukPropPickupArea::HandlePickupDestroyed(AActor* DestroyedActor)
{
	TObjectPtr<AActor> Prop;
	if (PickupToProp.RemoveAndCopyValue(DestroyedActor, Prop) && Prop)
	{
		Prop->Destroy();
	}
}
