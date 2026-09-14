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
; json_mem_alloc / json_mem_free ;////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Custom memory allocation callbacks for the JSON parser.                    ;;
;;============================================================================;;

; void* json_mem_alloc(size_t size, int zero, void* user_data)
align 4
json_mem_alloc:
        push     ebp
        mov      ebp, esp
        push     ecx edi
        stdcall  mem.Alloc, [ebp+8]
        test     eax, eax
        jz       .done
        cmp      dword [ebp+12], 0
        je       .done
        push     eax
        mov      edi, eax
        mov      ecx, [ebp+8]
        xor      eax, eax
        cld
        rep      stosb
        pop      eax
  .done:
        pop      edi ecx
        pop      ebp
        ret

; void json_mem_free(void* ptr, void* user_data)
align 4
json_mem_free:
        push     ebp
        mov      ebp, esp
        cmp      dword [ebp+8], 0
        je       .done
        stdcall  mem.Free, [ebp+8]
  .done:
        pop      ebp
        ret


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
        mov      edx, [esi + json_object_entry.value]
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
        push     ecx esi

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


;;============================================================================;;
; find_newest_event_of_type ;/////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Scans an events array backward for the first event whose "type" field      ;;
;? matches, and returns that event's "content" value.                         ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = json_value* (events array; must be type json_array)             ;;
;>      ecx = pointer to ASCIIZ event type string                             ;;
;< OUT: edx = json_value* for that event's "content", or 0 if none found      ;;
;;============================================================================;;
find_newest_event_of_type:
        cmp      dword [eax + json_value.type], json_array
        je       .type_ok
        xor      edx, edx
        ret

.type_ok:
        push     ebx esi edi
        mov      edi, ecx                           ; event type string

        mov      ecx, [eax + json_value.u_length]
        test     ecx, ecx
        jz       .not_found

        mov      esi, [eax + json_value.u_ptr]
        lea      esi, [esi + ecx*4 - 4]             ; pointer to the last array element

.event_loop:
        mov      ebx, [esi]                         ; this event object

        mov      eax, key_type
        call     get_json_key_value                 ; "type" value
        test     edx, edx
        jz       .next_event

        mov      eax, edi
        call     json_cmp_asciiz                   ; match?
        test     eax, eax
        jz       .next_event

        mov      eax, key_content
        call     get_json_key_value                 ; "content" value
        test     edx, edx
        jnz      .found

.next_event:
        sub      esi, 4
        dec      ecx
        jnz      .event_loop

.not_found:
        xor      edx, edx

.found:
        pop      edi esi ebx
        ret


;;============================================================================;;
; map_rooms_from_sync ;///////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Maps data from a /sync response to application-specific structures.        ;;
;?                                                                            ;;
;? Note: This proc always does a full rebuild of the destination structures   ;; 
;? it does not merge or append.                                               ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = json_value* (root of the full /sync response)                   ;;
;< OUT: eax = 0 on success, -1 if the response has no rooms.join object       ;;
;;============================================================================;;
map_rooms_from_sync:
        mov      ebx, eax
        mov      eax, key_rooms
        call     get_json_key_value                             ; get 'rooms' object
        test     edx, edx
        jz       .bad_shape

        mov      ebx, edx
        mov      eax, key_join
        call     get_json_key_value                             ; get 'join' object
        test     edx, edx
        jz       .bad_shape

        mov      eax, edx
        cmp      dword [eax + json_value.type], json_object     ; a json object?
        jne      .bad_shape

        mov      ecx, [eax + json_value.u_length]               ; number of joined rooms
        mov      [room_count], ecx
        mov      esi, [eax + json_value.u_ptr]                  ; json_object_entry array
        mov      ebp, room_array                                ; current Room* slot

        test     ecx, ecx
        jz       .done

.done:
        xor      eax, eax
        ret

.bad_shape:
        DEBUGF   1, " . sync response has no rooms.join\n"
        mov      eax, -1
        ret
