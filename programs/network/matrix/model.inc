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
ends

struct Room
        id              dd ?
        name_ptr        dd ?
        name_len        dd ?
        msg_array       dd ?
        msg_count       dd ?
        scroll_offset   dd ?
ends
