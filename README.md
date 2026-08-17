# Project Acoustics Sample Project (Unreal Editor plug-in and Wwise plug-in)

> [!IMPORTANT]
>
> Please download the sample project from [GitHub Releases](https://github.com/viayulo/AcousticsGameWwise/releases).
>
> This project requires `Git LFS` to function properly. Downloading as a ZIP archive may result in missing or broken assets. Note that cloning may fail if GitHub's monthly LFS bandwidth limit is reached.

See [aka.ms/acoustics](https://github.com/viayulo/ProjectAcoustics) for complete documentation.

The Project Acoustics Sample Project consists of a Wwise project and an Unreal Project.

## Details

A wave physics-based package that – while maintaining designer control and freedom - calculates acoustic parameters for portalling, reverb, occlusion and obstruction based on the materials and geometry of your virtual world.

A middleware editor plug-in for acoustic simulation parameter control:
- Participating mesh elements and probe points
- Material selection
- Analysis frequency
- Connection to customer’s Azure Batch subscription

A middleware runtime plug-in for post-simulation design considerations:
- Azure based calculation of acoustic parameters
- Middleware runtime plug-in for post-bake parameter adjustments
- Cross-platform Spatial Audio DSP (HRTF + Reverb)
- Beta support for limited dynamic objects (doors)

## Setup

The Project Acoustics Unreal plugin should already be setup in `AcousticsGame\Plugins\ProjectAcoustics`

### 1. Install the Project Acoustics Wwise plugin

* Open Wwise Launcher. In Plugins tab, under Install New Plugins, select `Add From Directory`. Point to the 'AcousticsWwisePlugin' directory. Complete that process.

### 2. Set up Wwise in the Unreal project

* Open Wwise Launcher. In Unreal Engine tab, open the sample Unreal Project `AcousticsGame\AcousticsGame.uproject`

* Select `Modify/Integrate Wwise in Project`. Complete that process.

### 3. Make necessary modifications to the Wwise code inside Unreal.

* Inside `AcousticsGame\Plugins\ProjectAcoustics\Resources`, run `PatchWwise.bat`. Wait for that to finish.

* If you do not have the DirectX SDK installed, you will need to comment out the line containing DXSDK_DIR in `AcousticsGame\Plugins\Wwise\Source\AkAudio\AkAudio.Build.cs`

### 4. Open the Unreal Project.

* If it asks you to rebuild modules, select Yes.
