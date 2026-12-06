# Contributing

This started as a personal learning project (embedded security on ESP32-S3 +
Raspberry Pi), but contributions, questions and suggestions are welcome —
whether that's a bug fix, a documentation improvement, or a discussion about
the design choices.

## Before opening a pull request

- Open an issue first for anything non-trivial (a new feature, a change to the
  protocol or the threat model), so we can agree on the approach before code
  is written.
- Keep commits focused: one logical change per commit.
- If you touch the cryptographic or protocol code (`node/main/`, `rpi/`),
  explain the security reasoning in the PR description — this project is a
  learning exercise first, so the "why" matters as much as the "what".

## Known limitations

See the "Security considerations" section in the README before proposing
security-related changes — some limitations (no authentication on the key
exchange, ATECC608A TempKey usage) are documented and already tracked.

## Reporting a security issue

This is a demonstrator project, not a production system — if you find a
genuine vulnerability beyond what's already documented, feel free to open an
issue directly rather than a private disclosure.
