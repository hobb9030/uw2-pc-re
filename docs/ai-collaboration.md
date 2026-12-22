# Collaboration with frontier AI models and agents

This project is designed to be a good target for contributors who have access
to frontier AI models or agent tooling. That access is most useful when it is
applied to **narrow, evidence-based tasks** with a human reviewing the result.
It is not a substitute for the original game files, careful comparison and
honest uncertainty.

Read [AGENTS.md](../AGENTS.md), [collaboration.md](collaboration.md) and
[research-methodology.md](research-methodology.md) first.

## What we need from AI-assisted contributors

### 1. Close a research question

Many behaviours are currently documented from secondary sources and marked
`[D]` or `[G]`. A strong AI-assisted contribution is a complete research loop:

1. Pick one small question (for example: one branch of a service, one VM action
   or one list/window behavior).
2. State the current hypothesis and where it comes from.
3. Design a minimal experiment that distinguishes hypotheses using a legally
   obtained copy of the original.
4. Compare the original's behaviour with the port and with the documentation.
5. Write the evidence down, update the code and change the marker only if
   justified.

The output should be a reviewable note plus a small code change, not a large
unverifiable dump.

### 2. Port or test a missing subsystem

Good candidates are listed in [roadmap.md](roadmap.md):

- story-host integration, story actions, quests, royal missions, character
  storylines, prologues and endings;
- full sea/world navigation and strategic fleet behaviour;
- remaining shipyard, harbour, palace, collector/cartographer and guild-job
  branches, plus combat/duel parity and the ending sequence;
- audio (OPL2/OPL3 and the original music driver);
- the public test harness and deterministic input scripts;
- Linux/CI/packaging and path abstraction.

The most useful AI work is often **finding the right function and writing the
test**, not only generating C code.

### 3. Prepare public research

Turn a private title-and-offset note into a clear English research note with:

- the question being answered;
- the files and offsets involved;
- the method (command, experiment, observation);
- what was verified (`[F]`), what is still inferred (`[D]`/`[G]`);
- how to reproduce it without committing game data.

### 4. Review and translation

- Review C11 code for unintended behaviour changes.
- Translate comments and research notes into precise technical English.
- Check that numbers, opcodes, file names and citations survived translation.
- Point out where a comment claims more than the evidence supports.

## What not to do

- **Do not upload game binaries or data to a model or external service** unless
  you have the right to do so and the service's terms allow it. A legally
  obtained copy is still copyrighted. Prefer local models/agents and work from
  the user's machine. Never paste whole game files into a prompt.
- Do not send dump files, save files, extracted assets or large verbatim
  disassembly to public services. Describe the structure and the question.
- Do not ask an agent to write a full replacement of a large module without
  tests and a clear specification.
- Do not accept "looks correct" as verification.
- Do not write a claim like "verified by Ghidra" unless the check was actually
  run and can be reproduced.
- Do not let an agent add game assets "for testing".

## Recommended workflow

1. **Orient.** Read `AGENTS.md`, `docs/status.md`, `docs/architecture.md` and
   the target module. Use search rather than pasting a 14,000-line file into a
   prompt.
2. **Frame the task.** Write one sentence describing the question and the
   success criterion.
3. **Research first.** With the original locally, use the emulator/debugger,
   the research notes and limited code references. Record exact observations.
4. **Implement small.** Make the smallest code change that could satisfy the
   question. Keep the original arithmetic and RNG order.
5. **Verify.** Build, run a focused check, compare with the original. Ask a
   second model or a human to review the diff if available.
6. **Write evidence.** Update the code comment, research note or docs with
   `[F]`, `[D]` or `[G]` and the reason.
7. **Submit.** One focused pull request, no game data, environment details and
   verification commands included.

## Prompt shapes that work well

The following are starting points, not magic recipes. Replace placeholders.

### Research question prompt

```text
You are helping with an independent interoperability project for the 1994
MS-DOS game Uncharted Waters: New Horizons. The original files are on my local
machine only and must not be uploaded or copied into the repository.

Question: <one concrete behavior or data-layout question>.
Existing evidence: <summary and citations to research files>.
What I can run locally: <DOSBox/debugger/port build>.

Propose a minimal set of experiments that distinguishes the hypotheses.
For each experiment give the exact input, what to observe and what each outcome
would mean. Then wait for my results. Do not claim a result you have not seen.
```

### Implementation prompt

```text
Repository tree: <selected files and relevant docs, not the whole repo>.
Task: implement <small behavior> in <module>.
Constraints:
- C11; match the existing style;
- preserve 16-bit semantics and RNG call order;
- English comments; mark unverified branches [D] or [G];
- no game data in the repository;
- include a focused check and list what you could not verify.
Before editing, restate the expected behavior and identify the source line(s)
that justify each step. Stop if the evidence is insufficient.
```

### Review prompt

```text
Review this diff for unintended behavior changes in a reverse-engineering port.
Check: numeric widths and overflow, signed/unsigned conversions, RNG call order,
resource lifetimes, UI geometry relative to the documented original, English
comments, no game data, marker consistency. Separate confirmed bugs from
uncertainties. Do not invent requirements.
```

## Context management

- This repository is compact; prefer targeted file reads to dumping everything.
- Keep a per-task note with: question, files inspected, observations, open
  questions, next step. This is exactly what a future contributor needs.
- If an AI session produces useful evidence, convert it into a repository note
  rather than leaving it in chat history.
- When an agent is unsure, it should ask or mark the gap, not fill it with
  plausible-sounding fiction.

## Human responsibility

A human maintainer must:

- decide whether a change matches the project's goals;
- verify the build/test claims;
- ensure no game content, private research dumps or third-party code with
  incompatible terms entered the change;
- approve the evidence marker;
- answer legal or rights-holder concerns.

Frontier models can accelerate analysis and implementation enormously. They do
not change the project's legal posture or the rule that the original behaviour
is the truth. Keep that boundary clear and the contribution becomes valuable
to everyone.
