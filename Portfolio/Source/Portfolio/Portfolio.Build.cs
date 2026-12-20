// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Portfolio : ModuleRules
{
	public Portfolio(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
	
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput" });

		PrivateDependencyModuleNames.AddRange(new string[] {
            "UMG", "Slate", "SlateCore", "CommonUI", "CommonInput",
            "ModelViewViewModel", "FieldNotification"
        });
        PrivateIncludePaths.Add(ModuleDirectory + "/StreetUI");

        if (Target.bBuildEditor)
        {
            PrivateDependencyModuleNames.AddRange(new string[] {
                "UMGEditor", "UnrealEd", "AssetRegistry"
            });
        }
    }
}
