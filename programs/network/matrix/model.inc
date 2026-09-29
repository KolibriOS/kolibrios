;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;;                                                             ;;
;; Copyright (C) KolibriOS team 2026. All rights reserved.     ;;
;; Distributed under terms of the GNU General Public License   ;;
;;                                                             ;;
;;              GNU GENERAL PUBLIC LICENSE                     ;;
;;                 Version 2, June 1991                        ;;
;;                                                             ;;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;


; TODO: keeping track of string lengths may be unnecessary

struct Message
        sender_ptr      dd ?
        sender_len      dd ?
        body_ptr        dd ?
        body_len        dd ?
        event_id        rb EVENT_ID_MAX_LEN
        flags           dd ?
        origin_ts       dd ?                    ; Unix ms, low 32 bits (UTC)
        edit_ts         dd ?
ends

struct Room
        id              rb ROOM_ID_MAX_LEN
        id_len          dd ?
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
ends

struct Member
        used            dd ?                    ; 0 = free slot, 1 = occupied
        mxid_len        dd ?
        name_len        dd ?
        mxid            rb MEMBER_STR_MAX
        name            rb MEMBER_STR_MAX
ends