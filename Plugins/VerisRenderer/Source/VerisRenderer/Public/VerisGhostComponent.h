// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "VerisGhostComponent.generated.h"

/**
 * 
 */
UCLASS()
class VERISRENDERER_API UVerisGhostComponent : public UStaticMeshComponent
{
	GENERATED_BODY()
	
public:

	virtual void OnRegister() override;
	virtual void OnUnregister() override;

};
