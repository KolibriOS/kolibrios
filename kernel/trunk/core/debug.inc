;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;;                                                              ;;
;; Copyright (C) KolibriOS team 2004-2024. All rights reserved. ;;
;; Distributed under terms of the GNU General Public License    ;;
;;                                                              ;;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;


; diamond, 2006
sys_debug_services:
        cmp     ebx, sys_debug_services_table.count
        jae     @f
        jmp     dword [sys_debug_services_table + ebx*4]
@@:
        ret
iglobal
align 4
sys_debug_services_table:
        dd      debug_set_event_data
        dd      debug_getcontext
        dd      debug_setcontext
        dd      debug_detach
        dd      debug_suspend
        dd      debug_resume
        dd      debug_read_process_memory
        dd      debug_write_process_memory
        dd      debug_terminate
        dd      debug_set_drx
.count  = ($ - sys_debug_services_table)/4
endg

debug_set_event_data:
; in: ecx = pointer
; destroys eax
        mov     eax, [current_slot]
        mov     [eax + APPDATA.dbg_event_mem], ecx
        ret

get_debuggee_thread:
; in: ecx=PID
; out: CF=1 if error
;      CF=0 and eax = pointer to APPDATA if ok
; out: interrupts disabled
        cli
        mov     eax, ecx
        call    pid_to_thread
        test    eax, eax
        jz      .ret_bad

        push    ebx
        mov     ebx, [current_slot]
        cmp     [eax + APPDATA.debugger_thread], ebx
        pop     ebx
        jnz     .ret_bad
;       clc     ; automatically
        ret
.ret_bad:
        stc
        ret

debug_detach:
; in: ecx=pid
; destroys eax,ebx
        call    get_debuggee_thread
        jc      .ret
        and     dword [eax + APPDATA.debugger_thread], 0
        call    do_resume
.ret:
        sti
        ret

debug_terminate:
; in: ecx=pid
        call    get_debuggee_thread
        jc      debug_detach.ret
        mov     ecx, eax

        movzx   ecx, ch ; del when sysfn_term... will using APPDATA
        jmp     sysfn_terminate

debug_suspend:
; in: ecx=pid
; destroys eax,ecx
        call    get_debuggee_thread
        jc      .ret

; every thread that draws waits for a holder of the window map lock, so it
; stops in win_map_unlock
        test    [eax + APPDATA.win_map_held], WIN_MAP_HELD_READ or WIN_MAP_HELD_WRITE
        jz      @f
        lock or [eax + APPDATA.win_map_held], WIN_MAP_HELD_SUSPEND
        jmp     .ret
@@:
        mov     cl, [eax + APPDATA.state] ; process state
        test    cl, cl
        jz      .1
        cmp     cl, TSTATE_WAITING
        jnz     .ret
        mov     cl, TSTATE_WAIT_SUSPENDED
.2:
        mov     [eax + APPDATA.state], cl
.ret:
        sti
        ret
.1:
        inc     ecx
        jmp     .2

; win_map_unlock: the thread has let the lock go; it stops unless the
; debugger has resumed it since debug_suspend
debug_suspend_deferred:
        pushfd
        cli
        mov     eax, [current_slot]
        test    [eax + APPDATA.win_map_held], WIN_MAP_HELD_SUSPEND
        jz      .ret
        lock and [eax + APPDATA.win_map_held], not WIN_MAP_HELD_SUSPEND
        mov     [eax + APPDATA.state], TSTATE_RUN_SUSPENDED
        call    change_task
.ret:
        popfd
        ret

do_resume:
        lock and [eax + APPDATA.win_map_held], not WIN_MAP_HELD_SUSPEND
        mov     cl, [eax + APPDATA.state]
        cmp     cl, TSTATE_RUN_SUSPENDED
        jz      .1
        cmp     cl, TSTATE_WAIT_SUSPENDED
        jnz     .ret
        mov     cl, TSTATE_WAITING
.2:
        mov     [eax + APPDATA.state], cl
.ret:
        ret
.1:
        dec     ecx
        jmp     .2

debug_resume:
; in: ecx=pid
; destroys eax,ebx
        call    get_debuggee_thread
        jc      .ret

        call    do_resume
.ret:
        sti
        ret

debug_getcontext:
; in:
; ecx=pid
; edx=sizeof(CONTEXT)
; esi->CONTEXT
; destroys eax,ebx,ecx,edx,esi,edi, ebp

        xor     ebx, ebx            ; 0 - get only gp regs
        cmp     edx, 40
        je      .std_ctx

        cmp     edx, 48+288
        jne     .ret

        inc     ebx                 ; 1 - get sse context
                                  ; TODO legacy 32-bit FPU/MMX context
.std_ctx:
        call    get_debuggee_thread
        jc      .ret

        cmp     eax, [fpu_owner]
        jne     @f
        inc     bh                ; set swap context flag
@@:
        mov     edi, esi
        mov     eax, [eax + APPDATA.pl0_stack]
        lea     esi, [eax + RING0_STACK_SIZE]

.ring0:
; note that following code assumes that all interrupt/exception handlers
; save ring-3 context by pushad in this order
; top of ring0 stack: ring3 stack ptr (ss+esp), iret data (cs+eip+eflags), pushad
        sub     esi, 8+12+20h
        lodsd                     ;edi
        mov     [edi+24h], eax
        lodsd                     ;esi
        mov     [edi+20h], eax
        lodsd                     ; ebp
        mov     [edi+1Ch], eax
        lodsd                     ;esp
        lodsd                     ;ebx
        mov     [edi+14h], eax
        lodsd                     ;edx
        mov     [edi+10h], eax
        lodsd                     ;ecx
        mov     [edi+0Ch], eax
        lodsd                     ;eax
        mov     [edi+8], eax
        lodsd                     ;eip
        mov     [edi], eax
        lodsd                     ;cs
        lodsd                     ;eflags
        mov     [edi+4], eax
        lodsd                     ;esp
        mov     [edi+18h], eax

        dec     bl
        js      .ret
        dec     bl
        jns     .ret

        test    bh, bh            ; check swap flag
        jz      @F

        ffree   st0               ; swap context
@@:

        add     esi, 4            ;top of ring0 stack
                                  ;fpu/sse context saved here
        add     edi, 40
        mov     eax, 1            ;sse context
        stosd
        xor     eax, eax          ;reserved dword
        stosd

        mov     ecx, 288/4
        rep movsd                 ;copy sse context

.ret:
        sti
        ret

debug_setcontext:
; in:
; ecx=pid
; edx=sizeof(CONTEXT)
; esi->CONTEXT
; destroys eax,ecx,edx,esi,edi
        cmp     edx, 28h
        jnz     .ret

        call    get_debuggee_thread
        jc      .stiret

        mov     eax, [eax + APPDATA.pl0_stack]
        lea     edi, [eax + RING0_STACK_SIZE]

.ring0:
        sub     edi, 8+12+20h
        mov     eax, [esi+24h]    ;edi
        stosd
        mov     eax, [esi+20h]    ;esi
        stosd
        mov     eax, [esi+1Ch]    ;ebp
        stosd
        scasd
        mov     eax, [esi+14h]    ;ebx
        stosd
        mov     eax, [esi+10h]    ;edx
        stosd
        mov     eax, [esi+0Ch]    ;ecx
        stosd
        mov     eax, [esi+8]      ;eax
        stosd
        mov     eax, [esi]        ;eip
        stosd
        scasd
        mov     eax, [esi+4]      ;eflags
        stosd
        mov     eax, [esi+18h]    ;esp
        stosd
.stiret:
        sti
.ret:
        ret

debug_set_drx:
        call    get_debuggee_thread
        jc      .errret

        mov     ebp, eax
        lea     eax, [eax + APPDATA.dbg_regs]
; [eax]=dr0, [eax+4]=dr1, [eax+8]=dr2, [eax+C]=dr3
; [eax+10]=dr7
        cmp     esi, OS_BASE
        jae     .errret

        cmp     dl, 3
        ja      .errret
        mov     ecx, dr7
;fix me
        xchg    ecx, edx
        shr     edx, cl
        shr     edx, cl
        xchg    ecx, edx

        test    ecx, 2          ; bit 1+2*index = G0..G3, global break enable
        jnz     .errret2
        test    dh, dh
        jns     .new
; clear breakpoint
        movzx   edx, dl
        add     edx, edx
        and     dword [eax + edx*2], 0    ; clear DR<i>
        btr     dword [eax + 10h], edx    ; clear L<i> bit
        test    byte [eax + 10h], 55h
        jnz     .okret
        and     [ebp + APPDATA.dbg_state], not 1
.okret:
        and     dword [esp + SYSCALL_STACK.eax], 0
        sti
        ret
.errret:
        sti
        mov     dword [esp + SYSCALL_STACK.eax], 1
        ret
.errret2:
        sti
        mov     dword [esp + SYSCALL_STACK.eax], 2
        ret
.new:
; add new breakpoint
; dl=index; dh=flags; esi=address
        test    dh, 0xF0
        jnz     .errret
        mov     cl, dh
        and     cl, 3
        cmp     cl, 2
        jz      .errret
        mov     cl, dh
        shr     cl, 2
        cmp     cl, 2
        jz      .errret

        mov     ebx, esi
        test    bl, dl

        jnz     .errret
        or      byte [eax + 10h+1], 3     ; set GE and LE flags

        movzx   edx, dh
        movzx   ecx, dl
        add     ecx, ecx
        bts     dword [eax + 10h], ecx    ; set L<i> flag
        add     ecx, ecx
        mov     [eax + ecx], ebx;esi      ; set DR<i>
        shl     edx, cl
        mov     ebx, 0xF
        shl     ebx, cl
        not     ebx
        and     [eax + 10h+2], bx
        or      [eax + 10h+2], dx         ; set R/W and LEN fields
        or      [ebp + APPDATA.dbg_state], 1
        jmp     .okret

debug_read_process_memory:
; in:
; ecx=pid
; edx=length
; edi->buffer in debugger
; esi=address in debuggee
; out: [esp+36]=sizeof(read)
; destroys all
        call    get_debuggee_thread
        jc      .err

        mov     ecx, edi
        call    read_process_memory
        sti
        mov     dword [esp + SYSCALL_STACK.eax], eax
        ret
.err:
        or      dword [esp + SYSCALL_STACK.eax], -1
        ret

debug_write_process_memory:
; in:
; ecx=pid
; edx=length
; edi->buffer in debugger
; esi=address in debuggee
; out: [esp+36]=sizeof(write)
; destroys all
        call    get_debuggee_thread
        jc      debug_read_process_memory.err

        mov     ecx, edi
        call    write_process_memory
        sti
        mov     [esp + SYSCALL_STACK.eax], eax
        ret

debugger_notify:
; in: eax=debugger thread
;     ecx=size of debug message
;     [esp+4]..[esp+4+ecx]=message
; interrupts must be disabled!
; destroys all general registers
; interrupts remain disabled
        xchg    ebp, eax
        mov     edi, [timer_ticks]
        add     edi, 500        ; 5 sec timeout
.1:
        mov     esi, [ebp + APPDATA.dbg_event_mem]
        test    esi, esi
        jz      .ret
; read buffer header
        push    ecx
        push    eax
        push    eax
        mov     eax, ebp
        mov     ecx, esp
        mov     edx, 8
        call    read_process_memory
        cmp     eax, edx
        jz      @f
        add     esp, 12
        jmp     .ret
@@:
        cmp     dword [ecx], 0
        jg      @f
.2:
        pop     ecx
        pop     ecx
        pop     ecx
        cmp     dword [current_slot_idx], 1
        jnz     .notos
        cmp     [timer_ticks], edi
        jae     .ret
.notos:
        sti
        call    change_task
        cli
        jmp     .1
@@:
        mov     edx, [ecx+8]
        add     edx, [ecx+4]
        cmp     edx, [ecx]
        ja      .2
; advance buffer position
        push    edx
        mov     edx, 4
        sub     ecx, edx
        mov     eax, ebp
        add     esi, edx
        call    write_process_memory
        pop     eax
; write message
        mov     eax, ebp
        add     esi, edx
        add     esi, [ecx+8]
        add     ecx, 20
        pop     edx
        pop     edx
        pop     edx
        call    write_process_memory
; new debug event
        or      [ebp + APPDATA.occurred_events], EVENT_DEBUG
.ret:
        ret
