---
title: "SCICALC.H file reference · WIN31-docs"
description: "Source file WIN31/APPS/CALC/SCICALC.H in the calc module of WIN31-docs: 266 lines, C (tree-sitter+regex-fallback (merged)), documenting 0 function definitions"
keywords: ["SCICALC.H", "calc", "C", "WIN31-docs"]
slug: "/files/calc/win31-apps-calc-scicalc-h"
sidebar_label: "SCICALC.H"
---

# `WIN31/APPS/CALC/SCICALC.H`

SCICALC.H ***/

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| Lines | 266 |
| Parse method | tree-sitter+regex-fallback (merged) |
| Degraded parse | yes |
| Source | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H) |

## Functions and prototypes

| Function | Kind | Lines |
| --- | --- | --- |
| `CalcWndProc` | prototype | 217–225 |
| `CalcWndProc` | prototype | 225–225 |
| [Config](/functions/calc/config) | prototype | 226–226 |
| `StatBoxProc` | prototype | 227–227 |
| `DisplayError` | prototype | 230–230 |
| `EnableToggles` | prototype | 231–231 |
| `InitSciCalc` | prototype | 232–232 |
| `MenuFunctions` | prototype | 233–233 |
| `SciCalcFunctions` | prototype | 234–234 |
| `SetStat` | prototype | 235–235 |
| `StatFunctions` | prototype | 236–236 |
| `DisplayNum` | prototype | 238–238 |
| [BoxPaint](/functions/calc/boxpaint) | prototype | 241–241 |
| [ColorInit](/functions/calc/colorinit) | prototype | 242–242 |
| `DoOperation` | prototype | 243–243 |
| `DrawTheStupidThing` | prototype | 244–244 |
| `FlipThePuppy` | prototype | 245–245 |
| `GetKey` | prototype | 246–246 |
| `ProcessCommands` | prototype | 248–248 |
| `SetBox` | prototype | 249–249 |
| `SetNumDisplay` | prototype | 250–250 |
| `SetRadix` | prototype | 251–251 |
| `ShowExponent` | prototype | 252–252 |
| `StatAlloc` | prototype | 253–253 |
| `StatError` | prototype | 254–254 |
| [lstrlen](/functions/calc/lstrlen) | prototype | 259–259 |
| [lstrcpy](/functions/calc/lstrcpy) | prototype | 260–260 |
| [lstrcat](/functions/calc/lstrcat) | prototype | 261–261 |
| [lstrcmp](/functions/calc/lstrcmp) | prototype | 262–262 |
| [OutputDebugString](/functions/calc/outputdebugstring) | prototype | 264–264 |

## Globals

| Name | Line | Declaration |
| --- | --- | --- |
| `FAR` | 226 | `BOOL FAR` |
| `FAR` | 227 | `BOOL FAR` |
| `FAR` | 230 | `void FAR` |
| `FAR` | 231 | `void FAR` |
| `FAR` | 232 | `void FAR` |
| `FAR` | 233 | `void FAR` |
| `FAR` | 234 | `void FAR` |
| `FAR` | 235 | `void FAR` |
| `FAR` | 236 | `void FAR` |
| `FAR` | 259 | `int FAR` |
| `FAR` | 260 | `LPSTR FAR` |
| `FAR` | 261 | `LPSTR FAR` |
| `FAR` | 262 | `int FAR` |
| `FAR` | 264 | `void FAR` |

## Types and macros

- Structs/classes: none detected.
- Enums: none detected.

| Macro | Line | Replacement |
| --- | --- | --- |
| `XCHARSTD` | 36 | `23 /* max character width in std. mode */` |
| `XCHARS` | 37 | `33 /* Max character width of display. in SCI mode */` |
| `TOPLONG` | 38 | `4294967295.0 /* Limit of a long. */` |
| `aux` | 39 | `OutputDebugString /* To make easy use of function. */` |
| `CSTRINGS` | 42 | `78 /* Number of strings. */` |
| `CSTRMAX` | 43 | `110 /* Maximum length of any one string. */` |
| `CCHSTRINGSMAX` | 44 | `1024 /* Initial bytes to allocate for strings. */` |
| `IDS_FIRSTKEY` | 47 | `0` |
| `IDS_DECIMAL` | 48 | `IDS_FIRSTKEY+38` |
| `IDS_MODES` | 49 | `IDS_FIRSTKEY+61` |
| `IDS_ERRORS` | 50 | `IDS_MODES+6` |
| `IDS_HELPFILE` | 51 | `IDS_ERRORS+5` |
| `IDS_NOPASTE` | 52 | `IDS_ERRORS+6` |
| `IDS_STATMEM` | 53 | `IDS_ERRORS+7` |
| `IDS_STATFLAG` | 54 | `IDS_ERRORS+8` |
| `IDS_CALC` | 55 | `IDS_ERRORS+9` |
| `IDS_CREDITS` | 56 | `IDS_ERRORS+10` |
| `NUMKEYS` | 58 | `61` |
| `IDM_COPY` | 62 | `300` |
| `IDM_PASTE` | 63 | `301` |
| `IDM_ABOUT` | 64 | `303` |
| `IDM_SC` | 65 | `305` |
| `IDM_SSC` | 66 | `306` |
| `IDM_SEARCH` | 70 | `0x0021` |
| `IDM_USEHELP` | 71 | `0xFFFC` |
| `IDM_INDEX` | 72 | `0xFFFF` |
| `xwParam` | 85 | `wParam \>=x && wParam \<=y` |
| `RSHF` | 87 | `7` |
| `SIGN` | 89 | `80` |
| `CLEAR` | 90 | `81` |
| `CENTR` | 91 | `82` |
| `BACK` | 92 | `83` |
| `STAT` | 93 | `84` |
| `PNT` | 94 | `85` |
| `AND` | 96 | `86` |
| `OR` | 97 | `87` |
| `XOR` | 98 | `88` |
| `LSHF` | 99 | `89` |
| `DIV` | 100 | `90` |
| `MUL` | 101 | `91` |
| `ADD` | 102 | `92` |
| `SUB` | 103 | `93` |
| `MOD` | 104 | `94` |
| `PWR` | 105 | `95` |
| `CHOP` | 107 | `96` |
| `COM` | 108 | `97` |
| `SIN` | 109 | `98` |
| `COS` | 110 | `99` |
| `TAN` | 111 | `100` |
| `LN` | 112 | `101` |
| `LOG` | 113 | `102` |
| `SQR` | 114 | `103` |
| `CUB` | 115 | `104` |
| `FAC` | 116 | `105` |
| `REC` | 117 | `106` |
| `DMS` | 118 | `107` |
| `PERCENT` | 119 | `108` |
| `FE` | 120 | `109` |
| `PI` | 121 | `110` |
| `EQU` | 122 | `111` |
| `MCLEAR` | 124 | `112` |
| `RECALL` | 125 | `113` |
| `STORE` | 126 | `114` |
| `MPLUS` | 127 | `115` |
| `EXP` | 129 | `116` |
| `AVE` | 131 | `117` |
| `SUM` | 132 | `118` |
| `DEV` | 133 | `119` |
| `DATA` | 134 | `120` |
| `BIN` | 136 | `121` |
| `OCT` | 137 | `122` |
| `DEC` | 138 | `123` |
| `HEX` | 139 | `124` |
| `INV` | 140 | `125` |
| `HYP` | 141 | `126` |
| `DEG` | 143 | `127` |
| `RAD` | 144 | `128` |
| `GRAD` | 145 | `129` |
| `STATTEXT` | 148 | `400` |
| `MEMTEXT` | 149 | `401` |
| `PARTEXT` | 151 | `403` |
| `CD` | 153 | `404` |
| `CAD` | 154 | `405` |
| `ENDBOX` | 155 | `406` |
| `STATLIST` | 156 | `407` |
| `NUMTEXT` | 157 | `408` |
| `NTEXT` | 158 | `409` |
| `LOAD` | 159 | `410` |
| `FOCUS` | 160 | `411` |
| `MICRO` | 162 | `412` |
| `DISPLAY` | 163 | `413` |
| `DISPFP` | 165 | `415` |
| `SCERR_DIVIDEZERO` | 171 | `0` |
| `SCERR_DOMAIN` | 172 | `1` |
| `SCERR_UNDEFINED` | 173 | `2` |
| `SCERR_OVERFLOW` | 174 | `3` |
| `SCERR_UNDERFLOW` | 175 | `4` |
| `CONV` | 180 | `((c \>= 'A') ? (c-55):(c-48))` |
| `isxu` | 183 | `((c\>='0' && c\<='9') \|\| (c\>='A' && c\<='F')) ? (TRUE):(FALSE)` |
| `PI_VAL` | 185 | `3.1415926535897932384626 /* Value of PI. */` |
| `MATHE` | 186 | `2.71828182845905 /* Base of natural logarithms. */` |
| `ID_ED` | 187 | `495 /* Dummy ID value for hidden edit control. */` |
| `ROW0` | 190 | `54` |
| `TOPROW` | 191 | `38` |
| `SROW0` | 193 | `36` |
| `STOPROW` | 194 | `20` |
| `HIGH1` | 196 | `14` |
| `SEP` | 197 | `4` |
| `BORDER` | 198 | `6` |
| `XV` | 217 | `tmx/4 /* Some quickie definitions to save typing tmx/4 and */` |
| `YV` | 218 | `tmy/8 /* tmy/8 everywhere. Converts dialog box coordinates */` |
