// Copyright Epic Games, Inc. All Rights Reserved.

#include "VerisRenderer.h"
#include "Interfaces/IPluginManager.h"

#define LOCTEXT_NAMESPACE "FVerisRendererModule"

void FVerisRendererModule::StartupModule()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module
	AddShaderSourceDirectoryMapping(TEXT("/Plugin/VerisRenderer"), FPaths::Combine(IPluginManager::Get().FindPlugin(TEXT("VerisRenderer"))->GetBaseDir(), TEXT("Shaders")));
}

void FVerisRendererModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FVerisRendererModule, VerisRenderer)