;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;;                                                             ;;
;; Copyright (C) KolibriOS team 2026. All rights reserved.     ;;
;; Distributed under terms of the GNU General Public License   ;;
;;                                                             ;;
;;              GNU GENERAL PUBLIC LICENSE                     ;;
;;                 Version 2, June 1991                        ;;
;;                                                             ;;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;


struct Message
        sender_ptr      dd ?
        sender_len      dd ?
        body_ptr        dd ?
        body_len        dd ?
        event_id        rb EVENT_ID_MAX_LEN
        flags           dd ?
        origin_ts       dd ?                    ; Unix ms, low 32 bits (UTC)
        edit_ts         dq ?                    ; Unix ms of the edit shown, 0 if none
        txn_id          dd ?                    ; transaction ID while MESSAGE_FLAG_PENDING
        reply_to        rb EVENT_ID_MAX_LEN     ; event it replies to, "" if none
        media_ptr       dd ?                    ; MediaInfo; 0 if not a file
        mentions        dd ?                    ; MentionList after the body, in its block; 0 if none
ends

struct MentionSpan                              ; a MentionList: count dd, then these
        offset          dd ?                    ; in the stored body, past its label
        length          dd ?                    ; bytes
        own             dd ?                    ; 1: it mentions the user
        color           dd ?                    ; the user's index in sender_colors
ends

struct MediaInfo                                ; then "server/id" NUL ("" if it can't be saved), name NUL
        kind            dd ?                    ; MEDIA_*
        size            dd ?                    ; bytes, -1 if unknown
        icon            dd ?                    ; in the system icon sheet
ends

struct MimeType                                 ; mime_types: what an extension is sent as
        ext             rb MIME_EXT_MAX + 1     ; lower case, NUL-padded
        mime            dd ?                    ; ASCIIZ; 0 ends the table
        kind            dd ?                    ; MEDIA_*
ends

struct MsgHit                                   ; where a message was drawn
        body_ptr        dd ?                    ; identifies the message
        top             dd ?
        bottom          dd ?
ends

struct LinkHit                                  ; where a piece of a link was drawn
        body_ptr        dd ?                    ; the message
        offset          dd ?                    ; the whole link in its body
        length          dd ?
        left            dd ?                    ; this piece, one body line high
        right           dd ?
        top             dd ?
ends

struct FileHit                                  ; where a file card was drawn
        body_ptr        dd ?                    ; the message
        left            dd ?                    ; its button, FILE_BTN_SIZE square
        top             dd ?
        button          dd ?                    ; 1: the button was drawn
ends

struct Transfer                                 ; a download or an upload, TRANSFER_* state
        state           dd ?
        kind            dd ?                    ; TRANSFER_DOWNLOAD or TRANSFER_UPLOAD
        seq             dd ?                    ; queue order
        received        dd ?                    ; bytes so far (sent, for an upload)
        total           dd ?                    ; bytes, -1 if unknown
        media_size      dd ?                    ; the size the message gives, -1 if none
        error           dd ?                    ; TRANSFER_ERR_*, once failed
        cancel          dd ?                    ; 1: the user cancelled it while running
        txn             dd ?                    ; an upload's local echo
        mime            dd ?                    ; an upload's MIME type, ASCIIZ
        media_kind      dd ?                    ; an upload's MEDIA_*
        room_id         rb ROOM_ID_MAX_LEN      ; the file's message
        event_id        rb EVENT_ID_MAX_LEN
        link            rb MEDIA_LINK_MAX       ; "server/id"; an upload's, once done
        path            rb SAVE_PATH_MAX        ; cp866
        name            rb FILE_NAME_MAX + 1    ; an upload's, UTF-8
ends

struct Room
        id              rb ROOM_ID_MAX_LEN
        id_len          dd ?
        button          dd ?                    ; its sidebar button's ID, less ROOM_BUTTON_ID_BASE
        name            rb ROOM_NAME_MAX_LEN
        name_len        dd ?
        topic           rb ROOM_TOPIC_MAX_LEN
        topic_len       dd ?
        msg_array       dd ?
        msg_count       dd ?
        msg_capacity    dd ?
        scroll_offset   dd ?
        prev_batch      rb 512
        prev_batch_len  dd ?
        pag_state       dd ?                    ; 0 = idle, 1 = loading, 2 = exhausted
        can_send        dd ?                    ; 1 if the user may post messages
        is_creator      dd ?                    ; 1 if a creator in a room version 12+ room
        unread_count    dd ?
        highlight_count dd ?                    ; mentions
        notify_pending  dd ?                    ; 1: new mentions to announce
        receipt_pending dd ?                    ; 1 if the sync worker should send a read receipt
        last_event_id   rb EVENT_ID_MAX_LEN     ; newest timeline event, the receipt target
        read_event_id   rb EVENT_ID_MAX_LEN     ; event of the last receipt sent
        last_event_ts   dd ?                    ; time of the newest timeline event, seconds
        members         dd ?                    ; Member array, 0 if none
        member_count    dd ?
        member_slots    dd ?                    ; members that fit the array
ends

struct ActionJob                                ; a request for the action worker
        kind            dd ?                    ; ACTION_*
        txn             dd ?
        text_len        dd ?
        room_id         rb ROOM_ID_MAX_LEN
        event_id        rb EVENT_ID_MAX_LEN     ; deleted, edited or replied to
        mention         rb 256                  ; MXID a reply notifies, "" if none
        text            rb SEND_INPUT_MAX * 3   ; UTF-8; a file's name
        media_link      rb MEDIA_LINK_MAX       ; a file's "server/id"
        media_size      dd ?                    ; a file's bytes
        media_kind      dd ?                    ; a file's MEDIA_*
        media_mime      dd ?                    ; a file's MIME type, ASCIIZ
ends

struct Member                                   ; someone's display name in one room
        mxid_len        dd ?
        name_len        dd ?
        mxid            rb MEMBER_STR_MAX
        name            rb MEMBER_STR_MAX
ends