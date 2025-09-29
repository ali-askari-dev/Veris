// Fill out your copyright notice in the Description page of Project Settings.


#include "VerisRendererSubsystem.h"

#include "VerisRendererSceneViewExtension.h"

void UVerisRendererSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	UWorld* World = GetWorld();

	if (IsValid(World))
	{
		VerisRendererViewExtension = FSceneViewExtensions::NewExtension<FVerisRendererSceneViewExtension>(World);
	}
}

void UVerisRendererSubsystem::Deinitialize()
{
	VerisRendererViewExtension.Reset();
}

void UVerisRendererSubsystem::RegisterGhostComponent(UVerisGhostComponent* InGhostComponent)
{
	if (VerisRendererViewExtension.IsValid())
	{
		VerisRendererViewExtension->RegisterGhostComponent_GameThread(InGhostComponent);
	}
}

void UVerisRendererSubsystem::UnregisterGhostComponent(UVerisGhostComponent* InGhostComponent)
{

	if (VerisRendererViewExtension.IsValid())
	{
		VerisRendererViewExtension->UnregisterGhostComponent_GameThread(InGhostComponent);
	}
}

void UVerisRendererSubsystem::RegisterRevealComponent(UVerisRevealComponent* InRevealComponent)
{
	if (VerisRendererViewExtension.IsValid())
	{
		VerisRendererViewExtension->RegisterRevealComponent_GameThread(InRevealComponent);
	}
}

void UVerisRendererSubsystem::UnregisterRevealComponent(UVerisRevealComponent* InRevealComponent)
{
	if (VerisRendererViewExtension.IsValid())
	{
		VerisRendererViewExtension->UnregisterRevealComponent_GameThread(InRevealComponent);
	}
}
