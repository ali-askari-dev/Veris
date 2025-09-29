// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "VerisRendererSubsystem.generated.h"

class UVerisGhostComponent;
class UVerisRevealComponent;

class FVerisRendererSceneViewExtension;
/**
 * 
 */
UCLASS()
class VERISRENDERER_API UVerisRendererSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()
	
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	void RegisterGhostComponent(UVerisGhostComponent* InGhostComponent);
	void UnregisterGhostComponent(UVerisGhostComponent* InGhostComponent);

	void RegisterRevealComponent(UVerisRevealComponent* InRevealComponent);
	void UnregisterRevealComponent(UVerisRevealComponent* InRevealComponent);

private:
	TSharedPtr<FVerisRendererSceneViewExtension, ESPMode::ThreadSafe> VerisRendererViewExtension;



};

