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


__DEBUG__               equ 1
__DEBUG_LEVEL__         equ 1


version                 equ '0.1b'

; CONSTANTS
WIN_W                   equ 640
WIN_H                   equ 480
BTN_SEND_ID             equ 10

ROOM_BUTTON_H           equ 25
MESSAGE_BLOCK_H         equ 32

SCROLLBAR_WIDTH         equ 14
TOP_Y                   equ 0
INPUTBOX_HEIGHT         equ 30



include "../../macros.inc"      
include "../../KOSfuncs.inc"
include "../../proc32.inc"
include "../../develop/libraries/box_lib/box_lib.mac"
include "../../struct.inc"


struct Message
        sender_ptr      dd ?
        sender_len      dd ?
        body_ptr        dd ?
        body_len        dd ?
ends

struct Room
        id              dd ?
        name_ptr        dd ?
        name_len        dd ?
        msg_array       dd ?
        msg_count       dd ?
        scroll_offset   dd ?
ends


KOS_APP_START

include "../../dll.inc"
include "../../debug-fdo.inc"
include "gui.inc"

CODE

        DEBUGF   1, "--- Matrix Client v%s ---\n", version

        mcall    SF_SYS_MISC, SSF_HEAP_INIT

        DEBUGF   1, " . Loading dependencies..."
        stdcall  dll.Load, @IMPORT
        test     eax, eax
        jnz      exit

        stdcall  dll.Load, json_imports                 ; soft-load for now
        test     eax, eax
        jz       @f
        DEBUGF   1, " !Error: failed to load json.obj\n"
        jmp      exit

        DEBUGF   1, "ok\n"

        DEBUGF   1, " . Initializing JSON library..."

        cinvoke  json_init
        test     eax, eax
        jz       .init_ok
        DEBUGF   1, " !Error: failed to initialize JSON library > (%d)\n", eax
        jmp      exit

.init_ok:

        DEBUGF   1, "ok\n"

        mcall    SF_SET_EVENTS_MASK, EVM_REDRAW or EVM_KEY or EVM_BUTTON or EVM_MOUSE

        mov      ah, 100
        jmp      room_clicked    

redraw:
        call     draw_window

mainloop:
        mcall    SF_WAIT_EVENT

        cmp      eax, 1                  
        je       redraw
        cmp      eax, 2                  
        je       key_pressed
        cmp      eax, 3                  
        je       button
        cmp      eax, 6                         ; mouse event
        je       mouse

        jmp      mainloop                

key_pressed:
        mcall    SF_GET_KEY                     ; clear key buffer
        push     dword edit1
        call     [edit_box_key]

        cmp      ah, 13                         ; enter key pressed
        je       send_clicked

        jmp      mainloop

mouse:
; handle edit box mouse events
        push     dword edit1
        call     [edit_box_mouse]

; handle scrollbar mouse events        
        mov      eax, [chat_scrollbar.max_area]
        cmp      eax, [chat_scrollbar.cur_area]         ; no scrolling needed?
        jbe      @f

        mov      esi, [chat_scrollbar.position]         ; save current position

        push     dword chat_scrollbar
        call     [scrollbar_mouse]

        cmp      esi, [chat_scrollbar.position]         ; position changed?
        je       @f

        mov      eax, [chat_scrollbar.position]
        mov      [chat_scroll_offset], eax              ; update scroll offset

        mov      ebx, [active_room_ptr]
        test     ebx, ebx
        jz       .mouse_draw
        mov      [ebx + Room.scroll_offset], eax

.mouse_draw:
        call     draw_window                            ; TODO: optimize to redraw only chat area

  @@:
        jmp      mainloop

button:
        mcall    SF_GET_BUTTON
        cmp      ah, 1                          ; window close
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
        movzx    eax, ah                        ; get the clicked room ID
        mov      [active_room], eax             ; update the active room

        call     find_room_by_id
        mov      [active_room_ptr], ebx
        test     ebx, ebx
        jz       .not_found

        mov      eax, [ebx + Room.scroll_offset]
        mov      [chat_scroll_offset], eax

        jmp      redraw

.not_found:
        mov      dword [chat_scroll_offset], 0

        jmp      redraw

exit:
        mcall    -1


;------------------------------
; Import Section
;------------------------------

align 4
@IMPORT:
library boxlib, 'box_lib.obj'
import  boxlib, edit_box_draw,          'edit_box_draw',        \
                edit_box_key,           'edit_box_key',         \
                edit_box_mouse,         'edit_box_mouse',       \
                scrollbar_draw,         'scrollbar_v_draw',     \
                scrollbar_mouse,        'scrollbar_v_mouse'

align 4
json_imports:
library jsonlib, '/HD0/1/NETWORK/json.obj'
import  jsonlib, json_init,          'json_init',               \
                 json_parse,         'json_parse',              \
                 json_value_free,    'json_value_free'


;------------------------------
; Data Section
;------------------------------

DATA

include_debug_strings

; --- UI components & states ---
align 4
edit1                     edit_box 360, 160, 412, 0xffffff, 0x888888, 0, 0, 0x000000, 400, input_text, mouse_dd, 0, 0, 0
chat_scrollbar            scrollbar SCROLLBAR_WIDTH, 0, 0, TOP_Y, SCROLLBAR_WIDTH, 0, 0, 0, 0xDDDDDD, 0x888888, 0x555555, 1

mouse_dd                  dd 0
chat_total_lines          dd 0
chat_visible_lines        dd 0
chat_scroll_offset        dd 0
chat_len                  dd 0

; --- Strings ---
szZ str_title,            'Matrix Client'
szZ str_send,             'Send'

; users
szZ str_bob,              '@bob:matrix.org'
szZ str_alice,            '@alice:matrix.org'
szZ str_system,           'System'
szZ str_you,              'You'

; room names
szZ str_room1,            '#kolibrios'
szZ str_room2,            '#matrix-dev'
szZ str_room3,            '#gsoc2026'

; room default messages
szZ msg_room1,            "Welcome to kolibrios."
szZ msg_room2,            "Matrix dev chat."
szZ msg_room3,            "GSoC 2026."

; messages
szZ r1_m1_body,           'Welcome to #kolibrios!'
szZ r1_m2_body,           'Hey.'
szZ r1_m3_body,           'Hey.'
szZ r2_m1_body,           '...'


; --- App states ---
active_room               dd 100
active_room_ptr           dd 0
room_count                dd 3

align 4
room1_msgs:
;      sender_ptr  |  sender_len          |  body_ptr   |   body_len
    dd str_system,   str_system.size + 1,    r1_m1_body,    r1_m1_body.size + 1
    dd str_bob,      str_bob.size    + 1,    r1_m2_body,    r1_m2_body.size + 1
    dd str_alice,    str_alice.size  + 1,    r1_m3_body,    r1_m3_body.size + 1

room2_msgs:
;      sender_ptr  |  sender_len          |  body_ptr   |   body_len
    dd str_system,   str_system.size + 1,    r2_m1_body,    r2_m1_body.size + 1

align 4
room_array:
;       ID  |  Name Ptr |       Name Len      |  Msg Array   |   Msg Count |  Scroll Offset
    dd 100,   str_room1,  str_room1.size + 1,    room1_msgs,     3,            0
    dd 101,   str_room2,  str_room2.size + 1,    room2_msgs,     1,            0
    dd 102,   str_room3,  str_room3.size + 1,    0,              0,            0



;------------------------------
; Uninitialized Data Section
;------------------------------

UDATA

; buffers
input_text                rb 401
chat_buffer               rb 400

; system info
xsize                     dd ?
ysize                     dd ?
thread_info               process_information

KOS_APP_END