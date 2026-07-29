;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;;                                                             ;;
;; Copyright (C) KolibriOS team 2026. All rights reserved.     ;;
;; Distributed under terms of the GNU General Public License   ;;
;;                                                             ;;
;;              Matrix client for KolibriOS                    ;;
;;                                                             ;;
;;              GNU GENERAL PUBLIC LICENSE                     ;;
;;                 Version 2, June 1991                        ;;
;;                                                             ;;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

version equ '0.1b'

; --- CONSTANTS ---
WIN_W           = 640
WIN_H           = 480
BTN_SEND_ID     = 10

format binary as ""
use32

        org 0x0

        db  'MENUET01'                  ; 8 byte id
        dd  1                           ; header version
        dd  START                       ; program start
        dd  I_END                       ; program image size
        dd  IM_END + 65536              ; required memory size
        dd  IM_END + 65536
        dd  0
        dd  0

include "../../macros.inc"      
include "../../proc32.inc"
include "../../dll.inc"
include "../../develop/libraries/box_lib/box_lib.mac"

START:
        mcall 68, 11                    ; init heap

        stdcall dll.Load, @IMPORT       ; load box_lib
        test eax, eax
        jnz exit

        mcall 40, 39                    ; events: 1(Redraw) + 2(Key) + 4(Button) + 32(Mouse)

redraw:
        call draw_window

mainloop:
        mcall 10                        ; wait for event

        cmp eax, 1                  
        je  redraw
        cmp eax, 2                  
        je  key_pressed
        cmp eax, 3                  
        je  button
        cmp eax, 6                      ; mouse event
        je  mouse

        jmp mainloop                

key_pressed:
        mcall 2                         ; clear key buffer
        push dword edit1
        call [edit_box_key]
        jmp mainloop

mouse:
        push dword edit1
        call [edit_box_mouse]
        jmp mainloop

button:
        mcall 17                        ; get button ID                   
        cmp ah, 1                       ; window close
        je  exit
        
        cmp ah, BTN_SEND_ID
        je  send_clicked
    
        jmp mainloop

send_clicked:
; clear textbox on send
        mov [edit1.size], 0
        mov [edit1.pos], 0
        push dword edit1
        call [edit_box_draw]
        jmp mainloop

draw_window:
        mcall 12, 1                 

; draw window
        mcall 0, <100, WIN_W>, <100, WIN_H>, 0x34FFFFFF, 0, str_title
        mcall 4, <20, 30>, 0x000000, str_msg, msg_len

; draw send button
        mcall 8, <530, 60>, <410, 20>, BTN_SEND_ID, 0xCCCCCC
        mcall 4, <545, 416>, 0x000000, str_send, send_len

; draw edit box
        push dword edit1
        call [edit_box_draw]

        mcall 12, 2
        ret

exit:
        mcall -1


; --- DATA SECTION ---
str_title   db 'Matrix Client', 0
str_msg     db 'Matrix client for kolibrios before gta 6', 0
msg_len     = $ - str_msg

str_send    db 'Send', 0
send_len    = $ - str_send

align 4
@IMPORT:
library boxlib, 'box_lib.obj'
import  boxlib, edit_box_draw,  'edit_box_draw',        \
                edit_box_key,   'edit_box_key',         \
                edit_box_mouse, 'edit_box_mouse'

align 4
edit1 edit_box 500, 20, 412, 0xffffff, 0x888888, 0, 0, 0x000000, 400, input_text, mouse_dd, 0, 0, 0

input_text rb 401
mouse_dd   dd 0

I_END:
IM_END: