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
