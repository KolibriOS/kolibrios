;;============================================================================;;
; acquire_state_lock / release_state_lock ;///////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Protects app's states (room_array and the room/message state) shared by    ;;
;? the UI and workers                                                         ;;
;;============================================================================;;
acquire_state_lock:
        mov      eax, 1

.spin:
        xchg     eax, [state_lock]
        test     eax, eax
        jz       .locked
        mcall    SF_SLEEP, 1
        mov      eax, 1
        jmp      .spin

.locked:
        ret

release_state_lock:
        mov      dword [state_lock], 0
        ret


;;============================================================================;;
; sync_worker_thread ;////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Runs the Matrix sync loop outside the UI thread.                           ;;
;;============================================================================;;
sync_worker_thread:
        DEBUGF   1, " . sync worker started\n"

.loop:
        cmp      dword [sync_worker_stack], 0xDEADBEEF
        je       @f
        DEBUGF   1, "!! worker stack overflow !!\n"
        mov      dword [sync_worker_stack], 0xDEADBEEF

  @@:
        cmp      dword [sync_stop], 0
        jnz      .done

        call     matrix_sync
        test     eax, eax
        jz       .ok

; pause before retrying
        DEBUGF   1, " . sync failed, retrying...\n"
        mcall    SF_SLEEP, 50
        jmp      .loop

.ok:
        mov      dword [sync_dirty], 1
        jmp      .loop

.done:
        DEBUGF   1, " . sync worker stopped\n"
        mov      dword [sync_worker_alive], 0
        mov      dword [sync_worker_tid], 0
        mcall    SF_TERMINATE_PROCESS


;;============================================================================;;
; start_sync_worker  ;////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Starts the Matrix sync worker thread.                                      ;;
;;============================================================================;;
start_sync_worker:
        cmp      dword [sync_worker_tid], 0
        jnz      .done

        mov      dword [sync_stop], 0
        mov      dword [sync_worker_alive], 1

        DEBUGF   1, " . creating sync worker\n"

        mov      dword [sync_worker_stack], 0xDEADBEEF 

        mcall    SF_CREATE_THREAD, SSF_CREATE_THREAD, sync_worker_thread, \
                 sync_worker_stack + SYNC_WORKER_STACK_SIZE

        cmp      eax, -1
        jne      .created
        mov      dword [sync_worker_alive], 0

        DEBUGF   1, " !Error: failed to create sync worker\n"
        jmp      .done

.created:
        mov      [sync_worker_tid], eax
        DEBUGF   1, " . sync worker created, tid=%d\n", eax

.done:
        ret


;;============================================================================;;
; acquire_pag_queue_lock / release_pag_queue_lock ;///////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Serialises access to the pagination job queue.                             ;;
;;============================================================================;;
acquire_pag_queue_lock:
        mov     eax, 1
  .spin:
        xchg    eax, [pag_queue_lock]
        test    eax, eax
        jz      .locked
        mcall   SF_SLEEP, 1
        mov     eax, 1
        jmp     .spin
  .locked:
        ret

release_pag_queue_lock:
        mov     dword [pag_queue_lock], 0
        ret


;;============================================================================;;
; enqueue_pag_job ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Adds a room id to the pagination job queue.                                ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = pointer to room id string                                       ;;
;< OUT: eax = 0 on success, -1 if the queue is full                           ;;
;;============================================================================;;
enqueue_pag_job:
        push    ebx ecx edx esi edi
        push    eax                             ; save room id pointer

        call    acquire_pag_queue_lock

        pop     esi                             ; esi = room id pointer

        mov     ecx, [pag_queue_tail]
        mov     edx, ecx
        inc     edx
        and     edx, PAG_QUEUE_CAP - 1
        cmp     edx, [pag_queue_head]
        je      .full

        mov     edi, ecx
        imul    edi, ROOM_ID_MAX_LEN
        add     edi, pag_queue_id

        mov     ecx, ROOM_ID_MAX_LEN - 1
.copy:
        lodsb
        stosb
        test    al, al
        jz      .copied
        dec     ecx
        jnz     .copy
        mov     byte [edi], 0

.copied:
        mov     ecx, [pag_queue_tail]
        inc     ecx
        and     ecx, PAG_QUEUE_CAP - 1
        mov     [pag_queue_tail], ecx

        call    release_pag_queue_lock

        pop     edi esi edx ecx ebx
        xor     eax, eax
        ret

.full:
        DEBUGF  1, "pag: queue full, dropping job\n"

        call    release_pag_queue_lock

        pop     edi esi edx ecx ebx
        mov     eax, -1
        ret

;;============================================================================;;
; pag_worker_thread ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Runs background pagination jobs outside the UI thread.                     ;;
;;============================================================================;;
pag_worker_thread:
        DEBUGF   1, " . pagination worker started\n"

.loop:
        cmp      dword [pag_worker_stack], 0xDEADBEEF
        je       @f
        DEBUGF   1, "!! pag worker stack overflow !!\n"
        mov      dword [pag_worker_stack], 0xDEADBEEF

  @@:
        cmp      dword [sync_stop], 0
        jnz      .done

; pop a job under the queue lock, release before the network call
        call     acquire_pag_queue_lock

        mov      eax, [pag_queue_head]
        cmp      eax, [pag_queue_tail]
        je       .idle_locked

; copy the room id out of the slot before advancing the head
        mov      ecx, eax
        imul     ecx, ROOM_ID_MAX_LEN
        add      ecx, pag_queue_id

        push     esi edi
        mov      esi, ecx
        mov      edi, pag_current_room_id
        mov      ecx, ROOM_ID_MAX_LEN
        rep      movsb
        pop      edi esi

        mov      eax, [pag_queue_head]
        inc      eax
        and      eax, PAG_QUEUE_CAP - 1
        mov      [pag_queue_head], eax

        call     release_pag_queue_lock

        mov      eax, pag_current_room_id
        call     process_pagination
        mcall    SF_SLEEP, 5
        jmp      .loop

.idle_locked:
        call     release_pag_queue_lock

.idle:
        mcall    SF_SLEEP, 1
        jmp      .loop

.done:
        DEBUGF   1, " . pagination worker stopped\n"
        mov      dword [pag_worker_alive], 0
        mov      dword [pag_worker_tid], 0
        mcall    SF_TERMINATE_PROCESS

;;============================================================================;;
; start_pag_worker ;//////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Starts the pagination worker thread.                                       ;;
;;============================================================================;;
start_pag_worker:
        cmp      dword [pag_worker_tid], 0
        jnz      .done

        mov      dword [pag_worker_alive], 1

        DEBUGF   1, " . creating pagination worker\n"

        mov      dword [pag_worker_stack], 0xDEADBEEF

        mcall    SF_CREATE_THREAD, SSF_CREATE_THREAD, pag_worker_thread, \
                 pag_worker_stack + PAG_WORKER_STACK_SIZE

        cmp      eax, -1
        jne      .created
        mov      dword [pag_worker_alive], 0

        DEBUGF   1, " !Error: failed to create pagination worker\n"
        jmp      .done

.created:
        mov      [pag_worker_tid], eax
        DEBUGF   1, " . pagination worker created, tid=%d\n", eax

.done:
        ret


;;============================================================================;;
; force_close_context_socket ;////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Force-closes the socket that a worker's network_context is using.          ;;
;;----------------------------------------------------------------------------;;
;> IN : edx = network_context*                                                ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
force_close_context_socket:
        push    eax ebx

        mov     eax, [edx + network_context.ctx_http_id]
        mov     dword [edx + network_context.ctx_http_id], 0
        test    eax, eax
        jz      .done

        mov     eax, [eax + http_msg.socket]
        test    eax, eax
        jz      .done

        mov     [socket_to_close], eax
        mcall   close, [socket_to_close]

.done:
        pop     ebx eax
        ret


;;============================================================================;;
; maybe_enqueue_pagination ;//////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Checks the active room and enqueues a pagination job if appropriate.       ;;
;;============================================================================;;
maybe_enqueue_pagination:
        push     ebx

        mov      ebx, [active_room_ptr]
        test     ebx, ebx
        jz       .done

        cmp      dword [ebx + Room.pag_state], 0
        jne      .done

        cmp      dword [ebx + Room.prev_batch_len], 0
        je       .done

        mov      dword [ebx + Room.pag_state], 1
        lea      eax, [ebx + Room.id]
        call     enqueue_pag_job
        test     eax, eax
        jnz       .undo

        pop      ebx
        ret

.undo:
        mov      dword [ebx + Room.pag_state], 0

.done:
        pop      ebx
        ret