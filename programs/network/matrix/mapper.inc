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
; find_room_by_id ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Finds a room in room_array by its room ID, using a linear scan.            ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = pointer to ASCIIZ room ID                                       ;;
;< OUT: ebx = Room* if found, else 0                                          ;;
;? Clobbers eax, edx.                                                         ;;
;;============================================================================;;
find_room_by_id:
        push     ecx esi edi ebp
        mov      edi, eax                           ; the ID we are looking for
        mov      esi, room_array
        mov      ecx, [room_count]
        test     ecx, ecx
        jz       .not_found

.room_scan:
        lea      ebp, [esi + Room.id]
        mov      edx, edi                           ; restart the comparison

.strcmp:
        mov      al, byte [edx]
        cmp      al, byte [ebp]
        jne      .next_room
        test     al, al
        jz       .found
        inc      edx
        inc      ebp
        jmp      .strcmp

.next_room:
        add      esi, sizeof.Room
        dec      ecx
        jnz      .room_scan

.not_found:
        xor      ebx, ebx
        pop      ebp edi esi ecx
        ret

.found:
        mov      ebx, esi
        pop      ebp edi esi ecx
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
;< OUT: eax = 0 on success, -1 if the response has nothing to map             ;;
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

        mov      esi, [eax + json_value.u_ptr]                  ; json_object_entry array
        mov      ecx, [eax + json_value.u_length]               ; rooms in this response

        test     ecx, ecx
        jz       .nothing_to_map

.room_loop:
        push     ecx esi

; find the room by id, or just append a fresh slot for it
        mov      eax, [esi + json_object_entry.name]            ; room id
        call     find_room_by_id
        test     ebx, ebx
        jnz      .have_room

; new room?
        mov      ebx, [esi + json_object_entry.value]           ; this room's object
        mov      eax, [room_count]
        cmp      eax, ROOM_ARRAY_CAPACITY
        jae      .room_full

        inc      dword [room_count]
        imul     eax, sizeof.Room
        add      eax, room_array
        mov      ebp, eax                                       ; the slot to fill

; store room ID
        mov      eax, [esi + json_object_entry.name]
        call     strlen_asciiz                                  ; eax = length
        cmp      eax, ROOM_ID_MAX_LEN - 1
        jbe      @f
        mov      eax, ROOM_ID_MAX_LEN - 1
  @@:
        mov      [ebp + Room.id_len], eax
        mov      ecx, eax
        mov      esi, [esi + json_object_entry.name]
        lea      edi, [ebp + Room.id]
        rep      movsb
        mov      byte [edi], 0

        mov      dword [ebp + Room.name_len], 0
        jmp      .name_lookup

.have_room:
        mov      ebp, ebx                                       ; the existing slot
        mov      ebx, [esi + json_object_entry.value]           ; this room's object

.name_lookup:

; room name lookup
        push     ebx                                ; save the room object
        xor      edi, edi                           ; newest content.name

        mov      eax, key_state
        call     get_json_key_value                 ; room.state
        test     edx, edx
        jz       .check_timeline

        mov      ebx, edx
        mov      eax, key_events
        call     get_json_key_value                 ; state.events array
        test     edx, edx
        jz       .check_timeline

        mov      eax, edx
        mov      ecx, str_m_room_name
        call     find_newest_event_of_type          ; content of the newest m.room.name
        mov      edi, edx

.check_timeline:
        mov      ebx, [esp]
        mov      eax, key_timeline
        call     get_json_key_value                 ; room.timeline
        test     edx, edx
        jz       .name_lookup_done

        mov      ebx, edx
        mov      eax, key_events
        call     get_json_key_value                 ; timeline.events array
        test     edx, edx
        jz       .name_lookup_done

        mov      eax, edx
        mov      ecx, str_m_room_name
        call     find_newest_event_of_type          ; content of the newest m.room.name
        test     edx, edx
        jz       .name_lookup_done

        mov      edi, edx                           ; timeline's m.room.name overrides state's

.name_lookup_done:
        test     edi, edi
        jz       .no_name_event

; store content.name
        mov      ebx, edi
        mov      eax, key_name
        call     get_json_key_value                 ; content.name value
        test     edx, edx
        jz       .no_name_event

        mov      esi, [edx + json_value.u_ptr]
        mov      ecx, [edx + json_value.u_length]
        cmp      ecx, ROOM_NAME_MAX_LEN - 1
        jbe      @f
        mov      ecx, ROOM_NAME_MAX_LEN - 1
  @@:
        lea      edi, [ebp + Room.name]
        push     ecx
        rep      movsb
        pop      ecx
        mov      byte [edi], 0
        inc      ecx
        mov      [ebp + Room.name_len], ecx
        jmp      .name_done

.no_name_event:
        cmp      dword [ebp + Room.name_len], 0
        jnz      .name_done

        mov      ecx, [ebp + Room.id_len]
        lea      esi, [ebp + Room.id]
        lea      edi, [ebp + Room.name]
        push     ecx
        rep      movsb
        pop      ecx
        mov      byte [edi], 0
        inc      ecx
        mov      [ebp + Room.name_len], ecx

.name_done:
        pop      ebx

; messages
        mov      dword [ebp + Room.msg_array], 0
        mov      dword [ebp + Room.msg_count], 0

        mov      eax, key_timeline
        call     get_json_key_value                         ; room.timeline
        test     edx, edx
        jz       .messages_done

        mov      ebx, edx
        mov      eax, key_events
        call     get_json_key_value                         ; timeline.events
        test     edx, edx
        jz       .messages_done

        mov      eax, edx
        cmp      dword [eax + json_value.type], json_array
        jne      .messages_done

        mov      ecx, [eax + json_value.u_length]
        test     ecx, ecx
        jz       .messages_done

; allocate message array memory
        push     eax                                        ; events array
        imul     ecx, sizeof.Message
        pusha
        mcall    SF_SYS_MISC, SSF_MEM_ALLOC, ecx
        mov      [ebp + Room.msg_array], eax
        popa
        pop      eax

        mov      ecx, [eax + json_value.u_length]
        mov      esi, [eax + json_value.u_ptr]              ; json_value** (event pointers)
        mov      edi, [ebp + Room.msg_array]

.msg_scan:
        push     ecx esi

        mov      ebx, [esi]                                 ; this event object
        mov      eax, key_type
        call     get_json_key_value                         ; type
        test     edx, edx
        jz       .msg_next

        mov      eax, str_m_room_message
        call     json_cmp_asciiz                            ; message type?
        test     eax, eax
        jz       .msg_next

        mov      eax, key_sender
        call     get_json_key_value                         ; sender

        test     edx, edx
        jz       .msg_next

        mov      eax, [edx + json_value.u_ptr]
        mov      ecx, [edx + json_value.u_length]
        inc      ecx
        mov      [edi + Message.sender_ptr], eax
        mov      [edi + Message.sender_len], ecx

        mov      eax, key_content
        call     get_json_key_value                         ; content
        test     edx, edx
        jz       .msg_next

        mov      ebx, edx
        mov      eax, key_body
        call     get_json_key_value                         ; body
        test     edx, edx
        jz       .msg_next

        mov      eax, [edx + json_value.u_ptr]
        mov      ecx, [edx + json_value.u_length]
        inc      ecx
        mov      [edi + Message.body_ptr], eax
        mov      [edi + Message.body_len], ecx

        add      edi, sizeof.Message                        ; only advance on a full message

.msg_next:
        pop      esi ecx
        add      esi, 4
        dec      ecx
        jnz      .msg_scan

; message count (message is a fixed 16 bytes)
        mov      eax, edi
        sub      eax, [ebp + Room.msg_array]
        shr      eax, 4
        mov      [ebp + Room.msg_count], eax

.messages_done:
        mov      dword [ebp + Room.scroll_offset], 0

.next_room:
        pop      esi
        add      esi, sizeof.json_object_entry
        pop      ecx
        dec      ecx
        jnz      .room_loop

.done:
        xor      eax, eax
        ret

.room_full:
        DEBUGF   1, " . room_array is full, dropping room\n"
        jmp      .next_room

.nothing_to_map:
        DEBUGF   1, " . sync response has an empty rooms.join\n"
        mov      eax, -1
        ret

.bad_shape:
        DEBUGF   1, " . sync response has no rooms.join\n"
        mov      eax, -1
        ret
