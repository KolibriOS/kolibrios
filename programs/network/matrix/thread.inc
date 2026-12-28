;;============================================================================;;
; acquire_state_lock / release_state_lock ;///////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Protects app's states (room_array and the room/message state) shared by    ;;
;? the UI and workers. Clobbers eax.                                          ;;
;;============================================================================;;
acquire_state_lock:
        push     ebx                                            ; mcall sets it
        mov      eax, 1

.spin:
        xchg     eax, [state_lock]
        test     eax, eax
        jz       .locked
        mcall    SF_SLEEP, 1
        mov      eax, 1
        jmp      .spin

.locked:
        pop      ebx
        ret

release_state_lock:
        mov      dword [state_lock], 0
        ret


;;============================================================================;;
; sync_worker_thread ;////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Runs the Matrix sync loop outside the UI thread. On failure, publishes the ;;
;? error in sync_error and retries with exponential backoff.                  ;;
;;============================================================================;;
sync_worker_thread:
        DEBUGF   1, " . sync worker started\n"

.loop:
        cmp      dword [sync_worker_stack], STACK_CANARY
        je       @f
        DEBUGF   1, "!! worker stack overflow !!\n"
        mov      dword [sync_worker_stack], STACK_CANARY

  @@:
        cmp      dword [sync_stop], 0
        jnz      .done

        call     send_read_receipts

        call     matrix_sync
        test     eax, eax
        jz       .ok
        cmp      eax, SYNC_ERR_LOGGED_OUT
        je       .logged_out

        inc      dword [sync_fail_count]
        DEBUGF   1, " . sync failed (error %d), retry delay = %d\n", eax, [sync_retry_delay]

; a single network failure is common so only report it if it repeats
        cmp      eax, SYNC_ERR_NETWORK
        jne      .publish_error
        cmp      dword [sync_fail_count], SYNC_NET_ERR_SHOW_AFTER
        jb       .backoff

.publish_error:
        cmp      [sync_error], eax
        je       .backoff
        mov      [sync_error], eax
        mov      dword [sync_dirty], 1

.backoff:
        call     sync_backoff_wait
        jmp      .loop

.ok:
        mov      dword [sync_error], SYNC_ERR_NONE
        mov      dword [sync_fail_count], 0
        mov      dword [sync_retry_delay], SYNC_RETRY_MIN
        mov      dword [sync_dirty], 1
        jmp      .loop

.logged_out:
; the token was revoked so retrying cannot succeed
        DEBUGF   1, " . sync: access token rejected, sync stopped\n"
        mov      [sync_error], eax
        mov      dword [sync_dirty], 1

.wait_for_stop:
        cmp      dword [sync_stop], 0
        jnz      .done
        mcall    SF_SLEEP, SYNC_RETRY_SLICE
        jmp      .wait_for_stop

.done:
        DEBUGF   1, " . sync worker stopped\n"
        mov      dword [sync_worker_alive], 0
        mov      dword [sync_worker_tid], 0
        mcall    SF_TERMINATE_PROCESS


;;============================================================================;;
; send_read_receipts ;////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Marks the open room as read, then sends every pending read receipt. Never  ;;
;? sends two receipts for the same event.                                     ;;
;;----------------------------------------------------------------------------;;
;> IN : none                                                                  ;;
;< OUT: none                                                                  ;;
;? Clobbers eax, ebx, ecx, edx, esi, edi, ebp.                                ;;
;;============================================================================;;
send_read_receipts:
        call     acquire_state_lock

; new messages in the room the user is reading
        mov      ebx, [active_room_ptr]
        test     ebx, ebx
        jz       .find
        call     mark_room_read

.find:
        mov      ebx, room_array
        mov      ecx, [room_count]

.scan:
        test     ecx, ecx
        jz       .none
        cmp      dword [ebx + Room.receipt_pending], 0
        jne      .found
        add      ebx, sizeof.Room
        dec      ecx
        jmp      .scan

.found:
        mov      dword [ebx + Room.receipt_pending], 0
        cmp      byte [ebx + Room.last_event_id], 0
        je       .find                              ; no event to point at

; already sent for this event?
        lea      esi, [ebx + Room.last_event_id]
        lea      edi, [ebx + Room.read_event_id]

  @@:
        mov      al, [esi]
        cmp      al, [edi]
        jne      .send
        inc      esi
        inc      edi
        test     al, al
        jnz      @b
        jmp      .find

.send:
        lea      esi, [ebx + Room.last_event_id]
        lea      edi, [ebx + Room.read_event_id]
        call     copy_asciiz
        lea      esi, [ebx + Room.id]
        mov      edi, receipt_room_id
        call     copy_asciiz
        lea      esi, [ebx + Room.last_event_id]
        mov      edi, receipt_event_id
        call     copy_asciiz
        call     release_state_lock

        call     matrix_send_receipt

        call     acquire_state_lock
        jmp      .find

.none:
        call     release_state_lock
        ret


;;============================================================================;;
; sync_backoff_wait ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Sleeps for sync_retry_delay, then doubles it up to SYNC_RETRY_MAX. Sleeps  ;;
;? in short slices so that a shutdown (sync_stop) is not held up.             ;;
;;----------------------------------------------------------------------------;;
;> IN : none                                                                  ;;
;< OUT: none                                                                  ;;
;? Clobbers eax, ebx, ecx.                                                    ;;
;;============================================================================;;
sync_backoff_wait:
        mov      ecx, [sync_retry_delay]

.slice:
        cmp      dword [sync_stop], 0
        jnz      .grow
        push     ecx
        mcall    SF_SLEEP, SYNC_RETRY_SLICE
        pop      ecx
        sub      ecx, SYNC_RETRY_SLICE
        ja       .slice

.grow:
        mov      eax, [sync_retry_delay]
        shl      eax, 1
        cmp      eax, SYNC_RETRY_MAX
        jbe      @f
        mov      eax, SYNC_RETRY_MAX

  @@:
        mov      [sync_retry_delay], eax
        ret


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
        mov      dword [sync_error], SYNC_ERR_NONE
        mov      dword [sync_fail_count], 0
        mov      dword [sync_retry_delay], SYNC_RETRY_MIN

        DEBUGF   1, " . creating sync worker\n"

        mov      dword [sync_worker_stack], STACK_CANARY

        mcall    SF_THREAD_CONTROL, SSF_CREATE_THREAD, sync_worker_thread, \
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
;? Serialises access to the pagination job queue. Clobbers eax.               ;;
;;============================================================================;;
acquire_pag_queue_lock:
        push    ebx                                             ; mcall sets it
        mov     eax, 1
  .spin:
        xchg    eax, [pag_queue_lock]
        test    eax, eax
        jz      .locked
        mcall   SF_SLEEP, 1
        mov     eax, 1
        jmp     .spin
  .locked:
        pop     ebx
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
        cmp      dword [pag_worker_stack], STACK_CANARY
        je       @f
        DEBUGF   1, "!! pag worker stack overflow !!\n"
        mov      dword [pag_worker_stack], STACK_CANARY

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

        mov      dword [pag_worker_stack], STACK_CANARY

        mcall    SF_THREAD_CONTROL, SSF_CREATE_THREAD, pag_worker_thread, \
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
; maybe_enqueue_pagination ;//////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Checks the active room and enqueues a pagination job if appropriate. Call  ;;
;? it under state_lock.                                                       ;;
;;----------------------------------------------------------------------------;;
;? Clobbers eax.                                                              ;;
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


;;============================================================================;;
; scroll_load_older ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Loads older messages when the user has scrolled to the top.                ;;
;;----------------------------------------------------------------------------;;
;< OUT: none                                                                  ;;
;? Preserves all registers.                                                   ;;
;;============================================================================;;
scroll_load_older:
        pushad
        mov      dword [pag_chain_count], 0
        mov      dword [auto_pag_count], 0
        call     acquire_state_lock
        call     maybe_enqueue_pagination
        call     release_state_lock
        popad
        ret


;;============================================================================;;
; acquire_action_queue_lock / release_action_queue_lock ;/////////////////////;;
;;----------------------------------------------------------------------------;;
;? Serialises access to the action job queue. Clobbers eax.                   ;;
;;============================================================================;;
acquire_action_queue_lock:
        push     ebx                                            ; mcall sets it
        mov      eax, 1

.spin:
        xchg     eax, [action_queue_lock]
        test     eax, eax
        jz       .locked
        mcall    SF_SLEEP, 1
        mov      eax, 1
        jmp      .spin

.locked:
        pop      ebx
        ret

release_action_queue_lock:
        mov      dword [action_queue_lock], 0
        ret


;;============================================================================;;
; action_worker_thread ;//////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Runs the user's requests (ActionJob) one at a time, in queue order. Once   ;;
;? action_stop is set and the queue is empty, logs out and stops.             ;;
;;============================================================================;;
action_worker_thread:
        DEBUGF   1, " . action worker started\n"

.loop:
        cmp      dword [action_worker_stack], STACK_CANARY
        je       @f
        DEBUGF   1, "!! action worker stack overflow !!\n"
        mov      dword [action_worker_stack], STACK_CANARY

  @@:
; copy the job out under the queue lock
        call     acquire_action_queue_lock
        mov      eax, [action_queue_head]
        cmp      eax, [action_queue_tail]
        je       .idle

        imul     esi, eax, sizeof.ActionJob
        add      esi, action_queue
        mov      edi, action_current
        mov      ecx, sizeof.ActionJob
        cld
        rep      movsb

        inc      eax
        and      eax, ACTION_QUEUE_CAP - 1
        mov      [action_queue_head], eax
        call     release_action_queue_lock

        mov      eax, [action_current.kind]
        cmp      eax, ACTION_SEND
        jne      @f
        call     action_send
        jmp      .loop

  @@:
        cmp      eax, ACTION_DELETE
        jne      @f
        call     action_delete
        jmp      .loop

  @@:
        cmp      eax, ACTION_JOIN
        jne      @f
        call     action_join
        jmp      .loop

  @@:
        cmp      eax, ACTION_LEAVE
        jne      @f
        call     action_leave
        jmp      .loop

  @@:
        cmp      eax, ACTION_LOGIN
        jne      @f
        call     action_login
        jmp      .loop

  @@:
        cmp      eax, ACTION_EDIT
        jne      @f
        call     action_edit
        jmp      .loop

  @@:
        cmp      eax, ACTION_SEND_FILE
        jne      .loop
        call     action_send_file
        jmp      .loop

.idle:
        call     release_action_queue_lock
        cmp      dword [action_stop], 0
        jne      .done
        mcall    SF_SLEEP, 1
        jmp      .loop

.done:
        call     matrix_logout
        DEBUGF   1, " . action worker stopped\n"
        mov      dword [action_worker_alive], 0
        mov      dword [action_worker_tid], 0
        mcall    SF_TERMINATE_PROCESS


;;============================================================================;;
; start_action_worker ;///////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Starts the action worker thread.                                           ;;
;;============================================================================;;
start_action_worker:
        cmp      dword [action_worker_tid], 0
        jnz      .done

        mov      dword [action_worker_alive], 1
        mov      dword [action_worker_stack], STACK_CANARY

        mcall    SF_THREAD_CONTROL, SSF_CREATE_THREAD, action_worker_thread, \
                 action_worker_stack + ACTION_WORKER_STACK_SIZE

        cmp      eax, -1
        jne      .created
        mov      dword [action_worker_alive], 0
        DEBUGF   1, " !Error: failed to create action worker\n"
        jmp      .done

.created:
        mov      [action_worker_tid], eax
        DEBUGF   1, " . action worker created, tid=%d\n", eax

.done:
        ret


;;============================================================================;;
; terminate_workers ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Ends the workers that did not stop by themselves, so that none outlives    ;;
;? the main thread.                                                           ;;
;;============================================================================;;
terminate_workers:
        pushad
        mov      esi, .tids
        mov      edi, 4

.next:
        lodsd
        mov      ecx, [eax]
        test     ecx, ecx
        jz       @f
        DEBUGF   1, " . ending worker, tid=%d\n", ecx
        mcall    SF_SYSTEM, SSF_TERMINATE_THREAD_ID, ecx

  @@:
        dec      edi
        jnz      .next
        popad
        ret

align 4
.tids   dd       sync_worker_tid, pag_worker_tid, action_worker_tid, transfer_worker_tid


;;============================================================================;;
; action_send ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Sends action_current's message, then confirms its local echo, or marks it  ;;
;? not sent and offers it to send_restore.                                    ;;
;;============================================================================;;
action_send:
        mov      ebx, action_current
        call     matrix_send_message
        mov      ebp, eax

        call     acquire_state_lock
        call     echo_settle
        test     esi, esi
        jz       .unlock

; offer it to the UI thread for the input box, unless one is waiting
        cmp      dword [send_restore_len], 0
        jne      .unlock
        mov      eax, [action_current.txn]
        mov      [send_restore_txn], eax
        mov      dword [send_restore_kind], ACTION_SEND
        mov      esi, action_current.event_id                  ; a reply's target, or ""
        mov      edi, send_restore_event
        call     copy_asciiz
        mov      esi, action_current.room_id
        mov      edi, send_restore_room
        call     copy_asciiz
        mov      esi, action_current.text
        mov      edi, send_restore_text
        mov      ecx, [action_current.text_len]
        mov      [send_restore_len], ecx
        cld
        rep      movsb

.unlock:
        call     release_state_lock
        mov      dword [sync_dirty], 1
        ret


;;============================================================================;;
; echo_settle ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Settles action_current's local echo after its send: sent, it takes the     ;;
;? event ID (or goes, if sync already brought the message); failed, it is     ;;
;? marked "not sent". Nothing if sync already confirmed it.                   ;;
;? The caller holds state_lock.                                               ;;
;? Clobbers edx.                                                              ;;
;;----------------------------------------------------------------------------;;
;> IN : ebp = 0 if sent, else failed                                          ;;
;< OUT: esi = the echo if it failed, else 0                                   ;;
;;============================================================================;;
echo_settle:
        push     eax ebx edi
        xor      esi, esi
        mov      eax, action_current.room_id
        call     find_room_by_id
        test     ebx, ebx
        jz       .done
        mov      edi, ebx                       ; room
        mov      eax, [action_current.txn]
        call     find_pending_message
        test     ebx, ebx
        jz       .done                          ; sync already confirmed it

        test     ebp, ebp
        jnz      .failed

; sent: the echo takes the event ID, unless sync already brought the message
        push     ebx
        mov      ebx, edi
        lea      eax, [send_context + network_context.ctx_event_id]
        call     find_message_by_event_id
        test     ebx, ebx
        pop      esi                            ; the echo
        jnz      .drop_echo                     ; sync added its own copy

        lea      edi, [esi + Message.event_id]
        push     esi
        lea      esi, [send_context + network_context.ctx_event_id]
        call     copy_asciiz
        pop      esi
        and      dword [esi + Message.flags], not MESSAGE_FLAG_PENDING
        mov      dword [esi + Message.txn_id], 0
        xor      esi, esi
        jmp      .done

.drop_echo:
        mov      ebx, edi
        call     remove_message
        xor      esi, esi
        jmp      .done

.failed:
        DEBUGF   1, " !Error: failed to send message\n"
        or       dword [ebx + Message.flags], MESSAGE_FLAG_FAILED
        mov      esi, ebx

.done:
        pop      edi ebx eax
        ret


;;============================================================================;;
; action_send_file ;//////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Posts action_current's uploaded file to its room as a message of its kind  ;;
;? (m.file, m.image...), then settles its local echo like a text message's.   ;;
;;============================================================================;;
action_send_file:
        mov      ebx, action_current
        call     matrix_send_message
        mov      ebp, eax
        call     acquire_state_lock
        call     echo_settle
        call     release_state_lock
        mov      dword [sync_dirty], 1
        test     ebp, ebp
        jnz      .failed
        DEBUGF   1, " . send file: posted %s\n", action_current.text
        ret

.failed:
        DEBUGF   1, " !Error: send file: couldn't post %s\n", action_current.text
        ret


;;============================================================================;;
; action_slot ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Finds the free job slot at the queue's tail, for the UI thread to fill.    ;;
;;----------------------------------------------------------------------------;;
;< OUT: ebp = ActionJob*, 0 if the queue is full                              ;;
;;============================================================================;;
action_slot:
        push     eax ebx edx
        call     acquire_action_queue_lock
        mov      eax, [action_queue_tail]
        mov      ebp, eax
        inc      eax
        and      eax, ACTION_QUEUE_CAP - 1
        mov      edx, [action_queue_head]
        call     release_action_queue_lock
        cmp      eax, edx
        je       .full

; only the UI thread writes the slot at the tail
        imul     ebp, sizeof.ActionJob
        add      ebp, action_queue
        jmp      .done

.full:
        xor      ebp, ebp

.done:
        pop      edx ebx eax
        ret


;;============================================================================;;
; action_push ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Hands the slot from action_slot, now filled, to the worker.                ;;
;;============================================================================;;
action_push:
        push     eax ebx
        call     acquire_action_queue_lock
        mov      eax, [action_queue_tail]
        inc      eax
        and      eax, ACTION_QUEUE_CAP - 1
        mov      [action_queue_tail], eax
        call     release_action_queue_lock
        pop      ebx eax
        ret


;;============================================================================;;
; action_delete ;/////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Deletes action_current's message on the server and marks it deleted here   ;;
;? at once (the sync brings the same redaction later). Answers the dialog.    ;;
;;============================================================================;;
action_delete:
        mov      eax, action_current.room_id
        mov      ebx, action_current.event_id
        call     matrix_redact_event
        push     eax
        test     eax, eax
        jnz      .answer

        call     acquire_state_lock
        mov      eax, action_current.room_id
        call     find_room_by_id
        test     ebx, ebx
        jz       .unlock
        mov      eax, action_current.event_id
        call     find_message_by_event_id
        test     ebx, ebx
        jz       .unlock
        test     dword [ebx + Message.flags], MESSAGE_FLAG_DELETED
        jnz      .unlock
        call     mark_message_deleted

.unlock:
        call     release_state_lock
        mov      dword [sync_dirty], 1

.answer:
        pop      eax
        mov      [action_result], eax
        mov      dword [action_result_ready], 1
        ret


;;============================================================================;;
; action_join ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Joins the room in action_current.text and answers the dialog; a failure    ;;
;? leaves its message in join_error_ptr/len.                                  ;;
;;============================================================================;;
action_join:
        mov      eax, action_current.text
        call     matrix_join_room
        mov      [action_result], eax
        mov      dword [action_result_ready], 1
        ret


;;============================================================================;;
; action_leave ;//////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Leaves and forgets action_current's room, removes it here unless sync      ;;
;? already did, and answers the dialog.                                       ;;
;;============================================================================;;
action_leave:
        mov      eax, action_current.room_id
        call     matrix_leave_room
        test     eax, eax
        jnz      .answer

        mov      eax, action_current.room_id
        call     matrix_forget_room

        call     acquire_state_lock
        mov      eax, action_current.room_id
        call     find_room_by_id
        test     ebx, ebx
        jz       @f
        call     remove_room

  @@:
        call     release_state_lock
        xor      eax, eax

.answer:
        mov      [action_result], eax
        mov      dword [action_result_ready], 1
        ret


;;============================================================================;;
; action_login ;//////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Logs in with the login screen's fields, uploads the filters and runs the   ;;
;? first sync, then answers login_done. Uses sync_context: the sync worker    ;;
;? starts only after this.                                                    ;;
;;============================================================================;;
action_login:
        call     matrix_login
        test     eax, eax
        jnz      .answer

        DEBUGF   1, " . Uploading filters and fetching filter id...\n"
        mov      esi, filter_body_initial
        mov      edx, filter_body_initial.size
        mov      edi, filter_id_initial
        call     matrix_upload_filter
        test     eax, eax
        jz       @f
        DEBUGF   1, " !Error: uploading the initial sync filter\n"

  @@:
        mov      esi, filter_body
        mov      edx, filter_body.size
        mov      edi, filter_id_buf
        call     matrix_upload_filter
        test     eax, eax
        jz       @f
        DEBUGF   1, " !Error: uploading filter\n"

  @@:
        call     matrix_media_config
        DEBUGF   1, " . Fetching sync data...\n"
        call     matrix_sync
        test     eax, eax
        jz       @f
        DEBUGF   1, " !Error: fetching sync data\n"

; a failed first sync isn't a failed login: the sync worker retries
  @@:
        xor      eax, eax

.answer:
        mov      [action_result], eax
        mov      dword [action_result_ready], 1
        ret


;;============================================================================;;
; action_edit ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Sends action_current's edit, then shows the new text, or marks the         ;;
;? message "edit not saved" and offers the edit to send_restore.              ;;
;;============================================================================;;
action_edit:
        mov      ebx, action_current
        call     matrix_send_message
        mov      ebp, eax

        call     acquire_state_lock
        mov      eax, action_current.room_id
        call     find_room_by_id
        test     ebx, ebx
        jz       .unlock
        mov      eax, action_current.event_id
        call     find_message_by_event_id
        test     ebx, ebx
        jz       .unlock
        and      dword [ebx + Message.flags], not MESSAGE_FLAG_SAVING
        test     dword [ebx + Message.flags], MESSAGE_FLAG_DELETED
        jnz      .unlock
        test     ebp, ebp
        jnz      .failed

; saved: the new text at once, sync brings the same edit later
        mov      esi, action_current.text
        mov      ecx, [action_current.text_len]
        mov      edx, MESSAGE_FLAG_EDITED
        xor      eax, eax                                       ; we send none
        call     replace_message_body
        jmp      .unlock

.failed:
        DEBUGF   1, " !Error: failed to save an edit\n"
        or       dword [ebx + Message.flags], MESSAGE_FLAG_EDIT_FAILED

; offer it to the UI thread for the input box, unless one is waiting
        cmp      dword [send_restore_len], 0
        jne      .unlock
        mov      esi, action_current.room_id
        mov      edi, send_restore_room
        call     copy_asciiz
        mov      dword [send_restore_kind], ACTION_EDIT
        mov      esi, action_current.event_id
        mov      edi, send_restore_event
        call     copy_asciiz
        mov      esi, action_current.text
        mov      edi, send_restore_text
        mov      ecx, [action_current.text_len]
        mov      [send_restore_len], ecx
        cld
        rep      movsb

.unlock:
        call     release_state_lock
        mov      dword [sync_dirty], 1
        ret
