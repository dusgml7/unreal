// 축영(逐影) - 방해 공격: 다리 파괴

#include "ChukBridgeTrap.h"

#include "ChukGameDirector.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

AChukBridgeTrap::AChukBridgeTrap()
{
	PrimaryActorTick.bCanEverTick = false;

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->SetBoxExtent(FVector(300.f, 150.f, 150.f));
	Trigger->SetCollisionProfileName(TEXT("Trigger"));
	Trigger->ShapeColor = FColor::Orange;
	RootComponent = Trigger;
}

void AChukBridgeTrap::BeginPlay()
{
	Super::BeginPlay();
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &AChukBridgeTrap::HandleOverlap);
}

void AChukBridgeTrap::HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (bTriggered || !OtherActor || OtherActor != UGameplayStatics::GetPlayerPawn(this, 0))
	{
		return;
	}
	if (bOnlyDuringFinalChase)
	{
		const AChukGameDirector* Director = AChukGameDirector::Find(this);
		if (!Director || Director->GetPhase() != EChukGamePhase::FinalChase)
		{
			return;
		}
	}
	bTriggered = true;

	if (ACharacter* Character = Cast<ACharacter>(OtherActor))
	{
		Character->GetCharacterMovement()->StopMovementImmediately();
		Character->GetCharacterMovement()->DisableMovement();
		GetWorldTimerManager().SetTimer(StunTimer, this, &AChukBridgeTrap::EndStun, FMath::Max(0.01f, StunSeconds), false);
	}
	if (BreakSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, BreakSound, GetActorLocation());
	}
	OnBridgeBroken(OtherActor);
}

void AChukBridgeTrap::EndStun()
{
	if (ACharacter* Character = Cast<ACharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		Character->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	}
}
