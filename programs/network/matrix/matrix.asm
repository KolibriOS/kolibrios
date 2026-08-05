;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;;                                                             ;;
;; Copyright (C) KolibriOS team 2026. All rights reserved.     ;;
;; Distributed under terms of the GNU General Public License   ;;
;;                                                             ;;
;;              Matrix Client for KolibriOS                    ;;
;;                                                             ;;
;;              GNU GENERAL PUBLIC LICENSE                     ;;
;;                 Version 2, June 1991                        ;;
;;                                                             ;;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

version equ '0.1b'

; CONSTANTS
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

include "gui.inc"

START:
        mcall    68, 11                    ; init heap

        stdcall  dll.Load, @IMPORT       ; load box_lib
        test     eax, eax
        jnz      exit

        mcall    40, 39                    ; events: 1(Redraw) + 2(Key) + 4(Button) + 32(Mouse)

        mov      ah, 100
        jmp      room_clicked    

redraw:
        call     draw_window

mainloop:
        mcall    10                        ; wait for event

        cmp      eax, 1                  
        je       redraw
        cmp      eax, 2                  
        je       key_pressed
        cmp      eax, 3                  
        je       button
        cmp      eax, 6                      ; mouse event
        je       mouse

        jmp      mainloop                

key_pressed:
        mcall    2                         ; clear key buffer
        push     dword edit1
        call     [edit_box_key]

        cmp      ah, 13                      ; enter key pressed
        je       send_clicked

        jmp      mainloop

mouse:
        push     dword edit1
        call     [edit_box_mouse]
        jmp      mainloop

button:
        mcall    17                        ; get button ID                   
        cmp      ah, 1                       ; window close
        je       exit
        
        cmp      ah, BTN_SEND_ID
        je       send_clicked
        cmp      ah, 100
        je       room_clicked
        cmp      ah, 101
        je       room_clicked
        cmp      ah, 102
        je       room_clicked
    
        jmp      mainloop

room_clicked:
        movzx    eax, ah                   ; Get the clicked room ID
        mov      [active_room], eax          ; update the active room

        jmp      redraw

exit:
        mcall    -1


;------------------------------
; Import Section
;------------------------------

align 4
@IMPORT:
library boxlib, 'box_lib.obj'
import  boxlib, edit_box_draw,  'edit_box_draw',        \
                edit_box_key,   'edit_box_key',         \
                edit_box_mouse, 'edit_box_mouse'


;------------------------------
; Data Section
;------------------------------

str_title                 db 'Matrix Client', 0
str_msg                   db 'Matrix client for kolibrios before gta 6', 0
msg_len                   = $ - str_msg

str_send                  db 'Send', 0
send_len                  = $ - str_send

align 4
edit1                     edit_box 360, 160, 412, 0xffffff, 0x888888, 0, 0, 0x000000, 400, input_text, mouse_dd, 0, 0, 0
input_text                rb 401
mouse_dd                  dd 0
chat_buffer               rb 400
chat_len                  dd 0
active_room               dd 100

virtual at 0
    Message.sender_ptr    dd ?
    Message.sender_len    dd ?
    Message.body_ptr      dd ?
    Message.body_len      dd ?
    Message.SIZE          = $
end virtual

virtual at 0
    Room.id               dd ?
    Room.name_ptr         dd ?
    Room.name_len         dd ?
    Room.msg_array        dd ?
    Room.msg_count        dd ?
    Room.SIZE             = $
end virtual

; users
str_bob                   db '@bob:matrix.org', 0
len_bob                   = $ - str_bob
str_alice                 db '@alice:matrix.org', 0
len_alice                 = $ - str_alice
str_system                db 'System', 0
len_system                = $ - str_system
str_you                   db 'You', 0
len_you                   = $ - str_you

; messages
r1_m1_body                db 'Welcome to #kolibrios!', 0
r1_m1_len                 = $ - r1_m1_body
r1_m2_body                db 'Does the new UI support multiple messages?', 0
r1_m2_len                 = $ - r1_m2_body
r1_m3_body                db 'Yes, we are building the struct arrays now.', 0
r1_m3_len                 = $ - r1_m3_body

r2_m1_body                db 'Matrix dev chat initialized.', 0
r2_m1_len                 = $ - r2_m1_body

; room names
str_room1                 db '#kolibrios', 0
str_room1_len             = $ - str_room1
str_room2                 db '#matrix-dev', 0
str_room2_len             = $ - str_room2
str_room3                 db '#gsoc2026', 0
str_room3_len             = $ - str_room3

; room default messages
msg_room1                  db "Welcome to kolibrios.", 0
len_room1                  = $ - msg_room1
msg_room2                  db "Matrix dev chat.", 0
len_room2                  = $ - msg_room2
msg_room3                  db "GSoC 2026.", 0
len_room3                  = $ - msg_room3

room_count                 dd 3

align 4
room1_msgs:
;      sender_ptr  |  sender_len  |  body_ptr   |   body_len
    dd str_system,   len_system,    r1_m1_body,    r1_m1_len
    dd str_bob,      len_bob,       r1_m2_body,    r1_m2_len
    dd str_alice,    len_alice,     r1_m3_body,    r1_m3_len

room2_msgs:
;      sender_ptr  |  sender_len  |  body_ptr   |   body_len
    dd str_system,   len_system,    r2_m1_body,    r2_m1_len

align 4
room_array:
;       ID  |  Name Ptr |   Name Len     |  Msg Array   |   Msg Count
    dd 100,   str_room1,  str_room1_len,    room1_msgs,     3
    dd 101,   str_room2,  str_room2_len,    room2_msgs,     1
    dd 102,   str_room3,  str_room3_len,    0,              0

I_END:
IM_END: