// Fill out your copyright notice in the Description page of Project Settings.


#include "VerisGhostActor.h"
#include "VerisGhostComponent.h"

AVerisGhostActor::AVerisGhostActor(const FObjectInitializer& ObjectInitializer) :
	AStaticMeshActor(ObjectInitializer.SetDefaultSubobjectClass(StaticMeshComponentName, UVerisGhostComponent::StaticClass()))
{
}

void AVerisGhostActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

}

void AVerisGhostActor::BeginPlay()
{
	Super::BeginPlay();

	GetStaticMeshComponent()->SetVisibleInSceneCaptureOnly(true);
}
