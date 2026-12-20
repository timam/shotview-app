# ShotView Project Guidelines

## 1. Project Overview

ShotView is a desktop photo viewer. Prioritize the integrity of users' photos, privacy, responsive interaction and consistent behavior across supported platforms.

These instructions apply throughout the project. Keep the root file focused on durable conventions. Add a nested `AGENTS.md` only where a component or platform needs distinct instructions.

## 2. Core Principles

- Use [Ponytail](.agents/skills/ponytail/SKILL.md) in full mode for coding tasks and [Ponytail Review](.agents/skills/ponytail-review/SKILL.md) for code reviews. Both skills are bundled from [Ponytail 5.4.0](https://github.com/DietrichGebert/ponytail).
- Make the smallest complete change that satisfies the request. Preserve unrelated work and user edits.
- Favor simple, readable solutions. Reuse existing behavior and remove duplication when the shared responsibility is clear.
- Avoid speculative abstractions, unrelated refactoring and unrequested features.

## 3. Architecture

- Separate viewing behavior from presentation, file access and operating system integration.
- Give each piece of mutable state a clear owner. Derive related views from the same source of truth.
- Pass dependencies explicitly. Keep platform differences close to system interfaces and respect platform conventions and accessibility settings.

## 4. Coding Conventions

- Follow local naming, formatting, file organization and error handling patterns. Explain departures when an existing pattern no longer fits.
- Keep functions focused. Prefer explicit control flow and composition over inheritance.
- Make units, coordinate systems and resource ownership clear. Validate external inputs at system boundaries and give users actionable errors.

### C++20

- Follow the [C++ Core Guidelines](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines) for safety, resource management and interfaces. Target portable C++20 across supported compilers.
- Prefer values and automatic resource cleanup (RAII). Let members manage their own lifetimes. Use `std::unique_ptr` for exclusive heap ownership and `std::shared_ptr` only when ownership is genuinely shared.
- Initialize objects at declaration, use `const` for read-only access and use `override` on overriding methods. For borrowed contiguous data, prefer `std::span` and keep the backing storage alive for every use.
- Apply the [Google C++ Style Guide](https://google.github.io/styleguide/cppguide.html) to header hygiene. Each header should compile independently and directly include what it uses. Follow Qt for naming and formatting where the guides differ.

### Qt 6

- Follow [Qt Coding Style](https://wiki.qt.io/Qt_Coding_Style) and [Qt Coding Conventions](https://wiki.qt.io/Coding_Conventions). Use four spaces, aim for 100 columns, and use `UpperCamelCase` for types and `lowerCamelCase` for functions and variables. Reserve Qt's `Q` prefix for Qt types.
- Give each [QObject](https://doc.qt.io/qt-6/objecttrees.html) a clear lifetime owner. Avoid combining parent ownership with an owning smart pointer. Use `QPointer` when a borrowed object may be destroyed independently.
- Prefer typed [signal and slot connections](https://doc.qt.io/qt-6/signalsandslots.html). Give lambdas that capture an object a suitable lifetime context. Respect [thread affinity](https://doc.qt.io/qt-6/threads-qobject.html) and deliver worker results to the GUI thread before updating the UI.

### Qt Quick and QML

- Follow [QML Coding Conventions](https://doc.qt.io/qt-6/qml-codingconventions.html). Group the ID, declarations, functions, property assignments and child objects in that order.
- Follow [Qt Quick Best Practices](https://doc.qt.io/qt-6/qtquick-bestpractices.html). Keep application logic in C++ and presentation in QML. Prefer typed required properties for inputs and declarative bindings for derived values.

## 5. Development Workflow

1. Identify the requested outcome, affected platforms and observable acceptance criteria.
2. Read applicable instructions, related code and tests. Check for existing edits before changing files.
3. For defects, reproduce the failure where possible. Identify its cause and the check that will demonstrate the fix.
4. Implement the focused change, exercise the affected behavior and review the complete diff.

## 6. Build and Test

- Use the [README](README.md), applicable component instructions and checked-in task definitions to find supported setup, build, formatting, lint and test commands.
- Run focused checks during development and the relevant broader checks before handoff. Use the same entry points as project automation where available.
- For changed QML files, use [qmlformat](https://doc.qt.io/qt-6/qtqml-tooling-qmlformat.html) and [qmllint](https://doc.qt.io/qt-6/qtqml-tooling-qmllint.html) from the project's Qt toolchain.
- When a command is unavailable, perform the closest meaningful check and report what remains unverified. Never invent commands or claim an unrun check passed.

## 7. Testing Strategy

- Cover new behavior and add regression tests for fixes. Use deterministic, non-sensitive fixtures.
- Test core logic independently and verify interactions at system boundaries. Include failures, cancellation and cleanup where relevant.
- Exercise changed flows on affected platforms. For interface changes, check keyboard and pointer input, accessibility and representative display configurations.

## 8. Security and Privacy

- Preserve originals during viewing. Require explicit user intent before modifying, deleting or transmitting photos or metadata.
- Request only the access needed for the user's action. Respect file permissions and restore temporary desktop changes.
- Use structured diagnostics. Exclude secrets, private paths, image contents and sensitive metadata from logs. Keep credentials and private photos out of version control.

## 9. Performance

- Keep expensive work off the interaction path. Bound memory use, release resources promptly and prevent stale background results from replacing newer user choices.
- Measure before optimizing. Compare responsiveness, load times or memory use under equivalent conditions and report the observed result.

## 10. Dependencies

- Reuse existing tools and libraries where practical. Justify new dependencies by identifying the capability they provide.
- Check licensing, maintenance, security, distribution impact and platform support. Keep dependency changes scoped to the task.

## 11. Documentation

- Update the README for setup, build and usage changes. Document public interfaces and explain non-obvious constraints near the code.
- Keep product specifications, design rationale and architectural decisions in `docs/`. Record implementation checklists and milestones in issues or pull requests. Keep feature-specific cases with the tests.
- Revise this file when a project-wide practice changes or a recurring problem warrants a durable rule.

## 12. Git and Code Review

- Track bugs and feature requests in issues. Include expected and observed behavior for defects.
- Use `feature/<name>`, `bugfix/<name>` or `hotfix/<name>` for branches. Write imperative commit subjects and keep pull requests focused.
- Preserve uncommitted work. Avoid destructive version-control operations without explicit authorization. Exclude personal settings and agent scratch files from commits.
- Include reproduction steps for fixes and non-sensitive visual evidence for interface changes.

## 13. Definition of Done

- [ ] The requested behavior meets the acceptance criteria, including relevant failure paths.
- [ ] Applicable checks pass. Any failures, skipped checks and untested platforms are clearly identified.
- [ ] The diff has been reviewed for scope, correctness, readability, privacy and resource cleanup.
- [ ] Tests and documentation reflect the change where applicable.
- [ ] The handoff summarizes the result, verification and remaining limitations.
