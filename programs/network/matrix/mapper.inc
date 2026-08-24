;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;;                                                             ;;
;; Copyright (C) KolibriOS team 2026. All rights reserved.     ;;
;; Distributed under terms of the GNU General Public License   ;;
;;                                                             ;;
;;              GNU GENERAL PUBLIC LICENSE                     ;;
;;                 Version 2, June 1991                        ;;
;;                                                             ;;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;


;;============================================================================;;
; get_json_key_value ;////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Gets the value for a given key in a JSON object.                           ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = json_value* (must be type json_object), eax = key name pointer  ;;
;< OUT: edx = json_value* for that key's value, or 0 if not found             ;;
;;============================================================================;;
get_json_key_value:
        push     ecx esi edi eax ebx
        mov      ecx, [ebx + json_value.u_length]       ; number of keys
        mov      esi, [ebx + json_value.u_ptr]          ; json_object_entry array

.find_key:
        mov      edi, [esi + json_object_entry.name]
        push     eax

.strcmp:
        mov      dh, byte [eax]
        cmp      dh, byte [edi]
        jne      .next_key
        test     dh, dh
        jz       .match
        inc      eax
        inc      edi
        jmp      .strcmp

.next_key:
        pop      eax
        add      esi, sizeof.json_object_entry
        dec      ecx
        jnz      .find_key

        pop      ebx eax edi esi ecx
        xor      edx, edx
        ret

.match:
        pop      eax
        mov      edx, [esi + json_object_entry.value]          ; what if value is 0?
        pop      ebx eax edi esi ecx
        ret


;;============================================================================;;
; map_data_from_json ;////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Maps data from a JSON object to application-specific structures.           ;;
;? Note: This proc always does a full rebuild of the destination structures   ;; 
;? it does not merge or append.                                               ;;
;;                                                                            ;;
;? TODO: implement incremental sync instead of full rebuild                   ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = json_value* (root; must be type json_array)                     ;;
;< OUT: eax = 0 on success, -1 if root isn't an array                         ;;
;;============================================================================;;
map_data_from_json:
        cmp      dword [eax + json_value.type], json_array
        je       .type_ok
        mov      eax, -1
        ret

.type_ok:
        mov      ecx, [eax + json_value.u_length]
        mov      [room_count], ecx

        mov      esi, [eax + json_value.u_ptr]          ; json_value**
        mov      edi, room_array

.room_loop:
        push     ecx
        push     esi

        mov      ebx, [esi]                             ; ebx = json_value* (room object)

; extract ID
        mov      eax, key_id
        call     get_json_key_value
        mov      eax, [edx + json_value.u_length]
        mov      [edi + Room.id], eax

; extract name
        mov      eax, key_name
        call     get_json_key_value
        mov      eax, [edx + json_value.u_ptr]
        mov      ecx, [edx + json_value.u_length]
        inc      ecx
        mov      [edi + Room.name_ptr], eax
        mov      [edi + Room.name_len], ecx

; extract messages
        mov      eax, key_msgs
        call     get_json_key_value
        test     edx, edx
        jz       .next_room

        mov      ecx, [edx + json_value.u_length]
        mov      [edi + Room.msg_count], ecx

; allocate array memory
        pusha
        imul     ecx, sizeof.Message
        mcall    SF_SYS_MISC, SSF_MEM_ALLOC, ecx
        mov      [edi + Room.msg_array], eax

; map individual messages
        mov      ecx, [edx + json_value.u_length]
        mov      esi, [edx + json_value.u_ptr]          ; json_value**
        mov      edi, eax                               ; destination: new Message array

.msg_loop:
        mov      ebx, [esi]                             ; ebx = json_value* (message object)

; extract sender
        mov      eax, key_sender
        call     get_json_key_value
        push     ecx
        mov      ecx, [edx + json_value.u_ptr]
        mov      [edi + Message.sender_ptr], ecx
        mov      ecx, [edx + json_value.u_length]
        inc      ecx
        mov      [edi + Message.sender_len], ecx
        pop      ecx

; extract body
        mov      eax, key_body
        call     get_json_key_value
        push     ecx
        mov      ecx, [edx + json_value.u_ptr]
        mov      [edi + Message.body_ptr], ecx
        mov      ecx, [edx + json_value.u_length]
        inc      ecx
        mov      [edi + Message.body_len], ecx
        pop      ecx

        add      edi, sizeof.Message
        add      esi, 4
        dec      ecx
        jnz      .msg_loop
        popa

.next_room:
        add      edi, sizeof.Room
        pop      esi
        add      esi, 4                           ; next pointer in json_value array
        pop      ecx
        dec      ecx
        jnz      .room_loop

        xor      eax, eax
        ret
