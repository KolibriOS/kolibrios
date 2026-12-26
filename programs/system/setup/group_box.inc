; SPDX-License-Identifier: GPL-2.0-only
;
; group_box - a frame with a title over its top or its bottom line
; Copyright (C) 2026 KolibriOS team
;
; The frame is a line of work_graph and one of work_light inside it, as
; DrawFrame of the C-- programs draws it, the lines only: what is inside
; is the program's, not drawn over. The title crosses its top lines, or
; with GROUP_BOTTOM its bottom ones, in the middle of its capitals. It
; is work_text in any font of function 4, which fills the work colour
; under it itself; a space at both ends of the title keeps the lines off
; its letters. An empty title leaves the lines whole. The colours are
; those of a system_colors, of the system or the program's own.
;
; Called as the widgets of box_lib: push the GROUP_BOX, call
; group_box_draw; it keeps all the registers and takes the parameter off
; the stack. group_box_ring, the line of a pixel round a box, is there
; for the program's own boxes too.
;
; For the layout: the capitals of the 8x16 title are GROUP_TITLE_ABOVE
; rows above the top line and GROUP_TITLE_BELOW rows from it down. The
; title must fit in the frame.

; ====================================================================

; the style of a group: the font as function 4 takes it in ecx, and the
; flags in the low bits, where function 4 has the colour
GROUP_FONT_MASK   = 0x30000000                  ; 6x9, 8x16 cp866, UTF-16, UTF-8
GROUP_BOTTOM      = 1                           ; the title over the bottom lines
GROUP_FILL        = 0x40000000                  ; function 4: the background in edi
GROUP_ASCIIZ      = 0x80000000                  ; function 4: up to the zero

struct GROUP_BOX
        x_width         dd ?            ; x shl 16 + width, as the kernel takes them
        y_height        dd ?            ; y shl 16 + height
        title           dd ?            ; ' title ' in the font, zero terminated
        title_at        dd ?            ; x shl 16 + y of the title
        colors          dd ?            ; -> system_colors
        style           dd ?            ; the font + GROUP_BOTTOM
ends

; a GROUP_BOX in a table: the frame, its title, the colors, the style,
; and the x of the letters from the left of the frame, GROUP_TITLE_X if it
; is left out
macro group_box_row x, y, width, height, title, colors, style, title_x
{
        local   start, at_x, at_y
start:
        if title_x eq
                at_x = (x) + GROUP_TITLE_X
        else
                at_x = (x) + (title_x)
        end if
        at_y = y
        if (style) and GROUP_BOTTOM
                at_y = at_y + (height) - GROUP_FRAME_LINES
        end if
        if (style) and GROUP_FONT_MASK
                at_x = at_x - FONT_CHAR_W       ; the space before the letters
                at_y = at_y - GROUP_TITLE_DY
        else
                at_x = at_x - SMALL_CHAR_W
                at_y = at_y - GROUP_SMALL_TITLE_DY
        end if
        dd      (x) shl 16 + (width), (y) shl 16 + (height), title
        dd      at_x shl 16 + at_y, colors, style
        assert  $ - start = sizeof.GROUP_BOX
}

; the fonts: 6x9 the only small one, its capitals are its rows 0..6; the
; capitals of 8x16 are its rows 2..11
SMALL_CHAR_W      = 6
SMALL_CAPS_Y      = 0
SMALL_CAPS_H      = 7
FONT_CHAR_W       = 8
FONT_CAPS_Y       = 2
FONT_CAPS_H       = 10

GROUP_FRAME_LINES = 2                           ; of the frame, the inside past them

; from the title down to its lines: its capitals centred on them, as
; many rows above them as below; in 6x9 an odd number is left, the extra
; row above them
GROUP_TITLE_DY    = FONT_CAPS_Y + (FONT_CAPS_H - GROUP_FRAME_LINES)/2
GROUP_TITLE_ABOVE = GROUP_TITLE_DY - FONT_CAPS_Y
GROUP_TITLE_BELOW = FONT_CAPS_Y + FONT_CAPS_H - GROUP_TITLE_DY
assert GROUP_TITLE_ABOVE = GROUP_TITLE_BELOW - GROUP_FRAME_LINES
GROUP_SMALL_TITLE_DY = SMALL_CAPS_Y + (SMALL_CAPS_H - GROUP_FRAME_LINES + 1)/2

; the letters of the title by default GROUP_TITLE_GAP from the lines,
; the wide ones that fill their cell
GROUP_TITLE_GAP   = 12
GROUP_TITLE_X     = GROUP_FRAME_LINES + GROUP_TITLE_GAP

; ====================================================================

; stdcall group_box_draw, box: the GROUP_BOX at box; keeps all the
; registers
group_box_draw:
        pushad
        mov     ebp, [esp + 8*4 + 4]    ; past the registers and the return
        mov     esi, [ebp + GROUP_BOX.colors]
        mov     ebx, [ebp + GROUP_BOX.x_width]
        mov     ecx, [ebp + GROUP_BOX.y_height]

        ; the frame: work_graph, work_light a pixel inside it; x + 1 and
        ; width - 2 in one add, y and height the same
        mov     edx, [esi + system_colors.work_graph]
        call    group_box_ring
        add     ebx, (1 shl 16) - 2
        add     ecx, (1 shl 16) - 2
        mov     edx, [esi + system_colors.work_light]
        call    group_box_ring

        ; the title on the work colour
        mov     ecx, [ebp + GROUP_BOX.style]
        and     ecx, GROUP_FONT_MASK
        or      ecx, GROUP_FILL + GROUP_ASCIIZ
        or      ecx, [esi + system_colors.work_text]
        mov     edi, [esi + system_colors.work]
        mov     ebx, [ebp + GROUP_BOX.title_at]
        mov     edx, [ebp + GROUP_BOX.title]
        mcall   SF_DRAW_TEXT
        popad
        ret     4

; ====================================================================

; ebx = x shl 16 + width, ecx = y shl 16 + height, edx = the colour: a
; line of a pixel round the box; keeps all the registers
group_box_ring:
        pushad
        mov     esi, ebx
        mov     edi, ecx

        ; the top and the bottom line
        and     ecx, 0xFFFF0000
        inc     ecx
        mcall   SF_DRAW_RECT
        movzx   eax, di
        dec     eax
        shl     eax, 16
        add     ecx, eax
        mcall   SF_DRAW_RECT

        ; the left and the right line
        mov     ecx, edi
        and     ebx, 0xFFFF0000
        inc     ebx
        mcall   SF_DRAW_RECT
        movzx   eax, si
        dec     eax
        shl     eax, 16
        add     ebx, eax
        mcall   SF_DRAW_RECT
        popad
        ret
