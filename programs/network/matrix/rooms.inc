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
; find_room_by_index ;////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Finds a room by its position in room_array                                 ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = room index                                                      ;;
;< OUT: ebx = Room* if in range, else 0                                       ;;
;;============================================================================;;
find_room_by_index:
        cmp      eax, [room_count]
        jae      .not_found

        mov      ebx, eax
        imul     ebx, sizeof.Room
        add      ebx, room_array
        ret

.not_found:
        xor      ebx, ebx
        ret


;;============================================================================;;
; new_room_button ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Picks a button number no room has. Numbers are reused as late as possible, ;;
;? so a click on a removed room's button does not open another room. The      ;;
;? caller must hold state_lock.                                               ;;
;;----------------------------------------------------------------------------;;
;> IN : none                                                                  ;;
;< OUT: edx = the number, below ROOM_ARRAY_CAPACITY                           ;;
;;============================================================================;;
new_room_button:
        push     ebx ecx
        mov      edx, [last_room_button]

.next:
        inc      edx
        cmp      edx, ROOM_ARRAY_CAPACITY
        jb       @f
        xor      edx, edx

  @@:
        mov      ebx, room_array
        mov      ecx, [room_count]

.scan:
        test     ecx, ecx
        jz       .done
        cmp      [ebx + Room.button], edx
        je       .next
        add      ebx, sizeof.Room
        dec      ecx
        jmp      .scan

.done:
        mov      [last_room_button], edx
        pop      ecx ebx
        ret


;;============================================================================;;
; find_room_by_button ;///////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Finds a room by its button number.                                         ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = button number                                                   ;;
;< OUT: ebx = Room* if found, else 0                                          ;;
;<      eax = its index in room_array                                         ;;
;;============================================================================;;
find_room_by_button:
        push     ecx
        mov      ecx, eax
        mov      ebx, room_array
        xor      eax, eax

.scan:
        cmp      eax, [room_count]
        jae      .not_found
        cmp      [ebx + Room.button], ecx
        je       .done
        add      ebx, sizeof.Room
        inc      eax
        jmp      .scan

.not_found:
        xor      ebx, ebx

.done:
        pop      ecx
        ret


;;============================================================================;;
; remove_room ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Removes a room and keeps the active room selection valid. If the active    ;;
;? room itself is removed, the room that takes its slot (or the new last      ;;
;? room) becomes active. The caller must hold state_lock.                     ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Room*                                                           ;;
;< OUT: none                                                                  ;;
;? Clobbers eax, ecx, edx.                                                    ;;
;;============================================================================;;
remove_room:
; index of the room being removed
        mov      eax, ebx
        sub      eax, room_array
        xor      edx, edx
        mov      ecx, sizeof.Room
        div      ecx

        call     remove_room_from_array

        mov      ecx, [room_count]
        test     ecx, ecx
        jz       .no_rooms

        mov      edx, [active_room]
        cmp      edx, eax
        jb       .set_ptr                               ; before the removed room, unchanged
        ja       .shift_down                            ; after it, moved down one slot

; the active room itself was removed, select the room now in its slot
        cmp      edx, ecx
        jb       @f
        lea      edx, [ecx - 1]                         ; it was the last room

  @@:
        mov      [active_room], edx
        imul     edx, sizeof.Room
        add      edx, room_array
        mov      [active_room_ptr], edx
        mov      eax, [edx + Room.scroll_offset]
        cmp      eax, ROOM_SCROLL_BOTTOM
        jne      @f
        mov      eax, CHAT_SCROLL_BOTTOM

  @@:
        mov      [chat_scroll_offset], eax
        ret

.shift_down:
        dec      edx
        mov      [active_room], edx

.set_ptr:
        imul     edx, sizeof.Room
        add      edx, room_array
        mov      [active_room_ptr], edx
        ret

.no_rooms:
        mov      dword [active_room], 0
        mov      dword [active_room_ptr], 0
        mov      dword [chat_scroll_offset], 0
        ret


;;============================================================================;;
; remove_room_from_array ;////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Frees a room's messages and members and compacts it out of room_array.     ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Room* to remove                                                 ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
remove_room_from_array:
        pusha

        test    ebx, ebx
        jz      .done

; free every message's text block
        mov     esi, [ebx + Room.msg_array]
        test    esi, esi
        jz      .free_array

        mov     ecx, [ebx + Room.msg_count]
        test    ecx, ecx
        jz      .free_array

.free_loop:
        push    ebx ecx esi
        call    free_message_media
        mov     edx, [esi + Message.sender_ptr]
        test    edx, edx
        jz      .next_msg
        mcall   SF_SYS_MISC, SSF_MEM_FREE, edx

.next_msg:
        pop     esi ecx ebx
        add     esi, sizeof.Message
        dec     ecx
        jnz     .free_loop

.free_array:
        mov     edx, [ebx + Room.msg_array]
        test    edx, edx
        jz      .free_members
        push    ebx
        mcall   SF_SYS_MISC, SSF_MEM_FREE, edx
        pop     ebx

.free_members:
        mov     edx, [ebx + Room.members]
        test    edx, edx
        jz      .shift
        push    ebx
        mcall   SF_SYS_MISC, SSF_MEM_FREE, edx
        pop     ebx

.shift:
; shift subsequent rooms down
        mov     eax, [room_count]
        test    eax, eax
        jz      .done

        dec     eax                                     ; index of last room
        imul    eax, sizeof.Room
        add     eax, room_array                         ; pointer to last room

        cmp     ebx, eax
        je      .shrink                                 ; removing the last room, nothing to shift

.shift_loop:
        cmp     ebx, eax
        jae     .shrink

        push    eax
        lea     esi, [ebx + sizeof.Room]
        mov     edi, ebx
        mov     ecx, sizeof.Room
        cld
        rep     movsb
        pop     eax

        add     ebx, sizeof.Room
        jmp     .shift_loop

.shrink:
        dec     dword [room_count]

.done:
        popa
        ret


;;============================================================================;;
; clear_room_history ;////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Removes a room's messages, except local echoes, so that its history loads  ;;
;? again from the next prev_batch. The caller must hold state_lock.           ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Room*                                                           ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
clear_room_history:
        pushad
        mov      ecx, [ebx + Room.msg_count]
        mov      esi, ecx
        imul     esi, sizeof.Message
        add      esi, [ebx + Room.msg_array]

; from the last message back
.next:
        dec      ecx
        js       .messages_done
        sub      esi, sizeof.Message
        test     dword [esi + Message.flags], MESSAGE_FLAG_PENDING
        jnz      .next
        call     remove_message
        jmp      .next

.messages_done:
        mov      dword [ebx + Room.prev_batch_len], 0
        mov      byte  [ebx + Room.prev_batch], 0
        mov      dword [ebx + Room.pag_state], 0
        mov      dword [ebx + Room.scroll_offset], ROOM_SCROLL_BOTTOM
        cmp      ebx, [active_room_ptr]
        jne      .done

; the redraw loads the open room's history
        mov      dword [chat_scroll_offset], CHAT_SCROLL_BOTTOM
        mov      dword [auto_pag_count], 0
        mov      dword [pag_chain_count], 0

.done:
        popad
        ret


;;============================================================================;;
; remove_missing_rooms ;//////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Removes the rooms that are not in a sync response's rooms.join. The caller ;;
;? must hold state_lock.                                                      ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = json_value* (the join object)                                   ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
remove_missing_rooms:
        pushad
        mov      ebp, eax
        mov      esi, [room_count]

; from the last room back: removing one moves those after it
.next:
        dec      esi
        js       .done
        mov      edi, esi
        imul     edi, sizeof.Room
        add      edi, room_array
        mov      ebx, ebp
        lea      eax, [edi + Room.id]
        call     get_json_key_value
        test     edx, edx
        jnz      .next
        mov      ebx, edi
        call     remove_room
        jmp      .next

.done:
        popad
        ret


;;============================================================================;;
; find_message_by_body ;//////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Finds a message in a room by its body pointer, which identifies a drawn    ;;
;? message (MsgHit, menu_body_ptr) while the message array may have moved.    ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Room*                                                           ;;
;>      eax = body pointer                                                    ;;
;< OUT: ebx = Message* if found, else 0                                       ;;
;;============================================================================;;
find_message_by_body:
        push     ecx
        mov      ecx, [ebx + Room.msg_count]
        mov      ebx, [ebx + Room.msg_array]

.scan:
        test     ecx, ecx
        jz       .none
        cmp      [ebx + Message.body_ptr], eax
        je       .done
        add      ebx, sizeof.Message
        dec      ecx
        jmp      .scan

.none:
        xor      ebx, ebx

.done:
        pop      ecx
        ret


;;============================================================================;;
; find_message_by_event_id ;//////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Finds a message in a room's message list by its event_id, using a          ;;
;? linear scan.                                                               ;;
;? Clobbers eax, edx.                                                         ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Room*.                                                          ;;
;>      eax = pointer to ASCIIZ event_id                                      ;;
;< OUT: ebx = Message* if found, else 0                                       ;;
;;============================================================================;;
find_message_by_event_id:
        push     ecx esi edi ebp
        cmp      byte [eax], 0                       ; a local echo has no ID yet
        je       .not_found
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
;>      eax = MentionList of the new body, or 0                               ;;
;< OUT: eax = 0 on success, -1 on allocation failure                          ;;
;;============================================================================;;
struct replace_locals
        replace_target  dd ?
        replace_body    dd ?
        replace_length  dd ?
        replace_flags   dd ?
        replace_block   dd ?
        replace_prefix  dd ?    ; label length
        replace_mentions dd ?   ; MentionList, then its copy in the block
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
        mov      [replace_frame.replace_mentions], eax

; room for the label before the body (none once deleted)
        mov      eax, [ebx + Message.flags]
        or       eax, edx
        call     message_prefix
        mov      [replace_frame.replace_prefix], ecx

; allocate one replacement block: sender + NUL + label + new body + NUL + mentions
        mov      esi, [replace_frame.replace_mentions]
        call     mention_list_size
        add      ecx, [ebx + Message.sender_len]
        add      ecx, [replace_frame.replace_length]
        add      ecx, [replace_frame.replace_prefix]
        add      ecx, 1
        cld
        mcall    SF_SYS_MISC, SSF_MEM_ALLOC, ecx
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

; label, then the replacement body
        mov      eax, [replace_frame.replace_target]
        mov      eax, [eax + Message.flags]
        or       eax, [replace_frame.replace_flags]
        call     message_prefix
        rep      movsb

        mov      esi, [replace_frame.replace_body]
        mov      ecx, [replace_frame.replace_length]
        rep      movsb
        mov      byte [edi], 0

; then its mentions
        inc      edi
        mov      esi, [replace_frame.replace_mentions]
        mov      edx, [replace_frame.replace_prefix]
        call     store_mentions
        mov      [replace_frame.replace_mentions], eax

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
        add      eax, [replace_frame.replace_prefix]
        inc      eax
        mov      [esi + Message.body_len], eax
        mov      eax, [replace_frame.replace_flags]
        or       [esi + Message.flags], eax
        mov      eax, [replace_frame.replace_mentions]
        mov      [esi + Message.mentions], eax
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
;? A redaction removes the whole content, the reply relation and file too.    ;;
;? Clobbers ecx, edx, esi.                                                    ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Message*                                                        ;;
;< OUT: eax = 0 on success, -1 on allocation failure                          ;;
;;============================================================================;;
mark_message_deleted:
        mov      byte [ebx + Message.reply_to], 0
        mov      esi, ebx
        call     free_message_media
        mov      esi, str_message_deleted
        mov      ecx, str_message_deleted.size
        mov      edx, MESSAGE_FLAG_DELETED
        xor      eax, eax                                       ; no mentions
        jmp      replace_message_body


;;============================================================================;;
; room_grow_array ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Doubles a room's message array capacity, if needed.                        ;;
;;----------------------------------------------------------------------------;;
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
        text_block      dd ?    ; sender + NUL + body + NUL + mentions
        prefix_len      dd ?    ; label before the body
        mentions        dd ?    ; their copy in the block, or 0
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

; room for the label before the body
        mov      eax, [esi + Message.flags]
        call     message_prefix
        mov      [append_frame.prefix_len], ecx
        add      [append_frame.body_len], ecx

; text block, then the mentions
        mov      esi, [append_frame.src]
        mov      esi, [esi + Message.mentions]
        call     mention_list_size
        add      ecx, [append_frame.sender_len]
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

; label, then body
        mov      eax, [append_frame.src]
        mov      eax, [eax + Message.flags]
        call     message_prefix
        rep      movsb

        mov      esi, [append_frame.src]
        mov      esi, [esi + Message.body_ptr]
        mov      ecx, [append_frame.body_len]
        sub      ecx, [append_frame.prefix_len]
        rep      movsb
        mov      byte [edi], 0

; then its mentions
        inc      edi
        mov      esi, [append_frame.src]
        mov      esi, [esi + Message.mentions]
        mov      edx, [append_frame.prefix_len]
        call     store_mentions
        mov      [append_frame.mentions], eax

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
        mov      esi, dword [esi + Message.edit_ts]
        mov      dword [eax + Message.edit_ts], esi
        mov      esi, [append_frame.src]
        mov      esi, dword [esi + Message.edit_ts + 4]
        mov      dword [eax + Message.edit_ts + 4], esi

        mov      esi, [append_frame.src]
        mov      esi, [esi + Message.txn_id]
        mov      [eax + Message.txn_id], esi

        mov      esi, [append_frame.mentions]
        mov      [eax + Message.mentions], esi

        mov      esi, [append_frame.src]
        lea      esi, [esi + Message.reply_to]
        lea      edi, [eax + Message.reply_to]
        call     copy_asciiz

        mov      esi, [append_frame.src]
        mov      edi, eax
        call     copy_message_media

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
        prefix_len      dd ?    ; label before the body, see message_prefix
        mentions        dd ?    ; their copy in the block, or 0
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

; room for the label before the body
        mov      eax, [esi + Message.flags]
        call     message_prefix
        mov      [prepend_frame.prefix_len], ecx
        add      [prepend_frame.body_len], ecx

; allocate text block (sender + NUL + body + NUL + mentions)
        mov      esi, [prepend_frame.src]
        mov      esi, [esi + Message.mentions]
        call     mention_list_size
        add      ecx, [prepend_frame.sender_len]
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

; label, then body
        mov      eax, [prepend_frame.src]
        mov      eax, [eax + Message.flags]
        call     message_prefix
        rep      movsb

        mov      esi, [prepend_frame.src]
        mov      esi, [esi + Message.body_ptr]
        mov      ecx, [prepend_frame.body_len]
        sub      ecx, [prepend_frame.prefix_len]
        rep      movsb
        mov      byte [edi], 0

; then its mentions
        inc      edi
        mov      esi, [prepend_frame.src]
        mov      esi, [esi + Message.mentions]
        mov      edx, [prepend_frame.prefix_len]
        call     store_mentions
        mov      [prepend_frame.mentions], eax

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

        mov      esi, [prepend_frame.src]
        mov      esi, dword [esi + Message.edit_ts]
        mov      dword [eax + Message.edit_ts], esi
        mov      esi, [prepend_frame.src]
        mov      esi, dword [esi + Message.edit_ts + 4]
        mov      dword [eax + Message.edit_ts + 4], esi

        mov      esi, [prepend_frame.src]
        mov      esi, [esi + Message.txn_id]
        mov      [eax + Message.txn_id], esi

        mov      esi, [prepend_frame.mentions]
        mov      [eax + Message.mentions], esi

        mov      esi, [prepend_frame.src]
        lea      esi, [esi + Message.reply_to]
        lea      edi, [eax + Message.reply_to]
        call     copy_asciiz

        mov      esi, [prepend_frame.src]
        mov      edi, eax
        call     copy_message_media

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
; active_room_can_send ;//////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Checks whether the user may post in the active room.                       ;;
;;----------------------------------------------------------------------------;;
;> IN : none                                                                  ;;
;< OUT: eax = 1 if they may, or if there is no active room; 0 if not          ;;
;;============================================================================;;
active_room_can_send:
        mov      eax, [active_room_ptr]
        test     eax, eax
        jz       .yes
        mov      eax, [eax + Room.can_send]
        ret

.yes:
        mov      eax, 1
        ret


;;============================================================================;;
; mark_room_read ;////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Clears a room's unread counts and asks the sync worker to send a read      ;;
;? receipt for it. The caller must hold state_lock.                           ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Room*                                                           ;;
;< OUT: none                                                                  ;;
;? Clobbers eax.                                                              ;;
;;============================================================================;;
mark_room_read:
        mov      eax, [ebx + Room.unread_count]
        or       eax, [ebx + Room.highlight_count]
        jz       .done

        mov      dword [ebx + Room.unread_count], 0
        mov      dword [ebx + Room.highlight_count], 0
        mov      dword [ebx + Room.receipt_pending], 1
        mov      dword [sync_dirty_sidebar], 1

.done:
        ret


;;============================================================================;;
; find_pending_message ;//////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Finds the local echo (MESSAGE_FLAG_PENDING) with a transaction ID.         ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Room*                                                           ;;
;>      eax = transaction ID                                                  ;;
;< OUT: ebx = Message*, or 0 if none                                          ;;
;;============================================================================;;
find_pending_message:
        push     ecx esi
        mov      esi, [ebx + Room.msg_array]
        mov      ecx, [ebx + Room.msg_count]
        xor      ebx, ebx
        test     ecx, ecx
        jz       .done

.scan:
        test     dword [esi + Message.flags], MESSAGE_FLAG_PENDING
        jz       .next
        cmp      [esi + Message.txn_id], eax
        je       .found

.next:
        add      esi, sizeof.Message
        dec      ecx
        jnz      .scan
        jmp      .done

.found:
        mov      ebx, esi

.done:
        pop      esi ecx
        ret


;;============================================================================;;
; remove_message ;////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Removes a message from a room and frees its text. The caller must hold     ;;
;? state_lock.                                                                ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Room*                                                           ;;
;>      esi = Message* (in that room)                                         ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
remove_message:
        pusha

; end of the message array
        mov      edx, [ebx + Room.msg_count]
        imul     edx, sizeof.Message
        add      edx, [ebx + Room.msg_array]
        dec      dword [ebx + Room.msg_count]

        call     free_message_media
        mov      ecx, [esi + Message.sender_ptr]
        test     ecx, ecx
        jz       @f
        push     edx esi
        mcall    SF_SYS_MISC, SSF_MEM_FREE, ecx
        pop      esi edx

  @@:
; close the gap
        mov      edi, esi
        add      esi, sizeof.Message
        mov      ecx, edx
        sub      ecx, esi
        cld
        rep      movsb

        popa
        ret


;;============================================================================;;
; copy_message_media ;////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Gives a new message its own copy of the source's media.                    ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = source Message*                                                 ;;
;>      edi = new Message*                                                    ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
copy_message_media:
        pushad
        mov      ebp, edi
        mov      dword [ebp + Message.media_ptr], 0
        mov      edx, [esi + Message.media_ptr]
        test     edx, edx
        jz       .done

; MediaInfo, then "server/id" and the name, each with its NUL
        lea      eax, [edx + sizeof.MediaInfo]
        call     strlen_asciiz
        lea      ecx, [eax + 1 + sizeof.MediaInfo]
        lea      eax, [edx + ecx]
        call     strlen_asciiz
        lea      ecx, [ecx + eax + 1]

        push     ecx
        mcall    SF_SYS_MISC, SSF_MEM_ALLOC, ecx
        pop      ecx
        test     eax, eax
        jz       .done                                  ; the message just has no Download
        mov      [ebp + Message.media_ptr], eax
        mov      esi, edx
        mov      edi, eax
        cld
        rep      movsb

.done:
        popad
        ret


;;============================================================================;;
; free_message_media ;////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Frees a message's media, if any.                                           ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = Message*                                                        ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
free_message_media:
        pushad
        xor      ecx, ecx
        xchg     ecx, [esi + Message.media_ptr]
        test     ecx, ecx
        jz       .done
        mcall    SF_SYS_MISC, SSF_MEM_FREE, ecx

.done:
        popad
        ret


;;============================================================================;;
; mention_list_size ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? The bytes a MentionList takes: its count, then its spans.                  ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = MentionList, or 0                                               ;;
;< OUT: ecx = bytes, 0 if none                                                ;;
;;============================================================================;;
mention_list_size:
        xor      ecx, ecx
        test     esi, esi
        jz       .done
        mov      ecx, [esi]
        imul     ecx, sizeof.MentionSpan
        add      ecx, 4

.done:
        ret


;;============================================================================;;
; store_mentions ;////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Copies a MentionList after a stored body, its offsets moved past the       ;;
;? body's label.                                                              ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = MentionList, or 0                                               ;;
;>      edi = where it goes                                                   ;;
;>      edx = the label's length                                              ;;
;< OUT: eax = the copy, or 0 if none                                          ;;
;;============================================================================;;
store_mentions:
        push     ecx esi edi
        xor      eax, eax
        test     esi, esi
        jz       .done
        call     mention_list_size
        mov      eax, edi
        cld
        rep      movsb
        mov      ecx, [eax]
        lea      edi, [eax + 4]

.shift:
        jecxz    .done
        add      [edi + MentionSpan.offset], edx
        add      edi, sizeof.MentionSpan
        dec      ecx
        jmp      .shift

.done:
        pop      edi esi ecx
        ret


;;============================================================================;;
; media_name ;////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Finds the file name in a message's media.                                  ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = MediaInfo*                                                      ;;
;< OUT: eax = ASCIIZ file name                                                ;;
;;============================================================================;;
media_name:
        push     ecx edi
        lea      edi, [eax + sizeof.MediaInfo]
        xor      eax, eax
        or       ecx, -1
        cld
        repne    scasb                          ; past the link
        mov      eax, edi
        pop      edi ecx
        ret


;;============================================================================;;
; message_text ;//////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? A message's text for previews and copying: its body, or a file's name.     ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Message*                                                        ;;
;< OUT: edx = text                                                            ;;
;<      esi = length in bytes, 0 if none                                      ;;
;;============================================================================;;
message_text:
        push     eax
        mov      edx, [ebx + Message.body_ptr]
        mov      esi, [ebx + Message.body_len]
        dec      esi                            ; drop the NUL
        jg       .done
        xor      esi, esi

; a file without a caption: its name
        mov      eax, [ebx + Message.media_ptr]
        test     eax, eax
        jz       .done
        call     media_name
        mov      edx, eax
        call     strlen_asciiz
        mov      esi, eax

.done:
        pop      eax
        ret


;;============================================================================;;
; message_prefix ;////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Returns the label stored before a message body: "* " for an emote,         ;;
;? nothing otherwise. Files get a card instead (draw_file_card).              ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = message flags                                                   ;;
;< OUT: esi = label                                                           ;;
;<      ecx = label length, 0 if none                                         ;;
;;============================================================================;;
message_prefix:
        xor      ecx, ecx
        test     eax, MESSAGE_FLAG_DELETED
        jnz      .done
        test     eax, MESSAGE_FLAG_EMOTE
        jz       .done
        mov      esi, str_prefix_emote
        mov      ecx, str_prefix_emote.size

.done:
        ret


;;============================================================================;;
; room_activity ;/////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Time of a room's newest timeline event, else of its newest message.        ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Room*                                                           ;;
;< OUT: eax = Unix time in seconds                                            ;;
;;============================================================================;;
room_activity:
        mov      eax, [ebx + Room.last_event_ts]
        test     eax, eax
        jnz      .done

        mov      eax, [ebx + Room.msg_count]
        test     eax, eax
        jz       .done
        dec      eax
        imul     eax, sizeof.Message
        add      eax, [ebx + Room.msg_array]
        mov      eax, [eax + Message.origin_ts]

.done:
        ret


;;============================================================================;;
; open_first_room ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Opens room 0, the most recently active, when rooms exist but none is open. ;;
;? Asks for a full redraw, since the header and input row change too.         ;;
;? The caller holds state_lock.                                               ;;
;;----------------------------------------------------------------------------;;
;> IN : none                                                                  ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
open_first_room:
        cmp      dword [active_room_ptr], 0
        jne      .done
        cmp      dword [room_count], 0
        je       .done
        mov      dword [active_room], 0
        mov      dword [active_room_ptr], room_array
        mov      dword [input_dirty], 1

.done:
        ret


;;============================================================================;;
; sort_rooms_by_activity ;////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Orders room_array by latest activity, most recent first. Rooms with equal  ;;
;? activity keep their order. The active room stays selected. The caller      ;;
;? must hold state_lock.                                                      ;;
;;----------------------------------------------------------------------------;;
;> IN : none                                                                  ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
; the swaps below copy whole dwords
if sizeof.Room mod 4 <> 0
        display 'Room size must be a multiple of 4', 13, 10
        err
end if

sort_rooms_by_activity:
        pusha
        cmp      dword [room_count], 2
        jb       .done

; insertion sort: move each room up past older ones
        mov      esi, 1                             ; i

.outer:
        cmp      esi, [room_count]
        jae      .reselect
        mov      edi, esi                           ; j

.inner:
        test     edi, edi
        jz       .next
        mov      ebx, edi
        imul     ebx, sizeof.Room
        add      ebx, room_array                    ; room j
        lea      edx, [ebx - sizeof.Room]           ; room j-1
        call     room_activity
        mov      ecx, eax
        push     ebx
        mov      ebx, edx
        call     room_activity
        pop      ebx
        cmp      eax, ecx
        jae      .next                              ; j-1 is at least as recent

; swap rooms j-1 and j
        push     esi edi
        mov      esi, edx
        mov      edi, room_swap_tmp
        mov      ecx, sizeof.Room / 4
        cld
        rep      movsd
        mov      esi, ebx
        mov      edi, edx
        mov      ecx, sizeof.Room / 4
        rep      movsd
        mov      esi, room_swap_tmp
        mov      edi, ebx
        mov      ecx, sizeof.Room / 4
        rep      movsd
        pop      edi esi

; the active room moves with its slot (if one is open yet)
        cmp      dword [active_room_ptr], 0
        je       .swapped
        mov      eax, [active_room]
        cmp      eax, edi
        jne      @f
        dec      dword [active_room]
        jmp      .swapped

  @@:
        lea      ecx, [edi - 1]
        cmp      eax, ecx
        jne      .swapped
        inc      dword [active_room]

.swapped:
        dec      edi
        jmp      .inner

.next:
        inc      esi
        jmp      .outer

.reselect:
; no room selected yet: the first draw picks room 0, now the most recent
        cmp      dword [active_room_ptr], 0
        je       .done
        mov      eax, [active_room]
        imul     eax, sizeof.Room
        add      eax, room_array
        mov      [active_room_ptr], eax

.done:
        popa
        ret
