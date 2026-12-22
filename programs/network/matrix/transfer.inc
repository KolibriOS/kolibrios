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
; acquire_transfer_lock ;/////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Locks the transfers table. Clobbers eax.                                   ;;
;;============================================================================;;
acquire_transfer_lock:
        push     ebx                                            ; mcall sets it
        mov      eax, 1

.spin:
        xchg     eax, [transfer_lock]
        test     eax, eax
        jz       .locked
        mcall    SF_SLEEP, 1
        mov      eax, 1
        jmp      .spin

.locked:
        pop      ebx
        ret

release_transfer_lock:
        mov      dword [transfer_lock], 0
        ret


;;============================================================================;;
; transfer_queue ;////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Queues a download of the pending file (download_* buffers) to dialog_path, ;;
;? starting the transfer worker if needed. On the UI thread.                  ;;
;;----------------------------------------------------------------------------;;
;> IN : none                                                                  ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
transfer_queue:
        pushad
        call     start_transfer_worker
        call     acquire_transfer_lock
        mov      eax, TRANSFER_DOWNLOAD
        call     transfer_new
        test     edi, edi
        jz       .full
        mov      eax, [download_size]
        mov      [edi + Transfer.media_size], eax
        mov      ebx, edi
        mov      esi, download_room_id
        lea      edi, [ebx + Transfer.room_id]
        call     copy_asciiz
        mov      esi, download_event_id
        lea      edi, [ebx + Transfer.event_id]
        call     copy_asciiz
        mov      esi, download_link
        lea      edi, [ebx + Transfer.link]
        call     copy_asciiz
        mov      esi, dialog_path
        lea      edi, [ebx + Transfer.path]
        call     copy_asciiz
        mov      dword [ebx + Transfer.state], TRANSFER_QUEUED
        mov      dword [transfer_dirty], 1
        call     release_transfer_lock
        DEBUGF   1, " . download: queued %s\n", dialog_path
        popad
        ret

.full:
        call     release_transfer_lock
        DEBUGF   1, " !Error: download: %u transfers already waiting\n", TRANSFER_MAX
        popad
        ret


;;============================================================================;;
; upload_queue ;//////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Queues the picked file for upload to upload_room_id.                       ;;
;;----------------------------------------------------------------------------;;
;> IN : none: dialog_path, dialog_path_utf8, file_pick_size, upload_room_id,  ;;
;>      upload_txn                                                            ;;
;< OUT: eax = 1 if queued, 0 if all slots are busy                            ;;
;;============================================================================;;
upload_queue:
        pushad
        call     start_transfer_worker
        call     acquire_transfer_lock
        mov      eax, TRANSFER_UPLOAD
        call     transfer_new
        test     edi, edi
        jz       .full

        mov      eax, [file_pick_size]
        mov      [edi + Transfer.media_size], eax
        mov      [edi + Transfer.total], eax
        mov      eax, [upload_txn]
        mov      [edi + Transfer.txn], eax
        mov      byte [edi + Transfer.event_id], 0
        mov      byte [edi + Transfer.link], 0
        mov      ebp, edi
        mov      esi, upload_room_id
        lea      edi, [ebp + Transfer.room_id]
        call     copy_asciiz
        mov      esi, dialog_path
        lea      edi, [ebp + Transfer.path]
        call     copy_asciiz
        call     path_name
        mov      esi, ebx
        lea      edi, [ebp + Transfer.name]
        call     copy_asciiz
        lea      esi, [ebp + Transfer.name]
        call     mime_by_name
        mov      [ebp + Transfer.mime], eax
        mov      [ebp + Transfer.media_kind], edx
        mov      dword [ebp + Transfer.state], TRANSFER_QUEUED
        mov      dword [transfer_dirty], 1
        call     release_transfer_lock
        DEBUGF   1, " . upload: queued %s\n", dialog_path
        popad
        mov      eax, 1
        ret

.full:
        call     release_transfer_lock
        DEBUGF   1, " !Error: upload: %u transfers already waiting\n", TRANSFER_MAX
        popad
        xor      eax, eax
        ret


;;============================================================================;;
; transfer_new ;//////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Takes a slot for a new transfer and sets what every transfer starts with.  ;;
;? The caller holds transfer_lock.                                            ;;
;? Clobbers eax.                                                              ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = TRANSFER_DOWNLOAD or TRANSFER_UPLOAD                            ;;
;< OUT: edi = Transfer*, or 0 if all are waiting or running                   ;;
;;============================================================================;;
transfer_new:
        push     eax
        call     transfer_slot
        pop      eax
        test     edi, edi
        jz       .done
        mov      [edi + Transfer.kind], eax
        inc      dword [transfer_seq]
        mov      eax, [transfer_seq]
        mov      [edi + Transfer.seq], eax
        mov      dword [edi + Transfer.received], 0
        mov      dword [edi + Transfer.total], -1
        mov      dword [edi + Transfer.error], TRANSFER_ERR_NETWORK
        mov      dword [edi + Transfer.cancel], 0

.done:
        ret


;;============================================================================;;
; transfer_slot ;/////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Finds a slot for a new transfer: a free one, else the oldest finished one. ;;
;? The caller holds transfer_lock.                                            ;;
;;----------------------------------------------------------------------------;;
;> IN : none                                                                  ;;
;< OUT: edi = Transfer*, or 0 if all are waiting or running                   ;;
;;============================================================================;;
transfer_slot:
        push     eax ecx esi
        xor      edi, edi
        or       eax, -1                                        ; oldest seq so far
        mov      esi, transfers
        mov      ecx, TRANSFER_MAX

.next:
        cmp      dword [esi + Transfer.state], TRANSFER_FREE
        je       .free
        cmp      dword [esi + Transfer.kind], TRANSFER_UPLOAD    ; upload_poll frees those
        je       .skip
        cmp      dword [esi + Transfer.state], TRANSFER_DONE
        jb       .skip                                          ; waiting or running
        cmp      [esi + Transfer.seq], eax
        jae      .skip
        mov      eax, [esi + Transfer.seq]
        mov      edi, esi

.skip:
        add      esi, sizeof.Transfer
        dec      ecx
        jnz      .next
        jmp      .done

.free:
        mov      edi, esi

.done:
        pop      esi ecx eax
        ret


;;============================================================================;;
; transfer_card_text ;////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? The second line of a file card while its file moves or after:              ;;
;? "Waiting...", "42%  1.3 MB of 3.1 MB", "Saved", or why it failed; an       ;;
;? upload shows "Sending..." once all is sent. The newest transfer of the     ;;
;? message counts. The caller holds state_lock.                               ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Message* in the active room                                     ;;
;< OUT: eax = 1 if it has one, then:                                          ;;
;<      edx = text                                                            ;;
;<      esi = length                                                          ;;
;<      ecx = colour                                                          ;;
;<      eax = 0 if not                                                        ;;
;;============================================================================;;
transfer_card_text:
        push     ebx edi ebp
        call     acquire_transfer_lock
        call     transfer_find
        mov      ebx, eax
        test     ebx, ebx
        jz       .none

        mov      ecx, [color_txt_secondary]
        mov      eax, [ebx + Transfer.state]
        cmp      dword [ebx + Transfer.kind], TRANSFER_UPLOAD
        jne      .download

; all handed over, the answer not in yet: the network and the server may
; still take a while, so no "100%" meanwhile; then until upload_poll takes it
        mov      edx, str_upload_sending
        mov      esi, str_upload_sending.size
        cmp      eax, TRANSFER_DONE
        je       .found
        cmp      eax, TRANSFER_RUNNING
        jne      @f
        push     eax
        mov      eax, [ebx + Transfer.received]
        cmp      eax, [ebx + Transfer.total]
        pop      eax
        jae      .found

  @@:
        mov      ecx, COLOR_TXT_ERROR
        mov      edx, str_upload_failed
        mov      esi, str_upload_failed.size
        cmp      eax, TRANSFER_FAILED
        je       .found
        mov      ecx, [color_txt_secondary]

.download:
        mov      edx, str_transfer_waiting
        mov      esi, str_transfer_waiting.size
        cmp      eax, TRANSFER_QUEUED
        je       .found
        mov      edx, str_transfer_saved
        mov      esi, str_transfer_saved.size
        cmp      eax, TRANSFER_DONE
        je       .found
        cmp      eax, TRANSFER_RUNNING
        je       .progress

; failed: why
        mov      ecx, COLOR_TXT_ERROR
        mov      eax, [ebx + Transfer.error]
        mov      edx, [transfer_error_texts + eax * 4]
        mov      eax, edx
        call     strlen_asciiz
        mov      esi, eax
        jmp      .found

; "42%  1.3 MB of 3.1 MB", or just "1.3 MB" without a size
.progress:
        mov      edi, card_line
        mov      eax, [ebx + Transfer.total]
        cmp      eax, -1
        je       .received
        test     eax, eax
        jz       .received
        mov      ecx, eax
        mov      eax, 100
        cmp      [ebx + Transfer.received], ecx
        jae      @f                                             ; and the division can't overflow
        mov      eax, [ebx + Transfer.received]
        mov      edx, 100
        mul      edx
        div      ecx

  @@:
        call     itoa_decimal
        mov      dword [edi], '%  '
        add      edi, 3
        mov      eax, [ebx + Transfer.received]
        call     format_size
        mov      esi, str_transfer_of
        call     copy_asciiz
        mov      eax, [ebx + Transfer.total]
        call     format_size
        jmp      .built

.received:
        mov      eax, [ebx + Transfer.received]
        call     format_size

.built:
        mov      edx, card_line
        mov      esi, edi
        sub      esi, edx
        mov      ecx, [color_txt_secondary]

.found:
        call     release_transfer_lock
        mov      eax, 1
        pop      ebp edi ebx
        ret

.none:
        call     release_transfer_lock
        xor      eax, eax
        pop      ebp edi ebx
        ret


;;============================================================================;;
; transfer_find ;/////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Finds a message's newest transfer (highest seq), any state but free: a     ;;
;? download by event ID, an upload by its local echo's transaction.           ;;
;? The caller holds state_lock and transfer_lock.                             ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Message* in the active room                                     ;;
;< OUT: eax = Transfer*, or 0                                                 ;;
;;============================================================================;;
transfer_find:
        push     ecx edx esi edi
        xor      eax, eax
        xor      edx, edx                                       ; its seq
        mov      esi, transfers
        mov      ecx, TRANSFER_MAX

.next:
        cmp      dword [esi + Transfer.state], TRANSFER_FREE
        je       .skip
        cmp      [esi + Transfer.seq], edx
        jb       .skip
        cmp      dword [esi + Transfer.kind], TRANSFER_UPLOAD
        jne      .download

; an upload: its local echo, by transaction
        test     dword [ebx + Message.flags], MESSAGE_FLAG_PENDING
        jz       .skip
        mov      edi, [esi + Transfer.txn]
        cmp      edi, [ebx + Message.txn_id]
        jne      .skip
        jmp      .room

.download:
        push     esi
        lea      edi, [ebx + Message.event_id]
        add      esi, Transfer.event_id
        call     asciiz_equal
        pop      esi
        jne      .skip

.room:
        push     esi
        mov      edi, [active_room_ptr]
        add      edi, Room.id
        add      esi, Transfer.room_id
        call     asciiz_equal
        pop      esi
        jne      .skip
        mov      eax, esi
        mov      edx, [esi + Transfer.seq]

.skip:
        add      esi, sizeof.Transfer
        dec      ecx
        jnz      .next
        pop      edi esi edx ecx
        ret


;;============================================================================;;
; transfer_busy ;/////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Tells whether a message's file is waiting, downloading or uploading.       ;;
;? The caller holds state_lock.                                               ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Message* in the active room                                     ;;
;< OUT: eax = 1 if so, 0 if not                                               ;;
;;============================================================================;;
transfer_busy:
        call     acquire_transfer_lock
        call     transfer_find
        test     eax, eax
        jz       .done
        mov      eax, [eax + Transfer.state]
        cmp      eax, TRANSFER_RUNNING
        setbe    al                                             ; QUEUED or RUNNING
        movzx    eax, al

.done:
        call     release_transfer_lock
        ret


;;============================================================================;;
; transfer_cancel ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Cancels a message's download or upload: a waiting one is dropped, a        ;;
;? running one stops at the worker's next part (a download's partial file is  ;;
;? removed). A cancelled upload ends FAILED with TRANSFER_ERR_CANCELLED, for  ;;
;? upload_poll to remove its echo.                                            ;;
;? The caller holds state_lock.                                               ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Message* in the active room                                     ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
transfer_cancel:
        push     eax
        call     acquire_transfer_lock
        call     transfer_find
        test     eax, eax
        jz       .done
        cmp      dword [eax + Transfer.state], TRANSFER_QUEUED
        jne      .running
        cmp      dword [eax + Transfer.kind], TRANSFER_UPLOAD
        je       .upload
        mov      dword [eax + Transfer.state], TRANSFER_FREE
        DEBUGF   1, " . download: removed from the queue\n"
        jmp      .changed

; upload_poll removes its echo
.upload:
        mov      dword [eax + Transfer.error], TRANSFER_ERR_CANCELLED
        mov      dword [eax + Transfer.state], TRANSFER_FAILED
        DEBUGF   1, " . upload: removed from the queue\n"
        jmp      .changed

.running:
        cmp      dword [eax + Transfer.state], TRANSFER_RUNNING
        jne      .done
        mov      dword [eax + Transfer.cancel], 1

.changed:
        mov      dword [transfer_dirty], 1

.done:
        call     release_transfer_lock
        pop      eax
        ret


;;============================================================================;;
; asciiz_equal ;//////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Compares two NUL-terminated strings.                                       ;;
;;----------------------------------------------------------------------------;;
;> IN : esi, edi = the strings                                                ;;
;< OUT: ZF = 1 if equal                                                       ;;
;;============================================================================;;
asciiz_equal:
        push     eax esi edi

.next:
        mov      al, [esi]
        cmp      al, [edi]
        jne      .done
        inc      esi
        inc      edi
        test     al, al
        jnz      .next

.done:
        pop      edi esi eax
        ret


;;============================================================================;;
; upload_poll ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Hands each finished upload to the action worker, to post as a message of   ;;
;? its kind, and gives its echo the link; a failed one's echo is "not sent",  ;;
;? a cancelled one's is removed. Frees them. A full action queue waits for    ;;
;? the next call.                                                             ;;
;;============================================================================;;
upload_poll:
        pushad

; most of the time there is none: no locks for that (a dword read is atomic)
        mov      ebx, transfers
        mov      ecx, TRANSFER_MAX

.any:
        cmp      dword [ebx + Transfer.kind], TRANSFER_UPLOAD
        jne      .any_next
        cmp      dword [ebx + Transfer.state], TRANSFER_DONE
        jae      .lock                                          ; DONE or FAILED

.any_next:
        add      ebx, sizeof.Transfer
        dec      ecx
        jnz      .any
        popad
        ret

.lock:
        call     acquire_state_lock
        call     acquire_transfer_lock
        mov      ebx, transfers
        mov      ecx, TRANSFER_MAX

.next:
        cmp      dword [ebx + Transfer.kind], TRANSFER_UPLOAD
        jne      .skip
        cmp      dword [ebx + Transfer.state], TRANSFER_FAILED
        je       .failed
        cmp      dword [ebx + Transfer.state], TRANSFER_DONE
        jne      .skip

        call     action_slot
        test     ebp, ebp
        jz       .done
        mov      dword [ebp + ActionJob.kind], ACTION_SEND_FILE
        mov      eax, [ebx + Transfer.txn]
        mov      [ebp + ActionJob.txn], eax
        mov      eax, [ebx + Transfer.media_size]
        mov      [ebp + ActionJob.media_size], eax
        mov      eax, [ebx + Transfer.media_kind]
        mov      [ebp + ActionJob.media_kind], eax
        mov      eax, [ebx + Transfer.mime]
        mov      [ebp + ActionJob.media_mime], eax
        lea      esi, [ebx + Transfer.room_id]
        lea      edi, [ebp + ActionJob.room_id]
        call     copy_asciiz
        lea      esi, [ebx + Transfer.link]
        lea      edi, [ebp + ActionJob.media_link]
        call     copy_asciiz
        lea      esi, [ebx + Transfer.name]
        lea      edi, [ebp + ActionJob.text]
        call     copy_asciiz
        lea      esi, [ebp + ActionJob.text]
        sub      edi, esi
        mov      [ebp + ActionJob.text_len], edi
        mov      byte [ebp + ActionJob.event_id], 0
        mov      byte [ebp + ActionJob.mention], 0
        call     action_push

; the echo gets the link, so its card is complete once sent
        call     upload_echo
        test     eax, eax
        jz       .free
        push     ebx ebp
        mov      ebp, [ebp + ActionJob.text_len]
        mov      edx, ebx
        mov      ebx, eax
        mov      eax, [edx + Transfer.media_size]
        lea      esi, [edx + Transfer.name]
        lea      edx, [edx + Transfer.link]
        call     upload_media_build
        mov      eax, upload_media
        call     message_set_media
        pop      ebp ebx
        jmp      .free

.failed:
        call     upload_echo
        test     eax, eax
        jz       .free
        cmp      dword [ebx + Transfer.error], TRANSFER_ERR_CANCELLED
        je       .remove
        or       dword [eax + Message.flags], MESSAGE_FLAG_FAILED
        jmp      .free

.remove:
        push     ebx esi
        mov      esi, eax
        mov      ebx, edi
        call     remove_message
        pop      esi ebx

.free:
        mov      dword [ebx + Transfer.state], TRANSFER_FREE
        mov      dword [sync_dirty], 1

.skip:
        add      ebx, sizeof.Transfer
        dec      ecx
        jnz      .next

.done:
        call     release_transfer_lock
        call     release_state_lock
        popad
        ret


;;============================================================================;;
; upload_echo ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Finds an upload's local echo. The caller holds state_lock.                 ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Transfer* (an upload)                                           ;;
;< OUT: eax = Message*, or 0 if it is gone                                    ;;
;<      edi = its Room*                                                       ;;
;;============================================================================;;
upload_echo:
        push     ebx edx
        mov      edx, ebx
        lea      eax, [edx + Transfer.room_id]
        push     edx
        call     find_room_by_id
        pop      edx
        mov      edi, ebx
        xor      eax, eax
        test     ebx, ebx
        jz       .done
        mov      eax, [edx + Transfer.txn]
        call     find_pending_message
        mov      eax, ebx

.done:
        pop      edx ebx
        ret


;;============================================================================;;
; transfers_active ;//////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Counts the transfers waiting or running. Without the lock: a dword read is ;;
;? atomic, and a count a moment old is fine.                                  ;;
;;----------------------------------------------------------------------------;;
;> IN : none                                                                  ;;
;< OUT: eax = how many                                                        ;;
;;============================================================================;;
transfers_active:
        push     ecx esi
        xor      eax, eax
        mov      esi, transfers
        mov      ecx, TRANSFER_MAX

.next:
        cmp      dword [esi + Transfer.state], TRANSFER_QUEUED
        jb       @f
        cmp      dword [esi + Transfer.state], TRANSFER_RUNNING
        ja       @f
        inc      eax

  @@:
        add      esi, sizeof.Transfer
        dec      ecx
        jnz      .next
        pop      esi ecx
        ret


;;============================================================================;;
; close_clicked ;/////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? The window's close button: asks first if closing would stop transfers,     ;;
;? else exits. Asked already, or a dialog's job running: exits.               ;;
;;----------------------------------------------------------------------------;;
;? Event handler, entered with jmp; it never returns.                         ;;
;;============================================================================;;
close_clicked:
        cmp      dword [dialog_kind], DLG_QUIT
        je       exit
        cmp      dword [dialog_busy], 0
        jne      exit
        call     transfers_active
        test     eax, eax
        jz       exit
        mov      [quit_transfers], eax
        mov      eax, DLG_QUIT
        call     dialog_open
        jmp      redraw


;;============================================================================;;
; dialog_draw_quit_body ;/////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws the quit dialog's body: "Closing now stops N transfers."             ;;
;;============================================================================;;
dialog_draw_quit_body:
        pushad
        mov      esi, str_dg_quit_body1
        mov      edi, card_line
        call     copy_asciiz
        mov      eax, [quit_transfers]
        call     itoa_decimal
        mov      esi, str_dg_quit_body2
        call     copy_asciiz
        cmp      dword [quit_transfers], 1
        je       @f
        mov      byte [edi], 's'
        inc      edi

  @@:
        mov      byte [edi], '.'
        inc      edi
        mov      esi, edi
        mov      edx, card_line
        sub      esi, edx
        mov      eax, DIALOG_BODY_TOP
        call     dialog_text_pos
        mov      eax, DIALOG_TEXT_CHARS
        mov      ebx, [color_txt_secondary]
        call     draw_text_ellipsized
        popad
        ret


;;============================================================================;;
; transfer_poll ;/////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? From the main loop: posts finished uploads, and repaints the file cards    ;;
;? when a transfer changed state and every TRANSFER_REPAINT_TICKS while one   ;;
;? runs, for its progress.                                                    ;;
;;============================================================================;;
transfer_poll:
        pushad
        call     upload_poll
        xor      eax, eax
        xchg     eax, [transfer_dirty]
        test     eax, eax
        jnz      .repaint

        mov      esi, transfers
        mov      ecx, TRANSFER_MAX

.any:
        cmp      dword [esi + Transfer.state], TRANSFER_RUNNING
        je       .running
        add      esi, sizeof.Transfer
        dec      ecx
        jnz      .any
        jmp      .done

.running:
        mcall    SF_SYSTEM_GET, SSF_TIME_COUNT
        sub      eax, [transfer_painted]
        cmp      eax, TRANSFER_REPAINT_TICKS
        jb       .done

.repaint:
        mcall    SF_SYSTEM_GET, SSF_TIME_COUNT
        mov      [transfer_painted], eax
        call     repaint_file_cards

.done:
        popad
        ret


;;============================================================================;;
; transfer_worker_thread ;////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Runs the queued transfers one at a time, oldest first, on its own          ;;
;? connection, so a big file never holds up messages.                         ;;
;;============================================================================;;
transfer_worker_thread:
        DEBUGF   1, " . transfer worker started\n"

.loop:
        cmp      dword [transfer_worker_stack], STACK_CANARY
        je       @f
        DEBUGF   1, "!! transfer worker stack overflow !!\n"
        mov      dword [transfer_worker_stack], STACK_CANARY

  @@:
        cmp      dword [sync_stop], 0
        jnz      .done

; the oldest waiting one
        call     acquire_transfer_lock
        xor      ebx, ebx
        or       eax, -1
        mov      esi, transfers
        mov      ecx, TRANSFER_MAX

.find:
        cmp      dword [esi + Transfer.state], TRANSFER_QUEUED
        jne      .find_next
        cmp      [esi + Transfer.seq], eax
        jae      .find_next
        mov      eax, [esi + Transfer.seq]
        mov      ebx, esi

.find_next:
        add      esi, sizeof.Transfer
        dec      ecx
        jnz      .find
        test     ebx, ebx
        jz       .idle

; running: the UI leaves the slot alone, so it is read without the lock
        mov      dword [ebx + Transfer.state], TRANSFER_RUNNING
        mov      dword [transfer_dirty], 1
        call     release_transfer_lock
        cmp      dword [ebx + Transfer.kind], TRANSFER_UPLOAD
        je       .upload
        call     transfer_download
        jmp      .ran

.upload:
        call     transfer_upload

.ran:
        mov      ecx, TRANSFER_DONE
        test     eax, eax
        jz       @f
        mov      ecx, TRANSFER_FAILED
        js       @f
        mov      ecx, TRANSFER_FREE                             ; cancelled: the card is as before
        cmp      dword [ebx + Transfer.kind], TRANSFER_UPLOAD
        jne      @f
        mov      dword [ebx + Transfer.error], TRANSFER_ERR_CANCELLED
        mov      ecx, TRANSFER_FAILED                           ; upload_poll removes its echo

  @@:
        call     acquire_transfer_lock
        mov      [ebx + Transfer.state], ecx
        mov      dword [transfer_dirty], 1
        call     release_transfer_lock
        jmp      .loop

.idle:
        call     release_transfer_lock
        mcall    SF_SLEEP, 5
        jmp      .loop

.done:
        DEBUGF   1, " . transfer worker stopped\n"
        mov      dword [transfer_worker_alive], 0
        mov      dword [transfer_worker_tid], 0
        mcall    SF_TERMINATE_PROCESS


;;============================================================================;;
; start_transfer_worker ;/////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Starts the transfer worker thread, on the first transfer.                  ;;
;;============================================================================;;
start_transfer_worker:
        cmp      dword [transfer_worker_tid], 0
        jnz      .done

        mov      dword [transfer_worker_alive], 1
        mov      dword [transfer_worker_stack], STACK_CANARY

        mcall    SF_THREAD_CONTROL, SSF_CREATE_THREAD, transfer_worker_thread, \
                 transfer_worker_stack + TRANSFER_WORKER_STACK_SIZE

        cmp      eax, -1
        jne      .created
        mov      dword [transfer_worker_alive], 0
        DEBUGF   1, " !Error: failed to create transfer worker\n"
        jmp      .done

.created:
        mov      [transfer_worker_tid], eax

.done:
        ret


;;============================================================================;;
; transfer_download ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Downloads a file to its path, writing each 512 KiB buffer of http.obj as   ;;
;? it fills, so memory use doesn't grow with the file. The file is created    ;;
;? only once the server answers 200, and removed if the download fails.       ;;
;? A chunked reply must fit in one buffer. Gives up once sync_stop is set     ;;
;? (exit).                                                                    ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Transfer* (running)                                             ;;
;< OUT: eax = 0 if saved, -1 if not, 1 if cancelled                           ;;
;;============================================================================;;
transfer_download:
        pushad
        mov      ebp, transfer_context
        mov      dword [transfer_written], 0
        mov      dword [transfer_created], 0
        mov      dword [transfer_header_ok], 0

; /_matrix/client/v1/media/download/server/id, on our own homeserver
        mov      esi, str_media_download_path
        lea      edi, [ebp + network_context.ctx_path]
        call     copy_asciiz
        lea      esi, [ebx + Transfer.link]
        call     copy_asciiz
        lea      eax, [ebp + network_context.ctx_path]
        call     build_api_url
        mov      esi, eax
        call     build_auth_header
        invoke   HTTP_get, esi, 0, FLAG_STREAM or FLAG_REUSE_BUFFER, eax
        test     eax, eax
        jz       .no_connection
        mov      [transfer_http], eax

.receive:
        cmp      dword [sync_stop], 0
        jne      .stopped
        cmp      dword [ebx + Transfer.cancel], 0
        jne      .cancelled
        push     ebx                                            ; not kept on every error
        invoke   HTTP_receive, [transfer_http]
        pop      ebx
        mov      edx, [transfer_http]
        test     [edx + http_msg.flags], 0xFFFF0000             ; FLAG_*_ERROR and the like
        jnz      .http_error
        test     [edx + http_msg.flags], FLAG_GOT_HEADER
        jz       .wait

; nothing is written unless the server sends the file
        cmp      dword [transfer_header_ok], 0
        jne      .progress
        mov      ecx, [edx + http_msg.status]
        cmp      ecx, HTTP_OK
        jne      .bad_status
        mov      dword [transfer_header_ok], 1
        or       ecx, -1
        test     [edx + http_msg.flags], FLAG_CONTENT_LENGTH
        jz       @f
        mov      ecx, [edx + http_msg.content_length]

  @@:
        mov      [ebx + Transfer.total], ecx

.progress:
        mov      ecx, [edx + http_msg.content_received]
        mov      [ebx + Transfer.received], ecx

; a chunked reply only fits in one buffer: http.obj can't stream it
        test     [edx + http_msg.flags], FLAG_CHUNKED
        jz       .wait
        test     [edx + http_msg.flags], FLAG_GOT_ALL_DATA
        jnz      .wait
        cmp      [edx + http_msg.buffer_length], 0
        je       .too_big

; 0: the buffer is full or the file complete
.wait:
        test     eax, eax
        jz       .buffer_ready
        push     ebx                                            ; the Transfer: mcall sets ebx
        mcall    SF_SLEEP, 1
        pop      ebx
        jmp      .receive

.buffer_ready:
        cmp      dword [transfer_header_ok], 0
        je       .http_error
        call     transfer_write
        test     eax, eax
        jnz      .write_error
        test     [edx + http_msg.flags], FLAG_GOT_ALL_DATA
        jz       .receive
        lea      esi, [ebx + Transfer.path]
        DEBUGF   1, " . download: saved %u bytes to %s\n", [transfer_written], esi
        xor      eax, eax
        jmp      .free

; the server has no content for an empty file: still save it
.bad_status:
        cmp      ecx, HTTP_NOT_FOUND
        jne      .status_error
        cmp      dword [ebx + Transfer.media_size], 0
        jne      .status_error
        call     transfer_create_empty
        test     eax, eax
        jnz      .write_error
        lea      esi, [ebx + Transfer.path]
        DEBUGF   1, " . download: empty file, not on the server: created %s\n", esi
        xor      eax, eax
        jmp      .free

.status_error:
        cmp      ecx, HTTP_NOT_FOUND
        jne      @f
        mov      dword [ebx + Transfer.error], TRANSFER_ERR_NOT_FOUND

  @@:
        lea      esi, [ebx + Transfer.link]
        DEBUGF   1, " !Error: download: HTTP status %u for %s\n", ecx, esi
        jmp      .failed

.http_error:
        DEBUGF   1, " !Error: download: transfer failed, flags 0x%x\n", [edx + http_msg.flags]
        jmp      .failed

.too_big:
        DEBUGF   1, " !Error: download: chunked reply bigger than the buffer\n"
        jmp      .failed

.write_error:
        DEBUGF   1, " !Error: download: can't write the file (error %d)\n", eax
        mov      dword [ebx + Transfer.error], TRANSFER_ERR_WRITE
        jmp      .failed

.cancelled:
        DEBUGF   1, " . download: cancelled\n"
        call     transfer_remove_partial
        mov      eax, 1
        jmp      .free

.stopped:
        DEBUGF   1, " . download: stopped at exit\n"

.failed:
        call     transfer_remove_partial
        or       eax, -1

.free:
        push     eax
        invoke   HTTP_free, [transfer_http]
        pop      eax
        jmp      .done

.no_connection:
        DEBUGF   1, " !Error: download: can't connect\n"
        or       eax, -1

.done:
        mov      [esp + 28], eax
        popad
        ret


;;============================================================================;;
; transfer_upload ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Uploads a file to the media repository, reading and sending UPLOAD_CHUNK   ;;
;? bytes at a time, so memory use doesn't grow with the file. Puts the        ;;
;? "server/id" of the answer in Transfer.link. Gives up once sync_stop is     ;;
;? set (exit).                                                                ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Transfer* (running)                                             ;;
;< OUT: eax = 0 if uploaded, -1 if not, 1 if cancelled                        ;;
;;============================================================================;;
transfer_upload:
        pushad
        mov      ebp, transfer_context

; /_matrix/media/v3/upload?filename=name
        mov      esi, str_media_upload_path
        lea      edi, [ebp + network_context.ctx_path]
        call     copy_asciiz
        lea      esi, [ebx + Transfer.name]
        call     url_escape
        lea      eax, [ebp + network_context.ctx_path]
        call     build_api_url
        mov      esi, eax
        call     build_auth_header
        invoke   HTTP_post, esi, 0, 0, eax, [ebx + Transfer.mime], [ebx + Transfer.media_size]
        test     eax, eax
        jz       .no_connection
        mov      [transfer_http], eax

.next_part:
        cmp      dword [sync_stop], 0
        jne      .stopped
        cmp      dword [ebx + Transfer.cancel], 0
        jne      .cancelled
        mov      ecx, [ebx + Transfer.media_size]
        sub      ecx, [ebx + Transfer.received]
        jz       .sent
        cmp      ecx, UPLOAD_CHUNK
        jbe      @f
        mov      ecx, UPLOAD_CHUNK

  @@:
        call     upload_read
        test     eax, eax
        jnz      .read_error
        mov      esi, upload_buf

; a plain socket may take only part of it
.send:
        invoke   HTTP_send, [transfer_http], esi, ecx
        cmp      eax, -1
        je       .send_error
        test     eax, eax
        jnz      @f
        cmp      dword [sync_stop], 0                           ; stalled: still let exit and cancel in
        jne      .stopped
        cmp      dword [ebx + Transfer.cancel], 0
        jne      .cancelled
        push     ebx                                            ; the Transfer: mcall sets ebx
        mcall    SF_SLEEP, 1
        pop      ebx
        jmp      .send

  @@:
        add      esi, eax
        add      [ebx + Transfer.received], eax
        sub      ecx, eax
        jnz      .send
        jmp      .next_part

; then the server's answer
; http.obj times out 5 s after the last data received, or after the start:
; a body that took longer to send would time out at once
.sent:
        push     ebx
        mcall    SF_SYSTEM_GET, SSF_TIME_COUNT
        pop      ebx
        mov      [upload_wait_start], eax

.receive:
        cmp      dword [sync_stop], 0
        jne      .stopped
        cmp      dword [ebx + Transfer.cancel], 0
        jne      .cancelled
        push     ebx
        mcall    SF_SYSTEM_GET, SSF_TIME_COUNT
        pop      ebx
        mov      edx, eax
        sub      edx, [upload_wait_start]
        cmp      edx, UPLOAD_ANSWER_TICKS
        jae      @f
        mov      edx, [transfer_http]
        mov      [edx + http_msg.timestamp], eax                ; our limit instead

  @@:
        push     ebx                                            ; not kept on every error
        invoke   HTTP_receive, [transfer_http]
        pop      ebx
        test     eax, eax
        jz       .answered
        push     ebx
        mcall    SF_SLEEP, 1
        pop      ebx
        jmp      .receive

.answered:
        mov      edx, [transfer_http]
        test     [edx + http_msg.flags], 0xFFFF0000             ; FLAG_*_ERROR and the like
        jnz      .http_error
        test     [edx + http_msg.flags], FLAG_GOT_ALL_DATA
        jz       .http_error
        mov      ecx, [edx + http_msg.status]
        cmp      ecx, HTTP_OK
        jne      .status_error
        call     upload_read_uri
        test     eax, eax
        jnz      .bad_answer
        lea      esi, [ebx + Transfer.link]
        DEBUGF   1, " . upload: sent %u bytes, mxc://%s\n", [ebx + Transfer.received], esi
        xor      eax, eax
        jmp      .free

.status_error:
        DEBUGF   1, " !Error: upload: HTTP status %u\n", ecx
        jmp      .failed

.bad_answer:
        DEBUGF   1, " !Error: upload: no content_uri in the answer\n"
        jmp      .failed

.http_error:
        DEBUGF   1, " !Error: upload: transfer failed, flags 0x%x\n", [edx + http_msg.flags]
        jmp      .failed

.send_error:
        DEBUGF   1, " !Error: upload: send failed after %u bytes\n", [ebx + Transfer.received]
        jmp      .failed

.read_error:
        DEBUGF   1, " !Error: upload: can't read the file (error %d)\n", eax
        jmp      .failed

.cancelled:
        DEBUGF   1, " . upload: cancelled\n"
        mov      eax, 1
        jmp      .free

.stopped:
        DEBUGF   1, " . upload: stopped at exit\n"

.failed:
        or       eax, -1

.free:
        push     eax
        invoke   HTTP_free, [transfer_http]
        pop      eax
        jmp      .done

.no_connection:
        DEBUGF   1, " !Error: upload: can't connect\n"
        or       eax, -1

.done:
        mov      [esp + 28], eax
        popad
        ret


;;============================================================================;;
; upload_read ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Reads an upload's next part, from where the sending is, into upload_buf.   ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Transfer*                                                       ;;
;>      ecx = bytes                                                           ;;
;< OUT: eax = 0 if read, else the file system error (-1: the file shrank)     ;;
;;============================================================================;;
upload_read:
        push     ebx
        mov      dword [transfer_file_req], SSF_READ_FILE
        mov      eax, [ebx + Transfer.received]
        mov      [transfer_file_req + 4], eax                   ; offset
        mov      dword [transfer_file_req + 8], 0
        mov      [transfer_file_req + 12], ecx
        mov      dword [transfer_file_req + 16], upload_buf
        lea      eax, [ebx + Transfer.path]
        mov      [transfer_file_req.path], eax
        mcall    SF_FILE, transfer_file_req
        cmp      ebx, ecx
        jne      @f
        xor      eax, eax                                       ; all of it, even at the end
        jmp      .done

  @@:
        test     eax, eax
        jnz      .done
        or       eax, -1

.done:
        pop      ebx
        ret


;;============================================================================;;
; upload_read_uri ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Reads "content_uri" from the upload's answer into Transfer.link, as        ;;
;? "server/id".                                                               ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Transfer*                                                       ;;
;>      edx = http_msg*, complete                                             ;;
;< OUT: eax = 0 if read, -1 if not                                            ;;
;;============================================================================;;
upload_read_uri:
        push     ebx ecx edx esi edi
        mov      edi, ebx                                       ; edi = Transfer
        mov      esi, edx
        mov      eax, transfer_context
        call     json_arena_reset
        cinvoke  json_parse_ex, transfer_context + network_context.ctx_json_settings, \
                 [esi + http_msg.content_ptr], [esi + http_msg.content_received], 0
        test     eax, eax
        jz       .bad
        push     eax                                            ; the root

        mov      ebx, eax
        mov      eax, key_content_uri
        call     get_json_string
        or       eax, -1
        test     edx, edx
        jz       .free
        mov      esi, [edx + json_value.u_ptr]
        mov      ecx, [edx + json_value.u_length]
        add      edi, Transfer.link
        call     parse_mxc

.free:
        pop      ebx
        push     eax
        cinvoke  json_value_free_ex, transfer_context + network_context.ctx_json_settings, ebx
        pop      eax
        jmp      .done

.bad:
        or       eax, -1

.done:
        pop      edi esi edx ecx ebx
        ret


;;============================================================================;;
; transfer_write ;////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Writes what http.obj received since the last write, from the start of its  ;;
;? (reused) buffer: creates the file the first time, then appends. A file     ;;
;? that a full or failing disk may have left cut short is marked for removal. ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Transfer*                                                       ;;
;>      edx = http_msg*                                                       ;;
;< OUT: eax = 0 if written, else the file system error (-1: disk full)        ;;
;;============================================================================;;
transfer_write:
        push     ebx ecx
        mov      ecx, [edx + http_msg.content_received]
        sub      ecx, [transfer_written]
        mov      eax, SSF_WRITE_FILE
        cmp      dword [transfer_created], 0
        jne      @f
        mov      eax, SSF_CREATE_FILE                           ; or replace

  @@:
        mov      [transfer_file_req], eax
        mov      eax, [transfer_written]
        mov      [transfer_file_req + 4], eax                   ; offset
        mov      [transfer_file_req + 12], ecx
        mov      eax, [edx + http_msg.content_ptr]
        mov      [transfer_file_req + 16], eax
        lea      eax, [ebx + Transfer.path]
        mov      [transfer_file_req.path], eax
        mcall    SF_FILE, transfer_file_req
        test     eax, eax
        jz       .written
        cmp      eax, FILE_ERR_DISK_FULL
        je       @f
        cmp      eax, FILE_ERR_DEVICE
        jne      .done

  @@:
        mov      dword [transfer_created], 1                    ; it may be there, cut short
        jmp      .done

.written:
        mov      dword [transfer_created], 1
        add      [transfer_written], ebx
        cmp      ebx, ecx
        je       .done
        or       eax, -1                                        ; only part of it fit

.done:
        pop      ecx ebx
        ret


;;============================================================================;;
; transfer_create_empty ;/////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Creates (or empties) a download's file, with no content.                   ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Transfer*                                                       ;;
;< OUT: eax = 0 if created, else the file system error                        ;;
;;============================================================================;;
transfer_create_empty:
        push     ebx
        mov      dword [transfer_file_req], SSF_CREATE_FILE
        mov      dword [transfer_file_req + 4], 0
        mov      dword [transfer_file_req + 8], 0
        mov      dword [transfer_file_req + 12], 0              ; size
        lea      eax, [ebx + Transfer.path]
        mov      [transfer_file_req.path], eax
        mcall    SF_FILE, transfer_file_req
        pop      ebx
        ret


;;============================================================================;;
; transfer_remove_partial ;///////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Deletes a download's file if it was created: it is incomplete.             ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Transfer*                                                       ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
transfer_remove_partial:
        pushad
        cmp      dword [transfer_created], 0
        je       .done
        mov      edi, transfer_file_req
        xor      eax, eax
        mov      ecx, 5
        cld
        rep      stosd
        mov      dword [transfer_file_req], SSF_DELETE
        lea      eax, [ebx + Transfer.path]
        mov      [transfer_file_req.path], eax
        mcall    SF_FILE, transfer_file_req
        DEBUGF   1, " . download: partial file removed (%d)\n", eax

.done:
        popad
        ret
