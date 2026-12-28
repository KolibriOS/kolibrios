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
THEME_MIX_CARD                          equ 2       ; file cards
THEME_MIX_SCROLL_THUMB                  equ 8       ; scrollbar thumb, between work and work_light
THEME_MIX_SELECTION                     equ 4       ; selected text in edit boxes
THEME_MIX_TINT                          equ 2       ; loading and sync error strips
THEME_MIX_FILE_BTN                      equ 3       ; download button under the mouse
THEME_MIX_WARNING                       equ 3       ; room limit notice
THEME_MIX_SENDER                        equ 7       ; sender names, toward white on dark themes
THEME_MIX_MENTION                       equ 3       ; a mention's plate, toward the name's colour
THEME_DARK_LUMA                         equ 128

;; --- fixed colours ---
COLOR_RAW_ACCENT                        equ 0x003596FC
COLOR_RAW_ERROR                         equ 0x00D14848
COLOR_RAW_AMBER                         equ 0x00FFC107
COLOR_RAW_WARNING                       equ 0x007A5A00      ; on a light theme
COLOR_RAW_WARNING_LIGHT                 equ 0x00FFD54F      ; on a dark theme

COLOR_TXT_ACCENT                        equ FONT_ATTR or COLOR_RAW_ACCENT
COLOR_TXT_ERROR                         equ FONT_ATTR or COLOR_RAW_ERROR


COLOR_BTN_LEAVE                         equ 0x00A85040
COLOR_BTN_LEAVE_TEXT                    equ FONT_ATTR or 0x00FFFFFF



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
PANEL_BORDER_W                          equ 0
TOP_Y                                   equ 0


;; --- buttons ---
BUTTON_H                                equ 24      ; with the kernel's border
TEXT_BUTTON_W                           equ 80      ; a button with a word on it

;; --- scroll behavior ---
SCROLLBAR_WIDTH                         equ 24      ; with its right line on the frame

;; --- input fields, sunken as in SETUP ---
FIELD_H                                 equ 24      ; box_lib's 8x16 edit box (22) and a frame
FIELD_BOX_X                             equ 1       ; the box inside the frame, from its left
FIELD_BOX_Y                             equ 1       ; and from its top
FIELD_FRAME_W                           equ 3       ; the frame and box_lib's right border, beside the box

;; --- edit box text inset ---
EDIT_BOX_TEXT_PAD_X                     equ 2           ; where box_lib draws the text
EDIT_BOX_TEXT_PAD_Y                     equ 3


;; --- main window ---
; a header row over both panes, then the room list | the chat, and the
; send row under the chat; a line between each
MAIN_PAD                                equ 8       ; from a pane's edge to its text and controls
MAIN_HEADER_H                           equ 48      ; two text lines and the padding
LIST_TOP                                equ (WIN_MARGIN + MAIN_HEADER_H + 1)    ; under the header line
ROW_BUTTON_Y                            equ ((MAIN_HEADER_H - BUTTON_H) / 2)    ; a button in the header or the send row, centred

;; --- sidebar ---
SIDEBAR_WIDTH                           equ 192
SIDEBAR_SCROLLBAR_W                     equ SCROLLBAR_WIDTH
ROOM_ROW_H                              equ MAIN_HEADER_H
SIDEBAR_SCROLLBAR_AR_OFFSET             equ ROOM_ROW_H

;; --- unread count ---
BADGE_GAP                               equ MAIN_PAD    ; between the room name and the badge


;; --- chat area ---
SIDEBAR_LINE_X                          equ (WIN_MARGIN + SIDEBAR_WIDTH)        ; between the sidebar and the chat
CHAT_X                                  equ (SIDEBAR_LINE_X + 1)

LOADING_STRIP_H                         equ 24
STRIP_ICON_GAP                          equ 6
STRIP_TEXT_PAD                          equ 8

; chat scrollbar
SCROLL_SLACK_MESSAGES                   equ 12

; the send row: the edit box, the file and the send button
SEND_ROW_H                              equ (1 + MAIN_HEADER_H + WIN_MARGIN)   ; from its line to the window's bottom: as high as the header
COMPOSE_BAR_H                           equ LOADING_STRIP_H     ; above the send row while editing or replying
COMPOSE_MARK_W                          equ 3       ; bar left of the message edited or replied to
COMPOSE_NAME_CHARS                      equ 24      ; the name in "Replying to name: ..."

;; --- message typography ---
FONT_CHAR_W                             equ 8
FONT_SMALL_CHAR_W                       equ 6
GLYPH_LEFT                              equ 1       ; empty columns in an 8x16 cell left of the letters
GLYPH_TOP                               equ 2       ; empty rows in it above the letters
GLYPH_H                                 equ 10      ; the letters, without descenders
; a cell's Y to put its letters in the middle of a button or a 48 px row
BUTTON_LABEL_Y                          equ ((BUTTON_H - GLYPH_H) / 2 - GLYPH_TOP)
ROW_TEXT_Y                              equ ((MAIN_HEADER_H - GLYPH_H) / 2 - GLYPH_TOP)
STRIP_TEXT_Y                            equ ((LOADING_STRIP_H - GLYPH_H) / 2 - GLYPH_TOP)
LINE_DY                                 equ (GLYPH_H + 8)   ; from a line's letters to the next line's, 8 px under
TWO_LINES_Y                             equ ((MAIN_HEADER_H - LINE_DY - GLYPH_H) / 2 - GLYPH_TOP)   ; the first of two lines
CHAT_COLUMN_X                           equ (CHAT_X + MAIN_PAD)     ; where the letters, fields and cards start
CHAT_TEXT_X                             equ (CHAT_COLUMN_X - GLYPH_LEFT)  ; the cells of the text there
SENDER_LINE_H                           equ 16
BODY_LINE_H                             equ 18
; the spaces are measured to the letters, as on the login screen
SENDER_SPACE                            equ 8       ; under the sender's name
MESSAGE_SPACE                           equ 16      ; between messages
SENDER_BODY_GAP                         equ (GLYPH_H + SENDER_SPACE - SENDER_LINE_H)   ; both lines' letters GLYPH_TOP down
MESSAGE_GAP                             equ (MESSAGE_SPACE - (BODY_LINE_H - GLYPH_H))   ; after the last line
MSG_BOX_ABOVE                           equ (MESSAGE_SPACE / 2 - GLYPH_TOP)     ; the hover box: half the space
CHAT_CONTENT_TOP                        equ (LIST_TOP + LOADING_STRIP_H + MSG_BOX_ABOVE)   ; the first sender line, under the strip
CHAT_BOTTOM_SPACE                       equ (MESSAGE_SPACE - (BODY_LINE_H - GLYPH_TOP - GLYPH_H + MESSAGE_GAP))   ; the last letters MESSAGE_SPACE above the send line

;; --- file card ---
FILE_ICON_SIZE                          equ 18          ; the system's icons18.png
ICON_UNKNOWN                            equ 2
ICON_UPLOAD                             equ 32          ; green arrow up
ICON_DOWNLOAD                           equ 33          ; green arrow down
ICON_RELOAD                             equ 66          ; reload, on the history strip
ICON_CANCEL                             equ 67          ; red cross
ICON_EXT_MAX                            equ 6
ICON_KEY_BG                             equ 0xFFFFFF    ; icon pixels that take the background
ICON_KEY_SHADOW                         equ 0xCACBD6    ; and that take its shadow
ICON_SHADOW_MIX                         equ 3           ; shadow: the background, 3/16 toward black
FILE_CARD_H                             equ MAIN_HEADER_H                           ; two lines, as in the chat header
FILE_CARD_SLOT_H                        equ (FILE_CARD_H + BODY_LINE_H - GLYPH_H)   ; in a text line's place, its edges where letters would be
FILE_BTN_SIZE                           equ BUTTON_H                                ; the download button
FILE_BTN_MARGIN                         equ (FILE_CARD_H - FILE_BTN_SIZE) / 2
FILE_BTN_ICON_PAD                       equ (FILE_BTN_SIZE - FILE_ICON_SIZE) / 2
FILE_CARD_ICON_X                        equ (FILE_BTN_MARGIN + FILE_BTN_ICON_PAD)   ; as far in as the button's icon
FILE_CARD_TEXT_X                        equ (FILE_CARD_ICON_X + FILE_ICON_SIZE + MAIN_PAD - GLYPH_LEFT)
FILE_NAME_TAIL_CHARS                    equ 3           ; kept before the extension of a cut name
FILE_REF_ICON_CHARS                     equ 3           ; a file's icon in a reply line: 18 px and a gap

;; --- sidebar room limit notice ---
SIDEBAR_NOTICE_H                        equ (1 + ROOM_ROW_H)    ; the room limit notice: a line, then a row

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
LOGIN_FIELD_W                           equ 264
LOGIN_BOX_W                             equ (LOGIN_FIELD_W - FIELD_FRAME_W)

; from the top of one thing to the top of the next
LOGIN_HEADING_TO_LABEL                  equ (GLYPH_H + LOGIN_SPACE)
LOGIN_LABEL_TO_FIELD                    equ (GLYPH_TOP + GLYPH_H + LOGIN_LABEL_SPACE)
LOGIN_FIELD_TO_LABEL                    equ (FIELD_H + LOGIN_SPACE - GLYPH_TOP)
LOGIN_FIELD_TO_BUTTON                   equ (FIELD_H + LOGIN_SPACE)
LOGIN_BUTTON_TO_STATUS                  equ (BUTTON_H + LOGIN_SPACE - GLYPH_TOP)
; from the letters of the heading to the letters of the status
LOGIN_FORM_H                            equ (LOGIN_HEADING_TO_LABEL + LOGIN_LABEL_TO_FIELD * 2 + LOGIN_FIELD_TO_LABEL + LOGIN_FIELD_TO_BUTTON + LOGIN_BUTTON_TO_STATUS + GLYPH_H)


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
MAX_STYLE_RUNS                          equ 128


;; --- text ellipsis ---
ELLIPSIS_CHARS                          equ 3


;; --- text style vertical offsets ---
BOLD_X_OFFSET                           equ 1
BOLD_CHAR_W                             equ (FONT_CHAR_W + BOLD_X_OFFSET)     ; draw_text_bold_spaced
STRIKE_Y_OFFSET                         equ 8
UNDERLINE_Y_OFFSET                      equ 13
MENTION_BG_H                            equ 16
MENTION_PAD_X                           equ 1       ; the plate beyond the name's cells


;;============================================================
;; DIALOGS
;;============================================================

DLG_NONE                                equ 0
DLG_LEAVE                               equ 1

DIALOG_W                                equ 400
DIALOG_PAD                              equ 16      ; from the card's edges to the letters and the buttons
DIALOG_TEXT_CHARS                       equ (DIALOG_W - DIALOG_PAD * 2) / FONT_CHAR_W
DIALOG_LEAVE_NAME_CHARS                 equ DIALOG_TEXT_CHARS - 1      ; leaves room for the "?"
DIALOG_TITLE_TOP                        equ (DIALOG_PAD - GLYPH_TOP)   ; text cells, from the card's top
DIALOG_BODY_TOP                         equ (DIALOG_TITLE_TOP + GLYPH_H + MESSAGE_SPACE)   ; 16 under the title's letters
DIALOG_LINE2_TOP                        equ (DIALOG_BODY_TOP + LINE_DY)
DIALOG_LEAVE_STATUS_TOP                 equ (DIALOG_BODY_TOP + LINE_DY * 2)
DIALOG_PRIMARY_X                        equ (DIALOG_W - DIALOG_PAD - TEXT_BUTTON_W)        ; the buttons at the bottom right
DIALOG_CANCEL_X                         equ (DIALOG_PRIMARY_X - MAIN_PAD - TEXT_BUTTON_W)
DIALOG_H_ONE_LINE                       equ (DIALOG_BODY_TOP + GLYPH_TOP + GLYPH_H + MESSAGE_SPACE + BUTTON_H + DIALOG_PAD)   ; a line of text, the buttons 16 under it

BTN_DIALOG_CANCEL_ID                    equ 20
BTN_DIALOG_PRIMARY_ID                   equ 21

DLG_JOIN                                equ 2
DIALOG_JOIN_FIELD_TOP                   equ (DIALOG_BODY_TOP + GLYPH_TOP + GLYPH_H + MAIN_PAD)   ; the field's frame, 8 under the prompt
DIALOG_JOIN_ERR_TOP                     equ (DIALOG_JOIN_FIELD_TOP + FIELD_H + MAIN_PAD - GLYPH_TOP)
DIALOG_H_JOIN                           equ (DIALOG_JOIN_ERR_TOP + GLYPH_TOP + GLYPH_H + MESSAGE_SPACE + BUTTON_H + DIALOG_PAD)
DIALOG_JOIN_BOX_MAXLEN                  equ 128

DLG_DELETE                              equ 3
DLG_REPLACE                             equ 4
DLG_SEND_FILE                           equ 5
DLG_SEND_ERROR                          equ 6
DLG_QUIT                                equ 7
DIALOG_JOIN_ERR_MAX                     equ 200
