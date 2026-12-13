#include "ChukHeldItemComponent.h"

#include "ChukInventoryComponent.h"
#include "ChukItemTypes.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "Components/LightComponent.h"

UChukHeldItemComponent::UChukHeldItemComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	SetCanEverAffectNavigation(false);

	SetUsingAbsoluteScale(true);
}

void UChukHeldItemComponent::BeginPlay()
{
	Super::BeginPlay();

	Inventory = GetOwner() ? GetOwner()->FindComponentByClass<UChukInventoryComponent>() : nullptr;
	if (!Inventory)
	{
		UE_LOG(LogTemp, Warning, TEXT("[ChukHeldItem] Chuk Inventory component not found on %s"), *GetNameSafe(GetOwner()));
		SetStaticMesh(nullptr);
		return;
	}

	Inventory->OnHeldItemChanged.AddDynamic(this, &UChukHeldItemComponent::HandleHeldItemChanged);
	Inventory->OnItemUsed.AddDynamic(this, &UChukHeldItemComponent::HandleItemUsed);
	RefreshHeldItem();

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(LanternRefreshTimer, this, &UChukHeldItemComponent::RefreshLanternVisibility, 0.3f, false);
		if (bDimLanternLight) World->GetTimerManager().SetTimer(LanternDimTimer, this, &UChukHeldItemComponent::UpdateLanternLight, 0.1f, true, 0.5f);
	}
}

void UChukHeldItemComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	DestroyAllHeldActors();
	Super::EndPlay(EndPlayReason);
}

void UChukHeldItemComponent::HandleHeldItemChanged(FName )
{
	RefreshHeldItem();
}

void UChukHeldItemComponent::RefreshHeldItem()
{
	const FName HeldId = Inventory ? Inventory->GetHeldItem() : NAME_None;

	FChukItemData Data;
	const bool bHasData = !HeldId.IsNone() && Inventory->GetItemData(HeldId, Data);

	HideHeldActor();
	FTransform Offset = bHasData ? Data.HeldOffset : FTransform::Identity;

	if (USceneComponent* Parent = GetAttachParent())
	{
		const FVector ParentScale = Parent->GetSocketTransform(GetAttachSocketName()).GetScale3D();
		FVector Loc = Offset.GetLocation();
		Loc.X = FMath::IsNearlyZero(ParentScale.X) ? Loc.X : Loc.X / ParentScale.X;
		Loc.Y = FMath::IsNearlyZero(ParentScale.Y) ? Loc.Y : Loc.Y / ParentScale.Y;
		Loc.Z = FMath::IsNearlyZero(ParentScale.Z) ? Loc.Z : Loc.Z / ParentScale.Z;
		Offset.SetLocation(Loc);
	}
	SetRelativeTransform(Offset);

	if (bHasData && Data.HeldActorClass)
	{
		SetStaticMesh(nullptr);

		TObjectPtr<AActor>* Cached = HeldActorCache.Find(HeldId);
		if (Cached && IsValid(*Cached) && (*Cached)->IsA(Data.HeldActorClass))
		{
			HeldActor = *Cached;
			HeldActor->SetActorHiddenInGame(false);
		}
		else
		{
			FActorSpawnParameters Params;
			Params.Owner = GetOwner();
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			HeldActor = GetWorld() ? GetWorld()->SpawnActor<AActor>(Data.HeldActorClass, GetComponentTransform(), Params) : nullptr;
			if (HeldActor)
			{
				TArray<UPrimitiveComponent*> Prims;
				HeldActor->GetComponents<UPrimitiveComponent>(Prims);
				for (UPrimitiveComponent* Prim : Prims)
				{
					Prim->SetSimulatePhysics(false);
					Prim->SetCollisionEnabled(ECollisionEnabled::NoCollision);
					Prim->SetGenerateOverlapEvents(false);
				}
				HeldActor->AttachToComponent(this, FAttachmentTransformRules::SnapToTargetIncludingScale);
				HeldActorCache.Add(HeldId, HeldActor);
			}
		}
		// TODO(기획 확인): 방울을 다시 주워 횟수가 늘어나도 떨어진 방울은 다시 붙지 않음
	}
	else SetStaticMesh(bHasData ? Data.HeldMesh.Get() : nullptr);

	RefreshLanternVisibility();

	if (ShownItemId != HeldId)
	{
		ShownItemId = HeldId;
		OnHeldMeshChanged(ShownItemId);
	}
}

void UChukHeldItemComponent::HandleItemUsed(FName ItemId)
{
	if (!HeldActor || ItemId != ShownItemId || !Inventory) return;

	FChukItemData Data;
	if (!Inventory->GetItemData(ItemId, Data) || Data.HeldUseEventName.IsNone()) return;

	UFunction* Func = HeldActor->FindFunction(Data.HeldUseEventName);
	if (!Func || Func->ParmsSize > 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("[ChukHeldItem] %s has no event '%s' without inputs"), *GetNameSafe(HeldActor), *Data.HeldUseEventName.ToString());
		return;
	}
	HeldActor->ProcessEvent(Func, nullptr);
}

void UChukHeldItemComponent::HideHeldActor()
{
	if (HeldActor)
	{
		HeldActor->SetActorHiddenInGame(true);
		HeldActor = nullptr;
	}
}

void UChukHeldItemComponent::DestroyAllHeldActors()
{
	for (TPair<FName, TObjectPtr<AActor>>& Pair : HeldActorCache)
	{
		if (IsValid(Pair.Value)) Pair.Value->Destroy();
	}
	HeldActorCache.Empty();
	HeldActor = nullptr;
}

void UChukHeldItemComponent::UpdateLanternLight()
{
	AActor* Owner = GetOwner();
	if (!Owner || !Inventory || !bDimLanternLight || LanternActorNameKeyword.IsEmpty()) return;

	// 등불 빛 찾기: 등불 액터 안의 라이트 + 캐릭터에 붙은 라이트 중 이름에 키워드가 있는 것
	TArray<ULightComponent*> Lights;
	TArray<AActor*> Attached;
	Owner->GetAttachedActors(Attached, true, true);
	if (HeldActor) Attached.AddUnique(HeldActor);
	for (AActor* Actor : Attached)
	{
		if (!IsValid(Actor) || !Actor->GetClass()->GetName().Contains(LanternActorNameKeyword)) continue;
		TArray<ULightComponent*> Found;
		Actor->GetComponents<ULightComponent>(Found);
		Lights.Append(Found);
	}
	TArray<ULightComponent*> OwnLights;
	Owner->GetComponents<ULightComponent>(OwnLights);
	for (ULightComponent* Light : OwnLights)
	{
		if (Light && Light->GetName().Contains(LanternActorNameKeyword)) Lights.AddUnique(Light);
	}

	const float Ratio = Inventory->GetLanternIntensity01();
	const float Brightness = Ratio <= 0.f ? 0.f : FMath::Lerp(LanternMinBrightness, 1.f, Ratio);
	for (ULightComponent* Light : Lights)
	{
		if (!Light) continue;
		if (!LanternBaseIntensity.Contains(Light))
		{
			LanternBaseIntensity.Add(Light, Light->Intensity);
			UE_LOG(LogTemp, Log, TEXT("[ChukHeldItem] 등불 빛 찾음: %s / %s (밝기 %.1f)"), *GetNameSafe(Light->GetOwner()), *Light->GetName(), Light->Intensity);
		}
		Light->SetIntensity(LanternBaseIntensity[Light] * Brightness);
	}
}

void UChukHeldItemComponent::RefreshLanternVisibility()
{
	AActor* Owner = GetOwner();
	if (!Owner || LanternActorNameKeyword.IsEmpty()) return;

	const bool bShowLantern = Inventory && Inventory->IsHoldingLantern();

	TArray<AActor*> Attached;
	Owner->GetAttachedActors(Attached, true, true);
	for (AActor* Actor : Attached)
	{
		if (!IsValid(Actor) || Actor == HeldActor) continue;
		bool bIsCached = false;
		for (const TPair<FName, TObjectPtr<AActor>>& Pair : HeldActorCache) bIsCached |= (Pair.Value == Actor);
		if (!bIsCached && Actor->GetClass()->GetName().Contains(LanternActorNameKeyword)) Actor->SetActorHiddenInGame(!bShowLantern);
	}
}
