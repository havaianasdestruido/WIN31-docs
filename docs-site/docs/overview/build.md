---
title: "Building the Windows 3.1 Source tree"
description: "The toolchain the build files expect, the build entry points found in the tree, and what can and cannot be built on a modern host."
keywords:
  - "Windows 3.1 Source"
  - "build"
  - "toolchain"
  - "NMAKE"
  - "MASM"
slug: "/overview/build"
sidebar_label: "Build guide"
sidebar_position: 4
kind: "overview"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"The toolchain the build files expect, the build entry points found in the tree, and what can and cannot be built on a modern host.\",\"headline\":\"Building the Windows 3.1 Source tree\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"Windows 3.1 Source, build, toolchain, NMAKE, MASM\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/overview/build\"}]"}} />
</Head>

# Building the Windows 3.1 Source tree

The toolchain the build files expect, the build entry points found in the tree, and what can and cannot be built on a modern host.

## Configured build command

unknown — the tree targets 16-bit Windows (Microsoft C 6/7, MASM 6, LINK16, NMAKE, RC). It cannot be built on a modern host; see ASSUMPTIONS.md and docs-site/docs/overview/build.md.

## Toolchain the build files expect

- GNU as (gas)
- Microsoft C 6/7 (cl.exe)
- Microsoft LINK (link16)
- Microsoft Macro Assembler (masm)
- NMAKE
- RC (resource compiler)

## Build files found

- `DOS/DEV/EMM386/LHVXD/MAKEFILE`
- `DOS/DEV/EMM386/LHVXD/MAKEFLAG.MK`
- `DOS/DEV/EMM386/MAKEFILE`
- `DOS/DEV/HIMEM/MAKEFILE`
- `DOS/DEV/MAKEFILE`
- `DOS/DEV/RAMDRIVE/MAKEFILE`
- `DOS/DEV/SETENV.BAT`
- `DOS/TOOLS/BIN/DSKENVIR.BAT`
- `DOS/TOOLS/BIN/ROMENVIR.BAT`
- `SONIC/31/DEV/WINDOWS/MIDIMAP.CFG`
- `SONIC/ADLIB/BANK/MAKEFILE`
- `SONIC/ADLIB/MAKEFILE`
- `SONIC/BUILD/31_COPY.BAT`
- `SONIC/BUILD/31_OUT.BAT`
- `SONIC/BUILD/BUILD.BAT`
- `SONIC/BUILD/CHECK.BAT`
- `SONIC/BUILD/DOCOMP.BAT`
- `SONIC/BUILD/DOCOPY.BAT`
- `SONIC/BUILD/DOITALL.BAT`
- `SONIC/BUILD/DOONE.BAT`
- `SONIC/BUILD/DOPREP.BAT`
- `SONIC/BUILD/DOREL.BAT`
- `SONIC/BUILD/MAKEIT.BAT`
- `SONIC/BUILD/SETENV.BAT`
- `SONIC/CPL/DRIVERS/MAKEFILE`
- `SONIC/CPL/DRIVERS/SULIB/MAKEFILE`
- `SONIC/CPL/MIDI/MAKEFILE`
- `SONIC/CPL/MIDI/MIDIMAP.CFG`
- `SONIC/CPL/SOUND/MAKEFILE`
- `SONIC/MARKMIDI/MAKEFILE`
- `SONIC/MCICDA/MAKEFILE`
- `SONIC/MCIPIONR/MAKEFILE`
- `SONIC/MCISEQ/MAKEFILE`
- `SONIC/MCIWAVE/MAKEFILE`
- `SONIC/MMSOUND/MAKEFILE`
- `SONIC/MMSYSTEM/MAKEFILE`
- `SONIC/MMSYSTEM/MMTASK/MAKEFILE`
- `SONIC/MPLAYER/HELP/MPLAYER.CMD`
- `SONIC/MPLAYER/MAKEFILE`
- `SONIC/MPU401/MAKEFILE`
- `SONIC/SNDBLST1/MAKEFILE`
- `SONIC/SNDBLST2/MAKEFILE`
- `SONIC/SOUNDREC/FONT/MAKEFILE`
- `SONIC/SOUNDREC/HELP/SOUNDREC.CMD`
- `SONIC/SOUNDREC/MAKEFILE`
- `SONIC/SPEAKER/MAKEFILE`
- `SONIC/SSYNCDRV.BAT`
- `SONIC/STATDRV.BAT`
- `SONIC/TIMER/MAKEFILE`
- `SONIC/TIMER/VTDAPI/MAKEFILE`
- `SONIC/TOOLS/BIN/HC.BAT`
- `SONIC/TOOLS/BIN/HC.CMD`
- `SONIC/TOOLS/NETNAME/MAKEFILE`
- `SONIC/VADLIBD/MAKEFILE`
- `SONIC/VSBD/MAKEFILE`
- `WIN31/APPS/CALC/MAKEFILE`
- `WIN31/APPS/CALENDAR/MAKEFILE`
- `WIN31/APPS/CARDFILE/MAKEFILE`
- `WIN31/APPS/CHARMAP/MAKEFILE`
- `WIN31/APPS/CLIPBRD/MAKEFILE`
- `WIN31/APPS/CLOCK/MAKEFILE`
- `WIN31/APPS/COMMON/MAKEFILE`
- `WIN31/APPS/GAMES/MAKEFILE`
- `WIN31/APPS/GAMES/SOL/MAKEFILE`
- `WIN31/APPS/GAMES/WINMINE/MAKEFILE`
- `WIN31/APPS/MAKEFILE`
- `WIN31/APPS/NOTEPAD/MAKEFILE`
- `WIN31/APPS/PACKAGER/MAKEFILE`
- `WIN31/APPS/PBRUSH/MAKEFILE`
- `WIN31/APPS/RECORDER/MAKEFILE`
- `WIN31/APPS/SETUP/CLNDEB.BAT`
- `WIN31/APPS/SETUP/CLNRET.BAT`
- `WIN31/APPS/SETUP/COMMON/MAKEFILE`
- `WIN31/APPS/SETUP/DOS/DETECT/MAKEFILE`
- `WIN31/APPS/SETUP/DOS/INFCHK/MAKEFILE`
- `WIN31/APPS/SETUP/DOS/MAKEFILE`
- `WIN31/APPS/SETUP/DOS/MKINF/MAKEFILE`
- `WIN31/APPS/SETUP/DOS/VPICINST/MAKEFILE`
- `WIN31/APPS/SETUP/GRAB.BAT`
- `WIN31/APPS/SETUP/MAKEFILE`
- `WIN31/APPS/SETUP/PIFUTIL/MKPU.BAT`
- `WIN31/APPS/SETUP/SETENV.MK`
- `WIN31/APPS/SETUP/SETUPNET/MAKEFILE`
- `WIN31/APPS/SETUP/SPART/MAKEFILE`
- `WIN31/APPS/SETUP/UPDATDEV.BAT`
- `WIN31/APPS/SETUP/UPDATRTL.BAT`
- `WIN31/APPS/SETUP/WBUPDATE.BAT`
- `WIN31/APPS/SETUP/WIN/MAKEFILE`
- `WIN31/APPS/SETUP/WIN/RTF/MAKEFILE`
- `WIN31/APPS/SETUP/WINVER/MAKEFILE`
- `WIN31/APPS/SYSEDIT/MAKEFILE`
- `WIN31/APPS/TERMINAL/TERMINAL.MAK`
- `WIN31/APPS/TUTOR/MAKEFILE`
- `WIN31/APPS/WRITE/KMAKE.BAT`
- `WIN31/APPS/WRITE/KMAKEND.BAT`
- `WIN31/APPS/WRITE/MAKEFILE`
- `WIN31/BUILD.BAT`
- `WIN31/BUILD/CHKDATE.BAT`
- `WIN31/BUILD/TOOLS/DEBUG/D.BAT`
- `WIN31/BUILD/TOOLS/NODEBUG/HC.BAT`
- `WIN31/BUILD/TOOLS/NODEBUG/HC.CMD`
- `WIN31/CORE/DEBUG/TOOLHELP/MAKEFILE`
- `WIN31/CORE/DOSX/MAKEFILE`
- `WIN31/CORE/DOSX/MIGRATE.BAT`
- `WIN31/CORE/DOSX/MK.BAT`
- `WIN31/CORE/FONTS/ARIAL/MAKEFILE`
- `WIN31/CORE/FONTS/COUR/MAKEFILE`
- `WIN31/CORE/FONTS/DIGITAL/MAKEFILE`
- `WIN31/CORE/FONTS/FIXED/8514/MAKEALL.BAT`
- `WIN31/CORE/FONTS/FIXED/8514/MAKEFILE`
- `WIN31/CORE/FONTS/FIXED/CGA/MAKEFILE`
- `WIN31/CORE/FONTS/FIXED/EGA/MAKEALL.BAT`
- `WIN31/CORE/FONTS/FIXED/EGA/MAKEFILE`
- `WIN31/CORE/FONTS/FIXED/MAKEFILE`
- `WIN31/CORE/FONTS/FIXED/VGA/MAKEALL.BAT`
- `WIN31/CORE/FONTS/FIXED/VGA/MAKEFILE`
- `WIN31/CORE/FONTS/MAKEFILE`
- `WIN31/CORE/FONTS/PREVIEW/8514/MAKEFILE`
- `WIN31/CORE/FONTS/PREVIEW/EGA/MAKEFILE`
- `WIN31/CORE/FONTS/PREVIEW/MAKEFILE`

## Building today

The tree targets 16-bit Windows. Rebuilding it needs Microsoft C 6/7, MASM 6, LINK16, RC and the Windows 3.1 SDK headers, and a DOS or OS/2 host (or DOSBox with the original tools). The documented pipeline therefore parses the source in **degraded mode**: flags are synthesised instead of exported from a real build, which is recorded in `tools/docgen/state/compile_commands.json`.

## Building this documentation

```bash
cd tools/docgen
python3 -m pip install -r requirements.txt
python3 -m docgen --config docgen.yaml
cd ../../docs-site
npm install
npm run build
```