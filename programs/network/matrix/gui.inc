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


; ----------------------------
; SIDEBAR
;-----------------------------

; draw sidebar background
        mcall 13, <0, 150>, <0, WIN_H>, 0x00E0E0E0  ; Light grey

        mov ebx, room_array             
        mov ecx, [room_count]           
        mov edi, 30                     ; Y coordinate for the first button                     

.draw_rooms:
        pusha                           

        mov esi, 0x00D0D0D0             ; default button color (light grey)
        mov eax, [ebx + Room.id]
        cmp [active_room], eax          ; active room?    
        jne .color_set
        mov esi, 0x00FFFFFF             ; white for active room

.color_set:
; draw room button
        push ebx
        
        mov ecx, edi
        shl ecx, 16
        add ecx, 25                     ; <Y, 25>
        
        mov edx, [ebx + Room.id]
        
        mcall 8, <0, 150>, ecx, edx, esi 
        
        pop ebx

; draw room name
        push ebx
        
        mov edx, [ebx + Room.name_ptr]
        mov esi, [ebx + Room.name_len]
        
        mov ecx, 10                     ; X coordinate
        shl ecx, 16
        add ecx, edi                    ; Y coordinate
        add ecx, 6

        mcall 4, ecx, 0x000000, edx, esi 
        
        pop ebx
        
        popa                            

        add ebx, Room.SIZE              ; next room
        add edi, 25                     ; update the Y coordinate for the next button
        dec ecx                         
        jnz .draw_rooms


; display chat text
        mcall 4, <160, 30>, 0x000000, chat_buffer, [chat_len]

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