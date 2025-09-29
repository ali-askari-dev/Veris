// Fill out your copyright notice in the Description page of Project Settings.


#include "VerisGhostComponent.h"
#include "VerisRendererSubsystem.h"

void UVerisGhostComponent::OnRegister()
{
	Super::OnRegister();

	UVerisRendererSubsystem* Subsystem = GetWorld()->GetSubsystem<UVerisRendererSubsystem>();
	if (Subsystem)
	{
		Subsystem->RegisterGhostComponent(this);
	}
}

void UVerisGhostComponent::OnUnregister()
{
	Super::OnUnregister();

	UVerisRendererSubsystem* Subsystem = GetWorld()->GetSubsystem<UVerisRendererSubsystem>();
	if (Subsystem)
	{
		Subsystem->UnregisterGhostComponent(this);
	}

}
