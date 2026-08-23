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


; IN : none
; OUT: eax = 0 on success, -1 on failure
fetch_json:
        mcall    SF_FILE, file_info     ; TODO: replace this mock file read with proper fetch calls
        cmp      eax, 0
        je       .ok
        cmp      eax, 6
        je       .ok
        mov      eax, -1
        ret

.ok:
        xor      eax, eax
        ret

