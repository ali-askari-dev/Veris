// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/StaticMeshActor.h"
#include "VerisGhostActor.generated.h"

/**
 * 
 */
UCLASS()
class VERISRENDERER_API AVerisGhostActor : public AStaticMeshActor
{
	GENERATED_BODY()
	
public:
	AVerisGhostActor(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());


	virtual void OnConstruction(const FTransform& Transform) override;

	virtual void BeginPlay() override;

};
