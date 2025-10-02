// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "SceneViewExtension.h"

class FVerisRendererCustomRenderPass;
class UVerisGhostComponent;
class UVerisRevealComponent;

/**
 * 
 */
class VERISRENDERER_API FVerisRendererSceneViewExtension : public FWorldSceneViewExtension
{
public:
	FVerisRendererSceneViewExtension(const FAutoRegister& AutoReg, UWorld* InWorld);
	~FVerisRendererSceneViewExtension();

	void CollectGhostColor(uint32 InViewId, const TRefCountPtr<IPooledRenderTarget>& InRenderTarget);
	void CollectGhostNormal(uint32 InViewId, const TRefCountPtr<IPooledRenderTarget>& InRenderTarget);

	void CollectRevealColor(uint32 InViewId, const TRefCountPtr<IPooledRenderTarget>& InRenderTarget);
	void CollectRevealNormal(uint32 InViewId, const TRefCountPtr<IPooledRenderTarget>& InRenderTarget);

	void CollectTotalColor(uint32 InViewId, const TRefCountPtr<IPooledRenderTarget>& InRenderTarget);

	void RegisterGhostComponent_GameThread(UVerisGhostComponent* InGhostComponent);
	void UnregisterGhostComponent_GameThread(UVerisGhostComponent* InGhostComponent);

	void RegisterRevealComponent_GameThread(UVerisRevealComponent* InRevealComponent);
	void UnregisterRevealComponent_GameThread(UVerisRevealComponent* InRevealComponent);


protected:
	virtual void BeginRenderViewFamily(FSceneViewFamily& InViewFamily) override;
	virtual void PostRenderViewFamily_RenderThread(FRDGBuilder& GraphBuilder, FSceneViewFamily& InViewFamily) override;
	virtual void PrePostProcessPass_RenderThread(FRDGBuilder& GraphBuilder, const FSceneView& InView, const FPostProcessingInputs& Inputs) override;


	virtual void PreRenderView_RenderThread(FRDGBuilder& GraphBuilder, FSceneView& InView) override;

private:
	TMap<uint32, TRefCountPtr<IPooledRenderTarget>> GhostColorPerView_RenderThread;
	TMap<uint32, TRefCountPtr<IPooledRenderTarget>> GhostNormalPerView_RenderThread;

	TMap<uint32, TRefCountPtr<IPooledRenderTarget>> RevealColorPerView_RenderThread;
	TMap<uint32, TRefCountPtr<IPooledRenderTarget>> RevealNormalPerView_RenderThread;

	TMap<uint32, TRefCountPtr<IPooledRenderTarget>> TotalColorPerView_RenderThread;

	TSet<TWeakObjectPtr<UVerisGhostComponent>> GhostComponents;
	TSet<TWeakObjectPtr<UVerisRevealComponent>> RevealComponents;


public:
	TMap<uint32, FIntRect> ViewRectPerView_RenderThread;
};
