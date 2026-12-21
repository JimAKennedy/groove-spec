# Groove spec

A specification language for drum rhythms. A groove spec is a JSON document that
says what a rhythm is; any engine that supports it can perform it.

**Nothing is implemented yet.** This repository currently holds the design:

- [Vision](docs/plans/language-v1/vision.md): why this exists and what is built first
- [Language design](docs/language-design.md): what a spec can say and what it means

The first engine will be [Poly](https://github.com/JimAKennedy/poly), a polymetric
drum sequencer.

## Contributing code from elsewhere

This repository is Apache-2.0. Do not copy in code from GPL or AGPL projects,
including TidalCycles, Strudel and SuperCollider. Section 9 of the language design
lists what may be reused and what is for reference only.

## License

Apache-2.0. See [LICENSE](LICENSE).
