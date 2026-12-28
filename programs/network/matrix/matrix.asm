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


__DEBUG__                               equ 0
__DEBUG_LEVEL__                         equ 1


version                                 equ '0.1b'

; CONSTANTS

JSON_ARENA_SIZE_SYNC                    equ 32 * 1024 * 1024    ; the parse tree needs about 2x the JSON size
JSON_ARENA_SIZE_SEND                    equ 64 * 1024
JSON_ARENA_SIZE_PAG                     equ 32 * 1024 * 1024
JSON_ARENA_SIZE_TRANSFER                equ 16 * 1024
SYNC_WORKER_STACK_SIZE                  equ 16384 * 4
PAG_WORKER_STACK_SIZE                   equ 16384 * 4
PAG_QUEUE_CAP                           equ 4
ACTION_WORKER_STACK_SIZE                equ 16384 * 4
TRANSFER_WORKER_STACK_SIZE              equ 16384 * 4
ACTION_QUEUE_CAP                        equ 8                   ; a power of 2
SYNC_UI_TIMEOUT                         equ 20
BUSY_UI_TIMEOUT                         equ 2                   ; while a dialog waits for the worker
STACK_CANARY                            equ 0xDEADBEEF

; ActionJob.kind
ACTION_SEND                             equ 1
ACTION_DELETE                           equ 2
ACTION_JOIN                             equ 3
ACTION_LEAVE                            equ 4
ACTION_LOGIN                            equ 5
ACTION_EDIT                             equ 6
ACTION_SEND_FILE                        equ 7

; current_window
WINDOW_LOGIN                            equ 0
WINDOW_MAIN                             equ 1

; scroll sentinels
CHAT_SCROLL_BOTTOM                      equ 0x7FFFFFFF  ; show the newest messages
ROOM_SCROLL_BOTTOM                      equ 0xFFFFFFFF  ; inactive room left at the bottom

; sync retry backoff, in 1/100 s
SYNC_RETRY_MIN                          equ 100
SYNC_RETRY_MAX                          equ 3000
SYNC_RETRY_SLICE                        equ 10
SYNC_NET_ERR_SHOW_AFTER                 equ 2       ; consecutive failures
SYNC_START_OVER_AFTER                   equ 2       ; consecutive responses that could not be read
EXIT_WAIT_MAX                           equ 1500    ; for the workers to stop, in 1/100 s
EXIT_NOTICE_AFTER                       equ 50

; sync error codes, shown in the room status strip
SYNC_ERR_NONE                           equ 0
SYNC_ERR_NETWORK                        equ 1
SYNC_ERR_TOO_LARGE                      equ 2
SYNC_ERR_BAD_JSON                       equ 3
SYNC_ERR_LOGGED_OUT                     equ 4       ; access token rejected

ROOM_ID_MAX_LEN                         equ 256
ROOM_NAME_MAX_LEN                       equ 128
ROOM_TOPIC_MAX_LEN                      equ 256
ROOM_ARRAY_CAPACITY                     equ 100
ENCRYPTED_ROOM_GROW                     equ 64      ; slots added when the list is full
ENCRYPTED_ROOM_ID_SIZE                  equ 256
EVENT_ID_MAX_LEN                        equ 64
USER_ID_MAX                             equ 255
MEDIA_SERVER_MAX                        equ 255     ; mxc://server/id
MEDIA_ID_MAX                            equ 255
FILE_NAME_MAX                           equ 255
MENTION_MAX                             equ 8       ; highlighted per message
SAVE_PATH_MAX                           equ 4096
MEDIA_LINK_MAX                          equ MEDIA_SERVER_MAX + MEDIA_ID_MAX + 2   ; "server/id" and NUL
UPLOAD_MAX                              equ 50 * 1024 * 1024    ; Synapse's default, if the server doesn't say
FILE_ATTR_FOLDER                        equ 0x10                ; sysfn 70.5 attributes
UPLOAD_CHUNK                            equ 64 * 1024           ; read and sent at a time
UPLOAD_ANSWER_TICKS                     equ 60 * 100            ; the server's answer, once sent
MIME_EXT_MAX                            equ 7                   ; longest extension in mime_types

; transfers
TRANSFER_MAX                            equ 8
TRANSFER_FREE                           equ 0
TRANSFER_QUEUED                         equ 1
TRANSFER_RUNNING                        equ 2
TRANSFER_DONE                           equ 3
TRANSFER_FAILED                         equ 4
TRANSFER_DOWNLOAD                       equ 0
TRANSFER_UPLOAD                         equ 1
TRANSFER_ERR_NETWORK                    equ 0           ; why it failed, for the card
TRANSFER_ERR_NOT_FOUND                  equ 1
TRANSFER_ERR_WRITE                      equ 2
TRANSFER_ERR_CANCELLED                  equ 3
TRANSFER_REPAINT_TICKS                  equ 20          ; progress on the cards, at most this often
FILE_ERR_DISK_FULL                      equ 8           ; f70 errors that may leave a file cut short
FILE_ERR_DEVICE                         equ 11

; MediaInfo kinds, from the msgtype
MEDIA_FILE                              equ 0
MEDIA_IMAGE                             equ 1
MEDIA_AUDIO                             equ 2
MEDIA_VIDEO                             equ 3

MESSAGE_FLAG_DELETED                    equ 1
MESSAGE_FLAG_EDITED                     equ 2
MESSAGE_FLAG_PENDING                    equ 4       ; local echo
MESSAGE_FLAG_EMOTE                      equ 8
MESSAGE_FLAG_FILE                       equ 16
MESSAGE_FLAG_FAILED                     equ 32      ; a local echo that was not sent
MESSAGE_FLAG_RICH                       equ 64      ; formatting our markdown can't send
MESSAGE_FLAG_SAVING                     equ 128     ; our edit is on its way
MESSAGE_FLAG_EDIT_FAILED                equ 256

; html_tags kinds
HTML_TAG_OTHER                          equ 0
HTML_TAG_PLAIN                          equ 1       ; b, code, del...: our markdown sends them
HTML_TAG_LINK                           equ 2
HTML_TAG_REPLY                          equ 3
MSG_ARRAY_INITIAL_CAPACITY              equ 16

; pagination limits
MAX_AUTO_PAG_PER_REDRAW                 equ 5
MAX_PAG_CHAIN                           equ 5
PAG_MIN_NEW_MESSAGES                    equ 5       ; fewer from a page: fetch the next one

MEMBER_STR_MAX                          equ 96
MEMBER_GROW                             equ 20      ; members added to a room's array at once

MD_HTML_BUF_SIZE                        equ 8192
SEND_INPUT_MAX                          equ 400

; message menu
MSG_HIT_MAX                             equ 64          ; drawn messages kept for right-click hit-testing
MENU_ACTION_COPY                        equ 1           ; what a menu line does
MENU_ACTION_DELETE                      equ 2
MENU_ACTION_EDIT                        equ 3
MENU_ACTION_REPLY                       equ 4
MENU_ACTION_DOWNLOAD                    equ 5
MENU_ACTION_CANCEL_TRANSFER             equ 6

; compose_mode
COMPOSE_NONE                            equ 0
COMPOSE_EDIT                            equ 1
COMPOSE_REPLY                           equ 2
LMENU_SIZE                              equ 16          ; dd selected/clicked, x, y, position
SHM_WRITE                               equ 0x01        ; sysfn 68.22 flags
SHM_OPEN_ALWAYS                         equ 0x04
CLIP_TYPE_TEXT                          equ 0           ; clipboard slot: dd size, type, encoding, data
CLIP_ENCODING_CP866                     equ 1
CLIP_HEADER_SIZE                        equ 12
MOUSE_LEFT_HELD                         equ 1 shl 0     ; sysfn 37.3 state bits
MOUSE_RIGHT_HELD                        equ 1 shl 1
MOUSE_LEFT_PRESSED                      equ 1 shl 8     ; sysfn 37.3 event bits
MOUSE_RIGHT_PRESSED                     equ 1 shl 9

; links
LINK_HIT_MAX                            equ 64          ; drawn link pieces kept for clicking
LINK_URL_MAX                            equ 255         ; longest program parameter (sysfn 70.7)
FILE_HIT_MAX                            equ 32          ; drawn download buttons kept for clicking
CURSOR_LOAD_FROM_MEM                    equ 1           ; sysfn 37.4: .cur file data in memory

; mention notifications
NOTIFY_TITLE_CHARS                      equ 40          ; @notify widens to its longest line
NOTIFY_LINE_CHARS                       equ 60          ; "sender: message"
NOTIFY_SENDER_CHARS                     equ 20

; reply context
REPLY_TEXT_CHARS_MAX                    equ 256
REPLY_LINE_MAX                          equ 2 + 256 + 2 + 4 * REPLY_TEXT_CHARS_MAX


; for debugging purposes
; macro b ID {
;     int3
;     mov eax, ID
; }


include "../../macros.inc"
include "../../KOSfuncs.inc"
include "../../proc32.inc"
include "../../develop/libraries/box_lib/box_lib.mac"
include "../../struct.inc"
include "../../develop/libraries/libs-dev/libimg/libimg.inc"
include "../../network.inc"

format meos 01
entry START
stack 16384

include "../../dll.inc"
include "../../debug-fdo.inc"
include "ui.inc"
include "model.inc"
include "rooms.inc"
include "thread.inc"
include "text.inc"
include "rich.inc"
include "gui.inc"
include "icons.inc"
include "files.inc"
include "actions.inc"
include "dialog.inc"
include "json.inc"
include "mapper.inc"
include "utils.inc"
include "network.inc"
include "transfer.inc"

START:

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
        stdcall  dll.Load, http_imports
        test     eax, eax
        jz       .json_init
        DEBUGF   1, " !Error: failed to load http.obj\n"
        jmp      exit

.json_init:
        DEBUGF   1, "ok\n"

        DEBUGF   1, " . Initializing JSON library..."
        cinvoke  json_init
        test     eax, eax
        jz       .init_ok
        DEBUGF   1, " !Error: failed to initialize JSON library > (%d)\n", eax
        jmp      exit

.init_ok:

        DEBUGF   1,  "ok\n"

; no mouse events while inactive
        mcall    SF_SET_EVENTS_MASK, EVM_REDRAW or EVM_KEY or EVM_BUTTON or EVM_MOUSE or EVM_MOUSE_FILTER

        call     theme_init
        call     window_fit_screen

; the hand cursor shown over links, WebView's; 0 if it fails, then links keep the arrow
        mcall    SF_MOUSE_GET, SSF_LOAD_CURSOR, cursor_hand_file, CURSOR_LOAD_FROM_MEM
        mov      [cursor_hand], eax

        call     icons_load
        call     file_dialog_init

        mov      eax, sync_context
        mov      ecx, JSON_ARENA_SIZE_SYNC
        call     json_arena_init
        test     eax, eax
        jnz      exit

        mov      eax, send_context
        mov      ecx, JSON_ARENA_SIZE_SEND
        call     json_arena_init
        test     eax, eax
        jnz      exit

        mov      eax, pag_context
        mov      ecx, JSON_ARENA_SIZE_PAG
        call     json_arena_init
        test     eax, eax
        jnz      exit

        mov      eax, transfer_context
        mov      ecx, JSON_ARENA_SIZE_TRANSFER
        call     json_arena_init
        test     eax, eax
        jnz      exit

; allocate response buffers per context
        mov      ebx, sync_context
        mov      ecx, RESPONSE_SIZE_SYNC
        call     alloc_response_buffer
        test     eax, eax
        jnz      exit

        mov      ebx, send_context
        mov      ecx, RESPONSE_SIZE_SEND
        call     alloc_response_buffer
        test     eax, eax
        jnz      exit

        mov      ebx, pag_context
        mov      ecx, RESPONSE_SIZE_PAG
        call     alloc_response_buffer
        test     eax, eax
        jnz      exit

        call     start_action_worker

; the login screen first (rooms come with the first sync)
        jmp      redraw

; the kernel's redraw: it may only be about losing the focus, see define_window
redraw_event:
        mov      dword [redraw_from_event], 1

redraw:
        mov      eax, [current_window]

        cmp      eax, WINDOW_LOGIN
        je       .handle_login

        cmp      eax, WINDOW_MAIN
        je       .handle_main

        jmp      exit

.handle_login:
        call     draw_login_window
        jmp      mainloop

.handle_main:
        call     draw_main_window
        jmp      mainloop

mainloop:
; the message menu reports its click when it closes
        cmp      dword [menu_pid], 0
        je       .no_menu
        call     message_menu_poll

.no_menu:
; a sync found new mentions
        xor      eax, eax
        xchg     eax, [notify_dirty]
        test     eax, eax
        jz       @f
        call     notify_mentions

  @@:
; a failed send to put back in the input box
        cmp      dword [send_restore_len], 0
        je       @f
        call     send_restore

  @@:
; the message being edited was deleted, or its room left
        cmp      dword [compose_mode], 0
        je       @f
        call     compose_target_gone
        test     eax, eax
        jz       @f
        call     compose_cancel
        jmp      redraw

  @@:
; the worker answered the login or the open dialog
        cmp      dword [action_result_ready], 0
        je       @f
        cmp      dword [current_window], WINDOW_LOGIN
        je       login_done
        jmp      dialog_job_done

  @@:

        cmp      dword [dialog_kind], DLG_NONE
        jne      .mainloop_dialog

        cmp      dword [current_window], WINDOW_MAIN
        jne      .check_sidebar_dirty

; the active room's permission changed, so redraw the input row too
        xor      eax, eax
        xchg     eax, [input_dirty]
        test     eax, eax
        jnz      redraw

        xor      eax, eax
        xchg     eax, [sync_dirty]
        test     eax, eax
        jz       .check_sidebar_dirty
        mov      dword [rc_clear_header], 1
        call     redraw_chat

.check_sidebar_dirty:
        cmp      dword [current_window], WINDOW_MAIN
        jne      @f
        call     transfer_poll

  @@:
        cmp      dword [current_window], WINDOW_MAIN
        jne      .wait_event

        xor      eax, eax
        xchg     eax, [sync_dirty_sidebar]
        test     eax, eax
        jz       .wait_event
        call     redraw_sidebar

.mainloop_dialog:
.wait_event:
; poll fast while the login or a dialog waits for the worker
        mov      ebx, SYNC_UI_TIMEOUT
        mov      eax, [dialog_busy]
        or       eax, [login_in_progress]
        jz       @f
        mov      ebx, BUSY_UI_TIMEOUT

  @@:
        mcall    SF_WAIT_EVENT_TIMEOUT

        cmp      eax, EV_REDRAW
        je       redraw_event
        cmp      eax, EV_KEY
        je       key_pressed
        cmp      eax, EV_BUTTON
        je       button
        cmp      eax, EV_MOUSE
        je       mouse

        jmp      mainloop

key_pressed:
        mcall    SF_GET_KEY                     ; clear key buffer

        cmp      dword [dialog_kind], DLG_NONE
        jne      dialog_handle_key

        cmp      dword [current_window], WINDOW_MAIN
        je       .main_key

; the worker reads the fields while logging in
        cmp      dword [login_in_progress], 0
        jne      mainloop

; Tab cycles focus between login input fields
        cmp      ah, KEY_TAB
        je       .login_tab

        cmp      ah, KEY_ENTER
        je       .login_enter                   ; Enter key submits

        push     dword user_input_box
        call     [edit_box_key]
        push     dword pass_input_box
        call     [edit_box_key]
        call     login_fields_redrawn

        jmp      mainloop

.login_tab:
        test     dword [user_input_box.flags], ed_focus
        jz       .login_focus_user

        and      dword [user_input_box.flags], not ed_focus
        or       dword [pass_input_box.flags], ed_focus
        jmp      .login_refocus

.login_focus_user:
        or       dword [user_input_box.flags], ed_focus
        and      dword [pass_input_box.flags], not ed_focus

.login_refocus:
        call     draw_login_window
        jmp      mainloop

.login_enter:
        call     login_clicked
        jmp      mainloop

.main_key:
; Esc leaves edit mode
        cmp      ah, KEY_ESC
        jne      @f
        cmp      dword [compose_mode], 0
        je       @f
        call     compose_cancel
        jmp      redraw

  @@:
; no input box where the user can't post
        push     eax
        call     active_room_can_send
        test     eax, eax
        pop      eax
        jz       mainloop

        push     dword send_input_box
        call     [edit_box_key]
        call     send_field_redrawn
        cmp      ah, KEY_ENTER
        je       send_clicked

        jmp      mainloop

mouse:
        cmp      dword [dialog_kind], DLG_NONE
        jne      dialog_mouse_dispatch

        cmp      dword [current_window], WINDOW_MAIN
        je       .main_mouse
        cmp      dword [login_in_progress], 0
        jne      mainloop

        push     dword user_input_box
        call     [edit_box_mouse]
        push     dword pass_input_box
        call     [edit_box_mouse]
        call     login_fields_redrawn
        jmp      mainloop

.main_mouse:
        call     active_room_can_send
        test     eax, eax
        jz       .no_input_box
        push     dword send_input_box
        call     [edit_box_mouse]
        call     send_field_redrawn

.no_input_box:
; right click on a message opens its menu
; the press event bit lasts only until the next mouse packet,
; so also catch the held state turning on
        mcall    SF_MOUSE_GET, SSF_BUTTON_EXT
        mov      edx, eax
        and      edx, MOUSE_RIGHT_HELD
        xchg     edx, [mouse_right_held]
        test     eax, MOUSE_RIGHT_PRESSED
        jnz      .right_click
        test     eax, MOUSE_RIGHT_HELD
        jz       .no_right_click
        test     edx, edx
        jnz      .no_right_click

.right_click:
        call     message_menu_open
        jmp      mainloop

.no_right_click:
; left click: load history, download a file or open a link (eax still holds 37.3)
        mov      edx, eax
        and      edx, MOUSE_LEFT_HELD
        xchg     edx, [mouse_left_held]
        test     eax, MOUSE_LEFT_PRESSED
        jnz      .left_click
        test     eax, MOUSE_LEFT_HELD
        jz       .no_left_click
        test     edx, edx
        jnz      .no_left_click

.left_click:
        call     load_older_click
        test     eax, eax
        jnz      mainloop
        call     file_button_click
        test     eax, eax
        jnz      mainloop
        call     link_open_at_mouse
        test     eax, eax
        jnz      mainloop

.no_left_click:
        call     update_hover
        call     update_link_cursor

; position & delta
        mcall    SF_MOUSE_GET, SSF_WINDOW_POSITION
        shr      eax, 16
        mov      [mouse_x], eax

        mcall    SF_MOUSE_GET, SSF_SCROLL_DATA
        test     ax, ax
        jz       .process_sb_clicks                             ; no wheel event

        movsx    eax, ax                                        ; signed delta

        cmp      dword [mouse_x], WIN_MARGIN + SIDEBAR_WIDTH
        jl       .wheel_sidebar

; wheel over chat
        mov      ecx, [chat_scrollbar.position]
        mov      [mouse_prev_scroll], ecx
        mov      ebx, [chat_scrollbar.ar_offset]
        mov      edx, [chat_scrollbar.max_area]
        mov      esi, [chat_scrollbar.cur_area]
        call     scroll_by_wheel
        test     edx, edx
        jz       mainloop

        mov      [chat_scrollbar.position], eax
        mov      [chat_scroll_offset], eax

; trigger pagination only on transition to 0
        test     eax, eax
        jnz      .wheel_chat_persist
        cmp      dword [mouse_prev_scroll], 0
        je       .wheel_chat_persist

        call     scroll_load_older

.wheel_chat_persist:
        push     eax
        call     acquire_state_lock
        pop      eax
        mov      ebx, [active_room_ptr]
        test     ebx, ebx
        jz       .wheel_chat_unlock
        mov      [ebx + Room.scroll_offset], eax

.wheel_chat_unlock:
        call     release_state_lock
        call     redraw_chat
        jmp      mainloop

; wheel over sidebar
.wheel_sidebar:
        mov      ecx, [sidebar_scrollbar.position]
        mov      ebx, [sidebar_scrollbar.ar_offset]
        mov      edx, [sidebar_scrollbar.max_area]
        mov      esi, [sidebar_scrollbar.cur_area]
        call     scroll_by_wheel
        test     edx, edx
        jz       mainloop

        mov      [sidebar_scrollbar.position], eax
        call     redraw_sidebar
        jmp      mainloop

.process_sb_clicks:

; click & drag handling:
; sidebar scrollbar
        mov      eax, [sidebar_scrollbar.max_area]
        cmp      eax, [sidebar_scrollbar.cur_area]
        jbe      @f

        mov      eax, [sidebar_scrollbar.position]
        mov      [mouse_prev_scroll_sidebar], eax

        push     dword sidebar_scrollbar
        call     [scrollbar_mouse]

        mov      eax, [sidebar_scrollbar.position]
        cmp      eax, [mouse_prev_scroll_sidebar]
        je       @f

        call     redraw_sidebar
        jmp      mainloop

  @@:
; chat scrollbar
        mov      eax, [chat_scrollbar.max_area]
        cmp      eax, [chat_scrollbar.cur_area]
        jbe      @f

        mov      eax, [chat_scrollbar.position]
        mov      [mouse_prev_scroll], eax

        push     dword chat_scrollbar
        call     [scrollbar_mouse]

        mov      eax, [chat_scrollbar.position]
        cmp      eax, [mouse_prev_scroll]
        je       @f

        mov      [chat_scroll_offset], eax

; trigger pagination only on transition to 0
        test     eax, eax
        jnz      .no_pag_trigger
        cmp      dword [mouse_prev_scroll], 0
        je       .no_pag_trigger

        call     scroll_load_older

.no_pag_trigger:
; save room scroll_offset
        push     eax
        call     acquire_state_lock
        pop      eax
        mov      ebx, [active_room_ptr]
        test     ebx, ebx
        jz       .mouse_unlock
        mov      [ebx + Room.scroll_offset], eax

.mouse_unlock:
        call     release_state_lock

.mouse_draw:
        call     redraw_chat

  @@:
        jmp      mainloop

button:
        mcall    SF_GET_BUTTON
        cmp      ah, BTN_CLOSE_ID
        je       close_clicked

        cmp      dword [dialog_kind], DLG_NONE
        jne      dialog_handle_button

        cmp      dword [current_window], WINDOW_MAIN
        je       .main_button

        cmp      ah, BTN_LOGIN_ID
        jne      mainloop
        call     login_clicked
        jmp      mainloop

.main_button:
        cmp      ah, BTN_JOIN_ID
        je       join_clicked

        cmp      ah, BTN_LEAVE_ID
        je       leave_clicked

        cmp      ah, BTN_SEND_ID
        je       send_clicked

        cmp      ah, BTN_FILE_ID
        je       file_send_clicked

; anything else outside the room buttons is stale
        cmp      ah, ROOM_BUTTON_ID_BASE
        jb       mainloop
        cmp      ah, ROOM_BUTTON_ID_BASE + ROOM_ARRAY_CAPACITY - 1
        ja       mainloop
        jmp      room_clicked

dialog_mouse_dispatch:
        call     dialog_handle_mouse
        jmp      mainloop

room_clicked:
        movzx    eax, ah                        ; the room's button number
        sub      eax, ROOM_BUTTON_ID_BASE
        push     eax
        call     acquire_state_lock
        pop      eax
        call     find_room_by_button
        test     ebx, ebx
        jz       .not_found

; another room ends editing
        cmp      eax, [active_room]
        je       @f
        call     compose_cancel

  @@:
        mov      [active_room], eax             ; update the active room
        mov      [active_room_ptr], ebx

        mov      dword [auto_pag_count], 0
        mov      dword [pag_chain_count], 0

        call     mark_room_read

        mov      eax, [ebx + Room.scroll_offset]
        cmp      eax, ROOM_SCROLL_BOTTOM
        jne      @f
        mov      eax, CHAT_SCROLL_BOTTOM

  @@:
        mov      [chat_scroll_offset], eax
        call     release_state_lock

        jmp      redraw

.not_found:
        call     release_state_lock
        jmp      mainloop

exit:
        DEBUGF   1, " . stopping the workers\n"
        mov      dword [sync_stop], 1
        mov      dword [action_stop], 1
        mov      dword [exit_notice_shown], 0
        mcall    SF_SYSTEM_GET, SSF_TIME_COUNT
        mov      [exit_start], eax

; workers abort their own requests on sync_stop
; the action worker sends what is queued, then logs out
.wait_worker:
        mov      eax, [sync_worker_alive]
        or       eax, [pag_worker_alive]
        or       eax, [transfer_worker_alive]
        or       eax, [action_worker_alive]
        jz       .worker_stopped

; the window stays alive meanwhile: repainted, and a second close quits now
        mcall    SF_WAIT_EVENT_TIMEOUT, 1
        cmp      eax, EV_REDRAW
        je       .draw
        cmp      eax, EV_KEY
        jne      @f
        mcall    SF_GET_KEY
        jmp      .elapsed

  @@:
        cmp      eax, EV_BUTTON
        jne      .elapsed
        mcall    SF_GET_BUTTON
        cmp      ah, BTN_CLOSE_ID
        jne      .elapsed
        DEBUGF   1, " . closed again, not waiting\n"
        jmp      .end_workers

.elapsed:
        mcall    SF_SYSTEM_GET, SSF_TIME_COUNT
        sub      eax, [exit_start]
        cmp      eax, EXIT_WAIT_MAX
        jae      .too_long
        cmp      dword [exit_notice_shown], 0
        jne      .wait_worker
        cmp      eax, EXIT_NOTICE_AFTER
        jb       .wait_worker

.draw:
        call     draw_exit_window
        mov      dword [exit_notice_shown], 1
        jmp      .wait_worker

.too_long:
        DEBUGF   1, " ! workers didn't exit, ending them\n"

.end_workers:
        call     terminate_workers

.worker_stopped:
        mcall    SF_TERMINATE_PROCESS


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
library jsonlib, '/kolibrios/lib/json.obj'
import  jsonlib, json_init,                     'json_init',               \
                 json_parse,                    'json_parse',              \
                 json_parse_ex,                 'json_parse_ex',           \
                 json_value_free,               'json_value_free',         \
                 json_value_free_ex,            'json_value_free_ex'

align 4
http_imports:
library httplib, 'http.obj'
import  httplib, HTTP_get,                      'get',                     \
                  HTTP_post,                    'post',                    \
                  HTTP_put,                     'put',                     \
                  HTTP_send,                    'send',                    \
                  HTTP_receive,                 'receive',                 \
                  HTTP_free,                    'free',                    \
                  HTTP_disconnect,              'disconnect',              \
                  HTTP_find_header_field,       'find_header_field'

align 4
proc_imports:
library proclib, 'proc_lib.obj'
import  proclib, OpenDialog_Init,               'OpenDialog_init',         \
                 OpenDialog_Start,              'OpenDialog_start'

align 4
img_imports:
library imglib, 'libimg.obj'
import  imglib, img_decode,                     'img_decode',              \
                img_to_rgb2,                    'img_to_rgb2',             \
                img_destroy,                    'img_destroy'


;------------------------------
; Data Section
;------------------------------

include_debug_strings

; --- UI components & states ---
align 4
send_input_box                  edit_box 0, 0, 0, 0, 0, 0, 0, 0, SEND_INPUT_MAX, input_text, mouse_dd, 0, 0, 0
user_input_box                  edit_box LOGIN_BOX_W, 0, 0, 0, 0, 0, 0, 0, 255, user_input_text, user_mouse_dd, ed_focus, 0, 0
pass_input_box                  edit_box LOGIN_BOX_W, 0, 0, 0, 0, 0, 0, 0, 255, pass_input_text, pass_mouse_dd, ed_pass, 0, 0
dialog_join_box                 edit_box 0, 0, 0, 0, 0, 0, 0, 0, DIALOG_JOIN_BOX_MAXLEN, dialog_join_input, dialog_join_mouse_dd, 0, 0, 0
; the sizes are 1 less: box_lib draws a pixel more
chat_scrollbar                  scrollbar SCROLLBAR_WIDTH - 1, 0, 0, TOP_Y, SCROLLBAR_WIDTH - 1, 0, 0, 0, 0, 0, 0, 1
sidebar_scrollbar               scrollbar SIDEBAR_SCROLLBAR_W - 1, 0, 0, TOP_Y, SIDEBAR_SCROLLBAR_W - 1, 0, 0, 0, 0, 0, 0, SIDEBAR_SCROLLBAR_AR_OFFSET

sys_colors                      system_colors
sender_palette                  dd 0x001565C0, 0x00C62828, 0x002E7D32, 0x006A1B9A
                                dd 0x00E65100, 0x0000695C, 0x00AD1457, 0x004527A0

mouse_dd                        dd 0
mouse_prev_scroll               dd 0
mouse_prev_scroll_sidebar       dd 0
mouse_x                         dd 0
mouse_right_held                dd 0
mouse_left_held                 dd 0
user_mouse_dd                   dd 0
pass_mouse_dd                   dd 0
sidebar_list_bottom             dd 0
chat_scroll_offset              dd 0
chat_right                      dd 0                            ; the chat pane's end: its scrollbar's left line
chat_text_right                 dd 0                            ; the text's cells end MAIN_PAD before it
right_btn_x                     dd 0                            ; the Leave and Send buttons, MAIN_PAD from the frame
send_btn_y                      dd 0
separator_send_y                dd 0
file_btn_x                      dd 0
room_row_w                      dd 0                            ; the sidebar's rows, less its scrollbar if shown
chat_wrap_chars                 dd 0
chat_header_wrap_chars          dd 0
chat_visible_h                  dd 0
chat_total_h                    dd 0
chat_slice_h                    dd 0
wrap_line_len                   dd 0
wrap_line_next                  dd 0
wrap_line_used                  dd 0
dwt_ptr                         dd 0
dwt_len                         dd 0
dwt_x                           dd 0
dwt_last_line_len               dd 0
dwt_body_base                   dd 0
dwt_line_start_off              dd 0
dwt_line_end_off                dd 0
dwt_x_chars                     dd 0
dwt_run_start                   dd 0
dwt_run_end                     dd 0
dwt_run_style                   dd 0
dwt_run_color                   dd 0                            ; a mention run's text colour
dwt_record_links                dd 0        ; 1: remember drawn links in link_hits
dwt_clip_bottom                 dd 0

msg_loop_cur                    dd 0
msg_loop_y                      dd 0
msg_loop_remaining              dd 0
msg_loop_h                      dd 0
map_room_obj                    dd 0
map_mxid_ptr                    dd 0
map_mxid_len                    dd 0
map_name_ptr                    dd 0
map_name_len                    dd 0
map_rooms_all                   dd 0

msg_origin_ts                   dd 0

ds_sender_ptr                   dd 0
ds_sender_len                   dd 0
ds_drawn_len                    dd 0

aev_room                        dd 0
aev_event                       dd 0
aev_scratch                     dd 0
aev_mode                        dd 0
aev_content                     dd 0                    ; content or m.new_content of a new message

mention_body                    dd 0                    ; map_mentions
mention_body_len                dd 0
mention_from                    dd 0                    ; where to look for the next one
mention_mxid                    dd 0
mention_mxid_len                dd 0

disc_domain_ptr                 dd ?
disc_domain_len                 dd ?

; --- Dialog states ---
dialog_kind                     dd 0
dialog_lines:                                                   ; text lines under the title, by DLG_*
                                db 0                            ; DLG_NONE
                                db 3                            ; DLG_LEAVE
                                db 0                            ; DLG_JOIN: its own height
                                db 2                            ; DLG_DELETE
                                db 2                            ; DLG_REPLACE
                                db 2                            ; DLG_SEND_FILE
                                db 1                            ; DLG_SEND_ERROR, one more with the file's name
                                db 1                            ; DLG_QUIT
dialog_left                     dd 0
dialog_top                      dd 0
dialog_w                        dd 0
dialog_h                        dd 0

join_error_ptr                  dd 0
join_error_len                  dd 0
dialog_join_mouse_dd            dd 0

; --- Rich text state ---
style_run_count                 dd 0
style_runs                      rb sizeof.style_run * MAX_STYLE_RUNS
md_current_style                dd 0
md_run_color                    dd 0                            ; the next mention run's text colour
md_run_start                    dd 0
md_mentions                     dd 0                    ; the message's MentionList, or 0
md_mention_next                 dd 0                    ; the next MentionSpan
md_mention_left                 dd 0
md_out_style                    dd 0
md_html_len                     dd 0
md_url_start                    dd 0
md_body_base                    dd 0
md_url_end                      dd 0


dte_bold                        dd 0
text_button_left                dd 0                            ; draw_text_button: the button
text_button_top                 dd 0
text_button_text_color          dd 0                            ; and its label

; theme colours, set by theme_init
color_bg                        dd ?                            ; window, chat, inputs, active room
color_bg_sidebar                dd ?
color_bg_status                 dd ?
color_bg_loading                dd ?
color_bg_sync_error             dd ?
color_bg_warning                dd ?
color_bg_hover                  dd ?
color_line                      dd ?
color_btn                       dd ?
color_btn_text                  dd ?
color_bg_card                   dd ?                            ; file cards
color_bg_file_btn               dd ?                            ; download button under the mouse
color_field                     dd ?                            ; login fields: inside
color_field_dark                dd ?                            ; their left and top edge
color_field_light               dd ?                            ; their right and bottom edge
color_field_hint                dd ?                            ; their placeholder text
color_txt                       dd ?                            ; with the font bits
color_txt_secondary             dd ?
color_txt_edited                dd ?
color_txt_warning               dd ?
theme_dark                      dd ?                            ; 1 if the background is dark
sender_colors                   rd NUM_SENDER_COLORS

msg_hit_count                   dd 0
link_hit_count                  dd 0
file_hit_count                  dd 0
file_btn_hover                  dd 0                            ; body_ptr of the message whose button is lit
link_run                        dd SSF_START_APP, 0, link_url, 0, 0
                                db '/sys/network/webview', 0
cursor_hand                     dd 0
cursor_shown                    dd 0                            ; cursor_hand while over a link, else 0 (the arrow)
cursor_hand_file                file 'pointer.cur'              ; hand cursor

; the system Save dialog (proc_lib's OpenDialog)
align 4
file_dialog:
.type                           dd 1                            ; 0 Open, 1 Save
.procinfo                       dd file_dialog_procinfo
.com_area_name                  dd file_dialog_area_name
.com_area                       dd 0
.opendir_path                   dd file_dialog_dir              ; the folder it shows: the last one used
.dir_default_path               dd str_save_default_dir
.start_path                     dd str_opendial_path
.draw_window                    dd file_dialog_redraw
.status                         dd 0                            ; 1: a path was chosen
.openfile_path                  dd dialog_path
.filename_area                  dd save_name
.filter_area                    dd file_dialog_filter
.x_size                         dw 420
.x_start                        dw 0
.y_size                         dw 320
.y_start                        dw 0
file_dialog_filter              dd 0                            ; no filter
                                db 0
file_dialog_area_name           db 'FFFFFFFF_open_dialog', 0    ; the PID goes in
file_dialog_ready               dd 0                            ; 1: proc_lib loaded
file_info_req                   dd SSF_GET_INFO, 0, 0, 0, file_info_buf
                                db 0
.path                           dd 0
transfer_lock                   dd 0
transfer_seq                    dd 0
transfer_worker_tid             dd 0
transfer_worker_alive           dd 0
transfer_dirty                  dd 0                            ; 1: a transfer changed state, repaint the cards
transfer_painted                dd 0                            ; when the cards last showed progress (ticks)
transfer_error_texts            dd str_transfer_failed, str_transfer_not_found, str_transfer_write_failed, str_transfer_cancelled
transfer_file_req               dd 0, 0, 0, 0, 0                ; sysfn 70.0 / 70.2 / 70.3 / 70.8
                                db 0
.path                           dd 0
align 4
notify_dirty                    dd 0                            ; 1: some room has notify_pending set
notify_run                      dd SSF_START_APP, 0, notify_param, 0, 0
                                db '/sys/@notify', 0
msg_box_top                     dd 0                            ; box of the message being drawn
msg_box_bottom                  dd 0
msg_draw_partial                dd 0                            ; 1: repaint only the old and new hovered message
hover_body_ptr                  dd 0                            ; message drawn highlighted, 0 if none
hover_prev                      dd 0
hover_mouse_y                   dd -1
drawn_room                      dd 0                            ; what the last full draw showed, checked before a partial repaint
drawn_count                     dd 0
drawn_offset                    dd 0

menu_pid                        dd 0                            ; message menu process, 0 when closed
menu_shm                        dd 0                            ; LMENU shared area
menu_body_ptr                   dd 0                            ; message the menu was opened on
menu_run                        dd SSF_START_APP, 0
menu_run_items                  dd str_menu_items               ; its lines, picked when it opens
                                dd 0, 0
                                db '/sys/develop/menu', 0
menu_actions                    dd menu_actions_other
menu_action_count               dd 1
str_menu_items                  db 'Copy', 0
menu_actions_other              dd MENU_ACTION_COPY
str_menu_items_reply            db 'Reply', 13, 10, 'Copy', 0                                   ; sent messages
menu_actions_reply              dd MENU_ACTION_REPLY, MENU_ACTION_COPY
str_menu_items_own              db 'Reply', 13, 10, 'Copy', 13, 10, 'Delete', 0                 ; our own
menu_actions_own                dd MENU_ACTION_REPLY, MENU_ACTION_COPY, MENU_ACTION_DELETE
str_menu_items_edit             db 'Reply', 13, 10, 'Copy', 13, 10, 'Edit', 13, 10, 'Delete', 0 ; and editable
menu_actions_edit               dd MENU_ACTION_REPLY, MENU_ACTION_COPY, MENU_ACTION_EDIT, MENU_ACTION_DELETE
str_menu_items_file             db 'Reply', 13, 10, 'Copy', 13, 10, 'Download', 0               ; files
menu_actions_file               dd MENU_ACTION_REPLY, MENU_ACTION_COPY, MENU_ACTION_DOWNLOAD
str_menu_items_own_file         db 'Reply', 13, 10, 'Copy', 13, 10, 'Download', 13, 10, 'Delete', 0 ; our own files
menu_actions_own_file           dd MENU_ACTION_REPLY, MENU_ACTION_COPY, MENU_ACTION_DOWNLOAD, MENU_ACTION_DELETE
str_menu_items_file_busy        db 'Reply', 13, 10, 'Copy', 13, 10, 'Cancel download', 0        ; downloading
menu_actions_file_busy          dd MENU_ACTION_REPLY, MENU_ACTION_COPY, MENU_ACTION_CANCEL_TRANSFER
str_menu_items_own_file_busy    db 'Reply', 13, 10, 'Copy', 13, 10, 'Cancel download', 13, 10, 'Delete', 0
menu_actions_own_file_busy      dd MENU_ACTION_REPLY, MENU_ACTION_COPY, MENU_ACTION_CANCEL_TRANSFER, MENU_ACTION_DELETE
str_menu_items_upload_busy      db 'Copy', 13, 10, 'Cancel upload', 0                            ; our file, uploading
menu_actions_upload_busy        dd MENU_ACTION_COPY, MENU_ACTION_CANCEL_TRANSFER
dialog_failed                   dd 0
redact_txn_counter              dd 0
str_lmenu                       db 'LMENU', 0

status_len                      dd 0
status_bg                       dd 0
status_fg                       dd 0
load_older_shown                dd 0
status_icon                     dd 0                ; an icons18 index, 0 for none

mm_last_line_len                dd 0

bundled_edit_ts                 dq 0
bundled_replace_obj             dd 0
bundled_new_content             dd 0

; --- Strings ---
szZ str_title,                  'Matrix Client', ' - ', 'v', version
szZ str_send,                   'Send'
szZ str_save,                   'Save'
szZ str_compose_editing,        'Editing message'
szZ str_compose_replying,       'Replying to '
szZ str_compose_hint,           'Esc to cancel'
szZ str_reply_not_loaded,       'In reply to an earlier message'
szZ str_exit_logout,            'Logging out... Close again to quit now.'
szZ str_exit_closing,           'Closing... Close again to quit now.'
szZ str_login,                  'Login'
szZ str_login_heading,          'Matrix Login'
szZ str_username_label,         'Username'
szZ str_password_label,         'Password'
szZ str_sync,                   'Sync'
szZ str_leave,                  'Leave'
szZ hex_chars,                  '0123456789ABCDEF'
szZ str_send_placeholder,       'Type a message...'
szZ str_post_denied,            'You do not have permission to post to this room'
szZ str_message_deleted,        '[message deleted]'
szZ str_message_edited,         ' (edited)'
szZ str_message_not_saved,      ' (edit not saved)'
szZ str_prefix_emote,           '* '
szZ str_ellipsis,               '...'
szZ str_notify_mention,         'You were mentioned'
szZ str_notify_flags,           '" -tM'
szZ str_plus,                   '+'
szZ str_question_mark,          '?'
szZ str_empty,                  ''

; Unicode code points of cp866 bytes 0x80..0xFF
cp866_unicode:
        dw 0x0410, 0x0411, 0x0412, 0x0413, 0x0414, 0x0415, 0x0416, 0x0417   ; 80
        dw 0x0418, 0x0419, 0x041A, 0x041B, 0x041C, 0x041D, 0x041E, 0x041F   ; 88
        dw 0x0420, 0x0421, 0x0422, 0x0423, 0x0424, 0x0425, 0x0426, 0x0427   ; 90
        dw 0x0428, 0x0429, 0x042A, 0x042B, 0x042C, 0x042D, 0x042E, 0x042F   ; 98
        dw 0x0430, 0x0431, 0x0432, 0x0433, 0x0434, 0x0435, 0x0436, 0x0437   ; A0
        dw 0x0438, 0x0439, 0x043A, 0x043B, 0x043C, 0x043D, 0x043E, 0x043F   ; A8
        dw 0x2591, 0x2592, 0x2593, 0x2502, 0x2524, 0x2561, 0x2562, 0x2556   ; B0
        dw 0x2555, 0x2563, 0x2551, 0x2557, 0x255D, 0x255C, 0x255B, 0x2510   ; B8
        dw 0x2514, 0x2534, 0x252C, 0x251C, 0x2500, 0x253C, 0x255E, 0x255F   ; C0
        dw 0x255A, 0x2554, 0x2569, 0x2566, 0x2560, 0x2550, 0x256C, 0x2567   ; C8
        dw 0x2568, 0x2564, 0x2565, 0x2559, 0x2558, 0x2552, 0x2553, 0x256B   ; D0
        dw 0x256A, 0x2518, 0x250C, 0x2588, 0x2584, 0x258C, 0x2590, 0x2580   ; D8
        dw 0x0440, 0x0441, 0x0442, 0x0443, 0x0444, 0x0445, 0x0446, 0x0447   ; E0
        dw 0x0448, 0x0449, 0x044A, 0x044B, 0x044C, 0x044D, 0x044E, 0x044F   ; E8
        dw 0x0401, 0x0451, 0x0404, 0x0454, 0x0407, 0x0457, 0x040E, 0x045E   ; F0
        dw 0x00B0, 0x2219, 0x00B7, 0x221A, 0x2116, 0x00A4, 0x25A0, 0x00A0   ; F8

szZ str_rooms_label,            'Rooms'
szZ str_room_limit_1,           'Room limit reached:'
szZ str_room_limit_2,           'some are not shown'
szZ str_dg_leave_title,         'Leave room'
szZ str_dg_leave_body1,         'Are you sure you want to leave'
szZ str_dg_cancel,              'Cancel'
szZ str_dg_leave_confirm,       'Leave'
szZ str_dg_join_title,          'Join room'
szZ str_dg_join_prompt,         'Enter a room ID or alias'
szZ str_dg_join_confirm,        'Join'
szZ str_dg_join_empty_err,      'Please enter a room ID or alias'
szZ str_dg_delete_title,        'Delete message?'
szZ str_dg_delete_file_title,   'Delete file?'
szZ str_dg_delete_confirm,      'Delete'
szZ str_dg_delete_failed,       "Couldn't delete the message. Try again?"
szZ str_dg_replace_title,       'Replace file?'
szZ str_dg_replace_confirm,     'Replace'
szZ str_dg_replace_exists,      'already exists in '
szZ str_dg_send_file_title,     'Send file?'
szZ str_dg_send_file_confirm,   'Send'
szZ str_dg_send_file_to,        ' to '
szZ str_dg_send_error_title,    "Can't send file"
szZ str_dg_ok,                  'OK'
szZ str_send_err_folder,        "Folders can't be sent"
szZ str_send_err_big,           "Over the server's limit of "
szZ str_send_err_name,          'The name is too long to send'
szZ str_send_err_read,          "The file can't be read"
szZ str_send_err_dialog,        "The Open dialog couldn't be started"
szZ str_send_err_busy,          'Too many files waiting. Try again soon.'
szZ str_dg_quit_title,          'Stop transfers?'
szZ str_dg_quit_body1,          'Closing now stops '
szZ str_dg_quit_body2,          ' file transfer'
szZ str_dg_quit_confirm,        'Close'
szZ str_dg_deleting,            'Deleting...'
szZ str_dg_joining,             'Joining...'
szZ str_dg_leaving,             'Leaving...'
szZ str_dg_leave_failed,        "Couldn't leave the room. Try again?"
szZ str_redact_path_p2,         '/redact/'
szZ str_not_sent,               'not sent'
szZ str_dg_join_net_err,        'Could not reach the server'
szZ str_dg_join_parse_err,      'Unexpected server response'
szZ str_dg_join_not_found,      'Room not found'
szZ str_dg_join_forbidden,      'Cannot join this room'
szZ str_dg_join_gen_err,        'Could not join room'

szZ str_https_prefix,           'https://'

; --- HTML tags & entities ---
szZ str_tag_b_open,             '<b>'
szZ str_tag_b_close,            '</b>'
szZ str_tag_code_open,          '<code>'
szZ str_tag_code_close,         '</code>'
szZ str_tag_del_open,           '<del>'
szZ str_tag_del_close,          '</del>'
szZ str_tag_a_open,             '<a href="'
szZ str_tag_a_close,            '">'
szZ str_tag_a_end,              '</a>'
szZ str_href,                   'href="'
szZ str_mx_reply_end,           '</mx-reply>'
szZ str_mention_href,           'href="https://matrix.to/#/@'
html_tags                       db HTML_TAG_PLAIN, 1, 'b'
                                db HTML_TAG_PLAIN, 6, 'strong'
                                db HTML_TAG_PLAIN, 4, 'code'
                                db HTML_TAG_PLAIN, 3, 'del'
                                db HTML_TAG_PLAIN, 1, 's'
                                db HTML_TAG_PLAIN, 6, 'strike'
                                db HTML_TAG_PLAIN, 1, 'p'
                                db HTML_TAG_PLAIN, 2, 'br'
                                db HTML_TAG_LINK, 1, 'a'
                                db HTML_TAG_REPLY, 8, 'mx-reply'
                                db 0
szZ str_entity_amp,             '&amp;'
szZ str_entity_lt,              '&lt;'
szZ str_entity_gt,              '&gt;'
szZ str_entity_quot,            '&quot;'

; --- App states ---
current_window                  dd 0
active_room                     dd 0
active_room_ptr                 dd 0
room_count                      dd 0
last_room_button                dd -1                   ; number given to the newest room
initial_sync_done               dd 0
state_lock                      dd 0
sync_dirty                      dd 0
sync_dirty_sidebar              dd 0
input_dirty                     dd 0                    ; 1: full redraw
badge_reserve                   dd 0                    ; sidebar: pixels taken by the unread badge
room_row_text                   dd 0                    ; sidebar: the room name's colour
sync_stop                       dd 0
sync_worker_alive               dd 0
sync_worker_tid                 dd 0
sync_error                      dd SYNC_ERR_NONE
sync_fail_count                 dd 0
sync_unreadable                 dd 0                    ; responses in a row that could not be read
sync_retry_delay                dd SYNC_RETRY_MIN
room_limit_hit                  dd 0
encrypted_room_ids              dd 0                    ; allocated, grows
encrypted_room_count            dd 0
encrypted_room_slots            dd 0
encrypted_room_lost             dd 0                    ; 1: one could not be stored
exit_start                      dd 0                    ; when exit began, in 1/100 s
exit_notice_shown               dd 0

timezone_offset_min             dd TIMEZONE_OFFSET_MIN
tz_detected                     dd 0
tz_last_tried_sec               dd 0

pag_worker_alive                dd 0
pag_worker_tid                  dd 0

pag_queue_id                    rb ROOM_ID_MAX_LEN * PAG_QUEUE_CAP
pag_queue_head                  dd 0
pag_queue_tail                  dd 0
pag_queue_lock                  dd 0
pag_current_room_id             rb ROOM_ID_MAX_LEN

action_stop                     dd 0
action_worker_alive             dd 0
action_worker_tid               dd 0
action_queue_head               dd 0
action_queue_tail               dd 0
action_queue_lock               dd 0
action_result                   dd 0
action_result_ready             dd 0        ; 1: action_result is new
dialog_busy                     dd 0
pag_current_prev_batch          rb 512
pag_last_at_top                 dd 0
pag_work_room_ptr               dd 0
pag_work_chunk_array            dd 0
pag_work_chunk_count            dd 0
pag_work_chunk_idx              dd 0
pag_work_msg_count_before       dd 0
pag_chain_count                 dd 0
auto_pag_count                  dd 0
pag_old_scroll                  dd 0
sync_pre_msg_count              dd 0

pag_edit_pass                   dd 0
rc_clear_header                 dd 0

join_mouse_dd                   dd 0
join_input_status_ptr           dd 0
join_input_status_len           dd 0

; --- JSON keys ---
align 4
szZ key_id,                     'id'
szZ key_name,                   'name'
szZ key_msgs,                   'messages'
szZ key_sender,                 'sender'
szZ key_body,                   'body'
szZ key_formatted_body,         'formatted_body'
szZ key_rooms,                  'rooms'
szZ key_join,                   'join'
szZ key_leave,                  'leave'
szZ key_type,                   'type'
szZ key_content,                'content'
szZ key_redacts,                'redacts'
szZ key_relates_to,             'm.relates_to'
szZ key_rel_type,               'rel_type'
szZ key_new_content,            'm.new_content'
szZ key_in_reply_to,            'm.in_reply_to'
szZ key_state,                  'state'
szZ key_timeline,               'timeline'
szZ key_events,                 'events'
szZ key_origin_server_ts,       'origin_server_ts'
szZ str_m_room_name,            'm.room.name'
szZ str_m_room_topic,           'm.room.topic'
szZ str_m_room_message,         'm.room.message'
szZ str_m_room_redaction,       'm.room.redaction'
szZ str_m_replace,              'm.replace'
szZ key_state_key,              'state_key'
szZ key_displayname,            'displayname'
szZ key_membership,             'membership'
szZ key_prev_content,           'prev_content'
szZ str_m_room_member,          'm.room.member'
szZ str_m_room_encryption,      'm.room.encryption'
szZ str_m_room_power_levels,    'm.room.power_levels'
szZ str_m_room_create,          'm.room.create'
szZ key_unsigned,               'unsigned'
szZ key_m_relations,            'm.relations'
szZ key_users,                  'users'
szZ key_users_default,          'users_default'
szZ key_events_default,         'events_default'
szZ key_room_version,           'room_version'
szZ key_additional_creators,    'additional_creators'
szZ key_unread_notifications,   'unread_notifications'
szZ key_notification_count,     'notification_count'
szZ key_highlight_count,        'highlight_count'
szZ key_transaction_id,         'transaction_id'
szZ key_msgtype,                'msgtype'
szZ key_url,                    'url'
szZ key_content_uri,            'content_uri'
szZ key_filename,               'filename'
szZ key_info,                   'info'
szZ key_size,                   'size'
szZ key_upload_size,            'm.upload.size'
szZ str_m_emote,                'm.emote'
szZ str_m_image,                'm.image'
szZ str_m_video,                'm.video'
szZ str_m_audio,                'm.audio'
szZ str_m_file,                 'm.file'

; --- Auth states ---
szZ str_auth_prefix,            'Authorization: Bearer '
szZ content_type_json,          'application/json'
szZ str_default_homeserver,     'https://matrix.org'
szZ str_login_bad_mxid,         'Username must be in the form @user:server'
szZ str_user_placeholder,       '@username:server.com'
szZ str_logging_in,             'Logging in...'
szZ str_login_missing,          'Please enter a username and password.'
szZ str_login_failed,           'Login failed - check your username and password.'
szZ str_login_net_error,        'Could not reach the homeserver. Please try again.'
szZ str_login_bad_reply,        'Login failed - invalid response from the homeserver.'

szZ str_loading_hist,           'Loading older messages...'
szZ str_load_older,             'Click to load older messages'
szZ str_load_older_long,        'Loading paused: few messages found. Click to load more'
szZ str_room_start,             'Start of room'
szZ str_sync_err_network,       'Cannot reach the server. Retrying...'
szZ str_sync_err_too_large,     'Sync data is too large for this client. Retrying...'
szZ str_sync_err_bad_json,      'Server sent an invalid response. Retrying...'
szZ str_sync_err_logged_out,    'Session ended. Restart the app to log in again.'

; --- JSON stuff ---
; login payload
; p1 + username + p2 + password + p3 should do for now
szZ json_login_p1,              '{"type":"m.login.password","identifier":{"type":"m.id.user","user":"'
szZ json_login_p2,              '"},"password":"'
szZ json_login_p3,              '"}'

; json keys
szZ key_m_homeserver,           'm.homeserver'
szZ key_base_url,               'base_url'
szZ key_next_batch,             'next_batch'
szZ key_access_token,           'access_token'
szZ key_user_id,                'user_id'
szZ key_filter_id,              'filter_id'
szZ key_error,                  'error'
szZ key_event_id,               'event_id'
szZ key_prev_batch,             'prev_batch'
szZ key_limited,                'limited'
szZ key_chunk,                  'chunk'
szZ key_end,                    'end'
szZ key_topic,                  'topic'
szZ key_errcode,                'errcode'
szZ str_M_NOT_FOUND,            'M_NOT_FOUND'
szZ str_M_FORBIDDEN,            'M_FORBIDDEN'

; --- mxc:// characters allowed besides letters and digits ---
mxc_server_chars                db '.-:[]', 0
mxc_id_chars                    db '_-', 0

; --- file card ---
szZ str_media_file,             'File'
szZ str_media_image,            'Image'
szZ str_media_audio,            'Audio'
szZ str_media_video,            'Video'
szZ str_media_unavailable,      'Unavailable'
szZ str_transfer_waiting,       'Waiting...'
szZ str_transfer_saved,         'Saved'
szZ str_transfer_of,            ' of '
szZ str_transfer_failed,        'Download failed'
szZ str_transfer_not_found,     'Not on the server'
szZ str_transfer_write_failed,  "Couldn't save the file"
szZ str_transfer_cancelled,     'Cancelled'
szZ str_upload_sending,         'Sending...'
szZ str_upload_failed,          'Upload failed'
media_labels                    dd str_media_file, str_media_image, str_media_audio, str_media_video
media_msgtypes                  dd str_m_image, MEDIA_IMAGE, str_m_audio, MEDIA_AUDIO, str_m_video, MEDIA_VIDEO, 0
szZ str_size_b,                 ' B'
szZ str_size_kb,                ' KB'
szZ str_size_mb,                ' MB'
szZ str_size_gb,                ' GB'
szZ str_icons_path,             '/sys/icons18.png'
szZ str_opendial_path,          '/sys/File Managers/opendial'
szZ str_media_download_path,    '/_matrix/client/v1/media/download/'
szZ str_media_upload_path,      '/_matrix/media/v3/upload?filename='
szZ str_media_config_path,      '/_matrix/client/v1/media/config'
szZ str_media_config_path_v3,   '/_matrix/media/v3/config'                      ; servers before v1.11
szZ content_type_octet,         'application/octet-stream'
szZ str_save_default_dir,       '/tmp0/1/'
szZ bad_name_chars,             '/\:*?"<>|'
szZ str_icon_ini_path,          '/sys/File managers/icon2ext.ini'
szZ str_icons18_section,        '[icons18]'
szZ str_ext_png,                'png'
szZ str_ext_mp3,                'mp3'
szZ str_ext_mp4,                'mp4'
media_kind_exts                 dd 0, str_ext_png, str_ext_mp3, str_ext_mp4     ; an icon by MEDIA_* kind
icon_sheet                      dd 0                                            ; RGB, icon_count icons; 0 if not loaded
icon_count                      dd 0
icon_ini_section                dd 0                                            ; [icons18] lines; 0 if not loaded
icon_ini_end                    dd 0

; --- HTTP date ---
szZ str_date_header,            'date'
http_months                     dd 'Jan', 'Feb', 'Mar', 'Apr', 'May', 'Jun', \
                                   'Jul', 'Aug', 'Sep', 'Oct', 'Nov', 'Dec'

; --- API endpoints ---
szZ str_wellknown_path,         '/.well-known/matrix/client'
szZ str_login_path,             '/_matrix/client/v3/login'
szZ str_logout_path,            '/_matrix/client/v3/logout'
szZ str_filter_path_p1,         '/_matrix/client/v3/user/'
szZ str_filter_path_p2,         '/filter'
szZ str_sync_path_p1,           '/_matrix/client/v3/sync?filter='
szZ str_sync_path_p2,           '&timeout=3000'
szZ str_sync_path_p3,           '&since='
szZ str_send_path_p1,           '/_matrix/client/v3/rooms/'
szZ str_send_path_p2,           '/send/m.room.message/'
szZ str_messages_path_p2,       '/messages?from='
szZ str_messages_path_p3,       '&dir=b&limit=30&filter=%7B%22types%22%3A%5B%22m.room.message%22%2C%22m.room.redaction%22%5D%2C%22lazy_load_members%22%3Atrue%7D'
szZ str_join_path,              '/_matrix/client/v3/join/'
szZ str_leave_path_p2,          '/leave'
szZ str_forget_path_p2,         '/forget'
szZ str_receipt_path_p2,        '/receipt/m.read/'
szZ json_empty_object,          '{}'

; first sync
szZ filter_body_initial,        '{"presence":{"types":[]},"account_data":{"types":[]},"room":{"include_leave":false,"ephemeral":{"types":[]},"account_data":{"types":["m.fully_read"]},"state":{"lazy_load_members":true,"types":["m.room.name","m.room.topic","m.room.member","m.room.encryption","m.room.power_levels","m.room.create"]},"timeline":{"limit":5,"unread_thread_notifications":true}}}'
; starting over: every room, no messages
szZ filter_body_rooms,          '{"presence":{"types":[]},"account_data":{"types":[]},"room":{"include_leave":false,"ephemeral":{"types":[]},"account_data":{"types":[]},"state":{"lazy_load_members":true,"types":["m.room.name","m.room.topic","m.room.member","m.room.encryption","m.room.power_levels","m.room.create"]},"timeline":{"limit":1,"types":[],"unread_thread_notifications":true}}}'
; later syncs
szZ filter_body,                '{"presence":{"types":[]},"account_data":{"types":[]},"room":{"include_leave":false,"ephemeral":{"types":["m.receipt"]},"account_data":{"types":["m.fully_read"]},"state":{"lazy_load_members":true,"types":["m.room.name","m.room.topic","m.room.member","m.room.encryption","m.room.power_levels","m.room.create"]},"timeline":{"limit":20,"unread_thread_notifications":true}}}'

; p1 + escaped message body + p2
szZ json_send_p1,               '{"msgtype":"m.text","body":"'
szZ json_send_p2,               '","format":"org.matrix.custom.html","formatted_body":"'
szZ json_send_p3,               '"}'
szZ json_file_p0,               '{"msgtype":"'
szZ json_file_p1,               '","body":"'
szZ json_file_p2,               '","filename":"'
szZ json_file_p3,               '","url":"mxc://'
szZ json_file_p4,               '","info":{"size":'
szZ json_file_p5,               ',"mimetype":"'
szZ json_file_p6,               '"}}'
media_msgtype_names             dd str_m_file, str_m_image, str_m_audio, str_m_video    ; by MEDIA_*

; what a file is sent as, by its extension (else octet-stream, m.file)
macro mime_type ext*, type*, kind* {
  local here
  here: db ext
        times MIME_EXT_MAX + 1 - ($ - here) db 0
        dd type, kind
}
mime_types:
        mime_type 'png',  str_mime_png,  MEDIA_IMAGE
        mime_type 'jpg',  str_mime_jpeg, MEDIA_IMAGE
        mime_type 'jpeg', str_mime_jpeg, MEDIA_IMAGE
        mime_type 'gif',  str_mime_gif,  MEDIA_IMAGE
        mime_type 'webp', str_mime_webp, MEDIA_IMAGE
        mime_type 'bmp',  str_mime_bmp,  MEDIA_IMAGE
        mime_type 'mp3',  str_mime_mp3,  MEDIA_AUDIO
        mime_type 'ogg',  str_mime_ogg,  MEDIA_AUDIO
        mime_type 'oga',  str_mime_ogg,  MEDIA_AUDIO
        mime_type 'opus', str_mime_ogg,  MEDIA_AUDIO
        mime_type 'wav',  str_mime_wav,  MEDIA_AUDIO
        mime_type 'flac', str_mime_flac, MEDIA_AUDIO
        mime_type 'm4a',  str_mime_m4a,  MEDIA_AUDIO
        mime_type 'mp4',  str_mime_mp4,  MEDIA_VIDEO
        mime_type 'webm', str_mime_webm, MEDIA_VIDEO
        mime_type 'mkv',  str_mime_mkv,  MEDIA_FILE                     ; clients rarely play these
        mime_type 'avi',  str_mime_avi,  MEDIA_FILE
        mime_type 'svg',  str_mime_svg,  MEDIA_FILE                     ; nor show these as images
        mime_type 'pdf',  str_mime_pdf,  MEDIA_FILE
        mime_type 'txt',  str_mime_txt,  MEDIA_FILE
        mime_type 'html', str_mime_html, MEDIA_FILE
        mime_type 'json', str_mime_json, MEDIA_FILE
        mime_type 'zip',  str_mime_zip,  MEDIA_FILE
        mime_type '7z',   str_mime_7z,   MEDIA_FILE
        dd       0, 0, 0                                                ; the end: mime 0
szZ str_mime_png,               'image/png'
szZ str_mime_jpeg,              'image/jpeg'
szZ str_mime_gif,               'image/gif'
szZ str_mime_webp,              'image/webp'
szZ str_mime_bmp,               'image/bmp'
szZ str_mime_mp3,               'audio/mpeg'
szZ str_mime_ogg,               'audio/ogg'
szZ str_mime_wav,               'audio/wav'
szZ str_mime_flac,              'audio/flac'
szZ str_mime_m4a,               'audio/mp4'
szZ str_mime_mp4,               'video/mp4'
szZ str_mime_webm,              'video/webm'
szZ str_mime_mkv,               'video/x-matroska'
szZ str_mime_avi,               'video/x-msvideo'
szZ str_mime_svg,               'image/svg+xml'
szZ str_mime_pdf,               'application/pdf'
szZ str_mime_txt,               'text/plain'
szZ str_mime_html,              'text/html'
szZ str_mime_json,              'application/json'
szZ str_mime_zip,               'application/zip'
szZ str_mime_7z,                'application/x-7z-compressed'
szZ str_edit_fallback,          '* '
szZ json_edit_p2,               '","m.new_content":'
szZ json_edit_p3,               '"},"m.relates_to":{"rel_type":"m.replace","event_id":"'
szZ json_edit_p4,               '"}}'
szZ json_reply_p1,              '","m.relates_to":{"m.in_reply_to":{"event_id":"'
szZ json_reply_p2,              '"}}'
szZ json_mentions_p1,           ',"m.mentions":{"user_ids":["'
szZ json_mentions_p2,           '"]}'
szZ json_object_end,            '}'

next_batch_len                  dd 0
access_token_len                dd 0
login_in_progress               dd 0
login_error_flag                dd 0
login_status_ptr                dd 0
login_status_len                dd 0
login_body_len                  dd 0
user_id_len                     dd 0
send_body_len                   dd 0
send_txn_counter                dd 0
upload_limit                    dd UPLOAD_MAX                   ; bytes, from the server's media config
draw_dimmed                     dd 0
send_retry_len                  dd 0
send_retry_txn                  dd 0
send_restore_len                dd 0        ; a failed message for send_restore, 0 if none
send_restore_txn                dd 0
send_restore_kind               dd 0        ; ACTION_SEND or ACTION_EDIT
compose_mode                    dd 0        ; COMPOSE_*: the input box edits or replies to a message
edit_draft_len                  dd 0
edit_original_len               dd 0

;------------------------------
; Uninitialized Data Section
;------------------------------


sync_context                    rb sizeof.network_context
send_context                    rb sizeof.network_context
sync_worker_stack               rb SYNC_WORKER_STACK_SIZE

pag_context                     rb sizeof.network_context
pag_worker_stack                rb PAG_WORKER_STACK_SIZE

action_queue                    rb ACTION_QUEUE_CAP * sizeof.ActionJob
action_current                  ActionJob
action_worker_stack             rb ACTION_WORKER_STACK_SIZE
transfer_context                rb sizeof.network_context
transfer_worker_stack           rb TRANSFER_WORKER_STACK_SIZE

; buffers
homeserver_url                  rb 512
user_input_text                 rb 256
pass_input_text                 rb 256
input_text                      rb SEND_INPUT_MAX + 1
input_utf8                      rb SEND_INPUT_MAX * 3 + 1       ; typed text as UTF-8
send_retry_text                 rb SEND_INPUT_MAX * 3
send_restore_text               rb SEND_INPUT_MAX * 3
send_restore_room               rb ROOM_ID_MAX_LEN
compose_room_id                 rb ROOM_ID_MAX_LEN                      ; the message edited or replied to
compose_event_id                rb EVENT_ID_MAX_LEN
edit_draft                      rb SEND_INPUT_MAX                       ; the typed text, back after the edit
edit_scratch                    rb SEND_INPUT_MAX
mention_list                    rb 4 + MENTION_MAX * sizeof.MentionSpan ; a mapped message's mentions
media_scratch                   rb sizeof.MediaInfo + MEDIA_SERVER_MAX + MEDIA_ID_MAX + FILE_NAME_MAX + 3  ; a mapped message's media
edit_original                   rb SEND_INPUT_MAX                       ; the text when editing began
send_restore_event              rb EVENT_ID_MAX_LEN                     ; the edited or replied-to message, "" if none
join_input_text                 rb 256
chat_buffer                     rb 400
access_token_buf                rb 512
user_id_buf                     rb 256
filter_id_buf                   rb 64
filter_id_initial               rb 64
next_batch_buf                  rb 512

login_error_text                rb 256

dialog_join_input               rb DIALOG_JOIN_BOX_MAXLEN + 1
leave_room_id                   rb ROOM_ID_MAX_LEN
delete_room_id                  rb ROOM_ID_MAX_LEN              ; the message the delete dialog is about
delete_event_id                 rb EVENT_ID_MAX_LEN
delete_is_file                  dd ?                            ; 1: the title says "file"
receipt_room_id                 rb ROOM_ID_MAX_LEN
receipt_event_id                rb EVENT_ID_MAX_LEN
badge_text                      rb 4                            ; "99+" and a NUL
msg_hits                        rb MSG_HIT_MAX * sizeof.MsgHit
link_hits                       rb LINK_HIT_MAX * sizeof.LinkHit
file_hits                       rb FILE_HIT_MAX * sizeof.FileHit
link_url                        rb LINK_URL_MAX + 1
notify_param                    rb 256
notify_scratch                  rb NOTIFY_LINE_CHARS            ; one line in cp866
reply_line                      rb REPLY_LINE_MAX
sender_name_buf                 rb 2 * MEMBER_STR_MAX + 1               ; "name (MXID)"
card_line                       rb 48                                   ; a file card's second line
icon_palette                    rd 2                                    ; one-bit icons: background, icon
icon_buf                        rb FILE_ICON_SIZE * FILE_ICON_SIZE * 3  ; one system icon, recoloured
card_media                      dd ?                                    ; the MediaInfo being drawn
card_message                    dd ?
card_top                        dd ?
card_text_chars                 dd ?                                    ; characters that fit next to the icon
card_width                      dd ?
card_body                       dd ?                                    ; its message's body_ptr
card_button                     dd ?                                    ; 1: it has a button (download or cancel)
file_dialog_procinfo            rb 1024
file_dialog_dir                 rb SAVE_PATH_MAX
dialog_path                     rb SAVE_PATH_MAX                        ; chosen in the Open or Save dialog, cp866
dialog_path_utf8                rb SAVE_PATH_MAX * 3                    ; dialog_path in UTF-8, for the dialogs
file_info_buf                   rb 40
file_pick_size                  dd ?                                    ; bytes of the file picked to send
upload_room_id                  rb ROOM_ID_MAX_LEN                      ; the room to send it to
upload_txn                      dd ?                                    ; its local echo's
send_error_text                 rb 64                                   ; the send-error dialog's reason
send_error_named                dd ?                                    ; 1: it shows the picked file's name
quit_transfers                  dd ?                                    ; the quit dialog's count
upload_media                    rb sizeof.MediaInfo + MEDIA_LINK_MAX + FILE_NAME_MAX + 1   ; an echo's, built here
download_room_id                rb ROOM_ID_MAX_LEN                      ; the file asked for, until it is queued
download_event_id               rb EVENT_ID_MAX_LEN
download_link                   rb MEDIA_LINK_MAX
download_size                   dd ?
transfers                       rb TRANSFER_MAX * sizeof.Transfer
transfer_http                   dd ?                                    ; the transfer worker's request
transfer_written                dd ?
transfer_created                dd ?                                    ; 1: the file exists
transfer_header_ok              dd ?                                    ; 1: status 200 seen
upload_buf                      rb UPLOAD_CHUNK                         ; the transfer worker's, for uploads
upload_wait_start               dd ?                                    ; when the body was sent, in ticks
save_name                       rb FILE_NAME_MAX + 1

md_html_buf                     rb MD_HTML_BUF_SIZE

ts_buf                          rb 8                            ; "HH:MM" + null terminator

; system info
win_x                           dd ?                            ; initial window position and size (sysfn 0)
win_y                           dd ?
win_w                           dd ?
win_h                           dd ?
redraw_from_event               dd ?
window_was_active               dd ?                            ; at the last define_window
xsize                           dd ?
ysize                           dd ?
thread_info                     process_information

room_array                      rb sizeof.Room * ROOM_ARRAY_CAPACITY
room_swap_tmp                   rb sizeof.Room
