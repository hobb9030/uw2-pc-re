# Contributing

Contributions are welcome. This is a volunteer research and preservation
project; the most valuable contributions are small, well-evidenced and honest
about what they do and do not prove.

Before contributing, please read:

1. [LEGAL.md](LEGAL.md) — no game files, no extracted assets, no save files.
2. [docs/status.md](docs/status.md) — what is finished and what is not.
3. [docs/collaboration.md](docs/collaboration.md) — detailed contribution guide.
4. [docs/ai-collaboration.md](docs/ai-collaboration.md) — if you use AI models
   or agents.
5. [AGENTS.md](AGENTS.md) — the short contract for AI agents and AI-assisted
   work.
6. [src_dos/README.md](src_dos/README.md) — the C-source recovery workspace,
   a separate task from the portable port.

## Quick rules

- Work on one logical change per pull request.
- Keep code and documentation in English.
- Preserve original numeric widths, RNG order and timing semantics.
- Mark unverified behaviour with `[D]` or `[G]`; only mark `[F]` with a
  reproducible check.
- Never commit original game data or local research dumps.
- State how you verified your change and what you could not verify.
- Do not claim tests passed unless you ran them.
- Be kind and patient in review.

## Development workflow

```sh
# Configure and build (adjust SDL3 path as needed)
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/SDL3
cmake --build build --config Release

# Run from the repository root with a legally obtained uw2_orig/ directory
./build/bin/uw2_port
```

At present there is no public test target; the private data-driven harness is
being prepared. If a change can be checked without game data, include a small
self-contained check or describe the expected result clearly.

## Licensing

By opening a pull request you confirm that you have the right to submit your
contribution and that original parts of it are licensed under the MIT License
(see [LICENSE](LICENSE)). Third-party material must carry its own license and
attribution. Game content remains the property of its rights holders.

## Reporting issues

Include the operating system, compiler version, SDL3 version, build command,
exact steps to reproduce, expected vs actual behaviour and whether you were
using a legally obtained copy of the original game. Do not attach game files.
