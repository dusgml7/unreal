#include "ChukSisterSpawnPoint.h"

#include "Components/ArrowComponent.h"
#include "Components/CapsuleComponent.h"

AChukSisterSpawnPoint::AChukSisterSpawnPoint()
{
	PrimaryActorTick.bCanEverTick = false;

	Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
	Capsule->InitCapsuleSize(40.f, 90.f);
	Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Capsule->ShapeColor = FColor::Red;
	Capsule->SetHiddenInGame(true);
	RootComponent = Capsule;

	Arrow = CreateDefaultSubobject<UArrowComponent>(TEXT("Arrow"));
	Arrow->SetupAttachment(Capsule);
	Arrow->ArrowColor = FColor::Red;
	Arrow->SetHiddenInGame(true);
}
