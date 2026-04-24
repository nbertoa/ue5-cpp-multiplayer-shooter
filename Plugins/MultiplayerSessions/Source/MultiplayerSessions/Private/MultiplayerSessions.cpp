// Copyright Nicolás Bertoa - All Rights Reserved

#include "MultiplayerSessions.h"

#define LOCTEXT_NAMESPACE "FMultiplayerSessionsModule"

void FMultiplayerSessionsModule::StartupModule()
{
	// Called after the module is loaded into memory.
}

void FMultiplayerSessionsModule::ShutdownModule()
{
	// Called before the module is unloaded. Supports dynamic reloading.
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FMultiplayerSessionsModule, MultiplayerSessions)
