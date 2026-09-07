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
BTN_LOGIN_ID            equ 11

ROOM_BUTTON_H           equ 25
MESSAGE_BLOCK_H         equ 32

SCROLLBAR_WIDTH         equ 14
TOP_Y                   equ 0
INPUTBOX_HEIGHT         equ 30

LOGIN_FIELD_WIDTH       equ 260
LOGIN_FIELD_GAP         equ 30
LOGIN_BUTTON_W          equ 80
LOGIN_BUTTON_H          equ 22
LOGIN_BUTTON_GAP        equ 20
LOGIN_FORM_TOP_MARGIN   equ 0           ; useful for putting intro header and stuff

JSON_BUF_MAX_SIZE       equ 8192



include "../../macros.inc"      
include "../../KOSfuncs.inc"
include "../../proc32.inc"
include "../../develop/libraries/box_lib/box_lib.mac"
include "../../struct.inc"

KOS_APP_START

include "../../dll.inc"
include "../../debug-fdo.inc"
include "model.inc"
include "gui.inc"
include "json.inc"
include "mapper.inc"
include "data_source.inc"

CODE

        DEBUGF   1, "--- Matrix Client v%s ---\n", version

        mcall    SF_SYS_MISC, SSF_HEAP_INIT

        DEBUGF   1, " . Loading dependencies..."
        stdcall  dll.Load, @IMPORT
        test     eax, eax
        jz       @f
        DEBUGF   1, "!Error: failed to load box_lib.obj\n"
        jmp      exit

  @@:
        stdcall  dll.Load, json_imports                 ; soft-load for now
        test     eax, eax
        jz       @f
        DEBUGF   1, " !Error: failed to load json.obj\n"
        jmp      exit

  @@:
        DEBUGF   1, "ok\n"

        DEBUGF   1, " . Initializing JSON library..."
        cinvoke  json_init
        test     eax, eax
        jz       .init_ok
        DEBUGF   1, " !Error: failed to initialize JSON library > (%d)\n", eax
        jmp      exit

.init_ok:

        DEBUGF   1, "ok\n"

        DEBUGF   1,  " . Fetching JSON data..."
        call     fetch_json
        test     eax, eax
        jz       .fetch_ok
        DEBUGF   1,  " !Error: failed to fetch JSON data\n"
        jmp      exit

.fetch_ok:

        DEBUGF   1,  "ok\n"

        DEBUGF   1,  " . Parsing JSON data..."
        cmp      ebx, JSON_BUF_MAX_SIZE
        jb       @f
        mov      ebx, JSON_BUF_MAX_SIZE - 1
  @@:
        mov      byte[json_buf + ebx], 0                  ; null-terminate the buffer

        cinvoke  json_parse, json_buf, ebx
        test     eax, eax
        jnz      .parse_ok
        DEBUGF   1,  " !Error: failed to parse JSON data\n"
        jmp      exit

.parse_ok:

        DEBUGF   1,  "ok\n"

        DEBUGF   1,  " . Initializing app data..."
        mov      [current_json_root], eax          ; don't forget to free this on exit!
        call     map_data_from_json
        test     eax, eax
        jz       .map_ok
        DEBUGF   1,  " !Error: failed to initialize app data\n"
        jmp      exit

.map_ok:

        DEBUGF   1,  "ok\n"

        mcall    SF_SET_EVENTS_MASK, EVM_REDRAW or EVM_KEY or EVM_BUTTON or EVM_MOUSE

        cmp      dword [room_count], 0
        jz       redraw

        mov      ah, byte [room_array + Room.id]        ; select first room by default
        jmp      room_clicked

redraw:
        mov      eax, [current_window]

        cmp      eax, 0
        je       .handle_login

        cmp      eax, 1
        je       .handle_main

        jmp      exit

.handle_login:
        call     draw_login_window
        jmp      mainloop

.handle_main:
        call     draw_main_window
        jmp      mainloop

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
        push     dword send_input_box
        call     [edit_box_key]

        cmp      ah, 13                         ; enter key pressed
        je       send_clicked

        jmp      mainloop

mouse:
        cmp      dword [current_window], 1
        je       .main_mouse

        push     dword user_input_box
        call     [edit_box_mouse]
        push     dword pass_input_box
        call     [edit_box_mouse]
        jmp      mainloop

.main_mouse:
; handle edit box mouse events
        push     dword send_input_box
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
        call     redraw                            ; TODO: optimize to redraw only chat area

  @@:
        jmp      mainloop

button:
        mcall    SF_GET_BUTTON
        cmp      ah, 1                          ; window close
        je       exit
        
        cmp      ah, BTN_SEND_ID
        je       send_clicked

        cmp      ah, BTN_LOGIN_ID
        jne      @f
        call     login_clicked
        jmp      mainloop

  @@:
        jmp      room_clicked                   ; for now all other buttons are room buttons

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

        cmp      dword [current_json_root], 0
        je       @f
        cinvoke  json_value_free, [current_json_root]           ; free json tree

  @@:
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
send_input_box            edit_box 360, 160, 412, 0xffffff, 0x888888, 0, 0, 0x10000000, 400, input_text, mouse_dd, 0, 0, 0
user_input_box            edit_box LOGIN_FIELD_WIDTH, 0, 0, 0xffffff, 0x888888, 0x0080ff, 0, 0x10000000, 255, user_input_text, user_mouse_dd, 0, 0, 0
pass_input_box            edit_box LOGIN_FIELD_WIDTH, 0, 0, 0xffffff, 0x888888, 0x0080ff, 0, 0x10000000, 255, pass_input_text, pass_mouse_dd, ed_pass, 0, 0
chat_scrollbar            scrollbar SCROLLBAR_WIDTH, 0, 0, TOP_Y, SCROLLBAR_WIDTH, 0, 0, 0, 0xDDDDDD, 0x888888, 0x555555, 1

mouse_dd                  dd 0
user_mouse_dd             dd 0
pass_mouse_dd             dd 0
login_button_top          dd 0
chat_total_lines          dd 0
chat_visible_lines        dd 0
chat_scroll_offset        dd 0
chat_len                  dd 0

; --- Strings ---
szZ str_title,            'Matrix Client'
szZ str_send,             'Send'
szZ str_you,              'You'
szZ str_login,            'Login'

; --- App states ---
current_window            dd 0
active_room               dd 0
active_room_ptr           dd 0
room_count                dd 0

; --- JSON keys ---
align 4
szZ key_id,               'id'
szZ key_name,             'name'
szZ key_msgs,             'messages'
szZ key_sender,           'sender'
szZ key_body,             'body'

current_json_root         dd 0

; --- Mock data source ---
szZ mock_path,      '/HD0/1/NETWORK/mock.json'

align 4
file_info:
    dd 0                        ; read file
    dd 0, 0                     ; offset low, high
    dd JSON_BUF_MAX_SIZE        ; bytes to read
    dd json_buf                 ; buffer pointer
    db 0                        ; flags
    dd mock_path                ; file path pointer

;------------------------------
; Uninitialized Data Section
;------------------------------

UDATA

; buffers
user_input_text           rb 256
pass_input_text           rb 256
input_text                rb 401
chat_buffer               rb 400
json_buf                  rb JSON_BUF_MAX_SIZE

; system info
xsize                     dd ?
ysize                     dd ?
thread_info               process_information

room_array                rb sizeof.Room * 10

KOS_APP_END