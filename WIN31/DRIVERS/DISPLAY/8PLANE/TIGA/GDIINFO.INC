;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: HIGHGDI.INC                                                     ;
;                                                                        ;
;------------------------------------------------------------------------;
; 03/22/91 - Polygons enabled - JGL                                      ;
; 05/13/91 - StretchBlt enabled - MDA                                    ;
; 09/23/91 - StretchBlt enabled in both low/high - JGL                   ;
; 01/10/91 - polygons enabled for lores - JGL                            ;
;------------------------------------------------------------------------;
physical_device BITMAP <SCRSEL,1024,768,80,1,4,0A0000000H,0,0,0,0,0,0>

subttl          The GDI Information Data Structure
page +
public  GDIInfoDataStructure
GDIInfoDataStructure    label   word

public  info_table_base
info_table_base label byte
;
;This structure is appropriate for resolutions which are 1.33/1.00 ratio.
;

        dw      WINVER                  ;Version
        
        dw      DT_RASDISPLAY           ;Device classification

GIDSWidthInMM           label   word
         dw      280                     ;width of display in mm
GIDSHeightInMM          label   word
         dw      210                     ;height of display in mm

GIDSxResolution         label   word
        dw      1024                       ;width of display in pixels
;
GIDSyResolution         label   word
        dw      768                     ;height of display in raster lines
;
public  GIDSColourFormat
GIDSColourFormat        label   word
        dw      4                       ;Number of consecutive bits (within
                                        ;the same plane) required to make up
                                        ;a pixel

        dw      1                       ;Number of bit planes

        dw      0ffffh                  ;Number of brushes the device has

GIDSNbrofPens           label   word
        dw      16*6                   ;number of pens the device has
                                        ;(6 pen styles *  nbr of colours)
                                        ;(for explanation of +8, see
                                        ; ENUM.ASM)

        dw      0                       ;Reserved

        dw      0                       ;Number of fonts the device has
;
public  GIDSNbrofColours
GIDSNbrofColours        label   word
        dw      16                       ;number of colors

        dw      SIZE BITMAP             ;Size required for device descriptor

        dw      CC_ELLIPSES+CC_INTERIORS+CC_STYLED;Curves capabilities (ellipse)

        dw      LC_POLYLINE+LC_STYLED   ;Lines capabilities (polylines)

        dw      PC_SCANLINE+PC_INTERIORS+PC_POLYGON
                                        ;polygonal capabilities
                                        ;(scanlines, polygons)

        dw      TC_RA_ABLE+TC_CP_STROKE ;Text capabilities

        dw      CP_RECTANGLE            ;Clipping capabilities for OUTPUT
                                        ;(can do rectangular clipping)

GIDRasterCaps   label   word
        dw      RC_BITBLT+RC_GDI20_OUTPUT+RC_BITMAP64+RC_SAVEBITMAP+RC_DIBTODEV+RC_DI_BITMAP+RC_STRETCHBLT
                                        ;Raster Capabilities (bitblt able and
                                        ;supports ExtTextOut etc, large bitmaps,
                                        ;and SaveScreenBitmap)

        dw      10                      ;Distance moving X only

        dw      10                      ;Distance moving Y only

        dw      14                      ;Distance moving X and Y

        dw      28                      ;Length of segment for line styles
                                        ;(2 * Distance moving X and Y)

GIDSMetricLoRes         label   word
        dw      2800                    ;  HorzSize * 10
        dw      2100                    ;  VertSize * 10
        dw      1024                    ;  HorizRes
        dw      -768                    ;  -VertRes

GIDSMetricHiRes         label   word
        dw      28000                   ;  HorzSize * 100
        dw      21000                   ;  VertSize * 100
        dw       1024                    ;  HorizRes
        dw      -768                    ;  -VertRes

GIDSEnglishLoRes        label   word
        dw      4375                     ;  HorzSize * 1000 scaled  (/64)
        dw      4375                     ;  VertSize * 1000 scaled  (/48)
        dw      4064                     ;  HorzRes * 254 scaled    (/64)
        dw      -4064                    ;  -VertRes * 254 scaled  (/48)

GIDSEnglishHiRes        label   word
        dw      21875                    ;  HorzSize * 10000 scaled (/128)
        dw      21875                    ;  VertSize * 10000 scaled (/96)
        dw      2032                     ;  HorizRes * 254 scaled   (/128)
        dw      -2032                    ;  -VertRes * 254 scaled   (/96)

GIDSTwip                label   word
        dw      7875                    ;  HorzSize * 14400 scaled (/512)
        dw      7875                    ;  VertSize * 14400 scaled (/384)
        dw      508                     ;  HorizRes * 254 scaled   (/512)
        dw      -508                    ;  -VertRes * 254 scaled   (/384)
LogPixX                 label   word
        dw     120              ;Logical Pixels/inch in X
LogPixY                 label   word
        dw     120              ;Logical Pixels/inch in Y

        dw     DC_IgnoreDFNP  ;dpDCManage

        dw      0              ;Reserved fields
        dw      0
        dw      0
        dw      0
        dw      0
GIDSPalColors   label   word
        dw      0
GIDSPalReserve  label   word
        dw      16
GIDSPalResolut  label   word
        dw      18

;
;/************************************************************/
;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: LOWGDI.INC                                                      ;
;                                                                        ;
;------------------------------------------------------------------------;
; 09/26/89                                                               ;
;------------------------------------------------------------------------;
lphysical_device BITMAP <SCRSEL,640,480,80,1,4,0A0000000H,0,0,0,0,0,0>

subttl          The GDI Information Data Structure
page +
public  lGDIInfoDataStructure
lGDIInfoDataStructure    label   word

public  linfo_table_base
linfo_table_base label byte
;
;This structure is appropriate for resolutions which are 1.33/1.00 ratio.
;

        dw      WINVER                  ;Version 
        
        dw      DT_RASDISPLAY           ;Device classification

lGIDSWidthInMM           label   word
        dw      208                     ;width of display in mm
;       dw      280                     ;width of display in mm
lGIDSHeightInMM          label   word
        dw      156                     ;height of display in mm
;       dw      210                     ;height of display in mm

lGIDSxResolution         label   word
        dw      640                       ;width of display in pixels
;
lGIDSyResolution         label   word
        dw      480                      ;height of display in raster lines
;
public  lGIDSColourFormat
lGIDSColourFormat        label   word
        dw      4                       ;Number of consecutive bits (within
                                        ;the same plane) required to make up
                                        ;a pixel

        dw      1                       ;Number of bit planes

        dw      0ffffh                  ;Number of brushes the device has

lGIDSNbrofPens           label   word
        dw      16*6                   ;number of pens the device has
                                        ;(6 pen styles *  nbr of colours)
                                        ;(for explanation of +8, see
                                        ; ENUM.ASM)

        dw      0                       ;Reserved

        dw      0                       ;Number of fonts the device has
;
public  lGIDSNbrofColours
lGIDSNbrofColours        label   word
        dw      16                       ;number of colors

        dw      SIZE BITMAP             ;Size required for device descriptor

        dw      CC_ELLIPSES+CC_INTERIORS+CC_STYLED;Curves capabilities (ellipse)

        dw      LC_POLYLINE+LC_STYLED   ;Lines capabilities (polylines)

        dw      PC_SCANLINE+PC_INTERIORS+PC_POLYGON
                                        ;polygonal capabilities
                                        ;(scanlines, polygons)

        dw      TC_RA_ABLE+TC_CP_STROKE ;Text capabilities

        dw      CP_RECTANGLE            ;Clipping capabilities for OUTPUT
                                        ;(can do rectangular clipping)

lGIDRasterCaps   label   word
        dw      RC_BITBLT+RC_GDI20_OUTPUT+RC_BITMAP64+RC_SAVEBITMAP+RC_DIBTODEV+RC_DI_BITMAP+RC_STRETCHBLT
                                        ;Raster Capabilities (bitblt able and
                                        ;supports ExtTextOut etc, large bitmaps,
                                        ;and SaveScreenBitmap)

        dw      10                      ;Distance moving X only

        dw      10                      ;Distance moving Y only

        dw      14                      ;Distance moving X and Y

        dw      28                      ;Length of segment for line styles
                                        ;(2 * Distance moving X and Y)

lGIDSMetricLoRes         label   word
        dw      2080                    ;  HorzSize * 10
        dw      1560                    ;  VertSize * 10
        dw       640                    ;  HorizRes
        dw      -480                    ;  -VertRes

lGIDSMetricHiRes         label   word
        dw      20800                   ;  HorzSize * 100
        dw      15600                   ;  VertSize * 100
        dw       640                    ;  HorizRes
        dw      -480                    ;  -VertRes

lGIDSEnglishLoRes        label   word
        dw      325                     ;  HorzSize * 1000 scaled  (/64)
        dw      325                     ;  VertSize * 1000 scaled  (/48)
        dw      254                     ;  HorzRes * 254 scaled    (/64)
        dw      -254                    ;  -VertRes * 254 scaled  (/48)

lGIDSEnglishHiRes        label   word
        dw      1625                    ;  HorzSize * 10000 scaled (/128)
        dw      1625                    ;  VertSize * 10000 scaled (/96)
        dw      127                     ;  HorizRes * 254 scaled   (/128)
        dw      -127                    ;  -VertRes * 254 scaled   (/96)

lGIDSTwip                label   word
        dw      2340                    ;  HorzSize * 14400 scaled (/512)
        dw      2340                    ;  VertSize * 14400 scaled (/384)
        dw      127                     ;  HorizRes * 254 scaled   (/512)
        dw      -127                    ;  -VertRes * 254 scaled   (/384)

        dw     96              ;Logical Pixels/inch in X

        dw     96              ;Logical Pixels/inch in Y

        dw     DC_IgnoreDFNP  ;dpDCManage

        dw      0              ;Reserved fields
        dw      0
        dw      0
        dw      0
        dw      0
lGIDSPalColors   label   word
        dw      0
lGIDSPalReserve  label   word
        dw      16
lGIDSPalResolut  label   word
        dw      18



