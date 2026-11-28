# grabbag project rules

- Document every code change in Markdown in the same work session. Record
  the files or symbols changed, the rationale, the relevant user expectation,
  and the commit that contains the exact diff. Record changes in direction
  and failed attempts so they stay visible during a handoff.
- Put kernel build records in `docs/BUILD_LEDGER.md` and device measurements
  in `docs/RUNTIME_TEST_LOG.md`. Each build entry records the source commit,
  branch, configuration and output directory, build number, artifact hash,
  and verification status. Link raw logs when available.
- Write an active handoff before pausing work. At the start of resumed work
  or after context compaction, read the latest ledger and active handoff,
  then verify the current branch and worktree status before editing.
- Distinguish source conclusions, host checks, and live hardware results.
  Record unresolved questions and the next falsifiable test.
- Keep the known working build directories and configs unless a change is
  needed and documented. Use the model-specific vendor CRC gate before
  packaging a flashable kernel. Use the device's hardware measurements as
  evidence for clocks and rail voltages.
- Keep T225 and T227U packaging model-specific and keep Kernel Adiutor's
  grabbag changes separate from Suez. Put local test packages on E: and
  record the exact artifacts presented for testing.
