---
title: "Documentation coverage report · WIN31-docs"
description: "Generated deterministically from commit `fe5818471828de648e76f3552a3d722a8cfdb16d` (no timestamps; re-running on the same commit is byte-identical)."
keywords: ["coverage", "WIN31-docs"]
slug: "/coverage"
sidebar_label: "Coverage"
---

# Coverage report — WIN31-docs

Generated deterministically from commit `fe5818471828de648e76f3552a3d722a8cfdb16d` (no timestamps; re-running on the same commit is byte-identical).

| Metric | Count |
| --- | --- |
| Repository source files inventoried (.c/.h/.cc/.cpp/.cxx/.hpp/.hh/.hxx/.inl/.ipp/.s/.asm/.inc) | 6058 |
| Repository source lines inventoried | 3346907 |
| Scoped files parsed for this site | 41 |
| Scoped lines parsed | 17575 |
| Functions documented (definitions with pages) | 240 |
| External prototypes documented | 246 |
| Lambdas documented inside parent pages | 0 |
| Confirmed references | 1272 |
| Possible references | 16 |
| Generated pages in scope | 262 |
| Files parsed in degraded mode | 35 |
| Stale descriptions regenerated this run | 0 |
| Credential-shaped assignments redacted in prose (count only) | 0 |

## Parse methods

- `asm-dialect`: 2 files
- `tree-sitter`: 31 files
- `tree-sitter+regex-fallback (merged)`: 8 files

## Degraded files

- `WIN31/APPS/CALC/SCICALC.H`
- `WIN31/APPS/CALC/SCICOMM.C`
- `WIN31/APPS/CALC/SCIDRAW.C`
- `WIN31/APPS/CALC/SCIEXP.C`
- `WIN31/APPS/CALC/SCIFIN.C`
- `WIN31/APPS/CALC/SCIFUNC.C`
- `WIN31/APPS/CALC/SCIKEYS.C`
- `WIN31/APPS/CALC/SCIMAIN.C`
- `WIN31/APPS/CALC/SCIMENU.C`
- `WIN31/APPS/CALC/SCIOPER.C`
- `WIN31/APPS/CALC/SCIPROC.C`
- `WIN31/APPS/CALC/SCISET.C`
- `WIN31/APPS/CALC/SCISTAT.C`
- `WIN31/APPS/CALENDAR/CAL.C`
- `WIN31/APPS/CALENDAR/CAL2.C`
- `WIN31/APPS/CALENDAR/CALALARM.C`
- `WIN31/APPS/CALENDAR/CALCMD.C`
- `WIN31/APPS/CALENDAR/CALCMD2.C`
- `WIN31/APPS/CALENDAR/CALCOLOR.C`
- `WIN31/APPS/CALENDAR/CALDAY.C`
- `WIN31/APPS/CALENDAR/CALDAY2.C`
- `WIN31/APPS/CALENDAR/CALFILE.C`
- `WIN31/APPS/CALENDAR/CALFILE2.C`
- `WIN31/APPS/CALENDAR/CALINIT.C`
- `WIN31/APPS/CALENDAR/CALMAIN.C`
- `WIN31/APPS/CALENDAR/CALMARK.C`
- `WIN31/APPS/CALENDAR/CALMON2.C`
- `WIN31/APPS/CALENDAR/CALMONTH.C`
- `WIN31/APPS/CALENDAR/CALPRINT.C`
- `WIN31/APPS/CALENDAR/CALREM.C`
- `WIN31/APPS/CALENDAR/CALSPECL.C`
- `WIN31/APPS/CALENDAR/CALTDD.C`
- `WIN31/APPS/CALENDAR/CALTQR.C`
- `WIN31/APPS/CALENDAR/CDLGOPEN.C`
- `WIN31/APPS/CALENDAR/DECLARE.H`

## Scope and limitations

- Committed site documents the representative CALC and CALENDAR modules only; the indexer/parser are generic and can be repointed via generate_dirs, but the full 6,058-file tree would produce too many pages for a committed Docusaurus site.
- References are searched only inside the generated scope; callers elsewhere in the tree (and in binaries) are not counted, and 'No references found' never implies dead code.
- libclang cannot parse most 16-bit MS C files (FAR PASCAL, the repo's own 16-bit WINDOWS.H); those files are parsed by tree-sitter and marked degraded where libclang sees fewer definitions.
- MASM assembly is highlighted with the closest Prism grammar (NASM); there is no Prism MASM grammar.
- Descriptions without a preceding source comment are structural facts read from the signature/body and marked Inferred; they are not behavioural claims.
- Lighthouse scores are not measured in the generation environment (no Chrome); see the final report.
