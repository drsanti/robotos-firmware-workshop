# Distribution contract

The public workshop is the sole participant entry point. Include only approved distributable SDK static archives, public headers, intended board HAL/ports, required third-party dependencies and notices, complete example applications, approved models and preview binaries. Never copy proprietary SDK implementations, private models/datasets, device backups, credentials, user NVS or unintended debug/build paths. Respect license/redistribution obligations; do not choose a new blanket license without owner direction.

## SDK
Pin one tested SDK candidate/version, ABI, exact ESP-IDF/compiler/target/dependency matrix, feature configuration, source revision where approved, and SHA-256 per artifact. Include all transitive dependencies and valid imported IDF components. No private GitHub credentials, hidden sibling repository or private source required. Verify clean-room builds from the exact distributed package, not the development tree.

## Preview
Target v0.4.1; if only a release candidate is available label the exact RC version honestly, never relabel old binaries. Both boards must have matching validated bootloader, partition table, application image, flash arguments and manifest (including board, target, version, hashes and offsets). Use the approved canonical firmware distribution or verified export. Flash tool checks board selection and hashes, detects mismatch when reliable, asks confirmation for actual flash, preserves NVS by default, and refuses incompatible layouts unless an authorized documented migration is selected. No destructive reset as routine recovery. Support required OSs and serial port selection; no hardcoded port. Preview demonstrates real supported hardware and approved AI where available; missing models reported explicitly.

## Models
Use real evaluated and approved INT8 models, not deterministic runtime fixtures mislabeled as trained classifiers:
- Motion: rotate/shake (2, no background); idle/rotate/shake (3); idle/rotate/shake/walk/run (5).
- Speech: background/start/stop/next (4).
Provide exact bytes, model metadata (identity, digest, profile, tensor shapes/quantization, ordered classes/stable IDs/roles/policies, memory), provenance and evaluation/limitations, license and conversion/embed files generated consistently. No mandatory student training or model provisioning from a private service. Fresh boards must work using bundled approved model or verified automatic/documented provisioning without file edits. If approved recordings/models are unavailable, report blocked; do not fabricate them.

## Integration
Core development and canonical image distribution stay separate. Import approved versioned outputs rather than duplicating SDK maintenance. Host examples use real compatible canonical middleware contracts; avoid ad hoc message IDs and fabricated event scores. Bundle required public host tooling or provide a verified public installation path. Keep old workshop repository unchanged.
