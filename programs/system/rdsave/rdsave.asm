; SPDX-License-Identifier: NOASSERTION
;
; RDsave - save the RAM-disk to a real medium
;
; Authors: Mario79, Heavyiron, Lrz, Burer
;
; RDSAVE          the window: save to floppy A or B, to a system image
;                 found on the disks or to another file; the target is
;                 kept for the next boots only with "Remember this path"
; RDSAVE -then N  the question of End: after the save, or without it, the
;                 shutdown SSSF_SHUTDOWN_* N
; RDSAVE -pick    the Change of End: OK keeps the target picked, with
;                 Remember, on at the start; without it forgets the kept
;                 path, End saves to its default; no save. Then End again
; RDSAVE -pick -save  the same with the checkbox of End on: End again
;                 with "-save", the checkbox on
;
; Texts are in the language of the build, -dlang, all in cp866: it has
; no Spanish accents

; ====================================================================

include "../../macros.inc"
include "../../KOSfuncs.inc"
include "../../encoding.inc"

format meos KX
entry START
stack 4096

include "../../proc32.inc"

; ====================================================================

START:
        ; keys as scancodes, the same in every keyboard layout
        mcall   SF_KEYBOARD, SSF_SET_INPUT_MODE, KEYBOARD_SCANCODES

        call    read_params
        call    rd_read_target
        call    make_rows

        mov     esi, default_name
        mov     edi, filename_area
        call    rd_append
        invoke  OpenDialog_Init, OpenDialog_data

; ====================================================================

redraw:
        call    draw_window

still:
        mcall   SF_WAIT_EVENT

        cmp     eax, EV_REDRAW
        je      redraw
        cmp     eax, EV_KEY
        je      key
        cmp     eax, EV_BUTTON
        je      button

        jmp     still

; ====================================================================

key:
        mcall   SF_GET_KEY

        cmp     ah, SCAN_ESC
        je      quit
        cmp     ah, SCAN_ENTER
        je      save
        cmp     ah, SCAN_TAB
        je      browse

        jmp     still

; ====================================================================

button:
        mcall   SF_GET_BUTTON
        shr     eax, 8

        cmp     eax, BTN_CLOSE
        je      quit
        cmp     eax, BTN_CANCEL
        je      quit
        cmp     eax, BTN_SAVE
        je      save
        cmp     eax, BTN_DONT_SAVE
        je      shut_down
        cmp     eax, BTN_CHOOSE
        je      browse
        cmp     eax, BTN_REMEMBER
        je      toggle_remember
        cmp     eax, BTN_ROW
        jae     select_row

        jmp     still

; the end of RDsave; after the Change of End, End again, its checkbox as
; it was
quit:
        cmp     [pick], 0
        je      .end
        mcall   SF_FILE, end_run

.end:
        mcall   SF_TERMINATE_PROCESS

; ====================================================================

; eax = BTN_ROW + the row: its target; the other file with none picked
; yet: the dialog
select_row:
        sub     eax, BTN_ROW
        cmp     eax, [other_row]
        jne     .choose
        cmp     byte [other_path], 0
        je      browse

.choose:
        mov     [choice], eax
        call    apply_choice
        jmp     redraw

browse:
        call    pick_file
        jmp     redraw

toggle_remember:
        xor     [remember], 1
        jmp     redraw

save:
        ; no target picked yet, all marks empty: nothing to save
        cmp     [target], TARGET_NONE
        je      still
        cmp     [target], TARGET_FILE
        jne     .keep

        ; no file on the RAM-disk: the kernel would write the RAM-disk into
        ; itself, over the data it writes
        call    on_ramdisk
        test    eax, eax
        jz      .keep
        mov     eax, ERR_ON_RAMDISK
        jmp     .failed

        ; the path for the next boots only if the user asked; before the
        ; save, so the saved image keeps it; -pick only that
.keep:
        call    keep_path
        cmp     [pick], 0
        jne     quit

        ; "Saving" in the title while the save runs
        mov     ecx, T_SAVING
        call    get_text
        mcall   SF_SET_CAPTION, CAPTION_SET, edx

        call    rd_save
        test    eax, eax
        jnz     .failed

        cmp     [then], 0
        jne     shut_down

        mov     ecx, T_SAVED
        mov     edx, notify_ok
        call    notify
        jmp     quit

        ; the message of the error, the title back
.failed:
        mov     ecx, T_ON_RAMDISK
        cmp     eax, ERR_ON_RAMDISK
        je      .message
        mov     ecx, T_UNKNOWN
        cmp     eax, ERR_DEVICE
        ja      .message

        ; a file system error; one without a text of its own is unknown
        lea     ecx, [eax + T_ERRORS - 1]
        call    get_text
        cmp     byte [edx], 0
        jne     .message
        mov     ecx, T_UNKNOWN

.message:
        mov     edx, notify_error
        call    notify
        mcall   SF_SET_CAPTION, CAPTION_SET, [title]
        jmp     still

; the shutdown End asked for, with or without the save
shut_down:
        mcall   SF_SYSTEM, SSF_SHUTDOWN, [then]
        jmp     quit

; ====================================================================

; "-pick" in the command line: [pick] = 1; "-then N": [then] = N and
; [title] its question; else both stay 0 and [title] the name of the
; program
read_params:
        GetCommandLine esi
        mov     edi, pick_key
        mov     ecx, pick_key.len
        repe cmpsb
        jne     .then
        mov     [pick], 1
        mov     [end_run.params], esi   ; the parameters of End after it
        ret

.then:
        GetCommandLine esi
        mov     edi, then_key
        mov     ecx, then_key.len
        repe cmpsb
        jne     .done

        movzx   eax, byte [esi]
        sub     eax, '0'
        mov     edi, then_actions

.next:
        cmp     eax, [edi + THEN.action]
        je      .found

        add     edi, sizeof.THEN
        cmp     edi, then_actions_end
        jb      .next

        ret

.found:
        mov     [then], eax
        mov     ecx, [edi + THEN.title]
        call    get_text
        mov     [title], edx

.done:
        ret

; the rows of the group from what rd_read_target found: the floppies,
; the images, the other file; the layout below them, the row of the
; target as [choice], the kept path as [remember]; the dialog opens at a
; target file, else at /
make_rows:
        mov     eax, [rd_floppies]
        add     eax, [rd_image_count]
        mov     [other_row], eax

        ; the other file under the rows of a mark, the group round them;
        ; eax = the rows of a mark * ROW_STEP, then the height of the
        ; group, then each top below it
        imul    eax, ROW_STEP
        lea     ecx, [eax + FIRST_ROW_Y]
        mov     [other_y], ecx
        add     eax, GROUP_TOP + ROW_H + GAP + GROUP_FRAME_LINES ; its height
        lea     ecx, [eax + GROUP.Y shl 16]
        mov     [group_y_h], ecx
        add     eax, GROUP.Y + GAP
        mov     [remember_y], eax
        add     eax, CHECK_SIZE + GAP
        mov     [btn_y], eax
        add     eax, ROW_H + GAP
        mov     [client_h], eax

        ; Remember on for the kept path, and for the Change of End: it is
        ; there to keep one
        mov     eax, [rd_kept]
        or      eax, [pick]
        mov     [remember], eax

        ; the row of the target: a floppy, an image, else the other file
        mov     [choice], NO_CHOICE
        cmp     [target], TARGET_NONE
        je      .done
        cmp     [target], TARGET_FILE
        je      .file

        mov     eax, [rd_drive]
        sub     eax, [rd_first_floppy]
        mov     [choice], eax
        ret

.file:
        mov     esi, fname_buf
        mov     edi, dialog_path
        call    rd_append
        xor     ebx, ebx

.image:
        cmp     ebx, [rd_image_count]
        jae     .not_found
        imul    esi, ebx, PATH_MAX
        add     esi, rd_images
        mov     edi, fname_buf
        call    same_text
        test    eax, eax
        jnz     .found
        inc     ebx
        jmp     .image

.found:
        add     ebx, [rd_floppies]      ; the images after the floppies
        mov     [choice], ebx
        ret

.not_found:
        mov     esi, fname_buf
        mov     edi, other_path
        call    rd_append
        mov     eax, [other_row]
        mov     [choice], eax

.done:
        ret

; [target], fname_buf <- [choice]: a floppy, an image or the other file
apply_choice:
        mov     eax, [choice]
        cmp     eax, [rd_floppies]
        jae     .file
        add     eax, [rd_first_floppy]
        jmp     rd_floppy_target

.file:
        mov     [target], TARGET_FILE
        mov     esi, other_path
        cmp     eax, [other_row]
        je      .path
        sub     eax, [rd_floppies]      ; the images after the floppies
        imul    esi, eax, PATH_MAX
        add     esi, rd_images

.path:
        mov     edi, fname_buf
        call    rd_append
        ret

; esi, edi -> zero terminated texts: eax = 1 if they are the same in any
; case, as the file systems of FAT take paths, else 0
same_text:
        mov     al, [esi]
        call    to_lower
        mov     dl, al
        mov     al, [edi]
        call    to_lower
        cmp     al, dl
        jne     .differ
        inc     esi
        inc     edi
        test    al, al
        jnz     same_text

        mov     eax, 1
        ret

.differ:
        xor     eax, eax
        ret

; the dialog; a picked file is the other file and the target
pick_file:
        invoke  OpenDialog_Start, OpenDialog_data

        cmp     [OpenDialog_data.status], OPENDIALOG_OK
        jne     .done

        mov     esi, dialog_path
        mov     edi, other_path
        call    rd_append
        mov     eax, [other_row]
        mov     [choice], eax
        call    apply_choice

.done:
        ret

; with Remember the target into app.ini as the path for the next boots;
; without it a kept path out of it
keep_path:
        cmp     [remember], 0
        je      forget_path

        mov     edx, fname_buf
        mov     ecx, PATH_MAX
        call    rd_text_end             ; esi = its length
        invoke  ini_set_str, ini_file, ini_sec, key_file, fname_buf, esi
        ret

; a kept path out of app.ini, also one not there now
forget_path:
        invoke  ini_set_str, ini_file, ini_sec, key_file, ini_no_path, 0
        ret

; eax = 1 if fname_buf may be on the RAM-disk, else 0: a path without
; '/' first goes from the current folder, /sys/ (fs_lfn.inc
; get_full_file_name); one of ramdisk_prefixes first, in any case. /sys/ is
; the RAM-disk unless the loader gave another system folder: refused
; anyway
on_ramdisk:
        mov     eax, 1
        cmp     byte [fname_buf], '/'
        jne     .done

        mov     esi, fname_buf
        mov     edi, ramdisk_prefixes
        call    starts_with

.done:
        ret

; zero terminated, lower case, the list ending with an empty one
ramdisk_prefixes db "/rd/", 0, "/sys/", 0, 0

; ecx = the number of a cp866 text, edx -> the end of the parameters with
; the icon: @notify with the text under the name of the program
notify:
        mov     ebx, edx                ; the end
        call    get_text                ; edx -> the text

        mov     esi, notify_start
        mov     edi, notify_buf
        call    rd_append
        mov     esi, edx
        call    rd_append
        mov     esi, ebx
        call    rd_append
        mcall   SF_FILE, notify_run
        ret

; ====================================================================

draw_window:
        mcall   SF_REDRAW, SSF_BEGIN_DRAW
        mcall   SF_STYLE_SETTINGS, SSF_GET_COLORS, sc, sizeof.system_colors

        ; the text colour with the font flags
        mov     eax, [sc.work_text]
        or      eax, FONT
        mov     [text_color], eax

        ; the window in the centre of the screen, as SETUP; the kernel
        ; takes its place only the first time
        mcall   SF_STYLE_SETTINGS, SSF_GET_SKIN_HEIGHT
        mov     esi, [client_h]
        lea     esi, [esi + eax + WINDOW_BORDERS_H]
        mcall   SF_GET_SCREEN_SIZE

        movzx   ecx, ax
        sub     ecx, esi
        shr     ecx, 1
        shl     ecx, 16
        add     ecx, esi

        shr     eax, 16
        sub     eax, WINDOW_W
        shr     eax, 1
        shl     eax, 16
        lea     ebx, [eax + WINDOW_W]

        mov     edx, [sc.work]
        or      edx, WINDOW_STYLE
        mov     edi, [title]
        mcall   SF_CREATE_WINDOW, , , , 0

        ; the targets in a group: a line of work_graph and one of
        ; work_light inside it; over the top ones its title on work,
        ; GROUP_TITLE_PAD wider at both sides
        mov     ebx, (GROUP.X shl 16) + GROUP.W
        mov     ecx, [group_y_h]
        mov     edx, [sc.work_graph]
        call    frame
        add     ebx, (1 shl 16) - 2
        add     ecx, (1 shl 16) - 2
        mov     edx, [sc.work_light]
        call    frame

        mov     ecx, T_GROUP
        call    get_text
        mov     edi, edx
        call    text_chars
        imul    ebx, eax, FONT_CHAR_W
        add     ebx, ((GROUP_TITLE_X - GROUP_TITLE_PAD) shl 16) + 2*GROUP_TITLE_PAD
        mcall   SF_DRAW_RECT, , <GROUP_TITLE_Y, FONT_CHAR_H>, [sc.work]
        mcall   SF_DRAW_TEXT, <GROUP_TITLE_X, GROUP_TITLE_Y>, [text_color], edi

        call    draw_rows

        ; Choose at the right edge of the other file, a plain button as
        ; Save, its caption centred: x + (w - its width)/2
        mov     ebx, (CHOOSE_X shl 16) + CHOOSE_W
        mov     ecx, [other_y]
        shl     ecx, 16
        add     ecx, ROW_H
        mov     edx, BTN_CHOOSE
        mov     esi, [sc.work_button]
        call    define_button
        mov     eax, T_CHOOSE
        call    draw_caption

        ; Remember under the group
        mov     ecx, T_REMEMBER
        call    get_text
        mov     ebx, LABEL_X shl 16
        add     ebx, [remember_y]
        add     ebx, MARK_TEXT_DY
        mcall   SF_DRAW_TEXT, , [text_color]

        call    draw_marks
        call    draw_buttons

        mcall   SF_REDRAW, SSF_END_DRAW
        ret

; the labels of the rows, their capitals centred on the marks: the
; floppies, each image, the other file or its name; ebp = the row
draw_rows:
        xor     ebp, ebp

.floppy:
        cmp     ebp, [rd_floppies]
        jae     .images
        mov     ecx, [rd_first_floppy]
        add     ecx, ebp
        add     ecx, T_FLOPPY_A - FLOPPY_A
        call    get_text
        imul    ebx, ebp, ROW_STEP
        add     ebx, (LABEL_X shl 16) + FIRST_ROW_Y + MARK_TEXT_DY
        mcall   SF_DRAW_TEXT, , [text_color]
        inc     ebp
        jmp     .floppy

        ; edi -> the image
.images:
        mov     edi, rd_images

.image:
        cmp     ebp, [other_row]
        je      .other

        imul    ebx, ebp, ROW_STEP
        add     ebx, (LABEL_X shl 16) + FIRST_ROW_Y + MARK_TEXT_DY
        mov     edx, edi
        mov     ecx, IMAGE_PATH_CHARS
        call    draw_path

        add     edi, PATH_MAX
        inc     ebp
        jmp     .image

        ; the other file: its name, its end if it is longer than the place
        ; before Choose, else T_OTHER
.other:
        mov     ebx, LABEL_X shl 16
        add     ebx, [other_y]
        add     ebx, TEXT_DY
        cmp     byte [other_path], 0
        jne     .path

        mov     ecx, T_OTHER
        call    get_text
        mcall   SF_DRAW_TEXT, , [text_color]
        ret

.path:
        mov     edx, other_path
        mov     ecx, PATH_CHARS
        jmp     draw_path

; ebx = x shl 16 + y, edx -> a cp866 path, ecx = the most characters to
; show: its end drawn, ecx characters at most
draw_path:
        call    rd_text_end
        mov     ecx, [sc.work_text]
        or      ecx, FONT_CHARS
        mcall   SF_DRAW_TEXT
        ret

; Save and Cancel; asked by End, also the shutdown without a save; for
; its Change, OK and Cancel. Plain kernel buttons, their corners round as
; the kernel draws them: the square frame of button_box is for the small
; controls in the group
draw_buttons:
        mov     edi, buttons
        cmp     [then], 0
        je      .pick
        mov     edi, then_buttons

.pick:
        cmp     [pick], 0
        je      .button
        mov     edi, pick_buttons

.button:
        mov     ebx, [edi + BUTTON.x]
        shl     ebx, 16
        add     ebx, [edi + BUTTON.w]
        mov     ecx, [btn_y]
        shl     ecx, 16
        add     ecx, ROW_H
        mov     edx, [edi + BUTTON.id]
        mov     esi, [sc.work_button]
        call    define_button
        mov     eax, [edi + BUTTON.caption]
        call    draw_caption

        add     edi, sizeof.BUTTON
        cmp     [edi + BUTTON.x], BUTTONS_END
        jne     .button

        ret

; ebx = x shl 16 + width, ecx = y shl 16 + height of a button ROW_H high,
; eax = the number of its caption: the caption centred on it; keeps edi
draw_caption:
        shr     ecx, 16
        lea     ebp, [ecx + TEXT_DY]    ; the y of the text
        mov     ecx, eax
        call    get_text
        call    text_chars              ; eax = its characters
        imul    eax, FONT_CHAR_W
        movzx   ecx, bx                 ; the width of the button
        sub     ecx, eax
        shr     ecx, 1                  ; the room left of the text
        shr     ebx, 16
        add     ebx, ecx
        shl     ebx, 16
        add     ebx, ebp
        mov     ecx, [sc.work_button_text]
        or      ecx, FONT
        mcall   SF_DRAW_TEXT
        ret

; the marks, checkboxes: one for each row, the row of [choice] set, the
; other file with Choose at the right edge, its mark centred on Choose;
; then Remember, set if on
draw_marks:
        xor     ebp, ebp

.row:
        imul    ecx, ebp, ROW_STEP
        add     ecx, FIRST_ROW_Y
        mov     edi, ITEM_END - LABEL_X
        cmp     ebp, [other_row]
        jne     .choice
        add     ecx, (ROW_H - CHECK_SIZE)/2
        mov     edi, CHOOSE_X - GAP - LABEL_X

.choice:
        xor     eax, eax
        cmp     ebp, [choice]
        jne     .mark
        inc     eax

.mark:
        lea     edx, [ebp + BTN_ROW]
        call    draw_mark
        inc     ebp
        cmp     ebp, [other_row]
        jbe     .row

        mov     ecx, [remember_y]
        mov     edx, BTN_REMEMBER
        mov     eax, [remember]
        mov     edi, ITEM_END - LABEL_X
        jmp     draw_mark

; ecx = the top of a mark, edx = its id, eax = 1 if it is set, edi = the
; width of its label: the checkbox at MARK_X; the label after it presses
; as the box, a hidden button as high; keeps ebp
draw_mark:
        shl     ecx, 16
        add     ecx, CHECK_SIZE
        mov     ebx, (MARK_X shl 16) + CHECK_SIZE
        push    ecx edx
        call    draw_checkbox
        pop     edx ecx
        lea     ebx, [edi + LABEL_X shl 16]
        or      edx, BT_HIDE + BT_NOFRAME
        jmp     define_button

; ====================================================================

; edx -> a zero terminated cp866 text: eax = the number of its
; characters, a byte each; keeps edx
text_chars:
        mov     eax, edx

.byte:
        cmp     byte [eax], 0
        je      .done
        inc     eax
        jmp     .byte

.done:
        sub     eax, edx
        ret

; edx -> the text number ecx of the window language; keeps ecx
get_text:
        push    ecx
        mov     edx, texts
        jecxz   .done

.skip:
        inc     edx
        cmp     byte [edx - 1], 0
        jne     .skip
        loop    .skip

.done:
        pop     ecx
        ret

; ====================================================================

; layout of the client area: GAP between all that is seen, to the window
; border too: the capitals of the title, the lines of the group, the
; marks, Choose, the buttons; controls ROW_H high, texts in cells of
; FONT_CHAR_W; a RECT is x, y, width, height. The rows of the group and
; what is below them make_rows lays out at run time
GAP             = 12
ROW_H           = 24
TEXT_DY         = (ROW_H - FONT_CAPS_H)/2 - FONT_CAPS_Y ; the capitals centred in a row

; the group of the targets: its capitals GAP under the border, GAP from
; them to the first mark, the rows of a mark ROW_STEP apart, GAP to the
; other file with Choose, GAP from it to the lines; Remember and then the
; buttons GAP under the group; its height set by make_rows
GROUP_FRAME_LINES = 2                   ; of the frame, the inside past them
GROUP_TITLE_DY  = FONT_CAPS_Y + (FONT_CAPS_H - GROUP_FRAME_LINES)/2 ; its capitals centred on the top lines
GROUP_TITLE_ABOVE = GROUP_TITLE_DY - FONT_CAPS_Y
GROUP_TITLE_BELOW = FONT_CAPS_Y + FONT_CAPS_H - GROUP_TITLE_DY
GROUP_TITLE_PAD = 7                     ; with the empty column of a letter: 8
GROUP_TOP       = GROUP_TITLE_BELOW + GAP ; from the top line to the first mark
GROUP           RECT    GAP, GAP + GROUP_TITLE_ABOVE, CLIENT_W - 2*GAP, 0
ITEM_X          = GROUP.X + GROUP_FRAME_LINES + GAP
GROUP_TITLE_X   = ITEM_X - 1            ; its letters over the marks, less their empty column
GROUP_TITLE_Y   = GROUP.Y - GROUP_TITLE_DY
ITEM_END        = GROUP.X + GROUP.W - GROUP_FRAME_LINES - GAP
FIRST_ROW_Y     = GROUP.Y + GROUP_TOP   ; the top of the first mark
ROW_STEP        = CHECK_SIZE + GAP

; a target: its mark a checkbox, a character after it its label, the
; capitals centred on the mark; the other file with Choose at the right
; edge
MARK_X          = ITEM_X
MARK_TEXT_DY    = (CHECK_SIZE - FONT_CAPS_H)/2 - FONT_CAPS_Y
LABEL_X         = MARK_X + CHECK_SIZE + FONT_CHAR_W
IMAGE_PATH_CHARS = (ITEM_END - LABEL_X)/FONT_CHAR_W
CHOOSE_CHARS    = 10                    ; the longest caption of Choose, 'Выбрать...'
CHOOSE_W        = GAP + CHOOSE_CHARS*FONT_CHAR_W + GAP
CHOOSE_X        = ITEM_END - CHOOSE_W
PATH_CHARS      = (CHOOSE_X - GAP - LABEL_X)/FONT_CHAR_W

; the buttons over the whole width, two of them or three when End asks;
; the window fits three of the longest caption
BTN_CHARS       = 12                    ; the longest button caption, 'Не сохранять'
BTN_MIN_W       = GAP + BTN_CHARS*FONT_CHAR_W + GAP
BTN2_W          = (CLIENT_W - 3*GAP)/2
BTN3_W          = (CLIENT_W - 4*GAP)/3

; window
CLIENT_W        = GAP + 3*BTN_MIN_W + 2*GAP + GAP
assert IMAGE_PATH_CHARS >= 24 & PATH_CHARS >= 24
assert 2*BTN2_W + 3*GAP = CLIENT_W & 3*BTN3_W + 4*GAP = CLIENT_W
WINDOW_W        = CLIENT_W + 9          ; borders 5 + 5, the kernel adds a pixel
WINDOW_BORDERS_H = 4                    ; the bottom border 5 less the pixel the
                                        ; kernel adds; plus the skin height
WINDOW_STYLE    = 0x34000000            ; skinned, fixed size, caption, client coordinates

; text; the capitals of 8x16 are its rows 2..11
FONT_CHAR_W     = 8
FONT_CHAR_H     = 16
FONT_CAPS_Y     = 2
FONT_CAPS_H     = 10
FONT            = 0x90000000            ; zero terminated, 8x16 cp866
FONT_CHARS      = 0x10000000            ; 8x16 cp866, esi characters

; buttons; the row R of the group is BTN_ROW + R, its mark and its label
BTN_CLOSE       = 1
BTN_SAVE        = 2
BTN_DONT_SAVE   = 3
BTN_CANCEL      = 4
BTN_CHOOSE      = 5
BTN_REMEMBER    = 6
BTN_ROW         = 10

NO_CHOICE       = -1                    ; [choice] with no target

ERR_ON_RAMDISK  = -1                    ; a file on the RAM-disk itself, not saved

; keys: scancodes of a press, the release ones are 0x80 more; the keypad
; Enter comes as 0xE0 and then SCAN_ENTER
KEYBOARD_SCANCODES = 1                  ; SF 66.1
SCAN_ESC        = 0x01
SCAN_TAB        = 0x0F
SCAN_ENTER      = 0x1C

NOTIFY_MAX      = 256

CAPTION_SET     = 1                     ; SF 71.1

; proc_lib OpenDialog
OPENDIALOG_SAVE = 1
OPENDIALOG_OK   = 1
DIALOG_X        = 200
DIALOG_Y        = 120
DIALOG_W        = 420
DIALOG_H        = 320
NAME_MAX        = 256

; ====================================================================

include "save.inc"

; ====================================================================

data import
library libini, "libini.obj", proclib, "proc_lib.obj"
import  libini, \
        ini_get_str, "ini_get_str", \
        ini_set_str, "ini_set_str"
import  proclib, \
        OpenDialog_Init, "OpenDialog_init", \
        OpenDialog_Start, "OpenDialog_start"
end data

program_name    db "RDsave", 0

; a button of the bottom row: its x, width, id and the number of its
; caption; a table ends with an x of BUTTONS_END
struct BUTTON
        x               dd ?
        w               dd ?
        id              dd ?
        caption         dd ?
ends
BUTTONS_END     = 0

buttons:
        ;  x                         w       id             caption
        dd GAP,                      BTN2_W, BTN_SAVE,      T_SAVE
        dd GAP + BTN2_W + GAP,       BTN2_W, BTN_CANCEL,    T_CANCEL
        dd BUTTONS_END

then_buttons:
        dd GAP,                      BTN3_W, BTN_SAVE,      T_SAVE
        dd GAP + BTN3_W + GAP,       BTN3_W, BTN_DONT_SAVE, T_DONT_SAVE
        dd GAP + 2*(BTN3_W + GAP),   BTN3_W, BTN_CANCEL,    T_CANCEL
        dd BUTTONS_END

pick_buttons:
        dd GAP,                      BTN2_W, BTN_SAVE,      T_OK
        dd GAP + BTN2_W + GAP,       BTN2_W, BTN_CANCEL,    T_CANCEL
        dd BUTTONS_END

; the shutdown of "-then N" and the title of its question
struct THEN
        action          dd ?            ; SSSF_SHUTDOWN_*
        title           dd ?
ends

then_actions:
        ;  action                  title
        dd SSSF_SHUTDOWN_POWEROFF, T_BEFORE_OFF
        dd SSSF_SHUTDOWN_REBOOT,   T_BEFORE_REBOOT
        dd SSSF_SHUTDOWN_KERNEL,   T_BEFORE_KERNEL
then_actions_end:

default_name    db "kolibri.img", 0

; @notify 'RDsave\ntext' -tO or -tE: the title, the ok or the error icon
notify_start    db "'RDsave\n", 0
notify_ok       db "' -tO", 0
notify_error    db "' -tE", 0

notify_run:
        dd      SSF_START_APP
        dd      0
        dd      notify_buf
        dd      0, 0
        db      "/sys/@notify", 0

end_run:
        dd      SSF_START_APP
        dd      0
.params dd      0
        dd      0, 0
        db      "/sys/end", 0

OpenDialog_data:
        .type           dd OPENDIALOG_SAVE
        .procinfo       dd procinfo
        .com_area_name  dd opendialog_area
        .com_area       dd 0
        .opendir_path   dd temp_dir_path
        .default_dir    dd opendialog_dir
        .start_path     dd opendialog_path
        .draw_window    dd draw_window
        .status         dd 0
        .openfile_path  dd dialog_path
        .filename_area  dd filename_area
        .filter_area    dd filter
        .x_size         dw DIALOG_W
        .x_start        dw DIALOG_X
        .y_size         dw DIALOG_H
        .y_start        dw DIALOG_Y

opendialog_area db "FFFFFFFF_open_dialog", 0
opendialog_path db "/sys/File Managers/opendial", 0
opendialog_dir  db "/", 0

; the size of the filter with this dword, the extensions, 0
filter:
        dd .end - filter
        db "IMG", 0
        db "IMA", 0
.end:
        db 0

; ====================================================================

; the texts of a language: zero terminated cp866 strings in this order,
; the window texts, then the @notify ones: 'saved', the file system
; errors 1..11, an unknown error, a file on the RAM-disk. An error
; without a text shows the unknown one: 1 and 4 the kernel does not
; return (fs_lfn.inc ERROR_DISK_BASE, ERROR_PARTITION are not used), 6, 7
; and 9 give the user nothing to act on
T_GROUP         = 0
T_FLOPPY_A      = 1
T_FLOPPY_B      = 2
T_OTHER         = 3
T_CHOOSE        = 4
T_REMEMBER      = 5
T_SAVE          = 6
T_DONT_SAVE     = 7
T_CANCEL        = 8
T_OK            = 9
T_SAVING        = 10
T_BEFORE_OFF    = 11
T_BEFORE_REBOOT = 12
T_BEFORE_KERNEL = 13
T_SAVED         = 14
T_ERRORS        = 15                    ; error N is T_ERRORS - 1 + N
T_UNKNOWN       = T_ERRORS + ERR_DEVICE  ; after the last error, ERR_DEVICE
T_ON_RAMDISK    = T_UNKNOWN + 1         ; ERR_ON_RAMDISK
assert T_FLOPPY_B - T_FLOPPY_A = FLOPPY_B - FLOPPY_A ; the text of drive N by N

; the texts of the language of the build, English by default
if lang eq ru_RU

texts           cp866   'Куда сохранить образ системы', 0
                cp866   'дискета A', 0, 'дискета B', 0
                cp866   'другой файл', 0, 'Выбрать...', 0
                cp866   'Запомнить этот путь', 0
                cp866   'Сохранить', 0, 'Не сохранять', 0, 'Отмена', 0, 'ОК', 0
                cp866   'Сохранение...', 0
                cp866   'Перед выключением', 0
                cp866   'Перед перезагрузкой', 0
                cp866   'Перед перезапуском ядра', 0
                cp866   'Образ системы сохранён', 0
                db      0                                       ; 1
                cp866   'Файловая система не поддерживает запись', 0
                cp866   'Неизвестная файловая система', 0
                db      0                                       ; 4
                cp866   'Неверный путь', 0
                db      0                                       ; 6
                db      0                                       ; 7
                cp866   'Диск переполнен', 0
                db      0                                       ; 9
                cp866   'Доступ запрещён', 0
                cp866   'Ошибка устройства', 0
                cp866   'Неизвестная ошибка', 0
                cp866   'Образ нельзя сохранить на сам RAM-диск', 0

else if lang eq es_ES

texts           cp866   'Donde guardar la imagen del sistema', 0
                cp866   'disquete A', 0, 'disquete B', 0
                cp866   'otro archivo', 0, 'Elegir...', 0
                cp866   'Recordar esta ruta', 0
                cp866   'Guardar', 0, 'No guardar', 0, 'Cancelar', 0, 'Aceptar', 0
                cp866   'Guardando...', 0
                cp866   'Antes de apagar', 0
                cp866   'Antes de reiniciar', 0
                cp866   'Antes de reiniciar el nucleo', 0
                cp866   'La imagen del sistema se ha guardado', 0
                db      0                                       ; 1
                cp866   'El sistema de archivos no permite guardar', 0
                cp866   'Sistema de archivos desconocido', 0
                db      0                                       ; 4
                cp866   'Ruta incorrecta', 0
                db      0                                       ; 6
                db      0                                       ; 7
                cp866   'Disco lleno', 0
                db      0                                       ; 9
                cp866   'Acceso denegado', 0
                cp866   'Error de dispositivo', 0
                cp866   'Error desconocido', 0
                cp866   'La imagen no se puede guardar en el propio disco RAM', 0

else

texts           db      'Where to save the system image', 0
                db      'floppy A', 0, 'floppy B', 0
                db      'other file', 0, 'Choose...', 0
                db      'Remember this path', 0
                db      'Save', 0, "Don't save", 0, 'Cancel', 0, 'OK', 0
                db      'Saving...', 0
                db      'Before power off', 0
                db      'Before reboot', 0
                db      'Before kernel restart', 0
                db      'The system image is saved', 0
                db      0                                       ; 1
                db      'The file system does not support saving', 0
                db      'Unknown file system', 0
                db      0                                       ; 4
                db      'Incorrect path', 0
                db      0                                       ; 6
                db      0                                       ; 7
                db      'Disk is full', 0
                db      0                                       ; 9
                db      'Access denied', 0
                db      'Device error', 0
                db      'Unknown error', 0
                db      'The image cannot be saved on the RAM-disk itself', 0

end if

; ====================================================================

align 4
then            dd 0                    ; SSSF_SHUTDOWN_* of "-then N", 0 without
pick            dd 0                    ; 1 with "-pick"
title           dd program_name         ; the window title
choice          dd ?                    ; the row of the target, NO_CHOICE
remember        dd ?                    ; 1 to keep the path in app.ini
other_row       dd ?                    ; the row of the other file
other_y         dd ?                    ; the top of the other file row
remember_y      dd ?                    ; the top of the Remember mark
btn_y           dd ?                    ; the top of the bottom buttons
client_h        dd ?                    ; the height of the client area
text_color      dd ?                    ; work_text with FONT
group_y_h       dd ?                    ; y shl 16 + height of the group

sc              system_colors

notify_buf      rb NOTIFY_MAX
other_path      rb PATH_MAX
dialog_path     rb PATH_MAX
temp_dir_path   rb PATH_MAX
filename_area   rb NAME_MAX
procinfo        process_information
        save_data
