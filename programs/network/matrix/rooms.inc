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
        cmp      eax, 0xFFFFFFFF
        jne      @f
        mov      eax, 0x7FFFFFFF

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
;? Frees a room's message storage and compacts it out of room_array.          ;;
;-----------------------------------------------------------------------------;;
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
