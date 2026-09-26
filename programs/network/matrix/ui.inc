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
;; LAYOUT — pixel dimensions
;;============================================================

;; --- window ---
WIN_W                                   equ 640
WIN_H                                   equ 480

;; --- outer frame ---
WIN_MARGIN                              equ 0
PANEL_GAP                               equ 0
PANEL_BORDER_W                          equ 0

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

TOP_Y                                   equ 0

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

;; --- bottom input strip ---
INPUTBOX_TOP                            equ 412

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
