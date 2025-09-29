// Fill out your copyright notice in the Description page of Project Settings.


#include "VerisRendererSceneViewExtension.h"
#include "VerisRendererSubsystem.h"
#include "Rendering/CustomRenderPass.h"
#include "RenderGraphBuilder.h"
#include "RenderGraphUtils.h"

#include "Engine/TextureRenderTarget2D.h"
#include "Kismet/GameplayStatics.h"
#include "PixelShaderUtils.h"

#include "VerisGhostComponent.h"
#include "VerisRevealComponent.h"
#include "PostProcess/PostProcessInputs.h"


class FVerisPS : public FGlobalShader
{
public:
	DECLARE_GLOBAL_SHADER(FVerisPS);
	SHADER_USE_PARAMETER_STRUCT(FVerisPS, FGlobalShader);

	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
		SHADER_PARAMETER_STRUCT_REF(FViewUniformShaderParameters, View)
		SHADER_PARAMETER_RDG_UNIFORM_BUFFER(FSceneTextureUniformParameters, SceneTextures)

		SHADER_PARAMETER_SAMPLER(SamplerState, Sampler)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, GhostColorTexture)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, GhostNormalTexture)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, RevealColorTexture)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, RevealNormalTexture)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, TotalColorTexture)
		SHADER_PARAMETER(FVector4f, CameraForwardVector)

		RENDER_TARGET_BINDING_SLOTS()
	END_SHADER_PARAMETER_STRUCT()

	static void ModifyCompilationEnvironment(const FGlobalShaderPermutationParameters& Parameters, FShaderCompilerEnvironment& OutEnvironment)
	{
		FGlobalShader::ModifyCompilationEnvironment(Parameters, OutEnvironment);
	}
};

IMPLEMENT_GLOBAL_SHADER(FVerisPS, "/Plugin/VerisRenderer/Private/VerisPS.usf", "MainPS", SF_Pixel);



class FVerisGhostRenderPass : public FCustomRenderPassBase
{
	IMPLEMENT_CUSTOM_RENDER_PASS(FVerisGhostRenderPass);

public:
	FVerisGhostRenderPass(
		const FIntPoint& InRenderTargetSize,
		FVerisRendererSceneViewExtension *InParentExtension,
		const FSceneView& InView,
		ERenderMode InRenderMode,
		ERenderOutput InRenderOutput
	)
		: FCustomRenderPassBase(TEXT("VerisGhostRenderPass"), InRenderMode, InRenderOutput, InRenderTargetSize)
		, ParentExtension(InParentExtension)
		, ViewId(InView.GetViewKey())
		, ViewFeatureLevel(InView.GetFeatureLevel())
	{
	}

	virtual void OnPreRender(FRDGBuilder& GraphBuilder)
	{
		
		switch (GetRenderOutput())
		{
		case ERenderOutput::SceneColorAndDepth:
		{
			const FRDGTextureDesc TextureDesc = FRDGTextureDesc::Create2D(RenderTargetSize, PF_R8G8B8A8, FClearValueBinding(FLinearColor(0.0f, 0.0f, 0.0f, 0.0f)), TexCreate_RenderTargetable | TexCreate_ShaderResource);
			RenderTargetTexture = GraphBuilder.CreateTexture(TextureDesc, TEXT("VerisGhostColorTexture"));
			break;
		}
		case ERenderOutput::Normal:
		{
			const FRDGTextureDesc TextureDesc = FRDGTextureDesc::Create2D(RenderTargetSize, PF_R8G8B8A8_SNORM, FClearValueBinding::Black, TexCreate_RenderTargetable | TexCreate_ShaderResource);
			RenderTargetTexture = GraphBuilder.CreateTexture(TextureDesc, TEXT("VerisGhostNormalTexture"));
			break;
		}
		}


		AddClearRenderTargetPass(GraphBuilder, RenderTargetTexture, FLinearColor(0.0f, 0.0f, 0.0f, 0.0f), FIntRect(FInt32Point(), RenderTargetSize));

	}

	virtual void OnPostRender(FRDGBuilder& GraphBuilder) override
	{
		switch (GetRenderOutput())
		{
		case ERenderOutput::SceneColorAndDepth:
			ParentExtension->CollectGhostColor(ViewId, GraphBuilder.ConvertToExternalTexture(RenderTargetTexture));
			break;
		case ERenderOutput::Normal:
			ParentExtension->CollectGhostNormal(ViewId, GraphBuilder.ConvertToExternalTexture(RenderTargetTexture));
			break;
		}
	}

private:
	FVerisRendererSceneViewExtension* ParentExtension;
	const uint32 ViewId;
	const ERHIFeatureLevel::Type ViewFeatureLevel;
};


class FVerisRevealRenderPass : public FCustomRenderPassBase
{
	IMPLEMENT_CUSTOM_RENDER_PASS(FVerisRevealRenderPass);

public:
	FVerisRevealRenderPass(
		const FIntPoint& InRenderTargetSize,
		FVerisRendererSceneViewExtension *InParentExtension,
		const FSceneView& InView,
		ERenderMode InRenderMode,
		ERenderOutput InRenderOutput
	)
		: FCustomRenderPassBase(TEXT("VerisRevealRenderPass"), InRenderMode, InRenderOutput, InRenderTargetSize)
		, ParentExtension(InParentExtension)
		, ViewId(InView.GetViewKey())
		, ViewFeatureLevel(InView.GetFeatureLevel())
	{
	}

	virtual void OnPreRender(FRDGBuilder& GraphBuilder)
	{

		switch (GetRenderOutput())
		{
		case ERenderOutput::SceneColorAndDepth:
		{
			const FRDGTextureDesc TextureDesc = FRDGTextureDesc::Create2D(RenderTargetSize, PF_R8G8B8A8, FClearValueBinding::Black, TexCreate_RenderTargetable | TexCreate_ShaderResource);
			RenderTargetTexture = GraphBuilder.CreateTexture(TextureDesc, TEXT("VerisRevealColorTexture"));
			break;
		}
		case ERenderOutput::Normal:
		{
			const FRDGTextureDesc TextureDesc = FRDGTextureDesc::Create2D(RenderTargetSize, PF_R8G8B8A8_SNORM, FClearValueBinding::Black, TexCreate_RenderTargetable | TexCreate_ShaderResource);
			RenderTargetTexture = GraphBuilder.CreateTexture(TextureDesc, TEXT("VerisRevealNormalTexture"));
			break;
		}
		}

		AddClearRenderTargetPass(GraphBuilder, RenderTargetTexture, FLinearColor::Black, FIntRect(FInt32Point(), RenderTargetSize));
	}

	virtual void OnPostRender(FRDGBuilder& GraphBuilder) override
	{
		switch (GetRenderOutput())
		{
		case ERenderOutput::SceneColorAndDepth:
			ParentExtension->CollectRevealColor(ViewId, GraphBuilder.ConvertToExternalTexture(RenderTargetTexture));
			break;
		case ERenderOutput::Normal:
			ParentExtension->CollectRevealNormal(ViewId, GraphBuilder.ConvertToExternalTexture(RenderTargetTexture));
			break;
		}
	}

private:
	FVerisRendererSceneViewExtension* ParentExtension;
	const uint32 ViewId;
	const ERHIFeatureLevel::Type ViewFeatureLevel;
};


class FVerisTotalRenderPass : public FCustomRenderPassBase
{
	IMPLEMENT_CUSTOM_RENDER_PASS(FVerisTotalRenderPass);

public:
	FVerisTotalRenderPass(
		const FIntPoint& InRenderTargetSize,
		FVerisRendererSceneViewExtension *InParentExtension,
		const FSceneView& InView,
		ERenderMode InRenderMode,
		ERenderOutput InRenderOutput
	)
		: FCustomRenderPassBase(TEXT("VerisTotalRenderPass"), InRenderMode, InRenderOutput, InRenderTargetSize)
		, ParentExtension(InParentExtension)
		, ViewId(InView.GetViewKey())
		, ViewFeatureLevel(InView.GetFeatureLevel())
	{
	}

	virtual void OnPreRender(FRDGBuilder& GraphBuilder)
	{
		switch (GetRenderOutput())
		{
		case ERenderOutput::SceneColorAndDepth:
		{
			const FRDGTextureDesc TextureDesc = FRDGTextureDesc::Create2D(RenderTargetSize, PF_R8G8B8A8, FClearValueBinding(FLinearColor(0.0f, 0.0f, 0.0f, 0.0f)), TexCreate_RenderTargetable | TexCreate_ShaderResource);
			RenderTargetTexture = GraphBuilder.CreateTexture(TextureDesc, TEXT("VerisTotalColorTexture"));
			break;
		}
		}

		AddClearRenderTargetPass(GraphBuilder, RenderTargetTexture, FLinearColor(0.0f, 0.0f, 0.0f, 0.0f), FIntRect(FInt32Point(), RenderTargetSize));
	}

	virtual void OnPostRender(FRDGBuilder& GraphBuilder) override
	{
		switch (GetRenderOutput())
		{
		case ERenderOutput::SceneColorAndDepth:
			ParentExtension->CollectTotalColor(ViewId, GraphBuilder.ConvertToExternalTexture(RenderTargetTexture));
			break;
		}
	}

private:
	FVerisRendererSceneViewExtension* ParentExtension;
	const uint32 ViewId;
	const ERHIFeatureLevel::Type ViewFeatureLevel;
};





FVerisRendererSceneViewExtension::FVerisRendererSceneViewExtension(const FAutoRegister& AutoReg, UWorld* InWorld)
	: FWorldSceneViewExtension(AutoReg, InWorld)
{

}

FVerisRendererSceneViewExtension::~FVerisRendererSceneViewExtension()
{

}

void FVerisRendererSceneViewExtension::CollectGhostColor(uint32 InViewId, const TRefCountPtr<IPooledRenderTarget>& InRenderTarget)
{
	GhostColorPerView_RenderThread.Add(InViewId, InRenderTarget);
}

void FVerisRendererSceneViewExtension::CollectGhostNormal(uint32 InViewId, const TRefCountPtr<IPooledRenderTarget>& InRenderTarget)
{
	GhostNormalPerView_RenderThread.Add(InViewId, InRenderTarget);
}


void FVerisRendererSceneViewExtension::CollectRevealColor(uint32 InViewId, const TRefCountPtr<IPooledRenderTarget>& InRenderTarget)
{
	RevealColorPerView_RenderThread.Add(InViewId, InRenderTarget);
}

void FVerisRendererSceneViewExtension::CollectRevealNormal(uint32 InViewId, const TRefCountPtr<IPooledRenderTarget>& InRenderTarget)
{
	RevealNormalPerView_RenderThread.Add(InViewId, InRenderTarget);
}

void FVerisRendererSceneViewExtension::CollectTotalColor(uint32 InViewId, const TRefCountPtr<IPooledRenderTarget>& InRenderTarget)
{
	TotalColorPerView_RenderThread.Add(InViewId, InRenderTarget);
}




void FVerisRendererSceneViewExtension::RegisterGhostComponent_GameThread(UVerisGhostComponent* InGhostComponent)
{
	if (!GhostComponents.Contains(InGhostComponent))
	{
		GhostComponents.Add(InGhostComponent);
	}

	InGhostComponent->SetHoldout(true);
}

void FVerisRendererSceneViewExtension::UnregisterGhostComponent_GameThread(UVerisGhostComponent* InGhostComponent)
{
	if (!GhostComponents.Contains(InGhostComponent))
	{
		GhostComponents.Remove(InGhostComponent);
	}

	InGhostComponent->SetHoldout(false);
}

void FVerisRendererSceneViewExtension::RegisterRevealComponent_GameThread(UVerisRevealComponent* InRevealComponent)
{
	if (!RevealComponents.Contains(InRevealComponent))
	{
		RevealComponents.Add(InRevealComponent);
	}

	InRevealComponent->SetHoldout(true);
}

void FVerisRendererSceneViewExtension::UnregisterRevealComponent_GameThread(UVerisRevealComponent* InRevealComponent)
{
	if (!RevealComponents.Contains(InRevealComponent))
	{
		RevealComponents.Remove(InRevealComponent);
	}

	InRevealComponent->SetHoldout(false);
}

void FVerisRendererSceneViewExtension::BeginRenderViewFamily(FSceneViewFamily& InViewFamily)
{
	const TWeakObjectPtr<UWorld> WorldPtr = GetWorld();
	check(WorldPtr.IsValid());

	FSceneInterface* Scene = GWorld->GetWorld()->Scene;

	for (int32 ViewIndex = 0; ViewIndex < InViewFamily.Views.Num(); ++ViewIndex)
	{
		const FSceneView& InView = *InViewFamily.Views[ViewIndex];

		InView.ViewUniformBuffer;

		TSet<FPrimitiveComponentId> GhostPrimitiveIds;
		for (const TWeakObjectPtr<UVerisGhostComponent>& ComponentPtr : GhostComponents)
		{
			TStrongObjectPtr<UVerisGhostComponent> Primitive = ComponentPtr.Pin();

			if (Primitive.IsValid() && Primitive->bHoldout)
			{
				const FPrimitiveComponentId PrimId = Primitive->GetPrimitiveSceneId();

				if (InView.ShowOnlyPrimitives.IsSet())
				{
					if (InView.ShowOnlyPrimitives.GetValue().Contains(PrimId))
					{
						GhostPrimitiveIds.Add(Primitive->GetPrimitiveSceneId());
					}
				}
				else if (!InView.HiddenPrimitives.Contains(PrimId))
				{
					GhostPrimitiveIds.Add(Primitive->GetPrimitiveSceneId());
				}
			}
		}

		if (GhostPrimitiveIds.IsEmpty()) continue;

		FSceneInterface::FCustomRenderPassRendererInput PassInput;
		PassInput.EngineShowFlags = InViewFamily.EngineShowFlags;
		PassInput.EngineShowFlags.DisableFeaturesForUnlit();
		PassInput.EngineShowFlags.SetTranslucency(true);
		PassInput.EngineShowFlags.SetUnlitViewmode(true);

		PassInput.ViewLocation = InView.ViewMatrices.GetViewOrigin();
		PassInput.ViewRotationMatrix = InView.ViewMatrices.GetViewMatrix().RemoveTranslation();
		PassInput.ViewRotationMatrix.RemoveScaling();
		PassInput.ProjectionMatrix = InView.ViewMatrices.GetProjectionMatrix();
		PassInput.ViewActor = InView.ViewActor;

		PassInput.ShowOnlyPrimitives = GhostPrimitiveIds;
		PassInput.bIsSceneCapture = true;

		FVerisGhostRenderPass* CustomPass = new FVerisGhostRenderPass(
			InView.UnscaledViewRect.Size(),
			this,
			InView,
			FCustomRenderPassBase::ERenderMode::DepthAndBasePass,
			FCustomRenderPassBase::ERenderOutput::SceneColorAndDepth
		);
		PassInput.CustomRenderPass = CustomPass;
		Scene->AddCustomRenderPass(&InViewFamily, PassInput);

		FVerisGhostRenderPass* NormalPass = new FVerisGhostRenderPass(
			InView.UnscaledViewRect.Size(),
			this,
			InView,
			FCustomRenderPassBase::ERenderMode::DepthAndBasePass,
			FCustomRenderPassBase::ERenderOutput::Normal
		);
		PassInput.CustomRenderPass = NormalPass;
		Scene->AddCustomRenderPass(&InViewFamily, PassInput);

	}

	for (int32 ViewIndex = 0; ViewIndex < InViewFamily.Views.Num(); ++ViewIndex)
	{

		const FSceneView& InView = *InViewFamily.Views[ViewIndex];

		TSet<FPrimitiveComponentId> RevealPrimitiveIds;
		for (const TWeakObjectPtr<UVerisRevealComponent>& ComponentPtr : RevealComponents)
		{
			TStrongObjectPtr<UVerisRevealComponent> Primitive = ComponentPtr.Pin();

			if (Primitive.IsValid() && Primitive->bHoldout)
			{
				const FPrimitiveComponentId PrimId = Primitive->GetPrimitiveSceneId();

				if (InView.ShowOnlyPrimitives.IsSet())
				{
					if (InView.ShowOnlyPrimitives.GetValue().Contains(PrimId))
					{
						RevealPrimitiveIds.Add(Primitive->GetPrimitiveSceneId());
					}
				}
				else if (!InView.HiddenPrimitives.Contains(PrimId))
				{
					RevealPrimitiveIds.Add(Primitive->GetPrimitiveSceneId());
				}
			}
		}


		if (RevealPrimitiveIds.IsEmpty()) continue;


		FSceneInterface::FCustomRenderPassRendererInput PassInput;
		PassInput.EngineShowFlags = InViewFamily.EngineShowFlags;
		PassInput.EngineShowFlags.DisableFeaturesForUnlit();
		PassInput.EngineShowFlags.SetTranslucency(true);
		PassInput.EngineShowFlags.SetUnlitViewmode(true);

		PassInput.ViewLocation = InView.ViewMatrices.GetViewOrigin();
		PassInput.ViewRotationMatrix = InView.ViewMatrices.GetViewMatrix().RemoveTranslation();
		PassInput.ViewRotationMatrix.RemoveScaling();
		PassInput.ProjectionMatrix = InView.ViewMatrices.GetProjectionMatrix();
		PassInput.ViewActor = InView.ViewActor;

		PassInput.ShowOnlyPrimitives = RevealPrimitiveIds;
		PassInput.bIsSceneCapture = true;

		FVerisRevealRenderPass* ColorPass = new FVerisRevealRenderPass(
			InView.UnscaledViewRect.Size(),
			this,
			InView,
			FCustomRenderPassBase::ERenderMode::DepthAndBasePass,
			FCustomRenderPassBase::ERenderOutput::SceneColorAndDepth
		);
		PassInput.CustomRenderPass = ColorPass;
		Scene->AddCustomRenderPass(&InViewFamily, PassInput);

		FVerisRevealRenderPass* NormalPass = new FVerisRevealRenderPass(
			InView.UnscaledViewRect.Size(),
			this,
			InView,
			FCustomRenderPassBase::ERenderMode::DepthAndBasePass,
			FCustomRenderPassBase::ERenderOutput::Normal
		);
		PassInput.CustomRenderPass = NormalPass;
		Scene->AddCustomRenderPass(&InViewFamily, PassInput);

	}

	for (int32 ViewIndex = 0; ViewIndex < InViewFamily.Views.Num(); ++ViewIndex)
	{

		const FSceneView& InView = *InViewFamily.Views[ViewIndex];

		TSet<FPrimitiveComponentId> TotalPrimitiveIds;
		for (const TWeakObjectPtr<UVerisRevealComponent>& ComponentPtr : RevealComponents)
		{
			TStrongObjectPtr<UVerisRevealComponent> Primitive = ComponentPtr.Pin();

			if (Primitive.IsValid() && Primitive->bHoldout)
			{
				const FPrimitiveComponentId PrimId = Primitive->GetPrimitiveSceneId();

				if (InView.ShowOnlyPrimitives.IsSet())
				{
					if (InView.ShowOnlyPrimitives.GetValue().Contains(PrimId))
					{
						TotalPrimitiveIds.Add(Primitive->GetPrimitiveSceneId());
					}
				}
				else if (!InView.HiddenPrimitives.Contains(PrimId))
				{
					TotalPrimitiveIds.Add(Primitive->GetPrimitiveSceneId());
				}
			}
		}
		for (const TWeakObjectPtr<UVerisGhostComponent>& ComponentPtr : GhostComponents)
		{
			TStrongObjectPtr<UVerisGhostComponent> Primitive = ComponentPtr.Pin();

			if (Primitive.IsValid() && Primitive->bHoldout)
			{
				const FPrimitiveComponentId PrimId = Primitive->GetPrimitiveSceneId();

				if (InView.ShowOnlyPrimitives.IsSet())
				{
					if (InView.ShowOnlyPrimitives.GetValue().Contains(PrimId))
					{
						TotalPrimitiveIds.Add(Primitive->GetPrimitiveSceneId());
					}
				}
				else if (!InView.HiddenPrimitives.Contains(PrimId))
				{
					TotalPrimitiveIds.Add(Primitive->GetPrimitiveSceneId());
				}
			}
		}



		if (TotalPrimitiveIds.IsEmpty()) continue;


		FSceneInterface::FCustomRenderPassRendererInput PassInput;
		PassInput.EngineShowFlags = InViewFamily.EngineShowFlags;
		PassInput.EngineShowFlags.DisableFeaturesForUnlit();
		PassInput.EngineShowFlags.SetTranslucency(true);
		PassInput.EngineShowFlags.SetUnlitViewmode(true);

		PassInput.ViewLocation = InView.ViewMatrices.GetViewOrigin();
		PassInput.ViewRotationMatrix = InView.ViewMatrices.GetViewMatrix().RemoveTranslation();
		PassInput.ViewRotationMatrix.RemoveScaling();
		PassInput.ProjectionMatrix = InView.ViewMatrices.GetProjectionMatrix();
		PassInput.ViewActor = InView.ViewActor;

		PassInput.ShowOnlyPrimitives = TotalPrimitiveIds;
		PassInput.bIsSceneCapture = true;

		FVerisTotalRenderPass* ColorPass = new FVerisTotalRenderPass(
			InView.UnscaledViewRect.Size(),
			this,
			InView,
			FCustomRenderPassBase::ERenderMode::DepthAndBasePass,
			FCustomRenderPassBase::ERenderOutput::SceneColorAndDepth
		);
		PassInput.CustomRenderPass = ColorPass;
		Scene->AddCustomRenderPass(&InViewFamily, PassInput);
	}
}


void FVerisRendererSceneViewExtension::PostRenderViewFamily_RenderThread(FRDGBuilder& GraphBuilder, FSceneViewFamily& InViewFamily)
{
	GhostColorPerView_RenderThread.Reset();
	GhostNormalPerView_RenderThread.Reset();

	RevealColorPerView_RenderThread.Reset();
	RevealNormalPerView_RenderThread.Reset();

	TotalColorPerView_RenderThread.Reset();
}

void FVerisRendererSceneViewExtension::PrePostProcessPass_RenderThread(FRDGBuilder& GraphBuilder, const FSceneView& InView, const FPostProcessingInputs& Inputs)
{
	TRefCountPtr<IPooledRenderTarget>* GhostColorRT = GhostColorPerView_RenderThread.Find(InView.GetViewKey());
	TRefCountPtr<IPooledRenderTarget>* GhostNormalRT = GhostNormalPerView_RenderThread.Find(InView.GetViewKey());
	TRefCountPtr<IPooledRenderTarget>* RevealColorRT = RevealColorPerView_RenderThread.Find(InView.GetViewKey());
	TRefCountPtr<IPooledRenderTarget>* RevealNormalRT = RevealNormalPerView_RenderThread.Find(InView.GetViewKey());
	TRefCountPtr<IPooledRenderTarget>* TotalColorRT = TotalColorPerView_RenderThread.Find(InView.GetViewKey());

	if (!GhostColorRT) return;
	if (!GhostNormalRT) return;
	if (!RevealColorRT) return;
	if (!RevealNormalRT) return;
	if (!TotalColorRT) return;

	FRDGTextureRef GhostColorTexture = GraphBuilder.RegisterExternalTexture(*GhostColorRT);
	FRDGTextureRef GhostNormalTexture = GraphBuilder.RegisterExternalTexture(*GhostNormalRT);
	FRDGTextureRef RevealColorTexture = GraphBuilder.RegisterExternalTexture(*RevealColorRT);
	FRDGTextureRef RevealNormalTexture = GraphBuilder.RegisterExternalTexture(*RevealNormalRT);
	FRDGTextureRef TotalColorTexture = GraphBuilder.RegisterExternalTexture(*TotalColorRT);

	FVerisPS::FParameters* PassParameters = GraphBuilder.AllocParameters<FVerisPS::FParameters>();

	PassParameters->View = InView.ViewUniformBuffer;
	PassParameters->SceneTextures = Inputs.SceneTextures;

	PassParameters->Sampler = TStaticSamplerState<>::GetRHI();
	PassParameters->GhostColorTexture = GhostColorTexture;
	PassParameters->GhostNormalTexture = GhostNormalTexture;
	PassParameters->RevealColorTexture = RevealColorTexture;
	PassParameters->RevealNormalTexture = RevealNormalTexture;
	PassParameters->TotalColorTexture = TotalColorTexture;
	PassParameters->CameraForwardVector = FVector4f(FVector3f(InView.ViewRotation.Vector()), 0.0f);

	PassParameters->RenderTargets[0] = FRenderTargetBinding(Inputs.SceneTextures->GetContents()->SceneColorTexture, ERenderTargetLoadAction::ELoad);

	FGlobalShaderMap* GlobalShaderMap = GetGlobalShaderMap(InView.GetFeatureLevel());
	FVerisPS::FPermutationDomain PermutationVector;
	TShaderMapRef<FVerisPS> PixelShader(GlobalShaderMap, PermutationVector);

	FPixelShaderUtils::AddFullscreenPass(
		GraphBuilder,
		GlobalShaderMap,
		RDG_EVENT_NAME("Veris Merge PS"),
		PixelShader,
		PassParameters,
		InView.UnscaledViewRect,
		TStaticBlendState<CW_RGB, BO_Add, BF_SourceAlpha, BF_InverseSourceAlpha, BO_Add, BF_One, BF_Zero>::GetRHI()
	);



}



