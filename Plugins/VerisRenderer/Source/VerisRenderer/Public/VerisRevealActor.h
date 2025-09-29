// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/StaticMeshActor.h"
#include "VerisRevealActor.generated.h"

/**
 * 
 */
UCLASS()
class VERISRENDERER_API AVerisRevealActor : public AStaticMeshActor
{
	GENERATED_BODY()
	
public:
	AVerisRevealActor(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual void OnConstruction(const FTransform& Transform) override;

	virtual void BeginPlay() override;
};
