// 축영(逐影) - 유품 태우는 곳

#include "ChukBurnSpot.h"

#include "ChukGameDirector.h"
#include "ChukRelicSubsystem.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"

AChukBurnSpot::AChukBurnSpot()
{
	PrimaryActorTick.bCanEverTick = false;

	InteractBox = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractBox"));
	InteractBox->SetBoxExtent(FVector(80.f, 80.f, 80.f));
	// E 키 검사(Visibility)에만 걸리고 몸은 통과
	InteractBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractBox->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	InteractBox->ShapeColor = FColor::Orange;
	RootComponent = InteractBox;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(InteractBox);
}

void AChukBurnSpot::Interact_Implementation(AActor* InteractingActor)
{
	UChukRelicSubsystem* Relics = GetWorld()->GetSubsystem<UChukRelicSubsystem>();
	AChukGameDirector* Director = AChukGameDirector::Find(this);
	const int32 Found = Relics ? Relics->GetFoundCount() : 0;

	const bool bPhaseOk = !bRequireFinalChase || (Director && Director->GetPhase() == EChukGamePhase::FinalChase);
	if (!Relics || Found < UChukRelicSubsystem::RelicCount || !bPhaseOk)
	{
		OnBurnDenied(Found);
		return;
	}

	for (int32 i = 0; i < UChukRelicSubsystem::RelicCount; ++i)
	{
		Relics->BurnRelic(static_cast<EChukRelicType>(i));
	}
	if (BurnSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, BurnSound, GetActorLocation());
	}
	OnRelicsBurned();
	if (Director)
	{
		Director->FinishGame();
	}
}
