# Workflows

Build Windows applications
          ↓
Create NSIS installer
          ↓
Sign and verify installer
          ↓
Copy installer with architecture-specific filename
          ↓
Upload EXE with archive: false (prevents GH's automatic wrap of .exe's in .zip files)
          ↓
Download EXE → Run installer

- [CI](ci.yml): Linux tests and Linux/macOS/Windows builds run in parallel on PRs.
- Pushes to `develop`/`feat-*` build artifacts. Monday 01:30 UTC and manual runs on `develop` publish releases.
- macOS and Windows builds are signed when signing secrets are available. Fork PR builds are unsigned.
- [Weblate](auto-merge-weblate.yml): automatic approval/merge; Linux tests only, no artifacts.
- [Actions Storage Cleanup](actions-cleanup.yml): Sunday 00:00 UTC and manual runs delete completed workflow runs, with their logs and artifacts, older than 90 days. One run deletes at most 900 runs.

For integration testing, see the [PR template](../PULL_REQUEST_TEMPLATE.md).
