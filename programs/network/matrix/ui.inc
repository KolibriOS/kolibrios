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

;; --- font ---
FONT_NUM                                equ 3       ; 8x16 UTF-8, lengths are in characters
FONT_MULT                               equ 1
FONT_ATTR                               equ (FONT_NUM shl 28) or ((FONT_MULT - 1) shl 24)

FONT_NUM_SMALL                          equ 0
FONT_MULT_SMALL                         equ 1
FONT_ATTR_SMALL                         equ (FONT_NUM_SMALL shl 28) or ((FONT_MULT_SMALL - 1) shl 24)

EDIT_FONT_ATTR                          equ 0x10000000      ; edit boxes: 8x16 cp866

;; --- mixing with the system colours, in sixteenths ---
THEME_MIX_SECONDARY                     equ 5       ; secondary text
THEME_MIX_SHADE                         equ 1       ; sidebar, status strip, hovered message
THEME_MIX_ROOM                          equ 2       ; room buttons, scrollbar track
THEME_MIX_SELECTION                     equ 4       ; selected text in edit boxes
THEME_MIX_TINT                          equ 2       ; loading and sync error strips
THEME_MIX_FILE_BTN                      equ 3       ; download button under the mouse
THEME_MIX_WARNING                       equ 3       ; room limit notice
THEME_MIX_SENDER                        equ 7       ; sender names, toward white on dark themes
THEME_DARK_LUMA                         equ 128

;; --- fixed colours ---
COLOR_RAW_ACCENT                        equ 0x003596FC
COLOR_RAW_ERROR                         equ 0x00D14848
COLOR_RAW_AMBER                         equ 0x00FFC107
COLOR_RAW_WARNING                       equ 0x007A5A00      ; on a light theme
COLOR_RAW_WARNING_LIGHT                 equ 0x00FFD54F      ; on a dark theme

COLOR_TXT_ACCENT                        equ FONT_ATTR or COLOR_RAW_ACCENT
COLOR_TXT_ERROR                         equ FONT_ATTR or COLOR_RAW_ERROR

COLOR_BADGE_BG                          equ COLOR_RAW_ACCENT
COLOR_BADGE_MENTION_BG                  equ COLOR_RAW_ERROR
COLOR_BADGE_TEXT                        equ FONT_ATTR or 0x00FFFFFF

COLOR_BTN_LEAVE                         equ 0x00A85040
COLOR_BTN_LEAVE_TEXT                    equ FONT_ATTR or 0x00FFFFFF

COLOR_BTN_JOIN_CONFIRM                  equ COLOR_RAW_ACCENT
COLOR_BTN_JOIN_CONFIRM_TEXT             equ FONT_ATTR or 0x00FFFFFF


;; --- per-sender colors ---
NUM_SENDER_COLORS                       equ 8


;;============================================================
;; LAYOUT - pixel dimensions
;;============================================================

;; --- window ---
WIN_STYLE                               equ 0x73000000  ; skinned, resizable, caption, client-relative, no fill
WIN_W                                   equ 800
WIN_H                                   equ 640
WIN_OFFSET                              equ 50          ; from the top-left of the screen work area
WIN_MIN_CLIENT_W                        equ 600
WIN_MIN_CLIENT_H                        equ 380
WIN_STATE_ROLLED_UP                     equ 4           ; thread_info.wnd_state bit


;; --- outer frame ---
WIN_FRAME_GAP                           equ 8       ; from the client edge to the frame line
WIN_MARGIN                              equ (WIN_FRAME_GAP + 1)     ; the content, inside the line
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
EDIT_BOX_TEXT_PAD_X                     equ 2           ; where box_lib draws the text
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
STRIP_ICON_GAP                          equ 6
STRIP_TEXT_PAD                          equ 8
CHAT_REDRAW_STRIP_H                     equ 80

; chat scrollbar
SCROLLBAR_GAP                           equ 8
SCROLL_SLACK_MESSAGES                   equ 12

; send button
CHAT_SEND_BTN_W                         equ 60
CHAT_SEND_BTN_H                         equ BUTTON_H
CHAT_SEND_BTN_GAP                       equ 8       ; gap between send button and chat scrollbar
CHAT_INPUT_SEND_GAP                     equ 8       ; gap between input box and send button
CHAT_FILE_BTN_W                         equ BUTTON_H
CHAT_FILE_BTN_GAP                       equ 6
SEND_ROW_H                              equ 44      ; send row separator to the bottom of the client area
COMPOSE_BAR_H                           equ 20      ; above the send row while editing or replying
COMPOSE_MARK_W                          equ 3       ; bar left of the message edited or replied to
COMPOSE_NAME_CHARS                      equ 24      ; the name in "Replying to name: ..."
SEND_BTN_DY                             equ 5       ; send button below the separator
INPUTBOX_DY                             equ 7       ; input box below the separator

;; --- message typography ---
FONT_CHAR_W                             equ 8
FONT_SMALL_CHAR_W                       equ 6
SENDER_LINE_H                           equ 16
SENDER_BODY_GAP                         equ 6
BODY_LINE_H                             equ 18
MESSAGE_GAP                             equ 16
MSG_BOX_PAD_X                           equ 8       ; hover box: left of the text
MSG_BOX_GAP_RIGHT                       equ 4       ; hover box: right end before the scrollbar

;; --- file card ---
FILE_ICON_SIZE                          equ 18          ; the system's icons18.png
ICON_UNKNOWN                            equ 2
ICON_EXT_MAX                            equ 6
ICON_KEY_BG                             equ 0xFFFFFF    ; icon pixels that take the background
ICON_KEY_SHADOW                         equ 0xCACBD6    ; and that take its shadow
ICON_SHADOW_MIX                         equ 3           ; shadow: the background, 3/16 toward black
FILE_CARD_PAD_X                         equ 10
FILE_CARD_PAD_Y                         equ 6
FILE_CARD_H                             equ FILE_CARD_PAD_Y * 2 + BODY_LINE_H * 2
FILE_CARD_TEXT_X                        equ FILE_CARD_PAD_X * 2 + FILE_ICON_SIZE
FILE_CARD_W                             equ 320                                     ; or the chat's width, if narrower
FILE_BTN_SIZE                           equ 28                                      ; the download button
FILE_BTN_MARGIN                         equ (FILE_CARD_H - FILE_BTN_SIZE) / 2
FILE_BTN_ICON_PAD                       equ (FILE_BTN_SIZE - FILE_ICON_SIZE) / 2
FILE_CARD_GAP                           equ 6           ; between the card and a caption
FILE_NAME_TAIL_CHARS                    equ 3           ; kept before the extension of a cut name
FILE_REF_ICON_CHARS                     equ 3           ; a file's icon in a reply line: 18 px and a gap

;; --- sidebar room limit notice ---
SIDEBAR_NOTICE_GAP                      equ 6
SIDEBAR_NOTICE_PAD                      equ 5
SIDEBAR_NOTICE_H                        equ (SIDEBAR_NOTICE_GAP + SIDEBAR_NOTICE_PAD * 2 + SENDER_LINE_H * 2)

TIMEZONE_OFFSET_MIN                     equ 0       ; fallback
TIMESTAMP_WIDTH_CHARS                   equ 5       ; "HH:MM"
TIMESTAMP_GAP_CHARS                     equ 1       ; space between sender name and timestamp
SENDER_SUFFIX_CHARS                     equ 8       ; room after the name: "HH:MM" or "not sent"

;; --- login screen ---
; one column in the middle of the window: the heading, two labelled
; fields, the button and the status line; the spaces are measured to the
; letters, not to their 8x16 cells
LOGIN_SPACE                             equ 16      ; between the groups
LOGIN_LABEL_SPACE                       equ 8       ; under a label
LOGIN_TEXT_H                            equ 16      ; an 8x16 cell
LOGIN_GLYPH_TOP                         equ 2       ; empty rows in it above the letters
LOGIN_GLYPH_H                           equ 10      ; the letters, without descenders
LOGIN_FIELD_W                           equ 264
LOGIN_FIELD_H                           equ 24      ; box_lib's 8x16 edit box (22) and a frame
LOGIN_BOX_X                             equ 1       ; the box inside the frame
LOGIN_BOX_W                             equ (LOGIN_FIELD_W - 3)   ; box_lib adds a pixel of border
LOGIN_BUTTON_W                          equ 80
LOGIN_BUTTON_H                          equ BUTTON_H      ; with the kernel's border

; from the top of one thing to the top of the next
LOGIN_HEADING_TO_LABEL                  equ (LOGIN_GLYPH_H + LOGIN_SPACE)
LOGIN_LABEL_TO_FIELD                    equ (LOGIN_GLYPH_TOP + LOGIN_GLYPH_H + LOGIN_LABEL_SPACE)
LOGIN_FIELD_TO_LABEL                    equ (LOGIN_FIELD_H + LOGIN_SPACE - LOGIN_GLYPH_TOP)
LOGIN_FIELD_TO_BUTTON                   equ (LOGIN_FIELD_H + LOGIN_SPACE)
LOGIN_BUTTON_TO_STATUS                  equ (LOGIN_BUTTON_H + LOGIN_SPACE - LOGIN_GLYPH_TOP)
; from the letters of the heading to the letters of the status
LOGIN_FORM_H                            equ (LOGIN_HEADING_TO_LABEL + LOGIN_LABEL_TO_FIELD * 2 + LOGIN_FIELD_TO_LABEL + LOGIN_FIELD_TO_BUTTON + LOGIN_BUTTON_TO_STATUS + LOGIN_GLYPH_H)


;; --- button IDs ---
BTN_SEND_ID                             equ 10
BTN_LOGIN_ID                            equ 11
BTN_SYNC_ID                             equ 12
BTN_JOIN_ID                             equ 13
BTN_LEAVE_ID                            equ 14
BTN_FILE_ID                             equ 15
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
STYLE_MENTION                           equ 16
STYLE_MENTION_OWN                       equ 32
MAX_STYLE_RUNS                          equ 128


;; --- text ellipsis ---
ELLIPSIS_CHARS                          equ 3


;; --- text style vertical offsets ---
BOLD_X_OFFSET                           equ 1
BOLD_CHAR_W                             equ (FONT_CHAR_W + BOLD_X_OFFSET)     ; draw_text_bold_spaced
STRIKE_Y_OFFSET                         equ 8
UNDERLINE_Y_OFFSET                      equ 13
MENTION_BG_H                            equ 16


;;============================================================
;; DIALOGS
;;============================================================

DLG_NONE                                equ 0
DLG_LEAVE                               equ 1

DIALOG_W                                equ 400
DIALOG_H_LEAVE                          equ 160
DIALOG_PAD                              equ 20
DIALOG_TEXT_CHARS                       equ (DIALOG_W - DIALOG_PAD * 2) / FONT_CHAR_W
DIALOG_LEAVE_NAME_CHARS                 equ DIALOG_TEXT_CHARS - 1      ; leaves room for the "?"
DIALOG_TITLE_TOP                        equ 14
DIALOG_BODY_TOP                         equ 46
DIALOG_LINE2_TOP                        equ DIALOG_BODY_TOP + SENDER_LINE_H + 4
DIALOG_LEAVE_STATUS_TOP                 equ DIALOG_BODY_TOP + (SENDER_LINE_H + 4) * 2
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

DLG_DELETE                              equ 3
DLG_REPLACE                             equ 4
DLG_SEND_FILE                           equ 5
DLG_SEND_ERROR                          equ 6
DLG_QUIT                                equ 7
DIALOG_JOIN_ERR_MAX                     equ 200
