# Contributor instructions

This maintenance line targets playable HENPRI on macOS; see
[`docs/henpri-status.md`](docs/henpri-status.md) for the accepted scope.
Read `AGENT.md` for engine layering and regression conventions. Preserve the
existing Android library and embedding interfaces when touching shared code;
they are not additional gameplay targets for this project.

Keep Android JNI method signatures, NativeActivity entry points and existing host
defaults intact when adding embedded build options. Do not introduce Flutter or
downstream product dependencies into the engine. Validate the actual Tyranor-Next
Activity/plugin contract as well as the original shell; dynamic export names alone
do not establish JNI compatibility. See the embedded-host section in `AGENT.md`
and `docs/embedding.md` for build and regression requirements.
