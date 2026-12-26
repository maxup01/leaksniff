# AGENTS.md

## Agent skills

### Issue tracker

Issues live as local markdown files under `.scratch/<feature>/`. See `docs/agents/issue-tracker.md`.

### Triage labels

Default vocabulary (`needs-triage`, `needs-info`, `ready-for-agent`, `ready-for-human`, `wontfix`), recorded as a `Status:` line in each issue file. See `docs/agents/triage-labels.md`.

### Domain docs

Single-context: one `GLOSSARY.md` and `docs/adr/` at the repo root. See `docs/agents/domain.md`.

## Architecture rules

- Split components by logical responsibility. There is no shared storage component: each component owns and manages its own persistence.
- Each component exposes traits in a `*-api` crate and implements them in a separate implementation crate.
- A component depends only on `types` and other components' `*-api` crates, never on another implementation crate.
- Only the wiring crate (`node`) depends on concrete implementations and assembles them.
- Keep changes as small as possible. A change should touch one crate, or two when `node` also needs updating. If a change has to cross more crates, flag it before making it.
- Logging belongs only in `node`. Components don't log and don't depend on logging crates. `node` logs around the calls it makes into components, e.g. by wrapping their trait implementations.
- Functions that do a narrow job report errors only through their `Result` return type. They don't log, panic, `unwrap`, or swallow errors; they propagate them up to `node`, which decides how to log and handle them.
- Work in small increments: one method or function at a time, never large changes in one go.

## Development workflow: test-driven

1. Start from the spec, i.e. the issue under `.scratch/<feature>/`.
2. Create a dummy implementation of the component's traits: it compiles, with placeholder method bodies.
3. Write tests that pin down the behaviour the spec asks for. They should fail (red).
4. Implement the methods one at a time until the tests pass (green), then refactor.
5. Once a core component passes its tests, formally verify it: in Rust with [Verus](https://github.com/verus-lang/verus); in other languages with that language's equivalent verification tool. The verified specs should state the same behaviour the tests check.
6. Only once the component is done, add minimal documentation: why the component exists and why it works the way it does. Don't write documentation while writing tests or developing functionality.

## Ports and adapters (hexagonal)

- Each component's core logic depends only on ports, which are traits. Everything external (storage engine, network, clock, RPC transport) is an adapter that implements a port.
- The `*-api` traits are the ports between components. A component's own persistence also goes through a port it defines, with the storage engine as an adapter.
- An adapter can live outside Rust, e.g. Elixir for connection handling, Python for tooling, or other languages. It then implements a port across a process boundary (IPC, gRPC, or similar), with a thin Rust adapter crate on our side.
- Keep port signatures language-neutral so they can cross a process boundary: plain serializable data from `types`, no Rust-only constructs in what crosses the boundary, and fallible results that leave room for transport errors.
- `node` picks the adapters (in-process Rust or external) and wires them in.
