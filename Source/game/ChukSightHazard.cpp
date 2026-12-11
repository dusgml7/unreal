// 축영(逐影) - 보는 순간 발동하는 물체 (쥐 사체, 제웅)

#include "ChukSightHazard.h"

#include "ChukInventoryComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

AChukSightHazard::AChukSightHazard()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.1f; // 매 프레임 검사할 필요는 없음
	bDestroyOnPickup = false;
}

void AChukSightHazard::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bTriggered)
	{
		return;
	}

	const APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	APawn* Viewer = PC ? PC->GetPawn() : nullptr;
	FString Debug;
	const bool bSeen = Viewer && IsSeenBy(Viewer, bShowSightDebug ? &Debug : nullptr);
	SeenTime = bSeen ? SeenTime + DeltaSeconds : 0.f;

	if (bShowSightDebug && GEngine && !Debug.IsEmpty())
	{
		GEngine->AddOnScreenDebugMessage(static_cast<uint64>(GetUniqueID()), 0.2f, bSeen ? FColor::Green : FColor::Orange,
			FString::Printf(TEXT("[Sight] %s %s  seen %.1f/%.1fs"), *GetName(), *Debug, SeenTime, SightTimeRequired));
	}

	if (!bSeen)
	{
		return;
	}

	if (SeenTime < SightTimeRequired)
	{
		return;
	}

	UChukInventoryComponent* Inventory = Viewer->FindComponentByClass<UChukInventoryComponent>();
	if (!Inventory || !Inventory->AcquireItem(ItemId))
	{
		return;
	}

	bTriggered = true;
	SetActorTickEnabled(false);
	OnSeenByPlayer(Viewer);
	if (bDestroyAfterSeen)
	{
		Destroy();
	}
}

bool AChukSightHazard::IsSeenBy(const APawn* Viewer, FString* OutDebug) const
{
	const APlayerController* PC = Cast<APlayerController>(Viewer->GetController());
	if (!PC)
	{
		return false;
	}

	FVector EyeLocation;
	FRotator EyeRotation;
	PC->GetPlayerViewPoint(EyeLocation, EyeRotation);

	// 보이는 모양(메시)의 가운데를 본다. 메시가 없으면 액터 위치
	const FVector Target = (Mesh && Mesh->GetStaticMesh()) ? Mesh->Bounds.Origin : GetActorLocation();

	// 거리는 카메라가 아니라 캐릭터 기준 (3인칭 카메라는 캐릭터 뒤 몇 m 에 있으므로)
	const float Distance = FVector::Dist(Target, Viewer->GetActorLocation());
	if (Distance > SightMaxDistance)
	{
		return false; // 멀리 있는 것은 디버그 표시도 하지 않음
	}

	// 화면(카메라)에 걸려 있는지 — 카메라 뒤쪽이면 투영 실패
	FVector2D ScreenPos;
	int32 ViewX = 0, ViewY = 0;
	PC->GetViewportSize(ViewX, ViewY);
	if (ViewX <= 0 || ViewY <= 0 || !PC->ProjectWorldLocationToScreen(Target, ScreenPos))
	{
		if (OutDebug) { *OutDebug = FString::Printf(TEXT("dist %.0f  화면 밖(뒤쪽)"), Distance); }
		return false;
	}
	const float MarginX = ViewX * ScreenEdgeMargin;
	const float MarginY = ViewY * ScreenEdgeMargin;
	if (ScreenPos.X < MarginX || ScreenPos.X > ViewX - MarginX || ScreenPos.Y < MarginY || ScreenPos.Y > ViewY - MarginY)
	{
		if (OutDebug) { *OutDebug = FString::Printf(TEXT("dist %.0f  화면 밖"), Distance); }
		return false;
	}

	// 사이에 벽이 있는지. 이 물체 자신에 맞거나, 아무것도 안 맞거나, 물체 바로 옆(바닥 등)에서 맞으면 보이는 것
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ChukSightHazard), false, Viewer);
	Params.AddIgnoredActor(this);
	FHitResult Hit;
	const bool bBlocked = GetWorld()->LineTraceSingleByChannel(Hit, EyeLocation, Target, SightTraceChannel, Params)
		&& FVector::Dist(Hit.ImpactPoint, Target) > SightBlockTolerance;

	if (OutDebug)
	{
		*OutDebug = bBlocked
			? FString::Printf(TEXT("dist %.0f  가려짐: %s (%.0fcm 앞)"), Distance, *GetNameSafe(Hit.GetActor()), FVector::Dist(Hit.ImpactPoint, Target))
			: FString::Printf(TEXT("dist %.0f  보임"), Distance);
	}
	return !bBlocked;
}
