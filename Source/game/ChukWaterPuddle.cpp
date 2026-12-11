// 축영(逐影) - 방해 공격: 물웅덩이

#include "ChukWaterPuddle.h"

#include "ChukGaugeComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"

AChukWaterPuddle::AChukWaterPuddle()
{
	PrimaryActorTick.bCanEverTick = false;

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->SetBoxExtent(FVector(120.f, 120.f, 60.f));
	Trigger->SetCollisionProfileName(TEXT("Trigger"));
	RootComponent = Trigger;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Trigger);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetRelativeLocation(FVector(0.f, 0.f, -55.f));
}

void AChukWaterPuddle::BeginPlay()
{
	Super::BeginPlay();
	SetLifeSpan(LifeSeconds);
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &AChukWaterPuddle::HandleOverlap);
}

void AChukWaterPuddle::HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!OtherActor || OtherActor != UGameplayStatics::GetPlayerPawn(this, 0))
	{
		return;
	}
	if (UChukGaugeComponent* Gauge = OtherActor->FindComponentByClass<UChukGaugeComponent>())
	{
		Gauge->BlockRunFor(SlowSeconds);
	}
	if (StepSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, StepSound, GetActorLocation());
	}
	OnPlayerStepped(OtherActor);
}
