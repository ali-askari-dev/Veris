// Fill out your copyright notice in the Description page of Project Settings.


#include "VerisRevealComponent.h"
#include "VerisRendererSubsystem.h"


void UVerisRevealComponent::OnRegister()
{
	Super::OnRegister();

	UVerisRendererSubsystem* Subsystem = GetWorld()->GetSubsystem<UVerisRendererSubsystem>();
	if (Subsystem)
	{
		Subsystem->RegisterRevealComponent(this);
	}

}

void UVerisRevealComponent::OnUnregister()
{
	Super::OnUnregister();

	UVerisRendererSubsystem* Subsystem = GetWorld()->GetSubsystem<UVerisRendererSubsystem>();
	if (Subsystem)
	{
		Subsystem->UnregisterRevealComponent(this);
	}

}
