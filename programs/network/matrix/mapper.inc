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
; json_mem_alloc ;////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Bump-allocates from the arena passed as user_data.                         ;;
;;----------------------------------------------------------------------------;;
;> IN : [ebp+8]  = size in bytes                                              ;;
;>      [ebp+12] =  0 = leave uninitialised, nonzero = zero-fill              ;;
;>      [ebp+16] = json_arena*                                                ;;
;< OUT: eax = pointer to size bytes, or 0 if the arena is full (ar_full = 1)  ;;
;? Clobbers eax, ebx, ecx, edx, edi.                                          ;;
;;============================================================================;;
align 4
json_mem_alloc:
        push     ebp
        mov      ebp, esp
        push     ebx ecx edx edi

        mov      ecx, [ebp + 8]                         ; size
        add      ecx, 3
        and      ecx, -4                                ; round up to 4
        mov      edx, [ebp + 16]                        ; arena

        mov      ebx, [edx + json_arena.ar_cur]
        mov      eax, ebx                               ; result = old cur
        add      ebx, ecx                               ; new cur = old + size

        cmp      ebx, [edx + json_arena.ar_end]
        ja       .fail

        mov      [edx + json_arena.ar_cur], ebx

        cmp      dword [ebp + 12], 0
        je       .done

        mov      edi, eax
        mov      ecx, [ebp + 8]                         ; original unrounded size
        push     eax
        xor      eax, eax
        cld
        rep      stosb
        pop      eax

.done:
        pop      edi edx ecx ebx
        pop      ebp
        ret

.fail:
        mov      dword [edx + json_arena.ar_full], 1
        xor      eax, eax
        pop      edi edx ecx ebx
        pop      ebp
        ret


;;============================================================================;;
; json_mem_free ;/////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? No-op. The arena is reclaimed in bulk by json_arena_reset before the next  ;;
;? parse, so nothing needs to happen here.                                    ;;
;;============================================================================;;
align 4
json_mem_free:
        ret

;;============================================================================;;
; json_arena_init ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Allocates the arena's backing block once, and populates the context's      ;;
;? json_settings so json_parse_ex routes every allocation through             ;;
;? json_mem_alloc.                                                            ;;
;?                                                                            ;;
;? Idempotent (safe to call multiple times).                                  ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = network_context*                                                ;;
;>      ecx = arena size in bytes                                             ;;
;< OUT: eax = 0 on success, -1 on failure                                     ;;
;? Clobbers eax, edx. Preserves all other registers.                          ;;
;;============================================================================;;

json_arena_init:
        push     ebp esi
        mov      ebp, eax
        mov      esi, ecx                       ; requested size

; check if already initialized
        cmp      dword [ebp + network_context.ctx_arena + json_arena.ar_base], 0
        jne      .already

; allocate the block
        mcall    SF_SYS_MISC, SSF_MEM_ALLOC, esi
        test     eax, eax
        jz       .fail

        mov      [ebp + network_context.ctx_arena + json_arena.ar_base], eax
        mov      [ebp + network_context.ctx_arena + json_arena.ar_cur], eax
        add      eax, esi
        mov      [ebp + network_context.ctx_arena + json_arena.ar_end], eax

; wire settings
        lea      edx, [ebp + network_context.ctx_arena]
        mov      [ebp + network_context.ctx_json_settings + json_settings.max_memory], 0
        mov      [ebp + network_context.ctx_json_settings + json_settings.settings], 0
        mov      [ebp + network_context.ctx_json_settings + json_settings.mem_alloc], json_mem_alloc
        mov      [ebp + network_context.ctx_json_settings + json_settings.mem_free], json_mem_free
        mov      [ebp + network_context.ctx_json_settings + json_settings.user_data], edx
        mov      [ebp + network_context.ctx_json_settings + json_settings.value_extra], 0

.already:
        xor      eax, eax
        pop      esi ebp
        ret

.fail:
        mov      eax, -1
        pop      esi ebp
        ret


;;============================================================================;;
; json_arena_reset ;//////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Rewinds the arena to its start, freeing every allocation made since the    ;;
;? previous reset.                                                            ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = network_context*                                                ;;
;< OUT: none                                                                  ;;
;? Clobbers edx.                                                              ;;
;;============================================================================;;
json_arena_reset:
        mov      edx, [eax + network_context.ctx_arena + json_arena.ar_base]
        mov      [eax + network_context.ctx_arena + json_arena.ar_cur], edx
        mov      dword [eax + network_context.ctx_arena + json_arena.ar_full], 0
        ret


;;============================================================================;;
; add_member ;////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Adds or updates a member mapping.                                          ;;
;;============================================================================;;
struct add_member_locals
        target          dd ?            ; Member*
ends

add_member:
        push    ebp
        mov     ebp, esp
        push    ebx ecx edx esi edi
        sub     esp, sizeof.add_member_locals

        virtual at esp
          aml add_member_locals
        end virtual

; guard against oversized strings
        cmp     dword [map_mxid_len], MEMBER_STR_MAX - 1
        ja      .done
        cmp     dword [map_name_len], MEMBER_STR_MAX - 1
        ja      .done
        cmp     dword [map_mxid_len], 0
        je      .done
        cmp     dword [map_name_len], 0
        je      .done

; search for existing MXID
        mov     esi, member_table
        mov     ecx, MEMBER_CAPACITY

.search:
        cmp     dword [esi + Member.used], 0
        jz      .search_next

        mov     eax, [map_mxid_len]
        cmp     [esi + Member.mxid_len], eax
        jne     .search_next

        push    esi ecx
        lea     edi, [esi + Member.mxid]
        mov     esi, [map_mxid_ptr]
        mov     ecx, eax
        cld
        repe    cmpsb
        pop     ecx esi
        jne     .search_next

; overwrite the name
        mov     [aml.target], esi
        jmp     .write_name

.search_next:
        add     esi, sizeof.Member
        dec     ecx
        jnz     .search

; find first free slot
        mov     esi, member_table
        mov     ecx, MEMBER_CAPACITY

.find_free:
        cmp     dword [esi + Member.used], 0
        jz      .use_free
        add     esi, sizeof.Member
        dec     ecx
        jnz     .find_free
        jmp     .done                           ; table full

.use_free:
        mov     dword [esi + Member.used], 1
        mov     [aml.target], esi

; write MXID
        mov     edi, [aml.target]
        mov     ecx, [map_mxid_len]
        mov     [edi + Member.mxid_len], ecx
        mov     esi, [map_mxid_ptr]
        lea     ebx, [edi + Member.mxid]
        push    edi
        mov     edi, ebx
        cld
        rep     movsb
        mov     byte [edi], 0
        pop     edi

.write_name:
        mov     edi, [aml.target]
        mov     ecx, [map_name_len]
        mov     [edi + Member.name_len], ecx
        mov     esi, [map_name_ptr]
        lea     ebx, [edi + Member.name]
        push    edi
        mov     edi, ebx
        cld
        rep     movsb
        mov     byte [edi], 0
        pop     edi

.done:
        add     esp, sizeof.add_member_locals
        pop     edi esi edx ecx ebx
        pop     ebp
        ret


;;============================================================================;;
; find_member ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Looks up a member by MXID in the global table.                             ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = MXID ptr                                                        ;;
;>      ecx = MXID length (excluding NUL)                                     ;;
;< OUT: eax = Member* on success, 0 if not found                              ;;
;;============================================================================;;
find_member:
        push    ebx ecx edx esi edi

        mov     edi, esi
        mov     edx, ecx

        mov     esi, member_table
        mov     ecx, MEMBER_CAPACITY

.scan:
        cmp     dword [esi + Member.used], 0
        jz      .next
        cmp     [esi + Member.mxid_len], edx
        jne     .next

        push    esi ecx
        lea     esi, [esi + Member.mxid]
        mov     ecx, edx
        cld
        repe    cmpsb
        pop     ecx esi
        jne     .next

        mov     eax, esi
        pop     edi esi edx ecx ebx
        ret

.next:
        add     esi, sizeof.Member
        dec     ecx
        jnz     .scan

        xor     eax, eax
        pop     edi esi edx ecx ebx
        ret


;;============================================================================;;
; map_member_events ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Scans a state.events array for m.room.member events, and adds them to the  ;;
;? global member table.                                                       ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = json_value* (state.events array)                                ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
map_member_events:
        push    ebx ecx edx esi edi ebp

        cmp     dword [eax + json_value.type], json_array
        jne     .done

        mov     ecx, [eax + json_value.u_length]
        test    ecx, ecx
        jz      .done

        mov     esi, [eax + json_value.u_ptr]

.event_loop:
        push    ecx esi

        mov     ebx, [esi]                              ; event object

; type == "m.room.member" ?
        mov     eax, key_type
        call    get_json_key_value
        test    edx, edx
        jz      .next

        mov     eax, str_m_room_member
        call    json_cmp_asciiz
        test    eax, eax
        jz      .next

; get state_key (the MXID)
        mov     ebx, [esi]
        mov     eax, key_state_key
        call    get_json_string
        test    edx, edx
        jz      .next

        mov     eax, [edx + json_value.u_ptr]
        mov     [map_mxid_ptr], eax
        mov     eax, [edx + json_value.u_length]
        mov     [map_mxid_len], eax

; get content
        mov     ebx, [esi]
        mov     eax, key_content
        call    get_json_key_value
        test    edx, edx
        jz      .next

        mov     ebx, edx
        mov     eax, key_displayname
        call    get_json_string
        test    edx, edx
        jz      .next

; get displayname value
        mov     eax, [edx + json_value.u_ptr]
        mov     [map_name_ptr], eax
        mov     eax, [edx + json_value.u_length]
        mov     [map_name_len], eax

        call    add_member

.next:
        pop     esi ecx
        add     esi, 4
        dec     ecx
        jnz     .event_loop

.done:
        pop     ebp edi esi edx ecx ebx
        ret


;;============================================================================;;
; get_json_key_value ;////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Gets the value for a given key in a JSON object.                           ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = json_value* (must be type json_object), eax = key name pointer  ;;
;< OUT: edx = json_value* for that key's value, or 0 if not found             ;;
;? The value's type is not checked. To read a scalar, use get_json_string or  ;;
;? get_json_integer instead.                                                  ;;
;;============================================================================;;
get_json_key_value:
        push     ecx esi edi eax ebx

        cmp      dword [ebx + json_value.type], json_object
        jne      .not_found

        mov      ecx, [ebx + json_value.u_length]       ; number of keys
        test     ecx, ecx
        jz       .not_found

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

.not_found:
        pop      ebx eax edi esi ecx
        xor      edx, edx
        ret

.match:
        pop      eax
        mov      edx, [esi + json_object_entry.value]
        pop      ebx eax edi esi ecx
        ret


;;============================================================================;;
; get_json_string ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Gets the value for a given key, only if it is a json_string.               ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = json_value* (json_object)                                       ;;
;>      eax = key name pointer                                                ;;
;< OUT: edx = json_value* (json_string), or 0 if missing or another type      ;;
;;============================================================================;;
get_json_string:
        call     get_json_key_value
        test     edx, edx
        jz       .done
        cmp      dword [edx + json_value.type], json_string
        je       .done
        xor      edx, edx
.done:
        ret


;;============================================================================;;
; get_json_integer ;//////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Gets the value for a given key, only if it is a json_integer.              ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = json_value* (json_object)                                       ;;
;>      eax = key name pointer                                                ;;
;< OUT: edx = json_value* (json_integer), or 0 if missing or another type     ;;
;;============================================================================;;
get_json_integer:
        call     get_json_key_value
        test     edx, edx
        jz       .done
        cmp      dword [edx + json_value.type], json_integer
        je       .done
        xor      edx, edx
.done:
        ret


;;============================================================================;;
; get_bundled_edit_body ;/////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Reads the server-bundled edit.                                             ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = event object (json_value* of type json_object)                  ;;
;< OUT: eax = body pointer, 0 if no bundled edit                              ;;
;<      ecx = body length                                                     ;;
;<      [bundled_edit_ts] = the edit's ts, or 0 if no bundled edit            ;;
;;============================================================================;;
get_bundled_edit_body:
        push    ebx edx

        mov     dword [bundled_edit_ts], 0

        mov     eax, key_unsigned
        call    get_json_key_value
        test    edx, edx
        jz      .none

        mov     ebx, edx
        mov     eax, key_m_relations
        call    get_json_key_value
        test    edx, edx
        jz      .none

        mov     ebx, edx
        mov     eax, str_m_replace
        call    get_json_key_value
        test    edx, edx
        jz      .none

        mov     [bundled_replace_obj], edx      ; save m.replace object

; extract origin_server_ts
        mov     ebx, edx
        mov     eax, key_origin_server_ts
        call    get_json_integer
        test    edx, edx
        jz      .none
        mov     eax, [edx + json_value.u_length]
        mov     ecx, [edx + json_value.u_ptr]
        push    eax
        mov     eax, ecx
        xor     edx, edx
        mov     ecx, 1000                       ; convert ms to seconds
        div     ecx
        pop     eax
        div     ecx
        mov     [bundled_edit_ts], eax

; now read the bundled body
        mov     ebx, [bundled_replace_obj]
        mov     eax, key_content
        call    get_json_key_value
        test    edx, edx
        jz      .none

        mov     ebx, edx
        mov     eax, key_new_content
        call    get_json_key_value
        test    edx, edx
        jz      .none

        mov     ebx, edx
        mov     eax, key_body
        call    get_json_string
        test    edx, edx
        jz      .none

        mov     eax, [edx + json_value.u_ptr]
        mov     ecx, [edx + json_value.u_length]
        pop     edx ebx
        ret

.none:
        xor     eax, eax
        xor     ecx, ecx
        pop     edx ebx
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
; room_is_encrypted ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Checks a /sync room object for an m.room.encryption event, in its state or ;;
;? in its timeline.                                                           ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = json_value* (the room object)                                   ;;
;< OUT: eax = 1 if the room is encrypted, 0 otherwise                         ;;
;? Clobbers ecx, edx.                                                         ;;
;;============================================================================;;
room_is_encrypted:
        push     ebx esi
        mov      esi, ebx

        mov      eax, key_state
        call     get_json_key_value
        test     edx, edx
        jz       .check_timeline

        mov      ebx, edx
        mov      eax, key_events
        call     get_json_key_value
        test     edx, edx
        jz       .check_timeline

        mov      eax, edx
        mov      ecx, str_m_room_encryption
        call     find_newest_event_of_type
        test     edx, edx
        jnz      .encrypted

.check_timeline:
        mov      ebx, esi
        mov      eax, key_timeline
        call     get_json_key_value
        test     edx, edx
        jz       .not_encrypted

        mov      ebx, edx
        mov      eax, key_events
        call     get_json_key_value
        test     edx, edx
        jz       .not_encrypted

        mov      eax, edx
        mov      ecx, str_m_room_encryption
        call     find_newest_event_of_type
        test     edx, edx
        jnz      .encrypted

.not_encrypted:
        xor      eax, eax
        pop      esi ebx
        ret

.encrypted:
        mov      eax, 1
        pop      esi ebx
        ret


;;============================================================================;;
; is_known_encrypted_room ;///////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Checks whether a room was already dropped for being encrypted.             ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = pointer to ASCIIZ room ID                                       ;;
;< OUT: eax = 1 if it was, 0 otherwise                                        ;;
;;============================================================================;;
is_known_encrypted_room:
        push     ecx edx esi edi ebp
        mov      edi, eax                           ; the ID we are looking for
        mov      esi, encrypted_room_ids
        mov      ecx, [encrypted_room_count]
        test     ecx, ecx
        jz       .not_found

.id_scan:
        mov      ebp, esi
        mov      edx, edi                           ; restart the comparison

.strcmp:
        mov      al, byte [edx]
        cmp      al, byte [ebp]
        jne      .next_id
        test     al, al
        jz       .found
        inc      edx
        inc      ebp
        jmp      .strcmp

.next_id:
        add      esi, ROOM_ID_MAX_LEN
        dec      ecx
        jnz      .id_scan

.not_found:
        xor      eax, eax
        pop      ebp edi esi edx ecx
        ret

.found:
        mov      eax, 1
        pop      ebp edi esi edx ecx
        ret


;;============================================================================;;
; remember_encrypted_room ;///////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Adds a room ID to the list of rooms dropped for being encrypted. Does      ;;
;? nothing if the list is full or the ID is too long to store.                ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = pointer to ASCIIZ room ID                                       ;;
;< OUT: none                                                                  ;;
;? Preserves all registers.                                                   ;;
;;============================================================================;;
remember_encrypted_room:
        pusha
        mov      esi, eax

        call     strlen_asciiz
        cmp      eax, ROOM_ID_MAX_LEN - 1
        ja       .done

        mov      ecx, [encrypted_room_count]
        cmp      ecx, ENCRYPTED_ROOM_CAPACITY
        jae      .done

        imul     edi, ecx, ROOM_ID_MAX_LEN
        add      edi, encrypted_room_ids
        call     copy_asciiz
        inc      dword [encrypted_room_count]

.done:
        popa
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
; find_message_by_event_id ;//////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Finds a message in a room's message list by its event_id, using a          ;;
;? linear scan.                                                               ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Room*.                                                          ;;
;>      eax = pointer to ASCIIZ event_id                                      ;;
;< OUT: ebx = Message* if found, else 0                                       ;;
;;============================================================================;;
find_message_by_event_id:
        push     ecx esi edi ebp
        mov      edi, eax                            ; the event_id
        mov      esi, [ebx + Room.msg_array]
        mov      ecx, [ebx + Room.msg_count]
        test     ecx, ecx
        jz       .not_found

.msg_scan:
        lea      ebp, [esi + Message.event_id]
        mov      edx, edi                            ; restart the comparison

.strcmp:
        mov      al, byte [edx]
        cmp      al, byte [ebp]
        jne      .next_msg
        test     al, al
        jz       .found
        inc      edx
        inc      ebp
        jmp      .strcmp

.next_msg:
        add      esi, sizeof.Message
        dec      ecx
        jnz      .msg_scan

.not_found:
        xor      ebx, ebx
        pop      ebp edi esi ecx
        ret

.found:
        mov      ebx, esi
        pop      ebp edi esi ecx
        ret


;;============================================================================;;
; replace_message_body ;//////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Replaces a message body while preserving its sender and array position.    ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Message*                                                        ;;
;>      esi = body pointer                                                    ;;
;>      ecx = body length                                                     ;;
;>      edx = flags to set                                                    ;;
;< OUT: eax = 0 on success, -1 on allocation failure                          ;;
;;============================================================================;;
struct replace_locals
        replace_target  dd ?
        replace_body    dd ?
        replace_length  dd ?
        replace_flags   dd ?
        replace_block   dd ?
ends

replace_message_body:
        push     ebp
        mov      ebp, esp
        push     ebx ecx edx esi edi
        sub      esp, sizeof.replace_locals

        virtual at esp
          replace_frame replace_locals
        end virtual

        mov      [replace_frame.replace_target], ebx
        mov      [replace_frame.replace_body], esi
        mov      [replace_frame.replace_length], ecx
        mov      [replace_frame.replace_flags], edx

; allocate one replacement block: sender + NUL + new body + NUL
        mov      ecx, [ebx + Message.sender_len]
        add      ecx, [replace_frame.replace_length]
        add      ecx, 1
        mov      eax, ecx
        cld
        mcall    SF_SYS_MISC, SSF_MEM_ALLOC, eax
        test     eax, eax
        jz       .fail
        mov      [replace_frame.replace_block], eax

; copy the sender into the new block
        mov      esi, [replace_frame.replace_target]
        mov      edx, [esi + Message.sender_ptr]
        mov      edi, [replace_frame.replace_block]
        mov      ecx, [esi + Message.sender_len]
        mov      esi, edx
        rep      movsb

; copy the replacement body
        mov      esi, [replace_frame.replace_body]
        mov      ecx, [replace_frame.replace_length]
        rep      movsb
        mov      byte [edi], 0

; free the old block
        mov      esi, [replace_frame.replace_target]
        mov      edx, [esi + Message.sender_ptr]
        mcall    SF_SYS_MISC, SSF_MEM_FREE, edx

; update text pointers, length, and flags without moving the message slot
        mov      esi, [replace_frame.replace_target]
        mov      eax, [replace_frame.replace_block]
        mov      [esi + Message.sender_ptr], eax
        mov      [esi + Message.body_ptr], eax
        mov      edx, [esi + Message.sender_len]
        add      [esi + Message.body_ptr], edx
        mov      eax, [replace_frame.replace_length]
        inc      eax
        mov      [esi + Message.body_len], eax
        mov      eax, [replace_frame.replace_flags]
        or       [esi + Message.flags], eax
        xor      eax, eax
        jmp      .done

.fail:
        mov      eax, -1

.done:
        add      esp, sizeof.replace_locals
        pop      edi esi edx ecx ebx
        pop      ebp
        ret


;;============================================================================;;
; mark_message_deleted ;//////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Replaces a message's text block with the deleted-message placeholder.      ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Message*                                                        ;;
;< OUT: eax = 0 on success, -1 on allocation failure                          ;;
;;============================================================================;;
mark_message_deleted:
        mov      esi, str_message_deleted
        mov      ecx, str_message_deleted.size
        mov      edx, MESSAGE_FLAG_DELETED
        jmp      replace_message_body



;;============================================================================;;
; room_grow_array ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Doubles a room's message array capacity, if needed.                        ;;
;-----------------------------------------------------------------------------;;
;> IN : ebx = Room*                                                           ;;
;< OUT: eax = 0 on success, -1 on failure                                     ;;
;;============================================================================;;
room_grow_array:
        push    ebp
        mov     ebp, ebx                                ; ebp = Room*
        push    ebx ecx edx esi edi

        mov     eax, [ebp + Room.msg_capacity]
        test    eax, eax
        jnz     .double
        mov     eax, MSG_ARRAY_INITIAL_CAPACITY
        jmp     .have_new_capacity

.double:
        shl     eax, 1

.have_new_capacity:
        push    eax                                     ; save new capacity

        mov     ecx, eax
        imul    ecx, sizeof.Message
        mcall   SF_SYS_MISC, SSF_MEM_ALLOC, ecx
        test    eax, eax
        jz      .alloc_fail

        push    eax                                     ; new array

; copy existing messages into the new array
        mov     edx, [ebp + Room.msg_count]
        test    edx, edx
        jz      .nothing_to_copy

        imul    edx, sizeof.Message
        mov     esi, [ebp + Room.msg_array]
        mov     edi, [esp]                              ; new array
        mov     ecx, edx
        cld
        rep     movsb

.nothing_to_copy:
        mov     esi, [ebp + Room.msg_array]
        test    esi, esi
        jz      .no_old_array
        mcall   SF_SYS_MISC, SSF_MEM_FREE, esi

.no_old_array:
        pop     eax                                     ; new array
        mov     [ebp + Room.msg_array], eax
        pop     eax                                     ; new capacity
        mov     [ebp + Room.msg_capacity], eax
        xor     eax, eax
        jmp     .done

.alloc_fail:
        pop     eax                                     ; discard saved capacity
        mov     eax, -1

.done:
        pop     edi esi edx ecx ebx
        pop     ebp
        ret



;;============================================================================;;
; append_message_to_room ;////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Appends one message to a room's message list.                              ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Room*                                                           ;;
;>      esi = Message*                                                        ;;
;< OUT: eax = 0 on success, -1 on failure                                     ;;
;;----------------------------------------------------------------------------;;
;< All registers are preserved except eax.                                    ;;
;;============================================================================;;
struct append_locals
        room            dd ?    ; Room*
        src             dd ?    ; Message*
        sender_len      dd ?    ; raw sender byte count (no NUL)
        body_len        dd ?    ; raw body byte count (no NUL)
        text_block      dd ?    ; sender + NUL + body + NUL (for now)
ends

append_message_to_room:
        push     ebp
        mov      ebp, esp
        push     ebx ecx edx esi edi
        sub      esp, sizeof.append_locals

        virtual at ebp - (5*4) - sizeof.append_locals
          append_frame append_locals
        end virtual

        mov      [append_frame.room], ebx
        mov      [append_frame.src], esi

        mov      eax, [esi + Message.sender_len]
        mov      [append_frame.sender_len], eax
        mov      eax, [esi + Message.body_len]
        mov      [append_frame.body_len], eax

; text block
        mov      ecx, [append_frame.sender_len]
        add      ecx, [append_frame.body_len]
        add      ecx, 2                                 ; two NULs
        mcall    SF_SYS_MISC, SSF_MEM_ALLOC, ecx
        test     eax, eax
        jz       .fail
        mov      [append_frame.text_block], eax

        cld
        mov      edi, eax
        mov      esi, [append_frame.src]
        mov      esi, [esi + Message.sender_ptr]
        mov      ecx, [append_frame.sender_len]
        rep      movsb
        mov      byte [edi], 0
        inc      edi

        mov      esi, [append_frame.src]
        mov      esi, [esi + Message.body_ptr]
        mov      ecx, [append_frame.body_len]
        rep      movsb
        mov      byte [edi], 0

; message array
        mov      ebx, [append_frame.room]
        mov      eax, [ebx + Room.msg_count]
        cmp      eax, [ebx + Room.msg_capacity]
        jb       .have_capacity                         ; enough capacity in the array already 

        call     room_grow_array
        test     eax, eax
        jz       .have_capacity
        jmp      .fail_free_text                        ; failed to grow so just free the text block

.have_capacity:
        mov      ebx, [append_frame.room]
        mov      eax, [ebx + Room.msg_count]
        imul     eax, sizeof.Message
        add      eax, [ebx + Room.msg_array]            ; pointer to the next free msg slot

; sender
        mov      ecx, [append_frame.text_block]
        mov      [eax + Message.sender_ptr], ecx
        mov      edx, [append_frame.sender_len]
        inc      edx
        mov      [eax + Message.sender_len], edx        ; includes NUL

; body
        add      ecx, edx
        mov      [eax + Message.body_ptr], ecx
        mov      edx, [append_frame.body_len]
        inc      edx
        mov      [eax + Message.body_len], edx          ; includes NUL

; event id
        mov      esi, [append_frame.src]
        lea      esi, [esi + Message.event_id]
        lea      edi, [eax + Message.event_id]
        call     copy_asciiz
        mov      esi, [append_frame.src]
        mov      esi, [esi + Message.flags]
        mov      [eax + Message.flags], esi

; origin_server_ts
        mov      esi, [append_frame.src]
        mov      esi, [esi + Message.origin_ts]
        mov      [eax + Message.origin_ts], esi

        mov      esi, [append_frame.src]
        mov      esi, [esi + Message.edit_ts]
        mov      [eax + Message.edit_ts], esi

        inc      dword [ebx + Room.msg_count]

        xor      eax, eax
        jmp      .done

.fail_free_text:
        DEBUGF   1, " !Error: could not append message to room\n"
        mov      ecx, [append_frame.text_block]
        mcall    SF_SYS_MISC, SSF_MEM_FREE, ecx

.fail:
        mov      eax, -1

.done:
        add      esp, sizeof.append_locals
        pop      edi esi edx ecx ebx
        pop      ebp
        ret



;;============================================================================;;
; prepend_message_to_room ;///////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Prepends one message to the front of a room's message list.                ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Room*                                                           ;;
;>      esi = Message*                                                        ;;
;< OUT: eax = 0 on success, -1 on failure                                     ;;
;;============================================================================;;
struct prepend_locals
        room            dd ?
        src             dd ?
        sender_len      dd ?
        body_len        dd ?
        text_block      dd ?
ends

prepend_message_to_room:
        push     ebp
        mov      ebp, esp
        push     ebx ecx edx esi edi
        sub      esp, sizeof.prepend_locals

        virtual at ebp - (5*4) - sizeof.prepend_locals
          prepend_frame prepend_locals
        end virtual

        mov      [prepend_frame.room], ebx
        mov      [prepend_frame.src], esi

        mov      eax, [esi + Message.sender_len]
        mov      [prepend_frame.sender_len], eax
        mov      eax, [esi + Message.body_len]
        mov      [prepend_frame.body_len], eax

; allocate text block (sender + NUL + body + NUL)
        mov      ecx, [prepend_frame.sender_len]
        add      ecx, [prepend_frame.body_len]
        add      ecx, 2
        mcall    SF_SYS_MISC, SSF_MEM_ALLOC, ecx
        test     eax, eax
        jz       .fail
        mov      [prepend_frame.text_block], eax

        cld
        mov      edi, eax
        mov      esi, [prepend_frame.src]
        mov      esi, [esi + Message.sender_ptr]
        mov      ecx, [prepend_frame.sender_len]
        rep      movsb
        mov      byte [edi], 0
        inc      edi

        mov      esi, [prepend_frame.src]
        mov      esi, [esi + Message.body_ptr]
        mov      ecx, [prepend_frame.body_len]
        rep      movsb
        mov      byte [edi], 0

; ensure capacity
        mov      ebx, [prepend_frame.room]
        mov      eax, [ebx + Room.msg_count]
        cmp      eax, [ebx + Room.msg_capacity]
        jb       .have_capacity

        call     room_grow_array
        test     eax, eax
        jz       .have_capacity
        jmp      .fail_free_text

.have_capacity:
; shift existing entries up by one slot (backward copy to avoid overwrite)
        mov      ebx, [prepend_frame.room]
        mov      ecx, [ebx + Room.msg_count]
        test     ecx, ecx
        jz       .write_new

; esi: last byte of message [n-1]
; edi: last byte of message [n]
        mov      eax, ecx
        imul     eax, sizeof.Message                    ; N bytes to move

        mov      esi, [ebx + Room.msg_array]
        add      esi, eax
        dec      esi                                    ; &array[n] - 1

        mov      edi, esi
        add      edi, sizeof.Message

        mov      ecx, eax
        std
        rep      movsb
        cld

.write_new:
; write the new message at slot 0
        mov      ebx, [prepend_frame.room]
        mov      eax, [ebx + Room.msg_array]

; sender
        mov      ecx, [prepend_frame.text_block]
        mov      [eax + Message.sender_ptr], ecx
        mov      edx, [prepend_frame.sender_len]
        inc      edx
        mov      [eax + Message.sender_len], edx

; body
        add      ecx, edx
        mov      [eax + Message.body_ptr], ecx
        mov      edx, [prepend_frame.body_len]
        inc      edx
        mov      [eax + Message.body_len], edx

; event id
        mov      esi, [prepend_frame.src]
        lea      esi, [esi + Message.event_id]
        lea      edi, [eax + Message.event_id]
        call     copy_asciiz
        mov      esi, [prepend_frame.src]
        mov      esi, [esi + Message.flags]
        mov      [eax + Message.flags], esi

; origin_server_ts
        mov      esi, [prepend_frame.src]
        mov      esi, [esi + Message.origin_ts]
        mov      [eax + Message.origin_ts], esi

        mov      esi, [append_frame.src]
        mov      esi, [esi + Message.edit_ts]
        mov      [eax + Message.edit_ts], esi

        inc      dword [ebx + Room.msg_count]

        xor      eax, eax
        jmp      .done

.fail_free_text:
        mov      ecx, [prepend_frame.text_block]
        mcall    SF_SYS_MISC, SSF_MEM_FREE, ecx

.fail:
        mov      eax, -1

.done:
        add      esp, sizeof.prepend_locals
        pop      edi esi edx ecx ebx
        pop      ebp
        ret



;;============================================================================;;
; apply_matrix_event ;////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Applies one Matrix event to a room's message list. Handles redactions,     ;;
;? edits (m.replace), and plain m.room.message events.                        ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Room*                                                           ;;
;>      edx = json_value* (the event object)                                  ;;
;>      edi = scratch buffer                                                  ;;
;>      esi = mode: 0 = append, 1 = prepend                                   ;;
;< OUT: eax = 0 on success, -1 on failure                                     ;;
;? Clobbers eax, ecx, edx. Preserves ebx, esi, edi, ebp.                      ;;
;;============================================================================;;
apply_matrix_event:
        push    ebx ecx edx esi edi

        mov     [aev_room], ebx
        mov     [aev_event], edx
        mov     [aev_scratch], edi
        mov     [aev_mode], esi

; get event type
        mov     ebx, edx
        mov     eax, key_type
        call    get_json_key_value
        test    edx, edx
        jz      .done

; redaction?
        mov     eax, str_m_room_redaction
        call    json_cmp_asciiz
        test    eax, eax
        jnz     .redaction

; re-fetch type
        mov     ebx, [aev_event]
        mov     eax, key_type
        call    get_json_key_value
        test    edx, edx
        jz      .done

; m.room.message?
        mov     eax, str_m_room_message
        call    json_cmp_asciiz
        test    eax, eax
        jz      .done                                   ; not a message, ignore

; handles replace event
        mov     ebx, [aev_event]
        mov     eax, key_content
        call    get_json_key_value                      ; content
        test    edx, edx
        jz      .new_message

        mov     ebx, edx
        mov     eax, key_relates_to                     ; content.m.relates_to
        call    get_json_key_value
        test    edx, edx
        jz      .new_message

        mov     ebx, edx
        mov     eax, key_rel_type
        call    get_json_key_value                      ; rel_type
        test    edx, edx
        jz      .new_message

        mov     eax, str_m_replace
        call    json_cmp_asciiz
        test    eax, eax
        jz      .new_message

        cmp     dword [pag_edit_pass], 1                ; first pass ?
        je      .done

; --- edit path ---
        mov     ebx, [aev_event]
        mov     eax, key_content
        call    get_json_key_value
        test    edx, edx
        jz      .done
        mov     ebx, edx
        mov     eax, key_relates_to
        call    get_json_key_value
        test    edx, edx
        jz      .done
        mov     ebx, edx
        mov     eax, key_event_id
        call    get_json_string                         ; target event_id
        test    edx, edx
        jz      .done

        mov     ecx, [edx + json_value.u_length]
        cmp     ecx, EVENT_ID_MAX_LEN - 1
        ja      .done
        mov     esi, [edx + json_value.u_ptr]
        mov     edi, [aev_scratch]
        rep     movsb
        mov     byte [edi], 0

        mov     ebx, [aev_room]
        mov     eax, [aev_scratch]
        call    find_message_by_event_id
        test    ebx, ebx
        jz      .done

        push    ebx                                     ; save target Message*

; only the original sender may edit a message
        mov     ebx, [aev_event]
        mov     eax, key_sender
        call    get_json_string
        test    edx, edx
        jz      .edit_drop
        mov     ebx, [esp]                              ; target Message*
        mov     ecx, [edx + json_value.u_length]
        inc     ecx                                     ; sender_len includes the NUL
        cmp     ecx, [ebx + Message.sender_len]
        jne     .edit_drop
        dec     ecx
        mov     esi, [edx + json_value.u_ptr]
        mov     edi, [ebx + Message.sender_ptr]
        repe    cmpsb
        jne     .edit_drop

; extract the edit's origin_server_ts
        mov     ebx, [aev_event]
        mov     eax, key_origin_server_ts
        call    get_json_integer
        test    edx, edx
        jz      .edit_drop
        mov     eax, [edx + json_value.u_length]
        mov     ecx, [edx + json_value.u_ptr]
        push    eax
        mov     eax, ecx
        xor     edx, edx
        mov     ecx, 1000
        div     ecx
        pop     eax
        div     ecx                                     ; eax = edit_ts (seconds)

; check against the target's existing edit_ts
        mov     ebx, [esp]                              ; target Message*
        cmp     [ebx + Message.edit_ts], eax
        jge     .edit_drop                              ; existing >= new? skip

; store the new edit_ts
        mov     [ebx + Message.edit_ts], eax

; get the edit's new body
        mov     ebx, [aev_event]
        mov     eax, key_content
        call    get_json_key_value
        test    edx, edx
        jz      .edit_drop
        mov     ebx, edx
        mov     eax, key_new_content
        call    get_json_key_value                      ; content.m.new_content
        test    edx, edx
        jz      .edit_drop
        mov     ebx, edx
        mov     eax, key_body
        call    get_json_string                         ; m.new_content.body
        test    edx, edx
        jz      .edit_drop

        mov     esi, [edx + json_value.u_ptr]
        mov     ecx, [edx + json_value.u_length]
        mov     edx, MESSAGE_FLAG_EDITED
        pop     ebx
        call    replace_message_body
        jmp     .done

.edit_drop:
        pop     ebx
        jmp     .done

; --- redaction path ---
.redaction:
        cmp     dword [pag_edit_pass], 1                ; first pass?
        je      .done

        mov     ebx, [aev_event]
        mov     eax, key_content
        call    get_json_key_value
        test    edx, edx
        jz      .redaction_top

        mov     ebx, edx
        mov     eax, key_redacts
        call    get_json_string                         ; content.redacts
        test    edx, edx
        jnz     .redaction_found

.redaction_top:
        mov     ebx, [aev_event]
        mov     eax, key_redacts
        call    get_json_string
        test    edx, edx
        jz      .done

.redaction_found:
        mov     ecx, [edx + json_value.u_length]
        cmp     ecx, EVENT_ID_MAX_LEN - 1
        ja      .done
        mov     esi, [edx + json_value.u_ptr]
        mov     edi, [aev_scratch]
        rep     movsb
        mov     byte [edi], 0

        mov     ebx, [aev_room]
        mov     eax, [aev_scratch]
        call    find_message_by_event_id
        test    ebx, ebx
        jz      .done

        call    mark_message_deleted
        jmp     .done

; --- new message path ---
.new_message:
        cmp     dword [pag_edit_pass], 2                ; second pass?
        je      .done

        mov     ebx, [aev_event]
        mov     eax, key_event_id
        call    get_json_string
        test    edx, edx
        jz      .done

        mov     ecx, [edx + json_value.u_length]
        cmp     ecx, EVENT_ID_MAX_LEN - 1
        ja      .done
        mov     esi, [edx + json_value.u_ptr]
        mov     edi, [aev_scratch]
        rep     movsb
        mov     byte [edi], 0

; extract origin_server_ts (low 32 bits)
        mov     ebx, [aev_event]
        mov     eax, key_origin_server_ts
        call    get_json_integer
        test    edx, edx
        jz      .no_ts

        mov     eax, [edx + json_value.u_length]        ; low 32 bits of ms
        mov     ecx, [edx + json_value.u_ptr]           ; high 32 bits of ms

; convert to seconds
        push    eax
        mov     eax, ecx
        xor     edx, edx
        mov     ecx, 1000
        div     ecx                                     ; eax = high/1000, edx = high%1000
        pop     eax
        div     ecx                                     ; eax = seconds

        mov     [msg_origin_ts], eax
        jmp     .have_ts

.no_ts:
        mov     dword [msg_origin_ts], 0

.have_ts:
; timezone detection only for fresh events
        cmp     dword [aev_mode], 0             ; append mode?
        jne     .skip_tz

; detect the timezone
        mov     eax, [msg_origin_ts]
        call    tz_detect

.skip_tz:
; dedup
        mov     ebx, [aev_room]
        mov     eax, [aev_scratch]
        call    find_message_by_event_id
        test    ebx, ebx
        jz      .is_new_message

; existing message, just update the origin_server_ts
        mov     eax, [msg_origin_ts]
        mov     [ebx + Message.origin_ts], eax
        jmp     .done

.is_new_message:
; build a source descriptor on the stack
        sub     esp, sizeof.Message

        lea     edi, [esp + Message.event_id]
        mov     esi, [aev_scratch]
        call    copy_asciiz

        mov     eax, [msg_origin_ts]
        mov     [esp + Message.origin_ts], eax
        
        mov     dword [esp + Message.edit_ts], 0

        mov     ebx, [aev_event]
        mov     eax, key_sender
        call    get_json_string                         ; sender
        test    edx, edx
        jz      .msg_drop

        mov     eax, [edx + json_value.u_ptr]
        mov     ecx, [edx + json_value.u_length]
        mov     [esp + Message.sender_ptr], eax
        mov     [esp + Message.sender_len], ecx

; initialize flags to 0
        mov     dword [esp + Message.flags], 0

; try server-bundled edit first
        mov     ebx, [aev_event]
        call    get_bundled_edit_body
        test    eax, eax
        jz      .no_bundled_edit

        mov     [esp + Message.body_ptr], eax
        mov     [esp + Message.body_len], ecx
        or      dword [esp + Message.flags], MESSAGE_FLAG_EDITED
        mov     eax, [bundled_edit_ts]
        mov     [esp + Message.edit_ts], eax
        jmp     .have_body

.no_bundled_edit:
        mov     ebx, [aev_event]
        mov     eax, key_content
        call    get_json_key_value                      ; content
        test    edx, edx
        jz      .msg_drop

        mov     ebx, edx
        mov     eax, key_body
        call    get_json_string                         ; content.body
        test    edx, edx
        jz      .msg_drop

        mov     eax, [edx + json_value.u_ptr]
        mov     ecx, [edx + json_value.u_length]
        mov     [esp + Message.body_ptr], eax
        mov     [esp + Message.body_len], ecx

.have_body:
        mov     esi, esp
        mov     ebx, [aev_room]
        cmp     dword [aev_mode], 0
        jne     .msg_prepend

        call    append_message_to_room
        jmp     .msg_cleanup

.msg_prepend:
        call    prepend_message_to_room
        jmp     .msg_cleanup

.msg_drop:
.msg_cleanup:
        add     esp, sizeof.Message

.done:
        xor     eax, eax
        pop     edi esi edx ecx ebx
        ret



;;============================================================================;;
; map_rooms_from_sync ;///////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Maps data from a /sync response to application-specific structures.        ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = json_value* (root of the full /sync response)                   ;;
;< OUT: eax = 0 on success, -1 if the response has nothing to map             ;;
;;============================================================================;;
map_rooms_from_sync:
        mov      ebx, eax
        mov      eax, key_rooms
        call     get_json_key_value                             ; get 'rooms' object
        test     edx, edx
        jnz      .rooms_found
        jmp      .bad_shape

.rooms_found:
        mov      [map_rooms_all], edx                           ; save 'rooms' object
        mov      ebx, edx

; remove rooms users have left
        mov      eax, key_leave
        call     get_json_key_value                             ; get 'rooms.leave' object
        test     edx, edx
        jz       .no_leaves

        cmp      dword [edx + json_value.type], json_object
        jne      .no_leaves

        mov      esi, [edx + json_value.u_ptr]
        mov      ecx, [edx + json_value.u_length]
        test     ecx, ecx
        jz       .no_leaves

.leave_loop:
        push     ecx esi

        mov      eax, [esi + json_object_entry.name]            ; room id
        call     find_room_by_id
        test     ebx, ebx
        jz       .leave_skip

        DEBUGF   1, " . sync: removing left room %s\n", [esi + json_object_entry.name]
        call     remove_room

.leave_skip:
        pop      esi ecx
        add      esi, sizeof.json_object_entry
        dec      ecx
        jnz      .leave_loop

.no_leaves:
        mov      ebx, [map_rooms_all]
        mov      eax, key_join
        call     get_json_key_value                             ; get 'rooms.join' object
        test     edx, edx
        jnz      .join_found
        jmp      .bad_shape

.join_found:
        mov      eax, edx
        cmp      dword [eax + json_value.type], json_object     ; a json object?
        je       .join_object
        jmp      .bad_shape

.join_object:
        mov      esi, [eax + json_value.u_ptr]                  ; json_object_entry array
        mov      ecx, [eax + json_value.u_length]               ; rooms in this response

        test     ecx, ecx
        jz       .nothing_to_map

.room_loop:
        DEBUGF   1, " . room_loop iter, remaining=%d\n", ecx

        push     ecx esi

; drop encrypted rooms
        mov      eax, [esi + json_object_entry.name]
        call     is_known_encrypted_room
        test     eax, eax
        jnz      .next_room

        mov      ebx, [esi + json_object_entry.value]
        call     room_is_encrypted
        test     eax, eax
        jz       .find_room

; remember the encrypted room so we can drop it later
        mov      eax, [esi + json_object_entry.name]
        call     remember_encrypted_room
        call     find_room_by_id
        test     ebx, ebx
        jz       .next_room

        DEBUGF   1, " . sync: dropping room that became encrypted\n"
        call     remove_room
        jmp      .next_room

.find_room:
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

        mov      [map_room_obj], ebx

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

; a fresh start
        mov      dword [ebp + Room.msg_array], 0
        mov      dword [ebp + Room.msg_count], 0
        mov      dword [ebp + Room.msg_capacity], 0
        mov      dword [ebp + Room.name_len], 0
        mov      dword [ebp + Room.prev_batch_len], 0
        mov      byte  [ebp + Room.prev_batch], 0
        mov      dword [ebp + Room.pag_state], 0
        mov      dword [ebp + Room.topic_len], 0
        mov      dword [ebp + Room.scroll_offset], 0xFFFFFFFF
        jmp      .name_lookup

.have_room:
        mov      ebp, ebx                                       ; the existing slot
        mov      ebx, [esi + json_object_entry.value]           ; this room's object
        mov      [map_room_obj], ebx

.name_lookup:

; snapshot the active room's state
        mov      eax, [ebp + Room.msg_count]
        mov      [sync_pre_msg_count], eax

  @@:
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
        call     get_json_string                    ; content.name value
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

; topic lookup
        mov      ebx, [esp]
        xor      edi, edi

        mov      eax, key_state
        call     get_json_key_value
        test     edx, edx
        jz       .topic_check_timeline

        mov      ebx, edx
        mov      eax, key_events
        call     get_json_key_value
        test     edx, edx
        jz       .topic_check_timeline

        mov      eax, edx
        mov      ecx, str_m_room_topic
        call     find_newest_event_of_type
        mov      edi, edx

.topic_check_timeline:
        mov      ebx, [esp]
        mov      eax, key_timeline
        call     get_json_key_value
        test     edx, edx
        jz       .topic_lookup_done

        mov      ebx, edx
        mov      eax, key_events
        call     get_json_key_value
        test     edx, edx
        jz       .topic_lookup_done

        mov      eax, edx
        mov      ecx, str_m_room_topic
        call     find_newest_event_of_type
        test     edx, edx
        jz       .topic_lookup_done

        mov      edi, edx

.topic_lookup_done:
        test     edi, edi
        jz       .topic_done

        mov      ebx, edi
        mov      eax, key_topic                         ; "topic"
        call     get_json_string
        test     edx, edx
        jz       .topic_done

        mov      esi, [edx + json_value.u_ptr]
        mov      ecx, [edx + json_value.u_length]
        cmp      ecx, ROOM_TOPIC_MAX_LEN - 1
        jbe      @f
        mov      ecx, ROOM_TOPIC_MAX_LEN - 1

  @@:
        lea      edi, [ebp + Room.topic]
        push     ecx
        rep      movsb
        pop      ecx
        mov      byte [edi], 0
        inc      ecx
        mov      [ebp + Room.topic_len], ecx
        DEBUGF   1, " . room topic stored (%d bytes)\n", ecx
        jmp      .topic_persist

.topic_done:
        DEBUGF   1, " . room has no topic\n"
        jmp      .topic_persist

.topic_persist:
        pop      ebx

        push     ebx                            ; keep it

; member display names
        mov      eax, key_state
        call     get_json_key_value             ; room.state
        test     edx, edx
        jz       .members_done

        mov      ebx, edx
        mov      eax, key_events                ; state.events
        call     get_json_key_value
        test     edx, edx
        jz       .members_done

        mov      eax, edx
        call     map_member_events

.members_done:
        pop      ebx                                        ; restore room JSON object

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

        mov      esi, [eax + json_value.u_ptr]              ; json_value** (event pointers)

.msg_scan:
        DEBUGF   1, " . msg_scan iter, remaining=%d\n", ecx

        push     ecx esi

        mov      ebx, ebp                                   ; Room*
        mov      edx, [esi]                                 ; current event object

        lea      edi, [sync_context + network_context.ctx_scratch]
        xor      esi, esi                                   ; mode = APPEND
        call     apply_matrix_event

        pop      esi ecx

        add      esi, 4
        dec      ecx
        jnz      .msg_scan

.messages_done:
; show the newest messages
        mov      eax, [ebp + Room.msg_count]
        cmp      eax, [sync_pre_msg_count]
        jbe      .no_scroll_adjust                      ; no new messages

; if the room had fewer than SCROLL_SLACK_MESSAGES messages, treat as "at bottom"
        mov      ecx, [sync_pre_msg_count]
        cmp      ecx, SCROLL_SLACK_MESSAGES
        jbe      .scroll_room_to_bottom

        sub      ecx, SCROLL_SLACK_MESSAGES
        cmp      [ebp + Room.scroll_offset], ecx
        jae      .scroll_room_to_bottom

        jmp      .no_scroll_adjust

.scroll_room_to_bottom:
; update the active room scroll offset
        cmp      ebp, [active_room_ptr]
        jne      .inactive_room

        mov      dword [chat_scroll_offset], 0x7FFFFFFF
        mov      dword [ebp + Room.scroll_offset], 0x7FFFFFFF
        jmp      .no_scroll_adjust

.inactive_room:
; for inactive rooms, store the sentinel
        mov      dword [ebp + Room.scroll_offset], 0xFFFFFFFF
        jmp      .no_scroll_adjust

.no_scroll_adjust:
; capture timeline.prev_batch
        cmp      dword [ebp + Room.prev_batch_len], 0
        jnz      .next_room                                     ; already have a token

        mov      ebx, [map_room_obj]
        mov      eax, key_timeline
        call     get_json_key_value
        test     edx, edx
        jz       .no_prev_batch

        mov      ebx, edx
        mov      eax, key_prev_batch
        call     get_json_string
        test     edx, edx
        jz       .no_prev_batch

        mov      ecx, [edx + json_value.u_length]
        cmp      ecx, 511
        jbe      @f
        mov      ecx, 511

  @@:
        mov      [ebp + Room.prev_batch_len], ecx
        mov      esi, [edx + json_value.u_ptr]
        lea      edi, [ebp + Room.prev_batch]
        rep      movsb
        mov      byte [edi], 0
        DEBUGF   1, " . room prev_batch stored (%d bytes)\n", [ebp + Room.prev_batch_len]
        jmp      .next_room

.no_prev_batch:
        DEBUGF   1, " . room has no prev_batch\n"

.next_room:
        pop      esi
        add      esi, sizeof.json_object_entry
        pop      ecx
        dec      ecx
        jnz      .room_loop

.done:
        mov      dword [sync_dirty], 1
        mov      dword [sync_dirty_sidebar], 1
        xor      eax, eax
        ret

.room_full:
        DEBUGF   1, " . room_array is full, dropping room\n"
        mov      dword [room_limit_hit], 1
        jmp      .next_room

.nothing_to_map:
        DEBUGF   1, " . map: rooms.join is empty\n"
        mov      dword [sync_dirty], 1
        mov      dword [sync_dirty_sidebar], 1
        mov      eax, -1
        ret

.bad_shape:
        DEBUGF   1, " . map: sync response has no usable rooms.join\n"
        mov      dword [sync_dirty], 1
        mov      dword [sync_dirty_sidebar], 1
        mov      eax, -1
        ret
