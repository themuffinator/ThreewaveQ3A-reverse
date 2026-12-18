# AGENTS

## Mission
- Reverse engineer and replicate the original ThreewaveQ3A source code.

## Constraints
- Do not modify anything under `ref/`.
- Changes in `src/` must only be made to accurately replicate the original ThreewaveQ3A source.

## References
- `ref/QVM/` contains the QVMs for Quake III Arena and ThreewaveQ3A.
- `ref/SourceCode/` contains Quake III Arena source code.
- `ref/Assets/` and `ref/Installation/` contain ThreewaveQ3A assets and install files.

## Recommended workflow
1. Treat the QVMs as the ground truth for behavior.
2. Build a low-level translation/disassembly of both Quake III Arena and ThreewaveQ3A QVMs.
3. Diff the two translations to identify changes introduced by ThreewaveQ3A.
4. Map the deltas back into `src/` to reconstruct the original ThreewaveQ3A code.
5. Keep reverse-engineering artifacts and mapping notes in a dedicated `reverse_engineering/` directory.
