# Engineering Documentation

This directory is the canonical engineering record for the Room Comfort
Console repository. It documents the frozen Phase 0--2 baseline without
duplicating the complete local development journal.

## Start here

- [Phase 0--2 completion report](phase-reports/phase-0-2-completion.md)
- [System overview](architecture/system-overview.md)
- [Reference hardware](hardware/reference-board.md)
- [Validation index](validation/README.md)
- [Design decisions](decisions/README.md)
- [Deferred BSP enhancements](future/deferred-bsp-enhancements.md)
- [Phase 0--2 lessons](lessons/phase-0-2-lessons.md)

## Documentation map

| Area | Purpose |
|---|---|
| `architecture/` | System boundaries, ownership, and data flow |
| `hardware/` | Verified reference-board identity, interfaces, and resource allocation |
| `decisions/` | ADR-style records for consequential design choices |
| `validation/` | Test philosophy, evidence scope, results, and traceability |
| `phase-reports/` | Chronological milestone reports |
| `future/` | Intentionally deferred platform capabilities |
| `lessons/` | Durable engineering lessons derived from completed work |
| `reference/` | Vendor-document index and provenance |

## Evidence boundary

The repository records test procedures, acceptance criteria, summarized
results, and traceability to the validation firmware. The complete development
journal, unedited conversations, original photographs, and raw working notes
remain in the separate local historical archive. They are source material, not
parallel canonical documentation.

## Status vocabulary

- **Pass**: the stated acceptance criteria were met on the reference hardware.
- **Deferred**: deliberately excluded from the completed phase and assigned to
  future work.
- **Not implemented**: no claim is made that the capability exists in the
  production path.
- **Hardware-in-loop validation**: operator-assisted firmware exercising the
  physical board; not a traditional automated unit test.
