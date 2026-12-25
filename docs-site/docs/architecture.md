---
title: "Architecture overview · WIN31-docs"
description: "Architecture overview of WIN31-docs: the historic DOS, SONIC, WIN31 and WINHELP trees, the documented modules, and the detected cross-module call edges."
keywords: ["architecture", "WIN31-docs", "Windows 3.1"]
slug: "/architecture"
sidebar_label: "Architecture"
---

# Architecture overview

This repository is the historic Windows 3.1 / DOS source tree: 16-bit MS C and MASM sources under WIN31 (apps, core, drivers, SDK), DOS device drivers, the SONIC multimedia stack, and WINHELP. It is built, historically, with Microsoft NMAKE and MS C 6.x (see each directory's MAKEFILE), not with CMake. The generated documentation covers the representative modules listed below; the inventory counts the whole tree.

## Component map

```mermaid
flowchart TD
    area_github(.github<br/>1 files)
    area_dos(DOS<br/>241 files)
    area_sonic(SONIC<br/>728 files)
    area_win31(WIN31<br/>13064 files)
    area_win31-lst(WIN31.LST<br/>1 files)
    area_winhelp(WINHELP<br/>1036 files)
    mod_calc["calc module<br/>(documented)"]
    mod_calendar["calendar module<br/>(documented)"]
    mod_calc -->|1 calls| mod_calendar
    mod_calendar -->|56 calls| mod_calc
```

## Top-level inventory

| Tree | Files |
| --- | --- |
| .github | 1 |
| DOS | 241 |
| SONIC | 728 |
| WIN31 | 13064 |
| WIN31.LST | 1 |
| WINHELP | 1036 |

## Documented modules

- [calc](/modules/calc) — 61 documented symbols
- [calendar](/modules/calendar) — 425 documented symbols
