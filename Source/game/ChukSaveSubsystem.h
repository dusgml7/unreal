#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ChukSaveSubsystem.generated.h"

class UChukSaveGame;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FChukSaveEvent);

UCLASS()
class GAME_API UChukSaveSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	// TODO(기획 확인): 세이브 시점 — 유품 4개 발견 즉시 / 세이브 트리거 박스 / 둘 다
	UPROPERTY(BlueprintReadWrite, Category = "Chuk|Save")
	bool bAutoSaveOnAllRelicsFound = true;

	// TODO(기획 확인): 밤 시간 시스템(제한 시간, 아침 판정, 추격전 시작 시 초기화)은 미구현. 블루프린트에서 이 값을 읽고 쓸 수 있게만 해 둠
	UPROPERTY(BlueprintReadWrite, Category = "Chuk|Save")
	float NightTimeElapsed = 0.f;

	UPROPERTY(BlueprintAssignable, Category = "Chuk|Save")
	FChukSaveEvent OnSavePointSaved;

	UPROPERTY(BlueprintAssignable, Category = "Chuk|Save")
	FChukSaveEvent OnSavePointLoaded;

	UFUNCTION(BlueprintCallable, Category = "Chuk|Save")
	bool SaveToSavePoint();

	UFUNCTION(BlueprintCallable, Category = "Chuk|Save")
	bool LoadFromSavePoint();

	UFUNCTION(BlueprintPure, Category = "Chuk|Save")
	bool HasSavePoint() const;

	UFUNCTION(BlueprintCallable, Category = "Chuk|Save")
	void DeleteSavePoint();

	UFUNCTION(BlueprintCallable, Category = "Chuk|Save")
	void ResetNightTime() { NightTimeElapsed = 0.f; }

	static const FString SaveSlotName;
	static constexpr int32 SaveUserIndex = 0;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

private:
	UPROPERTY()
	TObjectPtr<UChukSaveGame> PendingLoad;

	UFUNCTION()
	void HandleAllRelicsFound();

	void ApplyPendingLoadToPlayer();
};
