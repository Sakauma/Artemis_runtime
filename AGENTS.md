# Working in this repository

- Read [CONTRIBUTING.md](CONTRIBUTING.md) for tests and [the maintenance notes](docs/engine-maintenance.md) before changing the engine.
- Keep gameplay changes focused on HENPRI on macOS. Preserve existing Android and embedding interfaces when editing shared code.
- Put regression cases in `tests/` and register them in `tests/CMakeLists.txt`.
- Keep game files and personal saves outside the checkout.
