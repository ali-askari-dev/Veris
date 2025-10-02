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
#include "SceneRendering.h"
#include "SceneRendererInterface.h"
#include "ScenePrivate.h"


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
		, ViewRect(FIntPoint(), InRenderTargetSize)
	{
	}

	virtual void OnPreRender(FRDGBuilder& GraphBuilder)
	{

		if (ParentExtension->ViewRectPerView_RenderThread.Contains(ViewId))
			RenderTargetSize = ParentExtension->ViewRectPerView_RenderThread[ViewId].Size();
		
		switch (GetRenderOutput())
		{
		case ERenderOutput::SceneColorAndAlpha:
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
		case ERenderOutput::SceneColorAndAlpha:
			ParentExtension->CollectGhostColor(ViewId, GraphBuilder.ConvertToExternalTexture(RenderTargetTexture));
			break;
		case ERenderOutput::Normal:
			ParentExtension->CollectGhostNormal(ViewId, GraphBuilder.ConvertToExternalTexture(RenderTargetTexture));
			break;
		}
	}

	void SetViewRect(const FIntRect& InViewRect)
	{
		ViewRect = InViewRect;
		RenderTargetSize = ViewRect.Size();
	}

private:
	FVerisRendererSceneViewExtension* ParentExtension;
	const uint32 ViewId;
	const ERHIFeatureLevel::Type ViewFeatureLevel;
	FIntRect ViewRect;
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
			FCustomRenderPassBase::ERenderOutput::SceneColorAndAlpha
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


}


void FVerisRendererSceneViewExtension::PostRenderViewFamily_RenderThread(FRDGBuilder& GraphBuilder, FSceneViewFamily& InViewFamily)
{
	GhostColorPerView_RenderThread.Reset();
	GhostNormalPerView_RenderThread.Reset();

	RevealColorPerView_RenderThread.Reset();
	RevealNormalPerView_RenderThread.Reset();

	TotalColorPerView_RenderThread.Reset();

	ViewRectPerView_RenderThread.Reset();
}

void FVerisRendererSceneViewExtension::PrePostProcessPass_RenderThread(FRDGBuilder& GraphBuilder, const FSceneView& InView, const FPostProcessingInputs& Inputs)
{
	if (!InView.bIsViewInfo)
		return;

	const FViewInfo& ViewInfo = static_cast<const FViewInfo&>(InView);
	auto& S = ViewInfo.ViewRect;


	TRefCountPtr<IPooledRenderTarget>* GhostColorRT = GhostColorPerView_RenderThread.Find(InView.GetViewKey());
	TRefCountPtr<IPooledRenderTarget>* GhostNormalRT = GhostNormalPerView_RenderThread.Find(InView.GetViewKey());

	if (!GhostColorRT) return;
	if (!GhostNormalRT) return;

	FRDGTextureRef GhostColorTexture = GraphBuilder.RegisterExternalTexture(*GhostColorRT);
	FRDGTextureRef GhostNormalTexture = GraphBuilder.RegisterExternalTexture(*GhostNormalRT);

	FVerisPS::FParameters* PassParameters = GraphBuilder.AllocParameters<FVerisPS::FParameters>();

	PassParameters->View = InView.ViewUniformBuffer;
	PassParameters->SceneTextures = Inputs.SceneTextures;

	PassParameters->Sampler = TStaticSamplerState<>::GetRHI();
	PassParameters->GhostColorTexture = GhostColorTexture;
	PassParameters->GhostNormalTexture = GhostNormalTexture;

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
		S,
		//TStaticBlendState<CW_RGB, BO_Add, BF_SourceAlpha, BF_InverseSourceAlpha, BO_Add, BF_One, BF_Zero>::GetRHI()
		TStaticBlendState<CW_RGB>::GetRHI()
	);



}



void FVerisRendererSceneViewExtension::PreRenderView_RenderThread(FRDGBuilder& GraphBuilder, FSceneView& InView)
{
	if (InView.bIsViewInfo)
	{
		FViewInfo& ViewInfo = static_cast<FViewInfo&>(InView);
		auto& S = ViewInfo.ViewRect;

		ViewRectPerView_RenderThread.Add(InView.GetViewKey(), S);
	}
}

