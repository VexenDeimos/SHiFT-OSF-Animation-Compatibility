# SHiFT - OSF Animation Compatibility

Standalone SFSE compatibility patch for SHiFT - Seamless Shoulder Swap and OSF Animation. It resolves a FreeFly camera hook conflict that can prevent SHiFT from recovering its camera binding and make shoulder switching unavailable.

## Requirements

- Starfield 1.16.244 and its matching SFSE version
- [SHiFT - Seamless Shoulder Swap 1.0.1](https://www.nexusmods.com/starfield/mods/18973) (internal DLL version 0.2.0.0)
- [OSF Animation 2.1.0](https://www.nexusmods.com/starfield/mods/17457)

SAD and the SHiFT DualSense Compatibility patch are not required. This fix is independent of input device. Keep both original mods installed. The patch validates the exact supported upstream binaries and refuses to modify unrecognized versions.

## Installation

Install the release archive as a separate mod using MO2 or Vortex, or copy its `SFSE` directory into Starfield's `Data` directory. Launch through SFSE. No original mod files need to be overwritten. The camera diagnostic plugin is not required.

Check `Documents\My Games\Starfield\SFSE\Logs\SHiFTOSFCompatibility.log` for `ACTIVE`. A single SHiFT warning that FreeFlyCameraState slot 12 could not be hooked is expected. Repeated recovery warnings are not expected. If the patch reports `INACTIVE`, do not force it to apply. Restart the game after enabling or disabling the patch.

## How it works

SHiFT installs a supplementary FreeFlyCameraState slot 12 post-hook that OSF subsequently replaces. SHiFT then rejects its camera binding because its recorded hook no longer matches. The shim runs once at SFSE PostPostLoad before camera initialization. It verifies module fingerprints, PE metadata, the exact SHiFT call-site signature, and the vanilla FreeFly slot. It redirects one call to MakePostStub inside HookOtherStates (Shift.dll RVA 0x10EAE). The relay compares the live vtable in RSI against Starfield RVA 0x4D05260. For FreeFly alone, it returns null and uses SHiFT's existing optional-hook failure path. All other calls go to the original function. The shim does not write game camera vtables, disable SHiFT recovery validation, or modify upstream DLL files on disk. OSF retains responsibility for its FreeFly camera hooks.

## Build from source

Install LLVM for Windows with `clang` and `lld-link` on PATH. In PowerShell 7 from the repository root:

```powershell
clang --version
lld-link --version
.\build.ps1
```

The resulting `SHiFTOSFCompatibility.dll` is written to the repository root. The script prints its SHA256. No external SDK is needed. To package, place the DLL in `SFSE/Plugins/` at the archive root.

## Validation and limitations

The v0.1.0 functional implementation passed local in-game regression testing as reported by the maintainer, including an OSF animation and subsequent shoulder switching. Version 1.0.0 changes the version metadata and documentation only; test the newly compiled binary before publishing. The patch is deliberately version-locked; game or upstream mod updates require verification. File fingerprints serve as compatibility guards, not cryptographic security signatures.

## Credits and licensing

Credit to the authors of SHiFT and OSF Animation for their original mods. No upstream source files or DLLs are bundled. Review the upstream licenses and choose the distribution license for this independent shim before publishing.
