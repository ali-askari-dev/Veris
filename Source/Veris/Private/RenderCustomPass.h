// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Rendering/CustomRenderPass.h"
#include "Engine/TextureRenderTarget2D.h"
#include "RenderCustomPass.generated.h"

class FMyCustomRenderPass final : public FCustomRenderPassBase
{
	IMPLEMENT_CUSTOM_RENDER_PASS(FMyCustomRenderPass);
public:

	FMyCustomRenderPass(const FString& InDebugName, ERenderMode InRenderMode, ERenderOutput InRenderOutput, UTextureRenderTarget2D* InRenderTarget)
		: FCustomRenderPassBase(InDebugName, InRenderMode, InRenderOutput, FIntPoint(InRenderTarget->GetSurfaceWidth(), InRenderTarget->GetSurfaceHeight()))
		, RenderTarget(InRenderTarget->GameThread_GetRenderTargetResource())
	{

	}

	virtual void OnPreRender(FRDGBuilder& GraphBuilder)
	{
		RenderTargetTexture = RenderTarget->GetRenderTargetTexture(GraphBuilder);
	}

	FRenderTarget* RenderTarget = nullptr;
};

UCLASS()
class ARenderCustomPass : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ARenderCustomPass();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;


	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	double FOVAngle = 90.0;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	UTextureRenderTarget2D* RenderTarget = nullptr;
};
