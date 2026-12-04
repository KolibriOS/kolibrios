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
;; THEME — Kolibri Chat Light
;;============================================================
;; Format: 0x00RRGGBB

;; --- font ---
FONT_NUM                                equ 3       ; 8x16 UTF-8, lengths are in characters
FONT_MULT                               equ 1
FONT_ATTR                               equ (FONT_NUM shl 28) or ((FONT_MULT - 1) shl 24)

FONT_NUM_SMALL                          equ 0      
FONT_MULT_SMALL                         equ 1
FONT_ATTR_SMALL                         equ (FONT_NUM_SMALL shl 28) or ((FONT_MULT_SMALL - 1) shl 24)

;; --- raw text  ---
COLOR_RAW_PRIMARY                       equ 0x001A1D1F
COLOR_RAW_SECONDARY                     equ 0x005E6E80
COLOR_RAW_ACCENT                        equ 0x003596FC
COLOR_RAW_ERROR                         equ 0x00D14848
COLOR_RAW_WARNING                       equ 0x007A5A00

;; --- text colors (with font bits) ---
COLOR_TXT_PRIMARY                       equ FONT_ATTR or COLOR_RAW_PRIMARY
COLOR_TXT_SECONDARY                     equ FONT_ATTR or COLOR_RAW_SECONDARY
COLOR_TXT_ACCENT                        equ FONT_ATTR or COLOR_RAW_ACCENT
COLOR_TXT_ERROR                         equ FONT_ATTR or COLOR_RAW_ERROR
COLOR_TXT_WARNING                       equ FONT_ATTR or COLOR_RAW_WARNING
COLOR_TXT_EDITED                        equ FONT_ATTR_SMALL or COLOR_RAW_SECONDARY
COLOR_TXT_HEADING                       equ COLOR_TXT_PRIMARY

;; --- surfaces ---
COLOR_BG_FRAME                          equ 0x00A0A5B0
COLOR_BG_WINDOW                         equ 0x00FFFFFF
COLOR_BG_SIDEBAR                        equ 0x00F2F5F8
COLOR_BG_CHAT                           equ 0x00FFFFFF
COLOR_LINE                              equ 0x00B0B0B0
COLOR_LOADING_BG                        equ 0x00E0EEFF
COLOR_STATUS_BG                         equ 0x00F0F0F0
COLOR_SYNC_ERROR_BG                     equ 0x00FBE3E3
COLOR_WARNING_BG                        equ 0x00FFF4CE
COLOR_BADGE_BG                          equ COLOR_RAW_ACCENT
COLOR_BADGE_MENTION_BG                  equ COLOR_RAW_ERROR
COLOR_BADGE_TEXT                        equ FONT_ATTR or 0x00FFFFFF

;; --- buttons ---
COLOR_BTN_FACE                          equ 0x00E4E9EE
COLOR_BTN_FACE_ACTIVE                   equ 0x00FFFFFF
COLOR_BTN_TEXT                          equ COLOR_TXT_PRIMARY

;; --- scrollbars ---
COLOR_SCROLLBAR_BG                      equ 0x00E0E6EC
COLOR_SCROLLBAR_FRONT                   equ 0x00FFFFFF
COLOR_SCROLLBAR_LINE                    equ 0x005E6E80

;; --- edit boxes ---
COLOR_INPUT_BG                          equ 0x00FFFFFF
COLOR_INPUT_BORDER                      equ 0x00C8D0D8
COLOR_INPUT_TEXT                        equ 0x001A1D1F
COLOR_INPUT_SEL                         equ 0x003596FC


;;============================================================
;; PER-BUTTON COLORS
;;============================================================

COLOR_BTN_LOGIN                         equ COLOR_BTN_FACE
COLOR_BTN_LOGIN_TEXT                    equ COLOR_BTN_TEXT

COLOR_BTN_SEND                          equ COLOR_BTN_FACE
COLOR_BTN_SEND_TEXT                     equ COLOR_BTN_TEXT

COLOR_BTN_JOIN                          equ COLOR_BTN_FACE
COLOR_BTN_JOIN_TEXT                     equ COLOR_BTN_TEXT

COLOR_BTN_LEAVE                         equ 0x00A85040
COLOR_BTN_LEAVE_TEXT                    equ FONT_ATTR or 0x00FFFFFF

COLOR_BTN_JOIN_CONFIRM                  equ 0x003596FC
COLOR_BTN_JOIN_CONFIRM_TEXT             equ FONT_ATTR or 0x00FFFFFF

COLOR_BTN_ROOM                          equ 0x00E8EDF3
COLOR_BTN_ROOM_ACTIVE                   equ 0x00FFFFFF
COLOR_BTN_ROOM_TEXT                     equ COLOR_BTN_TEXT


;; --- per-sender colors ---
NUM_SENDER_COLORS                       equ 8


;;============================================================
;; LAYOUT — pixel dimensions
;;============================================================

;; --- window ---
WIN_W                                   equ 800
WIN_H                                   equ 640
WINDOW_SPAWN_X                          equ 50
WINDOW_SPAWN_Y                          equ 50


;; --- outer frame ---
WIN_MARGIN                              equ 6
PANEL_GAP                               equ 0
PANEL_BORDER_W                          equ 0
TOP_Y                                   equ 0


;; --- buttons ---
BUTTON_LABEL_INSET_X                    equ 15
BUTTON_LABEL_INSET_Y                    equ 6
BUTTON_H                                equ 24

;; --- scroll behavior ---
SCROLLBAR_WIDTH                         equ 16

;; --- edit box text inset ---
EDIT_BOX_TEXT_PAD_X                     equ 3
EDIT_BOX_TEXT_PAD_Y                     equ 3


;; --- sidebar ---

; sidebar header
SIDEBAR_HEADER_H                        equ 34
SIDEBAR_HEADER_PAD_Y                    equ 6

; sidebar layout
SIDEBAR_WIDTH                           equ 185
SIDEBAR_SCROLLBAR_W                     equ SCROLLBAR_WIDTH
SIDEBAR_SCROLLBAR_GAP                   equ 4
SIDEBAR_CONTENT_MARGIN                  equ 8
SIDEBAR_LEFT_MARGIN                     equ 10
SIDEBAR_TOP_MARGIN                      equ (SIDEBAR_HEADER_H + 8)
SIDEBAR_BOTTOM_MARGIN                   equ 8
SIDEBAR_BUTTON_W                        equ SIDEBAR_WIDTH - SIDEBAR_SCROLLBAR_W - SIDEBAR_SCROLLBAR_GAP - (SIDEBAR_CONTENT_MARGIN * 2)
SIDEBAR_BUTTON_H                        equ 60
SIDEBAR_SCROLLBAR_AR_OFFSET             equ SIDEBAR_BUTTON_H

; '+' button
SIDEBAR_JOIN_BTN_W                      equ 22
SIDEBAR_JOIN_BTN_H                      equ 22
SIDEBAR_JOIN_BTN_TOP                    equ ((SIDEBAR_HEADER_H - SIDEBAR_JOIN_BTN_H) / 2)

SIDEBAR_BUTTON_PAD_X                    equ 6
SIDEBAR_BUTTON_PAD_Y                    equ 12
SIDEBAR_BUTTON_TEXT_PAD                 equ 12
SIDEBAR_ACCENT_W                        equ 3
SIDEBAR_JOIN_LBL_GLYPH_H                equ 13

;; --- unread badge ---
BADGE_PAD_X                             equ 5
BADGE_PAD_Y                             equ 1
BADGE_H                                 equ 16 + BADGE_PAD_Y * 2
BADGE_GAP                               equ 4       ; between the room name and the badge


;; --- chat area ---
CHAT_LEFT_MARGIN                        equ 20
CHAT_RIGHT_MARGIN                       equ 8
CHAT_TOP_MARGIN                         equ 30

; chat header
CHAT_HEADER_H                           equ 43
CHAT_HEADER_PAD_TOP                     equ 6
CHAT_HEADER_BTN_W                       equ 60
CHAT_HEADER_BTN_GAP                     equ 8
CHAT_CONTENT_TOP                        equ (WIN_MARGIN + CHAT_HEADER_H + CHAT_TOP_MARGIN)
CHAT_HEADER_SUB_GAP                     equ 2
CHAT_HEADER_BTN_H                       equ BUTTON_H
CHAT_HEADER_BTN_TOP                     equ ((CHAT_HEADER_H - CHAT_HEADER_BTN_H) / 2)
CHAT_HEADER_BTN_LBL_Y                   equ 5

LOADING_STRIP_H                         equ 20
CHAT_REDRAW_STRIP_H                     equ 80

; chat scrollbar
SCROLLBAR_GAP                           equ 8
SCROLL_SLACK_MESSAGES                   equ 12

; send button
CHAT_SEND_BTN_W                         equ 60
CHAT_SEND_BTN_H                         equ BUTTON_H
CHAT_SEND_BTN_Y                         equ 573
CHAT_SEND_BTN_GAP                       equ 8       ; gap between send button and chat scrollbar
CHAT_INPUT_SEND_GAP                     equ 8       ; gap between input box and send button
INPUTBOX_TOP                            equ 575
SEPARATOR_SEND_Y                        equ 568

;; --- message typography ---
FONT_CHAR_W                             equ 8
FONT_SMALL_CHAR_W                       equ 6
FONT_HEADING_CHAR_W                     equ FONT_CHAR_W
SENDER_LINE_H                           equ 16
SENDER_BODY_GAP                         equ 6
BODY_LINE_H                             equ 18
MESSAGE_GAP                             equ 16

;; --- sidebar room limit notice ---
SIDEBAR_NOTICE_GAP                      equ 6
SIDEBAR_NOTICE_PAD                      equ 5
SIDEBAR_NOTICE_H                        equ (SIDEBAR_NOTICE_GAP + SIDEBAR_NOTICE_PAD * 2 + SENDER_LINE_H * 2)

TIMEZONE_OFFSET_MIN                     equ 0       ; fallback
TIMESTAMP_WIDTH_CHARS                   equ 5       ; "HH:MM"
TIMESTAMP_GAP_CHARS                     equ 1       ; space between sender name and timestamp

;; --- login screen ---
LOGIN_FIELD_WIDTH                       equ 260
LOGIN_FIELD_GAP                         equ 30
LOGIN_BUTTON_W                          equ 80
LOGIN_BUTTON_H                          equ BUTTON_H
LOGIN_BUTTON_GAP                        equ 20
LOGIN_FORM_TOP_MARGIN                   equ 0
LOGIN_HEADING_GAP                       equ 52
LOGIN_LABEL_GAP                         equ 16
LOGIN_ERROR_GAP                         equ 14

; login button label offsets
LOGIN_BTN_LABEL_DX                      equ (LOGIN_BUTTON_W - 40) / 2
LOGIN_BTN_LABEL_DY                      equ BUTTON_LABEL_INSET_Y - 2

LOGIN_BUTTON_TOP_GAP                    equ 14


;; --- button IDs ---
BTN_SEND_ID                             equ 10
BTN_LOGIN_ID                            equ 11
BTN_SYNC_ID                             equ 12
BTN_JOIN_ID                             equ 13
BTN_LEAVE_ID                            equ 14
BTN_CLOSE_ID                            equ 1       ; window close button

;; --- key codes ---
KEY_TAB                                 equ 9
KEY_ENTER                               equ 13
KEY_ESC                                 equ 27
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
FONT_HEADING_BOLD_DX                    equ BOLD_X_OFFSET
STRIKE_Y_OFFSET                         equ 8
UNDERLINE_Y_OFFSET                      equ 13


;;============================================================
;; DIALOGS
;;============================================================

DLG_NONE                                equ 0
DLG_LEAVE                               equ 1

DIALOG_W                                equ 400
DIALOG_H_LEAVE                          equ 160
DIALOG_PAD                              equ 20
DIALOG_LEAVE_NAME_CHARS                 equ (DIALOG_W - DIALOG_PAD * 2) / FONT_CHAR_W - 1     ; leaves room for the "?"
DIALOG_TITLE_TOP                        equ 14
DIALOG_BODY_TOP                         equ 46
DIALOG_BTN_W                            equ 90
DIALOG_BTN_H                            equ BUTTON_H
DIALOG_BTN_GAP                          equ 12
DIALOG_BTN_BOTTOM_MARGIN                equ 16

BTN_DIALOG_CANCEL_ID                    equ 20
BTN_DIALOG_PRIMARY_ID                   equ 21

DLG_JOIN                                equ 2
DIALOG_H_JOIN                           equ 200
DIALOG_JOIN_PROMPT_TOP                  equ DIALOG_BODY_TOP
DIALOG_JOIN_BOX_TOP                     equ DIALOG_BODY_TOP + 24
DIALOG_JOIN_BOX_H                       equ 24
DIALOG_JOIN_ERR_TOP                     equ DIALOG_JOIN_BOX_TOP + DIALOG_JOIN_BOX_H + 8
DIALOG_JOIN_BOX_MAXLEN                  equ 128
DIALOG_JOIN_ERR_MAX                     equ 200
