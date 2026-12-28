# Ephone

Ephone is a native Android ARM64 mod for Minecraft Bedrock, loaded by LeviLauncher. It is developed from the BedrockTools codebase and currently targets Minecraft Bedrock **26.71**.

## Project goals

- A first-person smartphone model held in the player's offhand.
- A dedicated HUD button to take out and store the phone.
- A touch-first, full-screen phone interface.
- Local phone applications: profile, contacts, messages, social feed, gallery, and settings.
- Player-to-player messaging and voice calls through an independent service backend.
- Android ARM64 / OpenGL ES integration through LeviLauncher and Preloader.

## Current foundation

The repository contains the inherited BedrockTools native runtime, event bus, SDK wrappers, signature scanner, render passes, module registry, configuration manager, and JNI overlay bridge. Those components are being adapted incrementally; their presence does not mean the Ephone smartphone features are already implemented.

The internal C++ namespace and public headers still use `bedrocktools` to avoid breaking the inherited SDK surface while the native package identity is Ephone.

## Target platform

- LeviLauncher for Android
- Android ABI: `arm64-v8a`
- Graphics: OpenGL ES
- Native language: C++20
- Android NDK: r28c
- Minecraft Bedrock: `1.26.71*`

## Build

Requirements: xmake, Python 3, and Android NDK r28c.

```sh
xmake f -y -p android -a arm64-v8a -m release \
  --ndk=/path/to/android-ndk-r28c \
  --ndk_sdkver=28 --ndk_stdcxx=c++_shared
xmake -r -y
```

The Android release target generates `libEphone.so` and `Ephone.levipack`.

The `.levipack` is a ZIP-compatible LeviLauncher package. Its root contains `manifest.json`, `libEphone.so`, and `resources/minecraft.ttf`. The packaging script validates ELF class, endianness, AArch64 machine type, manifest, archive entries, and CRC before publishing.

## GitHub Actions

The workflow `.github/workflows/build.yml` builds the Android ARM64 release with NDK r28c, packages the `.levipack`, checks its archive integrity, and uploads both the package and raw shared library as workflow artifacts.

## Native reverse-engineering inputs

Use `scripts/verify_bedrock_binary.py /path/to/libminecraftpe.so` before validating signatures. The current supplied library dump is truncated; see [Bedrock ELF validation](docs/BEDROCK_BINARY_VALIDATION.md). Do not add offsets or signatures until the complete 26.71 binary has passed this check.

## Phone model source

The first handset source mesh is in `assets/phone/phone.obj` with materials in `assets/phone/phone.mtl`. It is an editable source asset, not yet attached to the player or drawn by the Bedrock renderer. `scripts/validate_phone_obj.py` and the host CI tests validate its geometry references and material names.

## Compatibility and reverse engineering policy

The manifest's Minecraft version declaration is a compatibility target, not proof that every inherited signature or structure is valid for a particular game binary. Signatures used by runtime hooks must be validated against the exact `libminecraftpe.so` build. Ambiguous or missing critical signatures must fail closed; do not substitute guessed offsets or symbols.

## Development status

The native package identity and initial `.levipack` CI pipeline are established in the feature branch. The phone state controller, dedicated HUD button, global-frame full-screen draw-command UI, app navigation, Android touch routing, Back/Escape handling, editable handset OBJ/MTL source, OBJ validator and ELF integrity validator are implemented in the feature branch. The UI currently shows local preview/empty states; the handset is not yet attached to the player, and persistent social services, messaging transport and voice calls remain implementation work.
