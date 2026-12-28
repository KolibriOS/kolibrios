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
;? Clobbers ebx, ecx, edx. Preserves all other registers.                     ;;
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
; json_repair_surrogates ;////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Replaces surrogate escapes that are not part of a pair with \ufffd.        ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = JSON text                                                       ;;
;>      ecx = its length                                                      ;;
;< OUT: eax = how many were replaced                                          ;;
;;============================================================================;;
json_repair_surrogates:
        push     ebx ecx edx esi
        xor      eax, eax
        lea      edx, [esi + ecx]                       ; end of the text

.scan:
        cmp      esi, edx
        jae      .done
        cmp      byte [esi], '\'
        je       .escape
        inc      esi
        jmp      .scan

.escape:
; too close to the end for \uXXXX?
        lea      ecx, [esi + 6]
        cmp      ecx, edx
        ja       .done
        cmp      byte [esi + 1], 'u'
        je       @f
        add      esi, 2
        jmp      .scan

  @@:
        call     .half
        cmp      bl, 1
        jb       .next
        ja       .replace

; a first half: the second one must follow
        lea      ecx, [esi + 12]
        cmp      ecx, edx
        ja       .replace
        cmp      word [esi + 6], '\u'
        jne      .replace
        add      esi, 6
        call     .half
        cmp      bl, 2
        je       .next
        sub      esi, 6

.replace:
        mov      dword [esi + 2], 'fffd'
        inc      eax

.next:
        add      esi, 6
        jmp      .scan

.done:
        pop      esi edx ecx ebx
        ret

; bl = which half of a pair the \uXXXX at esi is: 1, 2, or 0 if neither
.half:
        mov      cx, [esi + 2]
        or       cx, 0x2020                             ; lower case
        xor      ebx, ebx
        cmp      cl, 'd'
        jne      .half_done
        cmp      ch, '8'
        jb       .half_done
        inc      ebx
        cmp      ch, 'c'
        jb       .half_done
        inc      ebx

.half_done:
        ret


;;============================================================================;;
; add_member ;////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Stores a member's display name (map_mxid, map_name) in a room, and grows   ;;
;? the room's array if it is full. An empty name means they have none, a long ;;
;? one is cut. The caller must hold state_lock.                               ;;
;;----------------------------------------------------------------------------;;
;> IN : ebp = Room*                                                           ;;
;>      edx = 1 to replace a name we have, 0 to keep it                       ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
add_member:
        push     eax ebx ecx edx esi edi

; guard against an empty or oversized MXID
        mov      ecx, [map_mxid_len]
        dec      ecx
        cmp      ecx, MEMBER_STR_MAX - 1
        jae      .done

; cut a long name between two characters
        mov      ecx, [map_name_len]
        cmp      ecx, MEMBER_STR_MAX - 1
        jbe      .name_fits
        mov      esi, [map_name_ptr]
        mov      ecx, MEMBER_STR_MAX

.cut:
        dec      ecx
        mov      al, [esi + ecx]
        and      al, 0xC0
        cmp      al, 0x80
        jne      .name_cut
        test     ecx, ecx
        jnz      .cut

.name_cut:
        mov      [map_name_len], ecx

.name_fits:

        mov      eax, ebp
        mov      esi, [map_mxid_ptr]
        mov      ecx, [map_mxid_len]
        call     find_member
        test     eax, eax
        jz       .new
        test     edx, edx
        jz       .done
        mov      ebx, eax
        jmp      .write_name

.new:
        mov      eax, [ebp + Room.member_count]
        cmp      eax, [ebp + Room.member_slots]
        jb       .have_slot

        lea      ecx, [eax + MEMBER_GROW]
        imul     ecx, sizeof.Member
        mcall    SF_SYS_MISC, SSF_MEM_REALLOC, ecx, [ebp + Room.members]
        test     eax, eax
        jz       .done
        mov      [ebp + Room.members], eax
        add      dword [ebp + Room.member_slots], MEMBER_GROW

.have_slot:
        imul     ebx, [ebp + Room.member_count], sizeof.Member
        add      ebx, [ebp + Room.members]
        inc      dword [ebp + Room.member_count]

        mov      ecx, [map_mxid_len]
        mov      [ebx + Member.mxid_len], ecx
        mov      esi, [map_mxid_ptr]
        lea      edi, [ebx + Member.mxid]
        cld
        rep      movsb
        mov      byte [edi], 0

.write_name:
        mov      ecx, [map_name_len]
        mov      [ebx + Member.name_len], ecx
        mov      esi, [map_name_ptr]
        lea      edi, [ebx + Member.name]
        cld
        rep      movsb
        mov      byte [edi], 0

.done:
        pop      edi esi edx ecx ebx eax
        ret


;;============================================================================;;
; find_member ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Looks up a room's member by MXID. The caller must hold state_lock.         ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = Room*                                                           ;;
;>      esi = MXID pointer                                                    ;;
;>      ecx = MXID length (excluding NUL)                                     ;;
;< OUT: eax = Member*, or 0 if not found                                      ;;
;;============================================================================;;
find_member:
        push     ebx edx esi edi
        mov      ebx, [eax + Room.member_count]
        mov      eax, [eax + Room.members]
        mov      edx, esi

.next:
        dec      ebx
        js       .not_found
        cmp      [eax + Member.mxid_len], ecx
        jne      .skip
        push     ecx
        mov      esi, edx
        lea      edi, [eax + Member.mxid]
        cld
        repe     cmpsb
        pop      ecx
        je       .done

.skip:
        add      eax, sizeof.Member
        jmp      .next

.not_found:
        xor      eax, eax

.done:
        pop      edi esi edx ebx
        ret


;;============================================================================;;
; name_is_ambiguous ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Tells whether a member's display name does not say who they are: someone   ;;
;? else in the room has it too, or it looks like another MXID. The caller must;;
;? hold state_lock.                                                           ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = Member*, with a name                                            ;;
;>      edx = Room*                                                           ;;
;< OUT: eax = 1 if so, 0 if not                                               ;;
;;============================================================================;;
name_is_ambiguous:
        push     ebx ecx edx esi edi
        mov      ebx, eax

; is the name their own MXID?
        mov      ecx, [ebx + Member.name_len]
        lea      edi, [ebx + Member.name]
        cmp      ecx, [ebx + Member.mxid_len]
        jne      .find_at
        lea      esi, [ebx + Member.mxid]
        cld
        repe     cmpsb
        je       .no
        mov      ecx, [ebx + Member.name_len]
        lea      edi, [ebx + Member.name]

; "@", one or more characters, ":", one or more characters
.find_at:
        mov      al, '@'
        cld
        repne    scasb
        jne      .others
        dec      ecx
        jle      .others
        inc      edi
        mov      al, ':'
        repne    scasb
        jne      .others
        test     ecx, ecx
        jnz      .yes

.others:
        mov      eax, [edx + Room.members]
        mov      edx, [edx + Room.member_count]

.next:
        dec      edx
        js       .no
        cmp      eax, ebx
        je       .skip
        mov      ecx, [ebx + Member.name_len]
        cmp      [eax + Member.name_len], ecx
        jne      .skip
        lea      esi, [ebx + Member.name]
        lea      edi, [eax + Member.name]
        repe     cmpsb
        je       .yes

.skip:
        add      eax, sizeof.Member
        jmp      .next

.yes:
        mov      eax, 1
        jmp      .done

.no:
        xor      eax, eax

.done:
        pop      edi esi edx ecx ebx
        ret


;;============================================================================;;
; map_member_events ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Stores the display names that an array of events sets with m.room.member   ;;
;? in a room. Someone who joined without a name has none; someone who left    ;;
;? keeps the one they had. The caller must hold state_lock.                   ;;
;? Clobbers eax.                                                              ;;
;;----------------------------------------------------------------------------;;
;> IN : ebp = Room*                                                           ;;
;>      eax = json_value* (array of events)                                   ;;
;>      edx = 1 to replace the names we have, 0 to keep them                  ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
map_member_events:
        push     ebx ecx edx esi edi
        mov      edi, edx

        cmp      dword [eax + json_value.type], json_array
        jne      .done
        mov      ecx, [eax + json_value.u_length]
        mov      esi, [eax + json_value.u_ptr]
        test     ecx, ecx
        jz       .done

.event_loop:
        push     ecx

; type == "m.room.member" ?
        mov      ebx, [esi]                             ; event object
        mov      eax, key_type
        call     get_json_key_value
        test     edx, edx
        jz       .next
        mov      eax, str_m_room_member
        call     json_cmp_asciiz
        test     eax, eax
        jz       .next

; state_key is the MXID
        mov      ebx, [esi]
        mov      eax, key_state_key
        call     get_json_string
        test     edx, edx
        jz       .next
        mov      eax, [edx + json_value.u_ptr]
        mov      [map_mxid_ptr], eax
        mov      eax, [edx + json_value.u_length]
        mov      [map_mxid_len], eax

        mov      ebx, [esi]
        mov      eax, key_content
        call     get_json_key_value
        test     edx, edx
        jz       .next
        mov      ebx, edx
        mov      eax, key_displayname
        call     get_json_string
        test     edx, edx
        jnz      .have_name

; no name: did they join without one?
        mov      dword [map_name_len], 0
        mov      eax, key_membership
        call     get_json_string
        test     edx, edx
        jz       .next
        mov      eax, key_join
        call     json_cmp_asciiz
        test     eax, eax
        jnz      .store

; they left: the name they had
        mov      ebx, [esi]
        mov      eax, key_unsigned
        call     get_json_key_value
        test     edx, edx
        jz       .next
        mov      ebx, edx
        mov      eax, key_prev_content
        call     get_json_key_value
        test     edx, edx
        jz       .next
        mov      ebx, edx
        mov      eax, key_displayname
        call     get_json_string
        test     edx, edx
        jz       .next

.have_name:
        mov      eax, [edx + json_value.u_ptr]
        mov      [map_name_ptr], eax
        mov      eax, [edx + json_value.u_length]
        mov      [map_name_len], eax

.store:
        mov      edx, edi
        call     add_member

.next:
        pop      ecx
        add      esi, 4
        dec      ecx
        jnz      .event_loop

.done:
        pop      edi esi edx ecx ebx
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
;<      [bundled_edit_ts] = the edit's ts in ms (qword)                       ;;
;<      [bundled_new_content] = its m.new_content object                      ;;
;;============================================================================;;
get_bundled_edit_body:
        push    ebx edx

        mov     dword [bundled_edit_ts], 0
        mov     dword [bundled_edit_ts + 4], 0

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
        mov     dword [bundled_edit_ts], eax
        mov     eax, [edx + json_value.u_ptr]
        mov     dword [bundled_edit_ts + 4], eax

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
        mov     [bundled_new_content], edx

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
;? Clobbers ecx.                                                              ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = json_value* (events array; must be type json_array)             ;;
;>      ecx = pointer to ASCIIZ event type string                             ;;
;< OUT: edx = json_value* for that event's "content", or 0 if none found      ;;
;<      eax = json_value* for the event itself, or 0                          ;;
;;============================================================================;;
find_newest_event_of_type:
        cmp      dword [eax + json_value.type], json_array
        je       .type_ok
        xor      edx, edx
        xor      eax, eax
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
        xor      ebx, ebx

.found:
        mov      eax, ebx                           ; the event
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
        mov      esi, [encrypted_room_ids]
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
        add      esi, ENCRYPTED_ROOM_ID_SIZE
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
;? Adds a room ID to the list of rooms dropped for being encrypted, growing  ;;
;? the list if it is full. If that fails, sets encrypted_room_lost.           ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = pointer to ASCIIZ room ID                                       ;;
;< OUT: none                                                                  ;;
;? Preserves all registers.                                                   ;;
;;============================================================================;;
remember_encrypted_room:
        pusha
        mov      esi, eax

        call     strlen_asciiz
        cmp      eax, ENCRYPTED_ROOM_ID_SIZE - 1
        ja       .lost

        mov      ebp, [encrypted_room_count]
        cmp      ebp, [encrypted_room_slots]
        jb       .store

        lea      ecx, [ebp + ENCRYPTED_ROOM_GROW]
        imul     ecx, ENCRYPTED_ROOM_ID_SIZE
        mcall    SF_SYS_MISC, SSF_MEM_REALLOC, ecx, [encrypted_room_ids]
        test     eax, eax
        jz       .lost
        mov      [encrypted_room_ids], eax
        add      dword [encrypted_room_slots], ENCRYPTED_ROOM_GROW

.store:
        imul     edi, ebp, ENCRYPTED_ROOM_ID_SIZE
        add      edi, [encrypted_room_ids]
        call     copy_asciiz
        inc      dword [encrypted_room_count]
        jmp      .done

.lost:
        DEBUGF   1, " !Error: failed to remember an encrypted room\n"
        mov      dword [encrypted_room_lost], 1

.done:
        popa
        ret


;;============================================================================;;
; find_room_state_event ;/////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Finds the newest event of a type in a /sync room object: its timeline      ;;
;? first (newer), then its state.                                             ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = json_value* (the room object)                                   ;;
;>      ecx = pointer to ASCIIZ event type string                             ;;
;< OUT: edx = json_value* for the event's "content", or 0 if none found       ;;
;<      eax = json_value* for the event, or 0                                 ;;
;? Clobbers ecx.                                                              ;;
;;============================================================================;;
find_room_state_event:
        push     ebx esi edi
        mov      esi, ecx                           ; event type
        mov      edi, ebx                           ; room object

        mov      eax, key_timeline
        call     get_json_key_value
        test     edx, edx
        jz       .state
        mov      ebx, edx
        mov      eax, key_events
        call     get_json_key_value
        test     edx, edx
        jz       .state
        mov      eax, edx
        mov      ecx, esi
        call     find_newest_event_of_type
        test     edx, edx
        jnz      .done

.state:
        mov      ebx, edi
        mov      eax, key_state
        call     get_json_key_value
        test     edx, edx
        jz       .none
        mov      ebx, edx
        mov      eax, key_events
        call     get_json_key_value
        test     edx, edx
        jz       .none
        mov      eax, edx
        mov      ecx, esi
        call     find_newest_event_of_type
        jmp      .done

.none:
        xor      eax, eax
        xor      edx, edx

.done:
        pop      edi esi ebx
        ret


;;============================================================================;;
; json_level ;////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Reads a JSON integer (power level, count), clamped to signed 32 bits.      ;;
;;----------------------------------------------------------------------------;;
;> IN : edx = json_value* (json_integer), or 0 for the default of 0           ;;
;< OUT: eax = the value                                                       ;;
;;============================================================================;;
json_level:
        xor      eax, eax
        test     edx, edx
        jz       .done

        push     ecx edx
        mov      eax, [edx + json_value.u_length]   ; low 32 bits
        mov      ecx, [edx + json_value.u_ptr]      ; high 32 bits
        cdq
        cmp      edx, ecx
        je       .fits                              ; high is just the sign of low
        mov      eax, 0x7FFFFFFF
        test     ecx, ecx
        jns      .fits
        mov      eax, 0x80000000

.fits:
        pop      edx ecx

.done:
        ret


;;============================================================================;;
; is_room_creator ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Checks whether the user is a creator of a room version 12+ room, where     ;;
;? creators have unlimited power: the sender of m.room.create, or a user in   ;;
;? its additional_creators.                                                   ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = json_value* (the m.room.create event)                           ;;
;< OUT: eax = 1 if so, 0 if not                                               ;;
;;============================================================================;;
is_room_creator:
        push     ebx ecx edx esi edi
        mov      edi, eax                           ; the event

        mov      ebx, eax
        mov      eax, key_content
        call     get_json_key_value
        test     edx, edx
        jz       .no
        mov      ebx, edx                           ; content

; room version, digits only ("room_version" missing means version 1)
        mov      eax, key_room_version
        call     get_json_string
        test     edx, edx
        jz       .no
        mov      esi, [edx + json_value.u_ptr]
        mov      ecx, [edx + json_value.u_length]
        xor      eax, eax
        jecxz    .no

.digit:
        movzx    edx, byte [esi]
        sub      edx, '0'
        cmp      edx, 9
        ja       .no                                ; not a plain number
        imul     eax, 10
        add      eax, edx
        inc      esi
        dec      ecx
        jnz      .digit
        cmp      eax, 12
        jb       .no

; the sender is a creator
        push     ebx
        mov      ebx, edi
        mov      eax, key_sender
        call     get_json_string
        pop      ebx
        test     edx, edx
        jz       .additional
        mov      eax, user_id_buf
        call     json_cmp_asciiz
        test     eax, eax
        jnz      .yes

.additional:
        mov      eax, key_additional_creators
        call     get_json_key_value
        test     edx, edx
        jz       .no
        cmp      dword [edx + json_value.type], json_array
        jne      .no
        mov      ecx, [edx + json_value.u_length]
        mov      esi, [edx + json_value.u_ptr]
        jecxz    .no

.creator_loop:
        mov      edx, [esi]
        mov      eax, user_id_buf
        call     json_cmp_asciiz
        test     eax, eax
        jnz      .yes
        add      esi, 4
        dec      ecx
        jnz      .creator_loop

.no:
        xor      eax, eax
        jmp      .done

.yes:
        mov      eax, 1

.done:
        pop      edi esi edx ecx ebx
        ret


;;============================================================================;;
; power_levels_allow_post ;///////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Applies the m.room.power_levels rule for sending m.room.message: the       ;;
;? user's level (users[user], else users_default) must be at least the        ;;
;? required one (events["m.room.message"], else events_default). All          ;;
;? missing values default to 0.                                               ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = json_value* (the power levels content)                          ;;
;< OUT: eax = 1 if the user may post, 0 if not                                ;;
;;============================================================================;;
power_levels_allow_post:
        push     ebx ecx edx esi
        mov      esi, ebx

; the user's level
        mov      eax, key_users
        call     get_json_key_value
        test     edx, edx
        jz       .users_default
        mov      ebx, edx
        mov      eax, user_id_buf
        call     get_json_integer
        test     edx, edx
        jnz      .have_user_level

.users_default:
        mov      ebx, esi
        mov      eax, key_users_default
        call     get_json_integer

.have_user_level:
        call     json_level
        mov      ecx, eax

; the level needed to post
        mov      ebx, esi
        mov      eax, key_events
        call     get_json_key_value
        test     edx, edx
        jz       .events_default
        mov      ebx, edx
        mov      eax, str_m_room_message
        call     get_json_integer
        test     edx, edx
        jnz      .have_required

.events_default:
        mov      ebx, esi
        mov      eax, key_events_default
        call     get_json_integer

.have_required:
        call     json_level
        cmp      ecx, eax
        setge    al
        movzx    eax, al

        pop      esi edx ecx ebx
        ret


;;============================================================================;;
; map_room_permissions ;//////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Works out whether the user may post in a room, from the m.room.create and  ;;
;? m.room.power_levels events in its /sync data. Asks for the input row to    ;;
;? be redrawn if this changes for the active room.                            ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = json_value* (the room object)                                   ;;
;>      ebp = Room*                                                           ;;
;< OUT: none                                                                  ;;
;? Clobbers eax, ecx, edx.                                                    ;;
;;============================================================================;;
map_room_permissions:
        push     ebx esi edi
        mov      edi, ebx                           ; room object
        mov      esi, [ebp + Room.can_send]         ; to notice a change

; m.room.create only comes with the first sync, so remember the result
        mov      ecx, str_m_room_create
        call     find_room_state_event
        test     eax, eax
        jz       @f
        call     is_room_creator
        mov      [ebp + Room.is_creator], eax

  @@:
        cmp      dword [ebp + Room.is_creator], 0
        jne      .allowed

        mov      ebx, edi
        mov      ecx, str_m_room_power_levels
        call     find_room_state_event
        test     edx, edx
        jz       .check_change                      ; unchanged
        mov      ebx, edx
        call     power_levels_allow_post
        mov      [ebp + Room.can_send], eax
        jmp      .check_change

.allowed:
        mov      dword [ebp + Room.can_send], 1

.check_change:
        cmp      ebp, [active_room_ptr]
        jne      .done
        cmp      esi, [ebp + Room.can_send]
        je       .done
        mov      dword [input_dirty], 1

.done:
        pop      edi esi ebx
        ret


;;============================================================================;;
; map_room_unread ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Stores a room's unread_notifications counts and the ID of its newest       ;;
;? timeline event, which a read receipt points at.                            ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = json_value* (the room object)                                   ;;
;>      ebp = Room*                                                           ;;
;< OUT: none                                                                  ;;
;? Clobbers eax, ecx, edx.                                                    ;;
;;============================================================================;;
map_room_unread:
        push     ebx esi edi
        mov      esi, ebx                           ; room object

; newest timeline event
        mov      eax, key_timeline
        call     get_json_key_value
        test     edx, edx
        jz       .counts
        mov      ebx, edx
        mov      eax, key_events
        call     get_json_key_value
        test     edx, edx
        jz       .counts
        cmp      dword [edx + json_value.type], json_array
        jne      .counts
        mov      ecx, [edx + json_value.u_length]
        jecxz    .counts
        mov      ebx, [edx + json_value.u_ptr]
        mov      ebx, [ebx + ecx*4 - 4]

; its time is the room's latest activity, whatever kind of event it is
        mov      eax, key_origin_server_ts
        call     get_json_integer
        test     edx, edx
        jz       @f
        mov      eax, [edx + json_value.u_length]   ; low 32 bits of ms
        mov      ecx, [edx + json_value.u_ptr]      ; high 32 bits
        push     eax
        mov      eax, ecx
        xor      edx, edx
        mov      ecx, 1000
        div      ecx
        pop      eax
        div      ecx                                ; seconds
        mov      [ebp + Room.last_event_ts], eax

  @@:
        mov      eax, key_event_id
        call     get_json_string
        test     edx, edx
        jz       .counts
        mov      ecx, [edx + json_value.u_length]
        cmp      ecx, EVENT_ID_MAX_LEN - 1
        ja       .counts
        push     esi
        mov      esi, [edx + json_value.u_ptr]
        lea      edi, [ebp + Room.last_event_id]
        rep      movsb
        mov      byte [edi], 0
        pop      esi

.counts:
; missing from this sync: keep the previous counts
        mov      ebx, esi
        mov      eax, key_unread_notifications
        call     get_json_key_value
        test     edx, edx
        jz       .done
        mov      ebx, edx
        mov      eax, key_notification_count
        call     get_json_integer
        call     json_level
        mov      [ebp + Room.unread_count], eax
        mov      eax, key_highlight_count
        call     get_json_integer
        call     json_level

; more mentions than before: announce them, but not old ones the first sync finds
        cmp      eax, [ebp + Room.highlight_count]
        jbe      @f
        cmp      dword [initial_sync_done], 0
        je       @f
        mov      dword [ebp + Room.notify_pending], 1
        mov      dword [notify_dirty], 1

  @@:
        mov      [ebp + Room.highlight_count], eax

.done:
        pop      edi esi ebx
        ret


;;============================================================================;;
; confirm_local_echo ;////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? If the event being applied is one this client sent (its                    ;;
;? unsigned.transaction_id matches a pending local echo in the room), gives   ;;
;? the echo the event's ID and time and marks it as sent.                     ;;
;;----------------------------------------------------------------------------;;
;> IN : [aev_event], [aev_room], [aev_scratch] (event ID), [msg_origin_ts]    ;;
;< OUT: eax = 1 if an echo was confirmed, 0 if not                            ;;
;;============================================================================;;
confirm_local_echo:
        push     ebx ecx edx esi edi

        mov      ebx, [aev_event]
        mov      eax, key_unsigned
        call     get_json_key_value
        test     edx, edx
        jz       .no
        mov      ebx, edx
        mov      eax, key_transaction_id
        call     get_json_string
        test     edx, edx
        jz       .no

; our transaction IDs are decimal numbers
        mov      esi, [edx + json_value.u_ptr]
        mov      ecx, [edx + json_value.u_length]
        xor      eax, eax
        jecxz    .no

.digit:
        movzx    edx, byte [esi]
        sub      edx, '0'
        cmp      edx, 9
        ja       .no
        imul     eax, 10
        add      eax, edx
        inc      esi
        dec      ecx
        jnz      .digit

        mov      ebx, [aev_room]
        call     find_pending_message
        test     ebx, ebx
        jz       .no

        mov      esi, [aev_scratch]
        lea      edi, [ebx + Message.event_id]
        call     copy_asciiz
        mov      eax, [msg_origin_ts]
        mov      [ebx + Message.origin_ts], eax
        and      dword [ebx + Message.flags], not (MESSAGE_FLAG_PENDING or MESSAGE_FLAG_FAILED)
        mov      dword [ebx + Message.txn_id], 0
        mov      eax, 1
        jmp      .done

.no:
        xor      eax, eax

.done:
        pop      edi esi edx ecx ebx
        ret


;;============================================================================;;
; message_kind ;//////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Picks the kind flag for a message from its content.msgtype.                ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = json_value* (the event)                                         ;;
;< OUT: eax = MESSAGE_FLAG_EMOTE, MESSAGE_FLAG_FILE, or 0                     ;;
;;============================================================================;;
message_kind:
        push     ebx edx esi
        mov      eax, key_content
        call     get_json_key_value
        test     edx, edx
        jz       .none
        mov      ebx, edx
        mov      eax, key_msgtype
        call     get_json_string
        test     edx, edx
        jz       .none
        mov      esi, edx                           ; json_cmp_asciiz clobbers edx

        mov      eax, str_m_emote
        call     json_cmp_asciiz
        test     eax, eax
        jnz      .emote

irp type, str_m_image, str_m_video, str_m_audio, str_m_file
{
        mov      edx, esi
        mov      eax, type
        call     json_cmp_asciiz
        test     eax, eax
        jnz      .file
}

.none:
        xor      eax, eax
        jmp      .done

.emote:
        mov      eax, MESSAGE_FLAG_EMOTE
        jmp      .done

.file:
        mov      eax, MESSAGE_FLAG_FILE

.done:
        pop      esi edx ebx
        ret


;;============================================================================;;
; map_media ;/////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Reads a file message's kind, size, mxc:// URL and name into media_scratch. ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = json_value* (the event)                                         ;;
;< OUT: eax = media_scratch (a MediaInfo), or 0 if there is no content        ;;
;;============================================================================;;
map_media:
        push     ebx ecx edx esi edi

        mov      eax, key_content
        call     get_json_key_value
        test     edx, edx
        jz       .none
        cmp      dword [edx + json_value.type], json_object
        jne      .none
        mov      ebx, edx

; the kind, from the msgtype
        mov      dword [media_scratch + MediaInfo.kind], MEDIA_FILE
        mov      eax, key_msgtype
        call     get_json_string
        test     edx, edx
        jz       .size
        mov      esi, edx
        mov      ecx, media_msgtypes

.kind:
        mov      eax, [ecx]
        test     eax, eax
        jz       .size
        mov      edx, esi
        call     json_cmp_asciiz
        test     eax, eax
        jnz      .have_kind
        add      ecx, 8
        jmp      .kind

.have_kind:
        mov      eax, [ecx + 4]
        mov      dword [media_scratch + MediaInfo.kind], eax

; info.size, if it fits in 32 bits
.size:
        mov      dword [media_scratch + MediaInfo.size], -1
        mov      eax, key_info
        call     get_json_key_value
        test     edx, edx
        jz       .link
        cmp      dword [edx + json_value.type], json_object
        jne      .link
        push     ebx
        mov      ebx, edx
        mov      eax, key_size
        call     get_json_integer
        pop      ebx
        test     edx, edx
        jz       .link
        cmp      dword [edx + json_value.u_ptr], 0      ; high half: negative or 4 GiB and up
        jne      .link
        mov      eax, [edx + json_value.u_length]
        mov      dword [media_scratch + MediaInfo.size], eax

; encrypted files carry "file" instead, so no URL
.link:
        mov      eax, key_url
        call     get_json_string
        mov      edi, media_scratch + sizeof.MediaInfo
        test     edx, edx
        jz       .no_link
        mov      esi, [edx + json_value.u_ptr]
        mov      ecx, [edx + json_value.u_length]
        call     parse_mxc
        test     eax, eax
        jz       .name

; can't be saved: an empty link
.no_link:
        mov      edi, media_scratch + sizeof.MediaInfo
        mov      byte [edi], 0
        inc      edi

; file name: "filename", else the body
.name:
        push     edi                            ; the name's start
        mov      eax, key_filename
        call     get_json_string
        test     edx, edx
        jnz      .have_name
        mov      eax, key_body
        call     get_json_string
        test     edx, edx
        jz       .no_name

.have_name:
        mov      esi, [edx + json_value.u_ptr]
        mov      ecx, [edx + json_value.u_length]
        cmp      ecx, FILE_NAME_MAX
        jbe      .copy_name

; too long: cut at a character boundary
        mov      ecx, FILE_NAME_MAX

  @@:
        mov      al, [esi + ecx]
        and      al, 0xC0
        cmp      al, 0x80
        jne      .copy_name
        dec      ecx
        jnz      @b

.copy_name:
        rep      movsb

.no_name:
        mov      byte [edi], 0
        pop      esi
        mov      eax, dword [media_scratch + MediaInfo.kind]
        call     media_icon
        mov      dword [media_scratch + MediaInfo.icon], eax
        mov      eax, media_scratch
        jmp      .done

.none:
        xor      eax, eax

.done:
        pop      edi esi edx ecx ebx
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
        test    dword [ebx + Message.flags], MESSAGE_FLAG_DELETED
        jnz     .done                                   ; stays deleted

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
        mov     eax, [edx + json_value.u_length]        ; ms, low dword
        mov     ecx, [edx + json_value.u_ptr]           ; high dword

; only an edit newer than the one shown; at the same ms the later one in a
; sync wins, and the one shown when paging back (pages run newest first)
        mov     ebx, [esp]                              ; target Message*
        cmp     ecx, dword [ebx + Message.edit_ts + 4]
        jne     @f
        cmp     eax, dword [ebx + Message.edit_ts]
        jne     @f
        cmp     dword [pag_edit_pass], 2
        je      .edit_drop
        jmp     .edit_newer

  @@:
        jb      .edit_drop

.edit_newer:
        push    ecx eax                                 ; its ts, kept once applied

; get the edit's new body
        mov     ebx, [aev_event]
        mov     eax, key_content
        call    get_json_key_value
        test    edx, edx
        jz      .edit_drop_ts
        mov     ebx, edx
        mov     eax, key_new_content
        call    get_json_key_value                      ; content.m.new_content
        test    edx, edx
        jz      .edit_drop_ts
        mov     ebx, edx
        mov     eax, key_body
        call    get_json_string                         ; m.new_content.body
        test    edx, edx
        jz      .edit_drop_ts

        mov     esi, [edx + json_value.u_ptr]
        mov     ecx, [edx + json_value.u_length]
        call    message_rich_flag                       ; of m.new_content
        mov     edx, eax
        or      edx, MESSAGE_FLAG_EDITED
        call    map_mentions                            ; eax = the new body's
        mov     ebx, [esp + 8]                          ; target Message*
        and     dword [ebx + Message.flags], not (MESSAGE_FLAG_RICH or MESSAGE_FLAG_EDIT_FAILED)
        call    replace_message_body
        test    eax, eax
        jnz     .edit_drop_ts
        pop     dword [ebx + Message.edit_ts]
        pop     dword [ebx + Message.edit_ts + 4]
        pop     ebx
        jmp     .done

.edit_drop_ts:
        add     esp, 8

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
        test    ecx, ecx
        jz      .done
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
; our own message coming back: confirm the local echo instead of adding it
        cmp     dword [aev_mode], 0
        jne     .dedup
        call    confirm_local_echo
        test    eax, eax
        jnz     .done

.dedup:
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
        mov     dword [esp + Message.edit_ts + 4], 0
        mov     dword [esp + Message.txn_id], 0

        mov     ebx, [aev_event]
        mov     eax, key_sender
        call    get_json_string                         ; sender
        test    edx, edx
        jz      .msg_drop

        mov     eax, [edx + json_value.u_ptr]
        mov     ecx, [edx + json_value.u_length]
        cmp     ecx, USER_ID_MAX                        ; copied to fixed buffers later
        ja      .msg_drop
        mov     [esp + Message.sender_ptr], eax
        mov     [esp + Message.sender_len], ecx

; flags: the kind of message decides its label
        mov     ebx, [aev_event]
        call    message_kind
        mov     [esp + Message.flags], eax

; the file it links to
        mov     dword [esp + Message.media_ptr], 0
        test    eax, MESSAGE_FLAG_FILE
        jz      @f
        mov     ebx, [aev_event]
        call    map_media
        mov     [esp + Message.media_ptr], eax

  @@:

; the event it replies to
        mov     ebx, [aev_event]
        lea     edi, [esp + Message.reply_to]
        call    map_reply_target

; try server-bundled edit first
        mov     ebx, [aev_event]
        call    get_bundled_edit_body
        test    eax, eax
        jz      .no_bundled_edit

        mov     [esp + Message.body_ptr], eax
        mov     [esp + Message.body_len], ecx
        or      dword [esp + Message.flags], MESSAGE_FLAG_EDITED
        mov     eax, dword [bundled_edit_ts]
        mov     dword [esp + Message.edit_ts], eax
        mov     eax, dword [bundled_edit_ts + 4]
        mov     dword [esp + Message.edit_ts + 4], eax
        mov     ebx, [bundled_new_content]
        mov     [aev_content], ebx
        call    message_rich_flag
        or      [esp + Message.flags], eax
        jmp     .have_body

.no_bundled_edit:
        mov     ebx, [aev_event]
        mov     eax, key_content
        call    get_json_key_value                      ; content
        test    edx, edx
        jz      .msg_drop

        mov     ebx, edx
        mov     [aev_content], ebx
        call    message_rich_flag
        or      [esp + Message.flags], eax
        mov     eax, key_body
        call    get_json_string                         ; content.body
        test    edx, edx
        jz      .msg_drop

        mov     eax, [edx + json_value.u_ptr]
        mov     ecx, [edx + json_value.u_length]

; a reply from an older client starts with a quote of the original
        cmp     byte [esp + Message.reply_to], 0
        je      @f
        call    strip_reply_fallback

  @@:
        mov     [esp + Message.body_ptr], eax
        mov     [esp + Message.body_len], ecx

.have_body:
; a file's body is a caption only if it isn't just the name
        mov     eax, [esp + Message.media_ptr]
        test    eax, eax
        jz      .add_message
        call    media_name
        mov     edi, eax
        call    strlen_asciiz
        cmp     eax, [esp + Message.body_len]
        jne     .add_message
        mov     esi, [esp + Message.body_ptr]
        mov     ecx, eax
        repe    cmpsb
        jne     .add_message
        mov     dword [esp + Message.body_len], 0

.add_message:
; the users it mentions
        mov     dword [esp + Message.mentions], 0
        mov     ecx, [esp + Message.body_len]
        test    ecx, ecx
        jz      @f
        mov     ebx, [aev_content]
        mov     esi, [esp + Message.body_ptr]
        call    map_mentions
        mov     [esp + Message.mentions], eax

  @@:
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
; map_mentions ;//////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Finds the users a message mentions: the links to https://matrix.to/#/@...  ;;
;? in its formatted_body (outside the reply fallback) whose text is in the    ;;
;? body, in order. Fills mention_list.                                        ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = content or m.new_content (json_object)                          ;;
;>      esi = body                                                            ;;
;>      ecx = its length in bytes                                             ;;
;< OUT: eax = mention_list, or 0 if none                                      ;;
;;============================================================================;;
map_mentions:
        push    ebx ecx edx esi edi ebp
        mov     [mention_body], esi
        mov     [mention_body_len], ecx
        mov     dword [mention_from], 0
        mov     dword [mention_list], 0                 ; the count
        mov     eax, key_formatted_body
        call    get_json_string
        test    edx, edx
        jz      .done
        mov     esi, [edx + json_value.u_ptr]
        mov     edi, [edx + json_value.u_length]
        add     edi, esi                                ; end of the HTML
        cld

.find_tag:
        cmp     esi, edi
        jae     .done
        lodsb
        cmp     al, '<'
        jne     .find_tag
        cmp     esi, edi
        jae     .done
        cmp     byte [esi], '/'
        je      .skip_tag                               ; an end tag
        mov     ebx, esi                                ; the tag name

.name:
        cmp     esi, edi
        jae     .done
        mov     al, [esi]
        cmp     al, '>'
        je      .name_end
        cmp     al, '/'
        je      .name_end
        cmp     al, ' '
        jbe     .name_end
        inc     esi
        jmp     .name

.name_end:
        mov     ecx, esi
        sub     ecx, ebx
        call    html_tag_kind
        cmp     eax, HTML_TAG_LINK
        je      .link
        cmp     eax, HTML_TAG_REPLY
        je      .reply

.skip_tag:
        cmp     esi, edi
        jae     .done
        lodsb
        cmp     al, '>'
        jne     .skip_tag
        jmp     .find_tag

; the reply fallback: up to its end tag
.reply:
        mov     ecx, edi
        sub     ecx, esi
        sub     ecx, str_mx_reply_end.size
        jb      .done

.reply_scan:
        push    ecx esi edi
        mov     edi, str_mx_reply_end
        mov     ecx, str_mx_reply_end.size
        repe    cmpsb
        pop     edi esi ecx
        je      .reply_end
        inc     esi
        dec     ecx
        jns     .reply_scan
        jmp     .done

.reply_end:
        add     esi, str_mx_reply_end.size
        jmp     .find_tag

; a link: a user's if its href is https://matrix.to/#/@...
.link:
        xor     ebp, ebp

.link_attr:
        cmp     esi, edi
        jae     .done
        cmp     byte [esi], '>'
        je      .link_text
        mov     eax, edi
        sub     eax, esi
        cmp     eax, str_mention_href.size
        jb      .link_next                              ; too near the end for one
        push    esi edi
        mov     edi, str_mention_href
        mov     ecx, str_mention_href.size
        repe    cmpsb
        pop     edi esi
        je      .user

.link_next:
        inc     esi
        jmp     .link_attr

; the MXID, from its '@' up to the quote (or a query)
.user:
        add     esi, str_mention_href.size - 1
        mov     ebp, esi

  @@:
        cmp     esi, edi
        jae     .done
        cmp     byte [esi], '"'
        je      @f
        cmp     byte [esi], '?'
        je      @f
        inc     esi
        jmp     @b

  @@:
        mov     [mention_mxid], ebp
        mov     eax, esi
        sub     eax, ebp
        mov     [mention_mxid_len], eax
        jmp     .link_attr

; its text, up to the next tag; an entity in it wouldn't match the body
.link_text:
        inc     esi                                     ; past '>'
        test    ebp, ebp
        jz      .find_tag
        mov     edx, esi

  @@:
        cmp     esi, edi
        jae     .done
        cmp     byte [esi], '&'
        je      .find_tag
        cmp     byte [esi], '<'
        je      @f
        inc     esi
        jmp     @b

  @@:
        mov     ecx, esi
        sub     ecx, edx
        jz      .find_tag
        call    mention_add
        cmp     dword [mention_list], MENTION_MAX
        jb      .find_tag

.done:
        xor     eax, eax
        cmp     dword [mention_list], 0
        je      @f
        mov     eax, mention_list

  @@:
        pop     ebp edi esi edx ecx ebx
        ret


;;============================================================================;;
; mention_add ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Adds a mention to mention_list where its text is next in the body, after   ;;
;? the previous one. A text not found is left out.                            ;;
;;----------------------------------------------------------------------------;;
;> IN : edx = the text                                                        ;;
;>      ecx = its length, not 0                                               ;;
;>      mention_mxid, mention_mxid_len = the user                             ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
mention_add:
        pushad
        mov     esi, [mention_body]
        mov     ebx, [mention_from]                     ; ebx = offset tried

.try:
        mov     eax, [mention_body_len]
        sub     eax, ebx
        cmp     eax, ecx
        jb      .done
        push    ecx esi
        add     esi, ebx
        mov     edi, edx
        repe    cmpsb
        pop     esi ecx
        je      .found
        inc     ebx
        jmp     .try

.found:
        mov     eax, dword [mention_list]
        imul    eax, sizeof.MentionSpan
        lea     edi, [mention_list + 4 + eax]
        mov     [edi + MentionSpan.offset], ebx
        mov     [edi + MentionSpan.length], ecx
        add     ebx, ecx
        mov     [mention_from], ebx
        inc     dword [mention_list]

; the user's own MXID?
        xor     eax, eax
        mov     ecx, [user_id_len]
        cmp     ecx, [mention_mxid_len]
        jne     @f
        jecxz   @f
        mov     esi, [mention_mxid]
        push    edi
        mov     edi, user_id_buf
        repe    cmpsb
        pop     edi
        jne     @f
        inc     eax

  @@:
        mov     [edi + MentionSpan.own], eax

; the colour of the user's name in their own messages
        mov     esi, [mention_mxid]
        mov     ecx, [mention_mxid_len]
        xor     eax, eax
        jecxz   @f
        call    mxid_color_index

  @@:
        mov     [edi + MentionSpan.color], eax

.done:
        popad
        ret


;;============================================================================;;
; message_rich_flag ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Tells whether a message's formatted_body has formatting our markdown       ;;
;? can't send again, so editing it here would lose it.                        ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = content or m.new_content (json_object)                          ;;
;< OUT: eax = MESSAGE_FLAG_RICH if so, else 0                                 ;;
;;============================================================================;;
message_rich_flag:
        push    ecx edx esi
        mov     eax, key_formatted_body
        call    get_json_string
        xor     eax, eax
        test    edx, edx
        jz      .done
        mov     esi, [edx + json_value.u_ptr]
        mov     ecx, [edx + json_value.u_length]
        call    html_is_rich
        test    eax, eax
        jz      .done
        mov     eax, MESSAGE_FLAG_RICH

.done:
        pop     esi edx ecx
        ret


;;============================================================================;;
; html_is_rich ;//////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Tells whether HTML has tags other than b/strong, code, del/s/strike, p,    ;;
;? br, and links whose text is their URL (what our markdown sends).           ;;
;? mx-reply blocks are skipped.                                               ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = HTML                                                            ;;
;>      ecx = length in bytes                                                 ;;
;< OUT: eax = 1 if so, 0 if not                                               ;;
;;============================================================================;;
html_is_rich:
        push    ebx ecx edx esi edi ebp
        cld
        lea     edi, [esi + ecx]                        ; end of the HTML

.find_tag:
        cmp     esi, edi
        jae     .plain
        lodsb
        cmp     al, '<'
        jne     .find_tag

; edx = 1 for a closing tag
        xor     edx, edx
        cmp     esi, edi
        jae     .rich
        cmp     byte [esi], '/'
        jne     @f
        inc     esi
        inc     edx

  @@:
        mov     ebx, esi                                ; the tag name

.name:
        cmp     esi, edi
        jae     .rich                                   ; cut off
        mov     al, [esi]
        cmp     al, '>'
        je      .name_end
        cmp     al, '/'
        je      .name_end
        cmp     al, ' '
        jbe     .name_end
        inc     esi
        jmp     .name

.name_end:
        mov     ecx, esi
        sub     ecx, ebx
        call    html_tag_kind
        cmp     eax, HTML_TAG_OTHER
        je      .rich
        test    edx, edx
        jnz     .skip_tag
        cmp     eax, HTML_TAG_LINK
        je      .link
        cmp     eax, HTML_TAG_REPLY
        je      .reply

.skip_tag:
        cmp     esi, edi
        jae     .plain
        lodsb
        cmp     al, '>'
        jne     .skip_tag
        jmp     .find_tag

; skip the reply fallback, up to its end tag
.reply:
        mov     ecx, edi
        sub     ecx, esi
        sub     ecx, str_mx_reply_end.size
        jb      .plain

.reply_scan:
        push    ecx esi edi
        mov     edi, str_mx_reply_end
        mov     ecx, str_mx_reply_end.size
        repe    cmpsb
        pop     edi esi ecx
        je      .reply_end
        inc     esi
        dec     ecx
        jns     .reply_scan
        jmp     .plain

.reply_end:
        add     esi, str_mx_reply_end.size
        jmp     .find_tag

; a link: ebp = its URL (href), ecx = the URL's length
.link:
        xor     ebp, ebp

.link_attr:
        cmp     esi, edi
        jae     .rich
        cmp     byte [esi], '>'
        je      .link_text
        mov     eax, edi
        sub     eax, esi
        cmp     eax, str_href.size
        jb      .rich
        push    ecx esi edi
        mov     edi, str_href
        mov     ecx, str_href.size
        repe    cmpsb
        pop     edi esi ecx
        je      .link_url
        inc     esi
        jmp     .link_attr

.link_url:
        add     esi, str_href.size
        mov     ebp, esi

  @@:
        cmp     esi, edi
        jae     .rich
        cmp     byte [esi], '"'
        je      @f
        inc     esi
        jmp     @b

  @@:
        mov     ecx, esi
        sub     ecx, ebp
        inc     esi                                     ; past the quote
        jmp     .link_attr

; the text must be the URL itself, then </a>
.link_text:
        inc     esi                                     ; past '>'
        test    ebp, ebp
        jz      .rich
        test    ecx, ecx
        jz      .rich
        mov     eax, edi
        sub     eax, esi
        sub     eax, ecx
        cmp     eax, str_tag_a_end.size
        jl      .rich
        push    edi
        mov     edi, ebp
        repe    cmpsb
        jne     @f
        mov     edi, str_tag_a_end
        mov     ecx, str_tag_a_end.size
        repe    cmpsb

  @@:
        pop     edi
        jne     .rich
        jmp     .find_tag

.plain:
        xor     eax, eax
        jmp     .done

.rich:
        mov     eax, 1

.done:
        pop     ebp edi esi edx ecx ebx
        ret


;;============================================================================;;
; html_tag_kind ;/////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Looks a tag name up in html_tags, ignoring case.                           ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = tag name                                                        ;;
;>      ecx = its length                                                      ;;
;< OUT: eax = HTML_TAG_*                                                      ;;
;;============================================================================;;
html_tag_kind:
        push    edx esi edi
        mov     esi, html_tags

.entry:
        movzx   eax, byte [esi]                         ; the kind, 0 at the end
        test    eax, eax
        jz      .done
        movzx   edx, byte [esi + 1]                     ; the name's length
        lea     edi, [esi + 2]
        cmp     edx, ecx
        jne     .next

        push    eax
        xor     edx, edx

.compare:
        mov     al, [ebx + edx]
        cmp     al, 'A'
        jb      @f
        cmp     al, 'Z'
        ja      @f
        or      al, 0x20

  @@:
        cmp     al, [edi + edx]
        jne     .mismatch
        inc     edx
        cmp     edx, ecx
        jb      .compare
        pop     eax
        jmp     .done

.mismatch:
        pop     eax
        movzx   edx, byte [esi + 1]

.next:
        lea     esi, [edi + edx]
        jmp     .entry

.done:
        pop     edi esi edx
        ret


;;============================================================================;;
; map_reply_target ;//////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Copies the event ID a message replies to, from                             ;;
;? content.m.relates_to.m.in_reply_to.event_id. Thread messages carry one too ;;
;? (the message they follow), so they show as replies.                        ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = json_value* (the event object)                                  ;;
;>      edi = destination, EVENT_ID_MAX_LEN bytes                             ;;
;< OUT: the destination holds the event ID, or "" if not a reply              ;;
;? Clobbers eax, ebx, ecx, edx, esi.                                          ;;
;;============================================================================;;
map_reply_target:
        mov      byte [edi], 0
        mov      eax, key_content
        call     get_json_key_value
        test     edx, edx
        jz       .done
        mov      ebx, edx
        mov      eax, key_relates_to
        call     get_json_key_value
        test     edx, edx
        jz       .done
        mov      ebx, edx
        mov      eax, key_in_reply_to
        call     get_json_key_value
        test     edx, edx
        jz       .done
        mov      ebx, edx
        mov      eax, key_event_id
        call     get_json_string
        test     edx, edx
        jz       .done

        mov      ecx, [edx + json_value.u_length]
        cmp      ecx, EVENT_ID_MAX_LEN - 1
        ja       .done
        mov      esi, [edx + json_value.u_ptr]
        push     edi
        cld
        rep      movsb
        mov      byte [edi], 0
        pop      edi

.done:
        ret


;;============================================================================;;
; strip_reply_fallback ;//////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Skips the quote older clients put before a reply's text: the leading lines ;;
;? starting with "> ", then the empty line after them. Only if the first line ;;
;? looks like one ("> <@user> ..." or "> * <@user> ..."), so a reply that     ;;
;? starts with its own quote keeps it. Keeps the body if nothing would be     ;;
;? left.                                                                      ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = body pointer                                                    ;;
;>      ecx = length in bytes                                                 ;;
;< OUT: eax = text pointer, past the quote                                    ;;
;<      ecx = its length                                                      ;;
;;============================================================================;;
strip_reply_fallback:
        push     ebx edx esi edi ebp
        mov      ebx, eax                                       ; kept if nothing is left
        mov      ebp, ecx

; does it start like a fallback?
        cmp      ecx, 3
        jb       .keep
        cmp      word [eax], '> '
        jne      .keep
        cmp      byte [eax + 2], '<'
        je       .strip
        cmp      ecx, 5
        jb       .keep
        cmp      word [eax + 2], '* '                           ; an emote
        jne      .keep
        cmp      byte [eax + 4], '<'
        jne      .keep

.strip:
        mov      esi, eax
        mov      edx, ecx                                       ; bytes left

.line:
        cmp      edx, 2
        jb       .quote_end
        cmp      word [esi], '> '
        jne      .quote_end
        mov      edi, esi
        mov      ecx, edx
        mov      al, 10
        cld
        repne    scasb
        jne      .keep                                          ; all quote
        mov      esi, edi                                       ; the next line
        mov      edx, ecx
        jmp      .line

.quote_end:
; the empty line after it
        test     edx, edx
        jz       .keep
        cmp      byte [esi], 10
        jne      @f
        inc      esi
        dec      edx
        jz       .keep

  @@:
        mov      eax, esi
        mov      ecx, edx
        jmp      .done

.keep:
        mov      eax, ebx
        mov      ecx, ebp

.done:
        pop      ebp edi esi edx ebx
        ret


;;============================================================================;;
; timeline_is_limited ;///////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Tells whether the server left out messages between the last sync and this  ;;
;? one's timeline.                                                            ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = json_value* (the room object)                                   ;;
;< OUT: eax = 1 if so, 0 if not                                               ;;
;;============================================================================;;
timeline_is_limited:
        push     ebx edx
        mov      eax, key_timeline
        call     get_json_key_value
        test     edx, edx
        jz       .no
        mov      ebx, edx
        mov      eax, key_limited
        call     get_json_key_value
        test     edx, edx
        jz       .no
        cmp      dword [edx + json_value.type], json_boolean
        jne      .no
        cmp      dword [edx + json_value.u_length], 0       ; its value
        je       .no
        mov      eax, 1
        jmp      .done

.no:
        xor      eax, eax

.done:
        pop      edx ebx
        ret


;;============================================================================;;
; map_rooms_from_sync ;///////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Maps data from a /sync response to application-specific structures.        ;;
;? Clobbers ebx, ecx, edx, esi, edi, ebp.                                     ;;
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

; started over: the response has every room we are in
        cmp      dword [sync_unreadable], SYNC_START_OVER_AFTER
        jb       .room_loop
        DEBUGF   1, " . sync: starting over with %d rooms\n", ecx
        call     remove_missing_rooms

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

; new room? it could be an encrypted one we failed to remember
        cmp      dword [encrypted_room_lost], 0
        jne      .room_full

; not a valid room ID?
        cmp      dword [esi + json_object_entry.name_length], ROOM_ID_MAX_LEN - 1
        ja       .next_room

        mov      ebx, [esi + json_object_entry.value]           ; this room's object
        mov      eax, [room_count]
        cmp      eax, ROOM_ARRAY_CAPACITY
        jae      .room_full

        mov      [map_room_obj], ebx

        call     new_room_button
        inc      dword [room_count]
        imul     eax, sizeof.Room
        add      eax, room_array
        mov      ebp, eax                                       ; the slot to fill
        mov      [ebp + Room.button], edx

; store room ID
        mov      eax, [esi + json_object_entry.name]
        call     strlen_asciiz                                  ; eax = length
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
        mov      dword [ebp + Room.scroll_offset], ROOM_SCROLL_BOTTOM
        mov      dword [ebp + Room.can_send], 1         ; the default power levels allow it
        mov      dword [ebp + Room.is_creator], 0
        mov      dword [ebp + Room.unread_count], 0
        mov      dword [ebp + Room.highlight_count], 0
        mov      dword [ebp + Room.notify_pending], 0
        mov      dword [ebp + Room.receipt_pending], 0
        mov      byte  [ebp + Room.last_event_id], 0
        mov      byte  [ebp + Room.read_event_id], 0
        mov      dword [ebp + Room.last_event_ts], 0
        mov      dword [ebp + Room.members], 0
        mov      dword [ebp + Room.member_count], 0
        mov      dword [ebp + Room.member_slots], 0
        jmp      .name_lookup

.have_room:
        mov      ebp, ebx                                       ; the existing slot
        mov      ebx, [esi + json_object_entry.value]           ; this room's object
        mov      [map_room_obj], ebx

; a gap after the messages we have: keep only what follows it
        cmp      dword [sync_unreadable], SYNC_START_OVER_AFTER
        jae      .clear_history
        call     timeline_is_limited
        test     eax, eax
        jz       .name_lookup
        DEBUGF   1, " . sync: missed messages, history cleared\n"

.clear_history:
        xchg     ebx, ebp
        call     clear_room_history
        xchg     ebx, ebp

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

; store content.name; an empty, null or missing one means no name
        mov      ebx, edi
        mov      eax, key_name
        call     get_json_string                    ; content.name value
        test     edx, edx
        jz       .id_as_name
        mov      ecx, [edx + json_value.u_length]
        test     ecx, ecx
        jz       .id_as_name

        mov      esi, [edx + json_value.u_ptr]
        mov      eax, ROOM_NAME_MAX_LEN - 1
        call     utf8_fit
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

.id_as_name:
        mov      ecx, [ebp + Room.id_len]
        lea      esi, [ebp + Room.id]
        mov      eax, ROOM_NAME_MAX_LEN - 1
        call     utf8_fit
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

; an empty, null or missing topic clears it
        mov      ebx, edi
        mov      eax, key_topic                         ; "topic"
        call     get_json_string
        test     edx, edx
        jz       .topic_clear
        mov      ecx, [edx + json_value.u_length]
        test     ecx, ecx
        jz       .topic_clear

        mov      esi, [edx + json_value.u_ptr]
        mov      eax, ROOM_TOPIC_MAX_LEN - 1
        call     utf8_fit
        lea      edi, [ebp + Room.topic]
        push     ecx
        rep      movsb
        pop      ecx
        mov      byte [edi], 0
        inc      ecx
        mov      [ebp + Room.topic_len], ecx
        DEBUGF   1, " . room topic stored (%d bytes)\n", ecx
        jmp      .topic_persist

.topic_clear:
        mov      dword [ebp + Room.topic_len], 0
        mov      byte [ebp + Room.topic], 0

.topic_done:
        DEBUGF   1, " . room has no topic\n"
        jmp      .topic_persist

.topic_persist:
        pop      ebx

        push     ebx                            ; keep it

; may the user post here?
        call     map_room_permissions

; unread counts and the read receipt target
        call     map_room_unread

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
        mov      edx, 1                         ; the current names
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

; names changed since that state
        mov      eax, edx
        mov      edx, 1
        push     eax
        call     map_member_events
        pop      eax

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

        mov      dword [chat_scroll_offset], CHAT_SCROLL_BOTTOM
        mov      dword [ebp + Room.scroll_offset], CHAT_SCROLL_BOTTOM
        jmp      .no_scroll_adjust

.inactive_room:
; for inactive rooms, store the sentinel
        mov      dword [ebp + Room.scroll_offset], ROOM_SCROLL_BOTTOM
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
        DEBUGF   1, " . room limit reached, dropping room\n"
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
