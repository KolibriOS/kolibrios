; SPDX-License-Identifier: NOASSERTION
;
; End - the shutdown dialog of KolibriOS
;
; Authors: Veliant, Leency, Heavyiron, Burer
;
; Restarts the kernel, reboots or powers off, saving the RAM-disk first to
; the target of rdsave/save.inc if the checkbox is on; without a target or
; if the save fails, RDsave asks and does the shutdown. Drawn in the
; colours of the skin: the header in work_dark, the footer with Cancel
; halfway to work, the body between them in work; the shutdown buttons
; in their own colours, lighter or darker with the skin.

; ====================================================================

include "../../macros.inc"
include "../../KOSfuncs.inc"
include "../../encoding.inc"

format meos KX
entry START
stack 4096

include "../../proc32.inc"

; ====================================================================

; the kernel has made the heap, linking libini
START:
        ; keys as scancodes, the same in every keyboard layout
        mcall   SF_KEYBOARD, SSF_SET_INPUT_MODE, KEYBOARD_SCANCODES

        ; "-save" from RDsave after the Change: the checkbox was on
        GetCommandLine esi
        mov     edi, save_key
        mov     ecx, save_key.len
        repe cmpsb
        jne     .target
        mov     [autosave], 1

        ; the target, kept or found, shown in the label of the checkbox
.target:
        call    rd_read_target
        call    draw_window
        mcall   SF_SYSTEM, SSF_WINDOW_BEHAVIOR, SSSF_SET_WB, THIS_WINDOW, ZPOS_ALWAYS_TOP
        jmp     still

redraw:
        call    draw_window

; ====================================================================

still:
        mcall   SF_WAIT_EVENT

        cmp     al, EV_REDRAW
        je      redraw
        cmp     al, EV_KEY
        je      key
        cmp     al, EV_BUTTON
        je      button

        jmp     still

; ====================================================================

key:
        mcall   SF_GET_KEY

        cmp     ah, SCAN_ESC
        je      exit
        cmp     ah, SCAN_S
        je      .s

        mov     edi, buttons

.next:
        cmp     ah, [edi + BUTTON.key]
        je      .found

        add     edi, sizeof.BUTTON
        cmp     edi, buttons_end
        jb      .next

        jmp     still

.found:
        movzx   eax, [edi + BUTTON.id]
        mov     [action], eax
        jmp     shutdown

        ; Ctrl+S
.s:
        mcall   SF_KEYBOARD, SSF_GET_CONTROL_KEYS
        test    eax, CTRL_LEFT or CTRL_RIGHT
        jnz     toggle_autosave
        jmp     still

; ====================================================================

button:
        mcall   SF_GET_BUTTON
        shr     eax, 8                          ; the id, 0 without a press

        cmp     eax, BTN_CANCEL
        je      exit
        cmp     eax, BTN_AUTOSAVE
        je      toggle_autosave
        cmp     eax, BTN_CHANGE
        je      change

        ; the shutdown buttons, their id SSSF_SHUTDOWN_*
        cmp     eax, SSSF_SHUTDOWN_POWEROFF
        jb      still
        cmp     eax, SSSF_SHUTDOWN_KERNEL
        ja      still
        mov     [action], eax

; [action] = SSSF_SHUTDOWN_*
shutdown:
        cmp     [autosave], 0
        je      .now

        cmp     [target], TARGET_NONE
        je      .ask

        mov     edx, sz_saving
        call    draw_label

        call    rd_save
        test    eax, eax
        jz      .now

        ; not saved: say so, RDsave tells why on its own save
        mcall   SF_FILE, notify_run

        ; RDsave asks for the target and does the shutdown; this window
        ; away, as RDsave would open under it
.ask:
        mov     eax, [action]
        add     al, '0'
        mov     [then_key.action], al
        mov     [rdsave_run.params], then_key
        mcall   SF_FILE, rdsave_run     ; eax = its PID, negative: an error
        test    eax, eax
        jns     exit

        ; RDsave did not start: the window stays; not saved, said already
        ; after a failed save
        cmp     [target], TARGET_NONE
        jne     redraw
        mcall   SF_FILE, notify_run
        jmp     redraw

.now:
        mcall   SF_SYSTEM, SSF_SHUTDOWN, [action]

exit:
        mcall   SF_TERMINATE_PROCESS

; the checkbox is a button, so all of it again
toggle_autosave:
        xor     [autosave], 1
        jmp     redraw

; RDsave picks the path instead of this window and starts End again,
; the checkbox as it is; nothing if it does not start
change:
        mov     [rdsave_run.params], pick_key
        cmp     [autosave], 0
        je      .run
        mov     [rdsave_run.params], pick_save_key

.run:
        mcall   SF_FILE, rdsave_run     ; eax = its PID, negative: an error
        test    eax, eax
        jns     exit
        jmp     still

; ====================================================================

draw_window:
        mcall   SF_REDRAW, SSF_BEGIN_DRAW
        mcall   SF_STYLE_SETTINGS, SSF_GET_COLORS, sc, sizeof.system_colors
        call    make_colors

        ; the window in the centre of the screen; unmovable, so the kernel
        ; neither drags nor rolls it up
        mcall   SF_GET_SCREEN_SIZE      ; (width - 1) shl 16 + height - 1
        movzx   ecx, ax
        sub     ecx, DIALOG_H - 1
        shr     ecx, 1
        shl     ecx, 16
        add     ecx, DIALOG_H - 1
        shr     eax, 16
        sub     eax, DIALOG_W - 1
        shr     eax, 1
        shl     eax, 16
        lea     ebx, [eax + DIALOG_W - 1]
        mcall   SF_CREATE_WINDOW, , , WINDOW_STYLE, WINDOW_UNMOVABLE

        ; the header in work_dark, a line of a pixel each, each a step
        ; darker in every channel: from HEADER_ROWS/2 lighter at the top to
        ; as much darker at the bottom
        xor     edi, edi                ; the line

.header_line:
        mov     esi, HEADER_ROWS/2
        sub     esi, edi                ; the step
        mov     eax, [sc.work_dark]
        mov     edx, eax
        call    mix                     ; work_dark, the step added

        mov     edx, eax
        mov     ebx, DIALOG_W
        mov     ecx, edi
        shl     ecx, 16
        inc     ecx                     ; a line high
        mcall   SF_DRAW_RECT

        inc     edi
        cmp     edi, HEADER_ROWS
        jb      .header_line

        ; under the header in the frame, FRAME pixels at the sides and the
        ; bottom: a line of work_graph, three of work_dark, a line of
        ; work_graph; each box over the middle of the one before it. In it
        ; the body in work and the footer in work_dark, the line of
        ; work_graph between them left
        mcall   SF_DRAW_RECT, <0, DIALOG_W>, <BODY_Y, BODY_H>, [sc.work_graph]
        mcall   SF_DRAW_RECT, <1, DIALOG_W - 2>, <BODY_Y, BODY_H - 1>, [sc.work_dark]
        mcall   SF_DRAW_RECT, <FRAME - 1, DIALOG_W - 2*(FRAME - 1)>, <BODY_Y, BODY_H - (FRAME - 1)>, [sc.work_graph]
        mcall   SF_DRAW_RECT, <FRAME, DIALOG_W - 2*FRAME>, <BODY_Y, FOOTER_LINE_Y - BODY_Y>, [sc.work]
        mcall   SF_DRAW_RECT, <FRAME, DIALOG_W - 2*FRAME>, <FOOTER_LINE_Y + 1, DIALOG_H - FRAME - FOOTER_LINE_Y - 1>, [footer_color]

        ; round the header the outer line of work_graph; the title on it
        mov     ebx, DIALOG_W
        mov     ecx, HEADER_LINE_Y + 1
        mov     edx, [sc.work_graph]
        call    frame

        mov     eax, [sc.work_dark]
        call    text_on
        or      ecx, FONT_TITLE_LETTERS
        mov     ebx, (TITLE_X shl 16) + TITLE_TEXT_Y
        mov     edx, sz_title
        mov     ebp, (2*FONT_CHAR_W) shl 16
        call    draw_bold

        mov     ebx, (CHECK_X shl 16) + CHECK_SIZE
        mov     ecx, (CHECK_Y shl 16) + CHECK_SIZE
        mov     edx, BTN_AUTOSAVE
        mov     eax, [autosave]
        call    draw_checkbox
        call    draw_target

        ; the label clicks as the box
        mcall   SF_DEFINE_BUTTON, <LABEL_X, LABEL_W - 1>, <CHECK_ROW_Y, ROW_H - 1>, BTN_AUTOSAVE + BT_HIDE + BT_NOFRAME

        ; Change at the end of the row, a button in work, its text softer
        mov     ebx, (CHANGE_X shl 16) + CHANGE_W
        mov     ecx, (CHECK_ROW_Y shl 16) + ROW_H
        mov     edx, BTN_CHANGE
        mov     esi, [sc.work]
        call    button_box
        mov     eax, [sc.work_text]
        mov     edx, [sc.work]
        call    soften
        or      ecx, FONT
        mcall   SF_DRAW_TEXT, <CHANGE_X + (CHANGE_W - sz_change.chars*FONT_CHAR_W)/2, CHECK_ROW_Y + TEXT_DY>, , sz_change

        mov     edi, buttons

.button:
        mov     ebx, [edi + BUTTON.x_w]
        mov     ecx, (BTN_Y shl 16) + BTN_H
        movzx   edx, [edi + BUTTON.id]
        mov     esi, [edi + BUTTON.shade]
        call    button_box

        mov     ecx, [button_text]
        or      ecx, FONT_LETTERS
        mov     ebp, FONT_CHAR_W shl 16
        mov     ebx, [edi + BUTTON.caption_x_y]
        mov     edx, [edi + BUTTON.caption]
        call    draw_bold

        ; the hotkey regular and softer
        mov     eax, [button_text]
        mov     edx, [edi + BUTTON.shade]
        call    soften
        or      ecx, FONT
        mcall   SF_DRAW_TEXT, [edi + BUTTON.hotkey_x_y], , [edi + BUTTON.hotkey]

        add     edi, sizeof.BUTTON
        cmp     edi, buttons_end
        jb      .button

        ; Cancel in the footer over the whole width, a button in its
        ; colour, its text white or black on it as the title
        mov     ebx, (INNER shl 16) + CANCEL_W
        mov     ecx, (CANCEL_Y shl 16) + ROW_H
        mov     edx, BTN_CANCEL
        mov     esi, [footer_color]
        call    button_box
        mov     eax, [footer_color]
        call    text_on
        or      ecx, FONT
        mcall   SF_DRAW_TEXT, <INNER + (CANCEL_W - sz_cancel.chars*FONT_CHAR_W)/2, CANCEL_Y + TEXT_DY>, , sz_cancel

        mcall   SF_REDRAW, SSF_END_DRAW

        ret

; BUTTON.shade of the shutdown buttons: BUTTON.color at the lightness L of
; work_button, kept in DARKEST..LIGHTEST, so its text reads on them as on
; the buttons of the skin. Each channel
;   channel * min(L, BASE_LIGHTNESS) / BASE_LIGHTNESS
;           + max(L - BASE_LIGHTNESS, 0)
; darker than BASE_LIGHTNESS, dimmed with it; lighter, as colourful.
; [button_text] = the text on them, work_button_text in grey: its hue, as
; an orange one, is not for buttons of every colour. [footer_color] =
; halfway between work_dark and work, so the line of work_graph over it
; shows also in a skin with it as dark as work_dark
make_colors:
        mov     eax, [sc.work_dark]
        mov     edx, [sc.work]
        xor     esi, esi                ; no step
        call    mix
        mov     [footer_color], eax

        mov     eax, [sc.work_button_text]
        call    lightness
        imul    eax, 0x010101           ; in every channel
        mov     [button_text], eax

        mov     eax, [sc.work_button]
        call    lightness
        cmp     eax, DARKEST
        jae     .not_darkest
        mov     eax, DARKEST

.not_darkest:
        cmp     eax, LIGHTEST
        jbe     .not_lightest
        mov     eax, LIGHTEST

.not_lightest:
        ; ebp = min(L, BASE_LIGHTNESS), esi = max(L - BASE_LIGHTNESS, 0)
        mov     ebp, eax
        xor     esi, esi
        cmp     eax, BASE_LIGHTNESS
        jbe     .way
        mov     ebp, BASE_LIGHTNESS
        lea     esi, [eax - BASE_LIGHTNESS]

.way:
        mov     edi, buttons

.button:
        xor     ecx, ecx

.channel:
        ; channel * ebp / BASE_LIGHTNESS + esi
        movzx   eax, byte [edi + BUTTON.color + ecx]
        imul    eax, ebp
        shr     eax, BASE_SHIFT
        add     eax, esi
        mov     byte [edi + BUTTON.shade + ecx], al
        inc     ecx
        cmp     ecx, 3                  ; blue, green, red
        jb      .channel

        add     edi, sizeof.BUTTON
        cmp     edi, buttons_end
        jb      .button
        ret

; eax = a background: ecx = the text on it, white on one darker than
; DARK, else black
text_on:
        call    lightness
        mov     ecx, WHITE
        cmp     eax, DARK
        jb      .white
        mov     ecx, BLACK

.white:
        ret

; eax = a colour: eax = its lightness, (2 red + 5 green + blue) / 8
lightness:
        movzx   ecx, al                 ; blue
        movzx   edx, ah                 ; green
        imul    edx, 5
        add     ecx, edx
        shr     eax, 16                 ; red
        lea     eax, [ecx + eax*2]
        shr     eax, 3
        ret

; ebx = x shl 16 + y, ecx = the colour and a font of letters, edx -> UTF-8
; text, ebp = the width of a letter shl 16: bold, each letter twice a
; pixel apart and the next one a pixel further; keeps ecx, edi, ebp
draw_bold:
        mov     esi, 1                  ; a letter

.letter:
        mcall   SF_DRAW_TEXT
        add     ebx, 1 shl 16
        mcall   SF_DRAW_TEXT
        add     ebx, ebp

.skip:
        inc     edx
        mov     al, [edx]
        and     al, UTF8_TAIL_MASK
        cmp     al, UTF8_TAIL
        je      .skip

        cmp     byte [edx], 0
        jne     .letter

        ret

; the label of the checkbox: sz_save, with a target sz_save_to and
; the target in cp866, a floppy or the file, its end if it is longer than
; the place; without a target RDsave asks
draw_target:
        mov     edx, sz_save
        cmp     [target], TARGET_NONE
        je      draw_label

        mov     edx, sz_save_to
        call    draw_label

        mov     edx, fname_buf
        cmp     [target], TARGET_FLOPPY
        jne     .name
        mov     edx, sz_floppy_a
        cmp     [rd_drive], FLOPPY_A
        je      .name
        mov     edx, sz_floppy_b

.name:
        mov     ecx, NAME_CHARS
        call    rd_text_end
        mov     ecx, [sc.work_text]
        or      ecx, FONT_CP866
        mcall   SF_DRAW_TEXT, <NAME_X, CHECK_ROW_Y + TEXT_DY>
        ret

; edx -> a cp866 text: drawn in the place of the checkbox label
draw_label:
        push    edx
        mcall   SF_DRAW_RECT, <LABEL_X, LABEL_W>, <CHECK_ROW_Y, ROW_H>, [sc.work]
        pop     edx
        mov     ecx, [sc.work_text]
        or      ecx, FONT_LABEL
        mcall   SF_DRAW_TEXT, <LABEL_X, CHECK_ROW_Y + TEXT_DY>
        ret

; ====================================================================

; eax = a text colour, edx = its background: ecx = the text a quarter of
; the way to the background, halfway to the colour halfway between them;
; keeps ebx, edi, ebp
soften:
        xor     esi, esi                ; no step
        push    eax
        call    mix                     ; halfway
        mov     edx, eax
        pop     eax
        call    mix                     ; a quarter of the way
        mov     ecx, eax
        ret

; ====================================================================

include "../rdsave/save.inc"

; ====================================================================

; layout of the window: GAP from what is seen, the capitals and the
; boxes, to the next and to the frame; BTN_W is after the captions
GAP         = 16
ROW_H       = 24
TEXT_DY     = (ROW_H - FONT_CAPS_H)/2 - FONT_CAPS_Y ; the capitals centred in a row
FRAME       = 5                                 ; as a window of the skin
INNER       = FRAME + GAP

; the header at the top, as the caption of a window, in a line of
; work_graph: the capitals of the title in the double font GAP from the
; line over them and the one under them
TITLE_CAPS_H = 2*FONT_CAPS_H
HEADER_H    = GAP + TITLE_CAPS_H + GAP
HEADER_LINE_Y = 1 + HEADER_H
BODY_Y      = HEADER_LINE_Y + 1                 ; the window under the header
BODY_H      = DIALOG_H - BODY_Y
TITLE_W     = sz_title.chars*(2*FONT_CHAR_W + 1) - 1
TITLE_X     = (DIALOG_W - TITLE_W)/2
TITLE_TEXT_Y = 1 + GAP - 2*FONT_CAPS_Y
HEADER_ROWS = HEADER_LINE_Y + 1                 ; the header with its lines

; the checkbox row GAP under the header, as high as Change: the box at
; the left edge, centred in the row, a character after it the label,
; Change at the right edge, half a character round its text
CHECK_X     = INNER
CHECK_ROW_Y = HEADER_LINE_Y + 1 + GAP
CHECK_Y     = CHECK_ROW_Y + (ROW_H - CHECK_SIZE)/2
LABEL_X     = CHECK_X + CHECK_SIZE + FONT_CHAR_W
CHANGE_W    = (sz_change.chars + 1)*FONT_CHAR_W
CHANGE_X    = DIALOG_W - INNER - CHANGE_W
LABEL_W     = CHANGE_X - GAP - LABEL_X

; the shutdown buttons GAP under the row: the caption over its hotkey,
; each line centred, the capitals of the two centred together
BTN_Y       = CHECK_ROW_Y + ROW_H + GAP
BTN_H       = 48
LINES_H     = FONT_CHAR_H + FONT_CAPS_H
CAPTION_Y   = BTN_Y + (BTN_H - LINES_H)/2 - FONT_CAPS_Y
BTN_COL1    = INNER
BTN_COL2    = BTN_COL1 + BTN_W + GAP
BTN_COL3    = BTN_COL2 + BTN_W + GAP

; the footer GAP under the buttons, in a line of work_graph as the header;
; Cancel in it GAP from the line and from the frame
FOOTER_LINE_Y = BTN_Y + BTN_H + GAP
CANCEL_Y    = FOOTER_LINE_Y + 1 + GAP
CANCEL_W    = DIALOG_W - 2*INNER

; the window
DIALOG_W    = BTN_COL3 + BTN_W + INNER
DIALOG_H    = CANCEL_Y + ROW_H + GAP + FRAME
WINDOW_STYLE = 0x01000000                       ; SF 0 edx: no skin, drawn here
WINDOW_UNMOVABLE = 0x01000000                   ; SF 0 esi
THIS_WINDOW = -1                                ; SF 18.25 edx
ZPOS_ALWAYS_TOP = 1                             ; SF 18.25 esi

; text; the capitals of 8x16 are its rows 2..11
FONT        = 0xB0000000                        ; zero terminated, 8x16 UTF-8
FONT_CP866  = 0x10000000                        ; 8x16 cp866, esi characters
FONT_LABEL  = 0x90000000                        ; zero terminated, 8x16 cp866: the
                                                ; texts of the checkbox label, as the path
FONT_LETTERS = 0x30000000                       ; 8x16 UTF-8, esi letters
FONT_TITLE_LETTERS = 0x31000000                 ; the same, double size
BOLD_W      = FONT_CHAR_W + 1                   ; a bold letter, a pixel apart
UTF8_TAIL_MASK = 0xC0
UTF8_TAIL   = 0x80                              ; 10xxxxxx goes on with a letter
FONT_CHAR_W = 8
FONT_CHAR_H = 16
FONT_CAPS_Y = 2
FONT_CAPS_H = 10

; colours
; the shutdown buttons at the lightness BASE_LIGHTNESS, in the middle; in a
; skin half of it darker or lighter at most (make_colors). The default skin,
; its work_button 0x7887A6 of lightness 135, makes them 7 lighter
BASE_SHIFT = 7
BASE_LIGHTNESS = 1 shl BASE_SHIFT
DARKEST = BASE_LIGHTNESS / 2
LIGHTEST = BASE_LIGHTNESS + BASE_LIGHTNESS / 2
KERNEL_COLOR = 0x71809F
REBOOT_COLOR = 0x4C9F4C
POWEROFF_COLOR = 0x9F4C4C
DARK        = 160                               ; a lighter background gets black text
WHITE       = 0xFFFFFF

; buttons: the ids of the shutdown buttons are their SSSF_SHUTDOWN_*
BTN_CANCEL   = 1
BTN_AUTOSAVE = 5
BTN_CHANGE   = 7

; keys: scancodes of a press, the release ones are 0x80 more; Home, End
; and the keypad Enter come as 0xE0 and then the code of the keypad key
KEYBOARD_SCANCODES = 1                          ; SF 66.1
SCAN_ESC   = 0x01
SCAN_ENTER = 0x1C
SCAN_S     = 0x1F
SCAN_HOME  = 0x47
SCAN_END   = 0x4F
CTRL_LEFT  = 4                                  ; SF 66.3
CTRL_RIGHT = 8

; ====================================================================

; a shutdown button and its key
struct BUTTON
        x_w             dd ?            ; x shl 16 + BTN_W
        id              db ?
        key             db ?
        color           dd ?            ; at BASE_LIGHTNESS
        shade           dd ?            ; in this one, make_colors
        caption         dd ?
        caption_x_y     dd ?
        hotkey          dd ?
        hotkey_x_y      dd ?
ends

; a BUTTON in the table, its caption bold, both texts centred; the bold
; letters a pixel apart, so the last one is a pixel narrower
macro button_row x, id, key, color, caption, hotkey
{
        local   start
start:
        dd      x shl 16 + BTN_W
        db      id, key
        dd      color, 0
        dd      caption, (x + (BTN_W - caption#.chars*BOLD_W + 1)/2) shl 16 + CAPTION_Y
        dd      hotkey, (x + (BTN_W - hotkey#.chars*FONT_CHAR_W)/2) shl 16 + CAPTION_Y + FONT_CHAR_H
        assert  $ - start = sizeof.BUTTON
}

; a text and the number of its characters: its bytes but the ones that go
; on with a character, 10xxxxxx
struc text string
{
        local   n, b

        . db    string, 0

        n = 0
        repeat  $ - . - 1
                load    b byte from . + % - 1
                if b shr 6 <> 10b
                        n = n + 1
                end if
        end repeat
        .chars = n
}

; ====================================================================

buttons:
        ;          x         id                      key         color           caption    hotkey
        button_row BTN_COL1, SSSF_SHUTDOWN_KERNEL,   SCAN_HOME,  KERNEL_COLOR,   sz_kernel, sz_home
        button_row BTN_COL2, SSSF_SHUTDOWN_REBOOT,   SCAN_ENTER, REBOOT_COLOR,   sz_reboot, sz_enter
        button_row BTN_COL3, SSSF_SHUTDOWN_POWEROFF, SCAN_END,   POWEROFF_COLOR, sz_off,    sz_end
buttons_end:

; RDsave with the parameters of the question or of Change
rdsave_run:
        dd      SSF_START_APP
        dd      0
.params dd      0
        dd      0, 0
        db      "/sys/rdsave", 0

; the Change with the checkbox on; RDsave starts End again with what
; follows "-pick ", this "-save" turns the checkbox on
pick_save_key   db "-pick -save", 0

save_key        db "-save"
.len = $ - save_key

notify_run:
        dd      SSF_START_APP
        dd      0
        dd      sz_not_saved
        dd      0, 0
        db      "/sys/@notify", 0

; libini linked by the kernel before START
data import
library libini, "libini.obj"
import  libini, \
        ini_get_str, "ini_get_str"
end data

; ====================================================================

if lang eq ru_RU

sz_title        text "Завершение работы"
sz_save         cp866 "Сохранить изменения (Ctrl+S)"
.chars = $ - sz_save
                db 0
sz_save_to      cp866 "Сохранить на "
.chars = $ - sz_save_to
                db 0
sz_floppy_a     cp866 "дискету A", 0
sz_floppy_b     cp866 "дискету B", 0
sz_saving       cp866 "Сохранение...", 0
sz_not_saved    cp866 "'RDsave\nОбраз не сохранён' -tE", 0
BTN_CHARS       = 12                            ; the longest caption, 'Перезагрузка'
sz_kernel       text "Ядро"
sz_reboot       text "Перезагрузка"
sz_off          text "Выключение"
sz_cancel       text "Отмена"

else if lang eq es_ES

sz_title        text "Apagar KolibriOS"
sz_save         db "Guardar cambios (Ctrl+S)"
.chars = $ - sz_save
                db 0
sz_save_to      db "Guardar en "
.chars = $ - sz_save_to
                db 0
sz_floppy_a     db "disquete A", 0
sz_floppy_b     db "disquete B", 0
sz_saving       db "Guardando...", 0
sz_not_saved    db "'RDsave\nNo se pudo guardar la imagen' -tE", 0
BTN_CHARS       = 9                             ; 'Reiniciar'
sz_kernel       text "Núcleo"
sz_reboot       text "Reiniciar"
sz_off          text "Apagar"
sz_cancel       text "Cancelar"

else

sz_title        text "Shutdown KolibriOS"
sz_save         db "Save changes (Ctrl+S)"
.chars = $ - sz_save
                db 0
sz_save_to      db "Save to "
.chars = $ - sz_save_to
                db 0
sz_floppy_a     db "floppy A", 0
sz_floppy_b     db "floppy B", 0
sz_saving       db "Saving...", 0
sz_not_saved    db "'RDsave\nThe image is not saved' -tE", 0
BTN_CHARS       = 9                             ; 'Power Off'
sz_kernel       text "Kernel"
sz_reboot       text "Reboot"
sz_off          text "Power Off"
sz_cancel       text "Cancel"

end if

sz_home         text "[Home]"
sz_enter        text "[Enter]"
sz_end          text "[End]"
sz_change       text "..."

; the buttons fit the longest text, the window the label and the title
BTN_W       = GAP + BTN_CHARS*BOLD_W + GAP
irp t, sz_kernel, sz_reboot, sz_off, sz_home, sz_enter, sz_end
{
        assert t#.chars <= BTN_CHARS
}
; the label of the checkbox: the texts fit, a path of some length after
; sz_save_to
assert sz_save.chars*FONT_CHAR_W <= LABEL_W
NAME_X      = LABEL_X + sz_save_to.chars*FONT_CHAR_W
NAME_CHARS  = (LABEL_X + LABEL_W - NAME_X)/FONT_CHAR_W
assert NAME_CHARS >= 16
assert TITLE_W <= DIALOG_W - 2*INNER

; ====================================================================

align 4
autosave        rd 1                            ; 1: save before the shutdown
button_text     rd 1                            ; work_button_text in grey
footer_color    rd 1                            ; make_colors
action          rd 1                            ; SSSF_SHUTDOWN_* of the pressed button

sc              system_colors

        save_data
