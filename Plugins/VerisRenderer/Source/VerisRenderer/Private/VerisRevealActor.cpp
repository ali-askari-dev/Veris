// Fill out your copyright notice in the Description page of Project Settings.


#include "VerisRevealActor.h"
#include "VerisRevealComponent.h"

AVerisRevealActor::AVerisRevealActor(const FObjectInitializer& ObjectInitializer) :
	AStaticMeshActor(ObjectInitializer.SetDefaultSubobjectClass(StaticMeshComponentName, UVerisRevealComponent::StaticClass()))
{
}

void AVerisRevealActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
}

void AVerisRevealActor::BeginPlay()
{
	Super::BeginPlay();

	GetStaticMeshComponent()->SetVisibleInSceneCaptureOnly(true);

}
