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

draw_window:
        mcall 12, 1                 

; draw window
        mcall 0, <100, WIN_W>, <100, WIN_H>, 0x34FFFFFF, 0, str_title
        
; display chat text
        mcall 4, <20, 30>, 0x000000, chat_buffer, [chat_len]

; draw send button
        mcall 8, <530, 60>, <410, 20>, BTN_SEND_ID, 0xCCCCCC
        mcall 4, <545, 416>, 0x000000, str_send, send_len

; draw edit box
        push dword edit1
        call [edit_box_draw]

        mcall 12, 2
        ret


send_clicked:

; copy the text
        mov esi, input_text             ; source buffer
        mov edi, chat_buffer            ; destination buffer
        mov ecx, [edit1.size]
        
        test ecx, ecx                   ; no text to copy?
        jz  .clear_and_draw

        mov [chat_len], ecx
        
        rep movsb
        
        mov byte [edi], 0           


.clear_and_draw:
        mov [edit1.size], 0
        mov [edit1.pos], 0
        push dword edit1
        call [edit_box_draw]
        
        call draw_window
        
        jmp mainloop