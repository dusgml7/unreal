#include "ChukItemPickup.h"

#include "ChukInventoryComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"

AChukItemPickup::AChukItemPickup()
{
	PrimaryActorTick.bCanEverTick = false;

	InteractCollision = CreateDefaultSubobject<UCapsuleComponent>(TEXT("InteractCollision"));
	InteractCollision->InitCapsuleSize(40.f, 40.f);
	InteractCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractCollision->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	RootComponent = InteractCollision;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(InteractCollision);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AChukItemPickup::Interact_Implementation(AActor* InteractingActor)
{
	UChukInventoryComponent* Inventory = InteractingActor ? InteractingActor->FindComponentByClass<UChukInventoryComponent>() : nullptr;
	if (!Inventory || !Inventory->AcquireItem(ItemId)) return;

	OnPickedUp(InteractingActor);
	if (bDestroyOnPickup) Destroy();
}
