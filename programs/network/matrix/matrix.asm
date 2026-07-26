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

format binary as ""
use32

        org 0x0

        db  'MENUET01'                  ; 8 byte id
        dd  1                           ; header version
        dd  START                       ; program start
        dd  I_END                       ; program image size
        dd  IM_END + 4096               ; required amount of memory
        dd  IM_END + 4096
        dd  0
        dd  0


include "../../macros.inc"      

START:

        mcall 40, 7             ; events (redraw, key, button)      

redraw:
        call draw_window

mainloop:
        mcall 10                ; wait for event

        cmp eax, 1                  
        je  redraw
        cmp eax, 2                  
        je  key_pressed
        cmp eax, 3                  
        je  button

        jmp mainloop                

key_pressed:
        mcall 2                     
        jmp mainloop

button:
        mcall 17                ; get the button ID                   
        shr eax, 8
        cmp al, 1
        je  exit
    
        jmp mainloop

draw_window:
        mcall 12, 1                 

; draw the window
        mcall 0, <100, 400>, <100, 200>, 0x34FFFFFF, 0, str_title

; draw the message
        mcall 4, <20, 30>, 0x000000, str_msg, msg_len

        mcall 12, 2
        ret

exit:
    mcall -1


; DATA SECTION
str_title   db 'Matrix Client', 0
str_msg     db 'Matrix client for kolibrios before gta 6', 0
msg_len = $ - str_msg

I_END:
IM_END: