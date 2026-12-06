# Agent Instructions

## Engineering constraints

- Use C++17, CMake, and Git/GitHub. Develop primarily on Linux and verify portability on Windows.
- Prefer the C++ standard library. Obtain approval before introducing third-party dependencies. Avoid reliance on compiler-specific language extensions.
- Use simulated telemetry and identify its provenance.
- Keep the design simple, testable, and maintainable. Prefer RAII, value semantics, and the Rule of Zero. Avoid unnecessary inheritance, complex templates, design patterns, and manual dynamic memory management.

## Code conventions

- Use English identifiers and program output. Choose clear, consistent names.
- Keep module responsibilities distinct and dependencies acyclic. Keep core business logic outside `main`.
- Handle boundary cases and failure paths explicitly.
- Use comments to explain non-obvious design decisions. Add comments and abstractions only when they provide practical value.

## Build and test

- Use separate build directories for Linux and Windows. Keep build artifacts out of Git and preserve warning settings for project-owned code.
- Develop tests alongside features. Run affected tests and necessary regression tests after changes.
- Use explicit test failure signals that work in Release builds. An `assert` alone is insufficient.
- Report test results only from actual test runs.

## Git and operational safety

- Keep `main` stable and prefer dedicated branches for feature work. Inspect the worktree before making changes and preserve user edits.
- Obtain explicit authorization before committing, pushing, merging, tagging, or publishing a release.
- Avoid unauthorized operations that can lose data, including force pushes, `git reset --hard`, and `git clean`.
- Keep credentials, keys, and sensitive local configuration out of Git.

## AI collaboration

- Treat the formal repository documentation as the source of truth for requirements and design. Stay within the authorization for the current task.
- Stop and report significant design conflicts or changes outside the authorized scope.
- Distinguish static review, actual test results, and unverified inferences. Never fabricate implementation status, test results, performance measurements, or the user's development experience.

## Design documents

- [Requirements](docs/requirements.md)
- [CSV format](docs/csv-format.md)
- [Architecture](docs/architecture.md)
- [Testing](docs/testing.md)
