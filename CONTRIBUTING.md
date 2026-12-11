# Contributing to uQbit

1. Fork the repository and create a branch from `main`.
2. Make your change and add or update tests. `AGENTS.md` maps the source and lists the rules
   the code keeps (the engine's WebUI stays on 127.0.0.1, files stay under ~400 lines).
3. Run the tests: `cmake -B build && cmake --build build && ctest --test-dir build` and
   `node --test 'tests/**/*.test.mjs'` (the full list is under "Verify" in `AGENTS.md`).
4. Add a line to `CHANGELOG.md` if users will notice the change.
5. Open a pull request describing what changed and why.

Security problems: see `SECURITY.md`, not a public issue.
