# Supplied Bedrock ELF validation

## Purpose

Before matching native function signatures or deriving runtime addresses, verify that the exact supplied libminecraftpe.so is a complete ELF shared object for Android ARM64.

Run from the repository root:

```sh
python3 scripts/verify_bedrock_binary.py /path/to/libminecraftpe.so
```

The validator checks:

- ELF magic, ELF64 class and little-endian encoding.
- AArch64 machine type (EM_AARCH64 = 183).
- Program-header table bounds.
- Every program segment's file-backed range against the actual file size.
- The section-header table when the ELF header declares one.
- Presence of PT_LOAD and PT_DYNAMIC segments.
- GNU build ID from PT_NOTE when available.

The workflow tests the validator against generated complete, truncated and wrong-ABI ELF fixtures. The game library itself is not committed to the repository and is not uploaded as a CI artifact.

## Current supplied-file result

The libminecraftpe.so currently available in the development environment is not structurally complete:

- Physical file size: 315,457,536 bytes.
- ELF header declares the section-header table at byte 340,428,840.
- PT_LOAD segment 1 declares an end at byte 327,759,696.
- PT_DYNAMIC declares an end at byte 340,427,344.
- PT_NOTE declares an end at byte 336,822,460.

The file ends before multiple declared file-backed ELF ranges. The current dump therefore cannot be used as a trustworthy source for full signature validation or disassembly.

SHA-256 of the currently available file:
`81939846a2ed84086e118a3f455c7604d1d6ec911afdb90e8094ada7d055e7dc`

A complete copy of the same Bedrock 26.71 libminecraftpe.so is required before validating the remaining executable ranges and matching hooks. Do not compensate for a truncated file by guessing offsets, symbols, or function signatures.
