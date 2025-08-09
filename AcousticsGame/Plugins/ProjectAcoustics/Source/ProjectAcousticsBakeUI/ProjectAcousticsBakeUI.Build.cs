// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License.

using UnrealBuildTool;
using System.IO;

public class ProjectAcousticsBakeUI : ModuleRules
{
    public ProjectAcousticsBakeUI(ReadOnlyTargetRules Target) : base(Target)
    {
        //PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        PCHUsage = ModuleRules.PCHUsageMode.Default;
        OptimizeCode = CodeOptimization.InShippingBuildsOnly;
        PrivatePCHHeaderFile = "Public/AcousticsEditorModule.h";

        PublicIncludePaths.AddRange(
            new string[] {
                // ... add public include paths required here ...
            }
            );


        PrivateIncludePaths.AddRange(
            new string[] {
                "../ThirdParty/Include",
                "../Source/ProjectAcoustics/Public"
                // ... add other private include paths required here ...
            }
            );


        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core",
#if UE_4_22_OR_LATER
                "MeshDescription",
#endif
                "ProjectAcoustics"
                // ... add other public dependencies that you statically link with here ...
            }
            );


        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                "CoreUObject",
                "Engine",
                "RenderCore",
                "Slate",
                "SlateCore",
                "InputCore",
                "UnrealEd",
                "LevelEditor",
                "EditorStyle",
                "Projects",
#if UE_4_20_OR_LATER
                "NavigationSystem",
#else
                "NavMesh",
#endif
                "RawMesh",
                "Landscape",
                "DesktopWidgets",
                "PropertyEditor"
                // ... add private dependencies that you statically link with here ...
            }
            );


        DynamicallyLoadedModuleNames.AddRange(
            new string[]
            {
                // ... add any modules that your module loads dynamically here ...
            }
            );

        const string DllName = "Triton.Preprocessor.dll";

        var configuration = "Release";
        var arch = "Win64";
        var thirdPartyDir = Path.GetFullPath(Path.Combine(ModuleDirectory, "../../ThirdParty/"));
        var thirdPartyLibPath = Path.Combine(Path.Combine(thirdPartyDir, arch), configuration);
        var tritonPreprocessorDllPath = Path.Combine(thirdPartyLibPath, DllName);

        PublicLibraryPaths.Add(thirdPartyLibPath);
        PublicAdditionalLibraries.Add("Triton.Preprocessor.lib");

        PublicDelayLoadDLLs.Add(DllName);
#if UE_4_20_OR_LATER
        RuntimeDependencies.Add(tritonPreprocessorDllPath);
#else
        RuntimeDependencies.Add(new RuntimeDependency(tritonPreprocessorDllPath));
#endif
    }
}
