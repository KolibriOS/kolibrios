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
        jnz      .loop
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
;? Adds a room index to the pagination job queue.                             ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = room index                                                      ;;
;< OUT: none (job is dropped if the queue is full)                            ;;
;;============================================================================;;
enqueue_pag_job:
        push    ebx ecx

        mov     ebx, eax

        call    acquire_pag_queue_lock

        mov     eax, [pag_queue_tail]
        mov     ecx, eax
        inc     ecx
        and     ecx, PAG_QUEUE_CAP - 1
        cmp     ecx, [pag_queue_head]
        je      .full

        mov     [pag_queue_room + eax*4], ebx
        mov     [pag_queue_tail], ecx
        jmp     .done

.full:
        DEBUGF  1, "pag: queue full, dropping job for room %d\n", ebx

.done:
        call    release_pag_queue_lock
        pop     ecx ebx
        ret


;;============================================================================;;
; pag_worker_thread ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Runs background pagination jobs outside the UI thread.                     ;;
;;============================================================================;;
pag_worker_thread:
        DEBUGF   1, " . pagination worker started\n"

.loop:
; stack canary check
        cmp      dword [pag_worker_stack], 0xDEADBEEF
        je       @f
        DEBUGF   1, "!! pag worker stack overflow !!\n"
        mov      dword [pag_worker_stack], 0xDEADBEEF

  @@:
        cmp      dword [sync_stop], 0
        jnz      .done

; pop a job from the queue
        call     acquire_pag_queue_lock

        mov      eax, [pag_queue_head]
        cmp      eax, [pag_queue_tail]
        jne      .have_job

        call     release_pag_queue_lock
        mcall    SF_SLEEP, 1
        jmp      .loop

.have_job:
        mov      edx, [pag_queue_room + eax*4]
        inc      eax
        and      eax, PAG_QUEUE_CAP - 1
        mov      [pag_queue_head], eax
        call     release_pag_queue_lock

        DEBUGF   1, "pag: processing room index %d (no-op)\n", edx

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
