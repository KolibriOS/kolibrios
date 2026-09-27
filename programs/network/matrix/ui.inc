;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;;                                                             ;;
;; Copyright (C) KolibriOS team 2026. All rights reserved.     ;;
;; Distributed under terms of the GNU General Public License   ;;
;;                                                             ;;
;;              GNU GENERAL PUBLIC LICENSE                     ;;
;;                 Version 2, June 1991                        ;;
;;                                                             ;;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;



;;============================================================
;; THEME
;;============================================================
;; Format: 0x00RRGGBB

COLOR_BG_WINDOW                         equ 0x00EFF1F3
COLOR_BG_SIDEBAR                        equ 0x00D6DAE0
COLOR_BG_CHAT                           equ 0x00FFFFFF
COLOR_LINE                              equ 0x00BCC2C9

COLOR_TXT_PRIMARY                       equ 0x001A1D1F
COLOR_TXT_SECONDARY                     equ 0x006A7176
COLOR_TXT_ACCENT                        equ 0x003A7EBF
COLOR_TXT_ERROR                         equ 0x00D14848

COLOR_BTN_FACE                          equ 0x00C8CDD3
COLOR_BTN_FACE_ACTIVE                   equ 0x00FFFFFF
COLOR_BTN_TEXT                          equ 0x001A1D1F



;;============================================================
;; PER-BUTTON COLORS
;;============================================================

COLOR_BTN_LOGIN                         equ COLOR_BTN_FACE
COLOR_BTN_LOGIN_TEXT                    equ COLOR_BTN_TEXT

COLOR_BTN_SEND                          equ COLOR_BTN_FACE
COLOR_BTN_SEND_TEXT                     equ COLOR_BTN_TEXT

COLOR_BTN_SYNC                          equ COLOR_BTN_FACE
COLOR_BTN_SYNC_TEXT                     equ COLOR_BTN_TEXT

COLOR_BTN_JOIN                          equ COLOR_BTN_FACE
COLOR_BTN_JOIN_TEXT                     equ COLOR_BTN_TEXT

COLOR_BTN_LEAVE                         equ COLOR_BTN_FACE
COLOR_BTN_LEAVE_TEXT                    equ COLOR_BTN_TEXT

COLOR_BTN_ROOM                          equ COLOR_BTN_FACE
COLOR_BTN_ROOM_ACTIVE                   equ COLOR_BTN_FACE_ACTIVE
COLOR_BTN_ROOM_TEXT                     equ COLOR_BTN_TEXT



;;============================================================
;; LAYOUT — pixel dimensions
;;============================================================

;; --- window ---
WIN_W                                   equ 640
WIN_H                                   equ 480
WINDOW_SPAWN_X                          equ 100
WINDOW_SPAWN_Y                          equ 100


;; --- outer frame ---
WIN_MARGIN                              equ 0
PANEL_GAP                               equ 0
PANEL_BORDER_W                          equ 0
TOP_Y                                   equ 0


;; --- sidebar ---

; sidebar header
SIDEBAR_HEADER_H                        equ 34
SIDEBAR_HEADER_PAD_Y                    equ 6
SIDEBAR_JOIN_BTN_W                      equ 20
SIDEBAR_JOIN_BTN_GAP                    equ 4 

; sidebar layout
SIDEBAR_WIDTH                           equ 170
SIDEBAR_CONTENT_MARGIN                  equ 8
SIDEBAR_LEFT_MARGIN                     equ 10                              ; X of room name text
SIDEBAR_TOP_MARGIN                      equ (SIDEBAR_HEADER_H + 8)          ; Y of first room button
SIDEBAR_BUTTON_W                        equ SIDEBAR_WIDTH - (SIDEBAR_CONTENT_MARGIN * 2)
SIDEBAR_BUTTON_H                        equ 25
SIDEBAR_JOIN_BTN_H                      equ (SIDEBAR_BUTTON_H - 3)
SIDEBAR_BUTTON_PAD_X                    equ 6
SIDEBAR_BUTTON_PAD_Y                    equ 6
SIDEBAR_BUTTON_TEXT_PAD                 equ 12
SIDEBAR_JOIN_LBL_GLYPH_H                equ 13

; input
SIDEBAR_JOIN_BOX_W                      equ 120


;; --- chat area ---
CHAT_LEFT_MARGIN                        equ 20
CHAT_RIGHT_MARGIN                       equ 8
CHAT_TOP_MARGIN                         equ 30

; chat header
CHAT_HEADER_H                           equ 40
CHAT_HEADER_PAD_TOP                     equ 6
CHAT_HEADER_BTN_W                       equ 60
CHAT_HEADER_BTN_GAP                     equ 8
CHAT_CONTENT_TOP                        equ (CHAT_HEADER_H + CHAT_TOP_MARGIN)
CHAT_HEADER_SUB_GAP                     equ 2
CHAT_HEADER_BTN_H                       equ 22
CHAT_HEADER_BTN_TOP                     equ ((CHAT_HEADER_H - CHAT_HEADER_BTN_H) / 2)
CHAT_HEADER_BTN_LBL_Y                   equ 5

; chat scrollbar
SCROLLBAR_GAP                           equ 8

; bottom chat strip (input box + buttons)
CHAT_INPUT_LEFT                         equ 160
CHAT_INPUT_W                            equ 360
INPUTBOX_TOP                            equ 412

; send button
CHAT_SEND_BTN_X                         equ 530
CHAT_SEND_BTN_Y                         equ 410
CHAT_SEND_BTN_W                         equ 60
CHAT_SEND_BTN_H                         equ 20
CHAT_SEND_LBL_X                         equ 545
CHAT_SEND_LBL_Y                         equ 416


;; --- message typography ---
FONT_CHAR_W                             equ 6
SENDER_LINE_H                           equ 12
BODY_LINE_H                             equ 14
MESSAGE_GAP                             equ 8


;; --- login screen ---
LOGIN_FIELD_WIDTH                       equ 260
LOGIN_FIELD_GAP                         equ 30
LOGIN_BUTTON_W                          equ 80
LOGIN_BUTTON_H                          equ 22
LOGIN_BUTTON_GAP                        equ 20
LOGIN_FORM_TOP_MARGIN                   equ 0
LOGIN_HEADING_GAP                       equ 40
LOGIN_LABEL_GAP                         equ 16
LOGIN_ERROR_GAP                         equ 14

; login button label offsets
LOGIN_BTN_LABEL_DX                      equ 15
LOGIN_BTN_LABEL_DY                      equ 6


;; --- scroll behavior ---
SCROLL_SLACK_MESSAGES                   equ 12
SCROLLBAR_WIDTH                         equ 14


;; --- button IDs ---
BTN_SEND_ID                             equ 10
BTN_LOGIN_ID                            equ 11
BTN_SYNC_ID                             equ 12
BTN_JOIN_ID                             equ 13
BTN_LEAVE_ID                            equ 14
ROOM_BUTTON_ID_BASE                     equ 100

;; --- rich text styles ---
STYLE_PLAIN                             equ 0
STYLE_BOLD                              equ 1
STYLE_CODE                              equ 2
STYLE_STRIKE                            equ 4
STYLE_URL                               equ 8
MAX_STYLE_RUNS                          equ 32


;; --- text ellipsis ---
ELLIPSIS_CHARS                          equ 3


;; --- text style vertical offsets ---
BOLD_X_OFFSET                           equ 1
STRIKE_Y_OFFSET                         equ 3
UNDERLINE_Y_OFFSET                      equ 10

