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
; draw_file_card ;////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws a file message's card: icon, name, size or state, and the download   ;;
;? button. Drawn only whole, so typed text can never look like one.           ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Message* (with media)                                           ;;
;>      edi = top Y                                                           ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
draw_file_card:
        pushad

; drawn whole or not at all
        lea      eax, [edi + FILE_CARD_H]
        mov      edx, [chat_visible_h]
        add      edx, CHAT_CONTENT_TOP
        cmp      eax, edx
        ja       .done
        mov      [card_top], edi
        mov      eax, [chat_text_x]
        mov      [card_left], eax
        mov      [card_message], ebx
        mov      eax, [ebx + Message.media_ptr]
        mov      [card_media], eax
        mov      eax, [ebx + Message.body_ptr]
        mov      [card_body], eax
        call     message_can_download
        test     eax, eax
        jnz      @f
        test     dword [ebx + Message.flags], MESSAGE_FLAG_PENDING
        jz       @f
        call     transfer_busy                                  ; our upload: its cancel

  @@:
        mov      [card_button], eax

; FILE_CARD_W, or the chat's width if narrower
        mov      eax, [xsize]
        sub      eax, SCROLLBAR_WIDTH + CHAT_RIGHT_MARGIN
        sub      eax, [card_left]
        cmp      eax, FILE_CARD_W
        jle      @f
        mov      eax, FILE_CARD_W

  @@:
        mov      [card_width], eax
        call     file_card_record

; the text fits between the icon and the button
        sub      eax, FILE_CARD_TEXT_X + FILE_CARD_PAD_X
        cmp      dword [card_button], 0
        je       @f
        sub      eax, FILE_BTN_SIZE + FILE_BTN_MARGIN

  @@:
        cmp      eax, FONT_CHAR_W
        jl       .done
        xor      edx, edx
        mov      ecx, FONT_CHAR_W
        div      ecx
        mov      [card_text_chars], eax

; border, then the fill inside it
        mov      ebx, [card_width]
        mov      eax, [card_left]
        shl      eax, 16
        add      ebx, eax                                       ; <x, w>
        mov      ecx, [card_top]
        shl      ecx, 16
        add      ecx, FILE_CARD_H                               ; <y, h>
        mov      edx, [color_line]
        mcall    SF_DRAW_RECT
        add      ebx, (1 shl 16) - 2
        add      ecx, (1 shl 16) - 2
        mov      edx, [color_bg_card]
        mcall    SF_DRAW_RECT

; the icon
        mov      ebx, edx
        mov      eax, [card_media]
        mov      eax, [eax + MediaInfo.icon]
        mov      edx, [card_left]
        add      edx, FILE_CARD_PAD_X
        shl      edx, 16
        add      edx, [card_top]
        add      edx, (FILE_CARD_H - FILE_ICON_SIZE) / 2
        call     draw_file_icon

; the name
        mov      eax, [card_media]
        call     media_name
        mov      edx, eax
        call     strlen_asciiz
        mov      esi, eax
        mov      ecx, [card_left]
        add      ecx, FILE_CARD_TEXT_X
        shl      ecx, 16
        add      ecx, [card_top]
        add      ecx, FILE_CARD_PAD_Y
        mov      eax, [card_text_chars]
        mov      ebx, [color_txt]
        call     draw_name_ellipsized

; then its download, or the size or state
        mov      ebx, [card_message]
        call     transfer_card_text
        test     eax, eax
        jnz      @f
        mov      eax, [card_media]
        call     file_card_line
        mov      ecx, [color_txt_secondary]

  @@:
        mov      ebx, ecx
        mov      ecx, [card_left]
        add      ecx, FILE_CARD_TEXT_X
        shl      ecx, 16
        add      ecx, [card_top]
        add      ecx, FILE_CARD_PAD_Y + BODY_LINE_H
        mov      eax, [card_text_chars]
        call     draw_text_ellipsized

        cmp      dword [card_button], 0
        je       .done
        call     draw_file_button

.done:
        popad
        ret


;;============================================================================;;
; file_card_record ;//////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? A full draw remembers the card being drawn in file_hits: for clicks on its ;;
;? button, and for repainting its progress, button or not.                    ;;
;;----------------------------------------------------------------------------;;
;> IN : card_* of draw_file_card                                              ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
file_card_record:
        pushad
        cmp      dword [dwt_record_links], 0
        je       .done
        mov      ecx, [file_hit_count]
        cmp      ecx, FILE_HIT_MAX
        jae      .done
        imul     ecx, sizeof.FileHit
        add      ecx, file_hits
        mov      eax, [card_body]
        mov      [ecx + FileHit.body_ptr], eax
        mov      eax, [card_button]
        mov      [ecx + FileHit.button], eax
        mov      eax, [card_top]
        add      eax, FILE_BTN_MARGIN
        mov      [ecx + FileHit.top], eax
        mov      eax, [card_left]
        add      eax, [card_width]
        sub      eax, FILE_BTN_MARGIN + FILE_BTN_SIZE
        mov      [ecx + FileHit.left], eax
        inc      dword [file_hit_count]

.done:
        popad
        ret


;;============================================================================;;
; draw_file_button ;//////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws the button of the card being drawn (download or cancel), lit while   ;;
;? the mouse is over it.                                                      ;;
;;----------------------------------------------------------------------------;;
;> IN : card_* of draw_file_card                                              ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
draw_file_button:
        pushad
        mov      edi, [card_left]
        add      edi, [card_width]
        sub      edi, FILE_BTN_MARGIN + FILE_BTN_SIZE           ; edi = left
        mov      ebp, [card_top]
        add      ebp, FILE_BTN_MARGIN                           ; ebp = top

; lit if the mouse is on it, unless the menu or a dialog has it
        mcall    SF_MOUSE_GET, SSF_WINDOW_POSITION              ; sets ebx: colours after it
        movsx    edx, ax                                        ; y
        sar      eax, 16                                        ; x
        mov      ebx, [color_bg_card]
        mov      esi, [color_txt_secondary]
        cmp      dword [menu_pid], 0
        jne      .draw
        cmp      dword [dialog_kind], DLG_NONE
        jne      .draw
        sub      eax, edi
        cmp      eax, FILE_BTN_SIZE
        jae      .draw
        sub      edx, ebp
        cmp      edx, FILE_BTN_SIZE
        jae      .draw
        mov      eax, [card_body]
        mov      [file_btn_hover], eax
        mov      ebx, [color_bg_file_btn]
        mov      esi, COLOR_RAW_ACCENT

.draw:
        push     ebx
        mov      edx, ebx
        mov      ebx, edi
        shl      ebx, 16
        add      ebx, FILE_BTN_SIZE                             ; <x, w>
        mov      ecx, ebp
        shl      ecx, 16
        add      ecx, FILE_BTN_SIZE                             ; <y, h>
        mcall    SF_DRAW_RECT
        pop      ebx

        mov      eax, esi
        and      eax, 0x00FFFFFF
        lea      edx, [edi + FILE_BTN_ICON_PAD]
        shl      edx, 16
        lea      edx, [edx + ebp + FILE_BTN_ICON_PAD]
        mov      esi, icon_download
        push     eax ebx
        mov      ebx, [card_message]
        call     transfer_busy                                  ; then it cancels
        test     eax, eax
        pop      ebx eax
        jz       @f
        mov      esi, icon_cancel

  @@:
        call     draw_mono_icon
        popad
        ret


;;============================================================================;;
; repaint_file_cards ;////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Redraws the drawn file cards (file_hits) in place, for their transfer's    ;;
;? state.                                                                     ;;
;;============================================================================;;
repaint_file_cards:
        pushad
        cmp      dword [current_window], WINDOW_MAIN
        jne      .done
        cmp      dword [dialog_kind], DLG_NONE
        jne      .done
        call     acquire_state_lock
        call     drawn_state
        cmp      eax, [drawn_room]
        jne      .stale
        cmp      ecx, [drawn_count]
        jne      .stale
        cmp      edx, [drawn_offset]
        jne      .stale

        mov      dword [dwt_record_links], 0                    ; the hits stay as they are
        mov      esi, file_hits
        mov      ecx, [file_hit_count]

.card:
        test     ecx, ecx
        jz       .unlock
        push     ecx esi
        mov      eax, [esi + FileHit.body_ptr]
        mov      edi, [esi + FileHit.top]
        sub      edi, FILE_BTN_MARGIN
        mov      ebx, [active_room_ptr]
        call     find_message_by_body
        test     ebx, ebx
        jz       @f
        call     draw_file_card

  @@:
        pop      esi ecx
        add      esi, sizeof.FileHit
        dec      ecx
        jmp      .card

.stale:
        mov      dword [sync_dirty], 1

.unlock:
        call     release_state_lock

.done:
        popad
        ret


;;============================================================================;;
; file_button_at_mouse ;//////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Finds the drawn card button under the mouse, from file_hits.               ;;
;;----------------------------------------------------------------------------;;
;> IN : none                                                                  ;;
;< OUT: eax = its FileHit, or 0                                               ;;
;;============================================================================;;
file_button_at_mouse:
        push     ebx ecx edx esi
        mcall    SF_MOUSE_GET, SSF_WINDOW_POSITION
        movsx    edx, ax                                        ; y
        sar      eax, 16                                        ; x
        mov      esi, file_hits
        mov      ecx, [file_hit_count]

.find:
        test     ecx, ecx
        jz       .none
        cmp      dword [esi + FileHit.button], 0
        je       .next
        mov      ebx, eax
        sub      ebx, [esi + FileHit.left]
        cmp      ebx, FILE_BTN_SIZE
        jae      .next
        mov      ebx, edx
        sub      ebx, [esi + FileHit.top]
        cmp      ebx, FILE_BTN_SIZE
        jb       .found

.next:
        add      esi, sizeof.FileHit
        dec      ecx
        jmp      .find

.found:
        mov      eax, esi
        pop      esi edx ecx ebx
        ret

.none:
        xor      eax, eax
        pop      esi edx ecx ebx
        ret


;;============================================================================;;
; file_button_click ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Downloads the file whose button is under the mouse, or cancels its         ;;
;? transfer if it is waiting or running.                                      ;;
;;----------------------------------------------------------------------------;;
;> IN : none                                                                  ;;
;< OUT: eax = 1 if the mouse was on a button, 0 if not                        ;;
;;============================================================================;;
file_button_click:
        call     file_button_at_mouse
        test     eax, eax
        jz       .done
        mov      eax, [eax + FileHit.body_ptr]
        push     eax
        call     file_cancel
        test     eax, eax
        pop      eax
        jnz      @f
        call     file_download_start

  @@:
        mov      eax, 1

.done:
        ret


;;============================================================================;;
; file_cancel ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Cancels a file message's download, or its upload, if waiting or running.   ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = the message's body_ptr                                          ;;
;< OUT: eax = 1 if it was, 0 if not                                           ;;
;;============================================================================;;
file_cancel:
        push     ebx esi
        mov      esi, eax
        call     acquire_state_lock                             ; sets eax
        mov      eax, esi
        mov      ebx, [active_room_ptr]
        test     ebx, ebx
        jz       .not_busy
        call     find_message_by_body
        test     ebx, ebx
        jz       .not_busy
        call     transfer_busy
        test     eax, eax
        jz       .not_busy
        call     transfer_cancel
        call     release_state_lock
        mov      eax, 1
        pop      esi ebx
        ret

.not_busy:
        call     release_state_lock
        xor      eax, eax
        pop      esi ebx
        ret


;;============================================================================;;
; file_download_start ;///////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Downloads a file message's file, from its button or the menu's Download:   ;;
;? asks where to save it, then queues it.                                     ;;
;? On the UI thread, without state_lock: the dialog waits for the user.       ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = the message's body_ptr                                          ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
file_download_start:
        pushad
        mov      esi, eax
        call     acquire_state_lock                             ; sets eax
        mov      eax, esi
        mov      ebx, [active_room_ptr]
        test     ebx, ebx
        jz       .unlock
        lea      esi, [ebx + Room.id]
        mov      edi, download_room_id
        call     copy_asciiz
        call     find_message_by_body
        test     ebx, ebx
        jz       .unlock

; sync may have changed it since it was drawn
        call     message_can_download
        test     eax, eax
        jz       .unlock

; what to download: kept until the path is chosen
        lea      esi, [ebx + Message.event_id]
        mov      edi, download_event_id
        call     copy_asciiz
        mov      esi, [ebx + Message.media_ptr]
        mov      eax, [esi + MediaInfo.size]
        mov      [download_size], eax
        add      esi, sizeof.MediaInfo
        mov      edi, download_link
        call     copy_asciiz

; the sender chose the name: clean it before suggesting it
        mov      eax, [ebx + Message.media_ptr]
        call     media_name
        mov      esi, eax
        mov      edi, save_name
        call     clean_file_name
        call     release_state_lock

        cmp      dword [file_dialog_ready], 0
        je       .no_dialog
        mov      dword [file_dialog.status], 0
        invoke   OpenDialog_Start, file_dialog
        mov      eax, [file_dialog.status]
        cmp      eax, 1
        je       .chosen
        cmp      eax, 2
        je       .no_dialog
        DEBUGF   1, " . download: no file chosen\n"
        jmp      .done

; opendial doesn't ask before replacing a file: we do
.chosen:
        mov      esi, dialog_path
        call     file_exists
        test     eax, eax
        jz       .new_file
        call     replace_ask
        jmp      .done

.new_file:
        call     download_begin
        jmp      .done

.no_dialog:
        DEBUGF   1, " !Error: can't open the Save dialog\n"
        jmp      .done

.unlock:
        call     release_state_lock

.done:
        popad
        ret


;;============================================================================;;
; download_begin ;////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Starts downloading to dialog_path, once it is chosen (and a file there may ;;
;? be replaced).                                                              ;;
;;============================================================================;;
download_begin:
        call     transfer_queue
        ret


;;============================================================================;;
; file_exists ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Tells whether a file or folder exists at a path.                           ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = path (cp866)                                                    ;;
;< OUT: eax = 1 if it exists, 0 if not                                        ;;
;;============================================================================;;
file_exists:
        push     ebx
        mov      [file_info_req.path], esi
        mcall    SF_FILE, file_info_req
        test     eax, eax
        setz     al
        movzx    eax, al
        pop      ebx
        ret


;;============================================================================;;
; replace_ask ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Asks whether to replace the file at dialog_path.                           ;;
;;============================================================================;;
replace_ask:
        pushad
        call     dialog_path_to_utf8
        mov      eax, DLG_REPLACE
        call     dialog_open
        call     draw_main_window
        popad
        ret


;;============================================================================;;
; dialog_path_to_utf8 ;///////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Copies dialog_path into dialog_path_utf8: the dialogs draw UTF-8.          ;;
;;============================================================================;;
dialog_path_to_utf8:
        pushad
        mov      eax, dialog_path
        call     strlen_asciiz
        mov      ecx, eax
        mov      esi, dialog_path
        mov      edi, dialog_path_utf8
        call     cp866_to_utf8
        mov      byte [edi], 0
        popad
        ret


;;============================================================================;;
; path_name ;/////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Finds the name in dialog_path_utf8, after its last '/'.                    ;;
;;----------------------------------------------------------------------------;;
;> IN : none                                                                  ;;
;< OUT: ebx = the name                                                        ;;
;<      edi = its end, at the NUL                                             ;;
;;============================================================================;;
path_name:
        push     eax edx
        mov      edx, dialog_path_utf8
        mov      eax, edx
        call     strlen_asciiz
        lea      edi, [edx + eax]
        mov      ebx, edi

.find_slash:
        cmp      ebx, edx
        je       .done
        cmp      byte [ebx - 1], '/'
        je       .done
        dec      ebx
        jmp      .find_slash

.done:
        pop      edx eax
        ret


;;============================================================================;;
; replace_do_it ;/////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? The replace dialog's Replace: downloads over the file.                     ;;
;;----------------------------------------------------------------------------;;
;? Event handler, entered with jmp; it never returns.                         ;;
;;============================================================================;;
replace_do_it:
        call     dialog_close
        call     download_begin
        jmp      redraw


;;============================================================================;;
; dialog_draw_picked_name ;///////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws the name of the file in dialog_path_utf8 on a line of the dialog.    ;;
;;----------------------------------------------------------------------------;;
;> IN : ecx = packed <x, y>                                                   ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
dialog_draw_picked_name:
        pushad
        call     path_name
        mov      edx, ebx
        mov      esi, edi
        sub      esi, ebx
        mov      eax, DIALOG_TEXT_CHARS
        mov      ebx, [color_txt]
        call     draw_name_ellipsized
        popad
        ret


;;============================================================================;;
; dialog_draw_replace_body ;//////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws the replace dialog's body.                                           ;;
;;============================================================================;;
dialog_draw_replace_body:
        pushad

        call     path_name
        mov      ebp, ebx                                       ; ebp = name

; the name
        mov      eax, DIALOG_BODY_TOP
        call     dialog_text_pos
        call     dialog_draw_picked_name

; then where it is
        add      ecx, DIALOG_LINE2_TOP - DIALOG_BODY_TOP
        mov      edx, str_dg_replace_exists
        mov      esi, str_dg_replace_exists.size
        mov      eax, DIALOG_TEXT_CHARS
        mov      ebx, [color_txt_secondary]
        call     draw_text_ellipsized
        mov      edi, eax
        imul     eax, FONT_CHAR_W
        shl      eax, 16
        add      ecx, eax

        mov      edx, dialog_path_utf8
        lea      esi, [ebp - 1]
        sub      esi, edx                                       ; the folder, without the last '/'
        jg       @f
        mov      esi, 1                                         ; "/"

  @@:
        mov      eax, DIALOG_TEXT_CHARS
        sub      eax, edi
        cmp      eax, ELLIPSIS_CHARS + 1
        jl       .done
        call     draw_text_ellipsized

.done:
        popad
        ret


;;============================================================================;;
; file_dialog_init ;//////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Loads proc_lib for the Open and Save dialogs. On the UI thread: the        ;;
;? dialog talks to the thread that set it up. Failure only costs downloads    ;;
;? and sending files.                                                         ;;
;;============================================================================;;
file_dialog_init:
        pushad
        stdcall  dll.Load, proc_imports
        test     eax, eax
        jnz      .failed

; a path to start from: with none, proc_lib writes to a stray address
        mov      esi, str_save_default_dir
        mov      edi, dialog_path
        mov      ecx, str_save_default_dir.size + 1
        cld
        rep      movsb
        invoke   OpenDialog_Init, file_dialog
        mov      dword [file_dialog_ready], 1
        popad
        ret

.failed:
        DEBUGF   1, " !Error: failed to load proc_lib.obj\n"
        popad
        ret


;;============================================================================;;
; file_dialog_redraw ;////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Redraws the window while the Open or Save dialog is open.                  ;;
;;============================================================================;;
file_dialog_redraw:
        call     draw_main_window
        ret


;;============================================================================;;
; clean_file_name ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Makes a received file name safe to save under: cp866 (as the dialog and    ;;
;? paths use), no path or reserved characters, no leading or trailing dots    ;;
;? and spaces, "file" if nothing is left.                                     ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = UTF-8 name, NUL-terminated, at most FILE_NAME_MAX bytes         ;;
;>      edi = destination, FILE_NAME_MAX + 1 bytes                            ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
clean_file_name:
        pushad
        cld
        mov      eax, esi
        call     strlen_asciiz
        mov      ecx, eax
        push     edi
        call     utf8_to_cp866
        mov      byte [edi], 0
        pop      edi

; control and reserved characters become '_' (cp866 has '?' for unknown ones)
        mov      esi, edi

.scan:
        mov      al, [esi]
        test     al, al
        jz       .trim_end
        cmp      al, ' '
        jb       .bad
        cmp      al, 0x7F
        je       .bad
        push     edi
        mov      edi, bad_name_chars
        mov      ecx, bad_name_chars.size
        repne    scasb
        pop      edi
        jne      .next

.bad:
        mov      byte [esi], '_'

.next:
        inc      esi
        jmp      .scan

; no dots or spaces at the end
.trim_end:
        cmp      esi, edi
        je       .empty
        mov      al, [esi - 1]
        cmp      al, '.'
        je       .cut_end
        cmp      al, ' '
        jne      .trim_start

.cut_end:
        dec      esi
        mov      byte [esi], 0
        jmp      .trim_end

; nor at the start: a leading dot hides the file
.trim_start:
        mov      esi, edi

.skip:
        mov      al, [esi]
        cmp      al, '.'
        je       .skip_one
        cmp      al, ' '
        jne      .move

.skip_one:
        inc      esi
        jmp      .skip

.move:
        lodsb
        stosb
        test     al, al
        jnz      .move
        popad
        ret

.empty:
        mov      dword [edi], 'file'
        mov      byte [edi + 4], 0
        popad
        ret


;;============================================================================;;
; draw_file_ref ;/////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws a file in a reply line: its icon, then its name cut in the middle.   ;;
;? The icon can't be typed, so a text reply can't pass for a file.            ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Message* (with media)                                           ;;
;>      ecx = packed <x, y> of the text                                       ;;
;>      eax = characters of room                                              ;;
;>      edx = background                                                      ;;
;< OUT: eax = characters used, the icon counting FILE_REF_ICON_CHARS          ;;
;;============================================================================;;
draw_file_ref:
        pushad
        mov      dword [esp + 28], 0
        sub      eax, FILE_REF_ICON_CHARS
        cmp      eax, ELLIPSIS_CHARS + 1
        jl       .done                                          ; no room
        mov      edi, eax                                       ; edi = room for the name
        mov      ebp, [ebx + Message.media_ptr]

; the icon, centred on the text
        push     ecx
        mov      ebx, edx
        lea      edx, [ecx - 1]
        mov      eax, [ebp + MediaInfo.icon]
        call     draw_file_icon
        pop      ecx

; then the name
        add      ecx, (FILE_REF_ICON_CHARS * FONT_CHAR_W) shl 16
        mov      eax, ebp
        call     media_name
        mov      edx, eax
        call     strlen_asciiz
        mov      esi, eax
        call     utf8_length
        cmp      eax, edi
        jbe      @f
        mov      eax, edi

  @@:
        add      eax, FILE_REF_ICON_CHARS
        mov      [esp + 28], eax
        mov      eax, edi
        mov      ebx, [color_txt_secondary]
        call     draw_name_ellipsized

.done:
        popad
        ret


;;============================================================================;;
; draw_name_ellipsized ;//////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws a file name, cutting a long one in the middle so its extension       ;;
;? stays visible: "a_long_fi...ame.txt".                                      ;;
;;----------------------------------------------------------------------------;;
;> IN : edx = name                                                            ;;
;>      esi = its length in bytes                                             ;;
;>      ecx = packed <x, y>                                                   ;;
;>      eax = max characters                                                  ;;
;>      ebx = text colour                                                     ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
draw_name_ellipsized:
        pushad
        mov      edi, eax                                       ; edi = max
        call     utf8_length
        mov      ebp, eax                                       ; ebp = characters
        cmp      ebp, edi
        jbe      .plain

; the tail: from the last dot (not a leading one), plus a few characters before it
        xor      eax, eax
        mov      ecx, esi

.find_dot:
        dec      ecx
        jle      .tail
        cmp      byte [edx + ecx], '.'
        jne      .find_dot
        push     edx esi
        add      edx, ecx
        sub      esi, ecx
        call     utf8_length
        pop      esi edx

.tail:
        add      eax, FILE_NAME_TAIL_CHARS
        mov      ecx, edi
        sub      ecx, ELLIPSIS_CHARS
        jle      .plain
        shr      ecx, 1
        jz       .plain                                         ; too narrow to cut twice
        cmp      eax, ecx
        jbe      @f
        mov      eax, ecx                                       ; at most half

  @@:
        push     eax                                            ; tail characters

; the head and "..."
        neg      eax
        add      eax, edi
        push     eax
        mov      ebx, [esp + 8 + 16]                            ; colour
        mov      ecx, [esp + 8 + 24]                            ; <x, y>
        call     draw_text_ellipsized
        pop      eax

; then the tail after them
        imul     eax, FONT_CHAR_W
        shl      eax, 16
        add      ecx, eax
        mov      eax, ebp
        sub      eax, [esp]
        call     utf8_prefix
        add      edx, eax
        sub      esi, eax
        pop      eax
        call     draw_text_ellipsized
        popad
        ret

.plain:
        mov      eax, edi
        mov      ebx, [esp + 16]
        mov      ecx, [esp + 24]
        call     draw_text_ellipsized
        popad
        ret


;;============================================================================;;
; file_card_line ;////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? A file card's second line: the size, else the kind, or "Unavailable"       ;;
;? when the file can't be saved. Our own echo shows "Sending..." while it     ;;
;? is posted, and the size once it failed.                                    ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = MediaInfo*                                                      ;;
;< OUT: edx = text                                                            ;;
;<      esi = length                                                          ;;
;;============================================================================;;
file_card_line:
        push     eax edi

; our local echo: being posted, or not sent (then the size)
        mov      edi, [card_message]
        test     dword [edi + Message.flags], MESSAGE_FLAG_FAILED
        jnz      .known
        mov      edx, str_upload_sending
        mov      esi, str_upload_sending.size
        test     dword [edi + Message.flags], MESSAGE_FLAG_PENDING
        jnz      .done

        mov      edx, str_media_unavailable
        mov      esi, str_media_unavailable.size
        cmp      byte [eax + sizeof.MediaInfo], 0       ; the link
        je       .done

.known:
        mov      esi, [eax + MediaInfo.size]
        cmp      esi, -1
        jne      .size

; no size: the kind
        mov      eax, [eax + MediaInfo.kind]
        mov      edx, [media_labels + eax * 4]
        mov      eax, edx
        call     strlen_asciiz
        mov      esi, eax
        jmp      .done

.size:
        mov      eax, esi
        mov      edi, card_line
        call     format_size
        mov      esi, edi
        mov      edx, card_line
        sub      esi, edx

.done:
        pop      edi eax
        ret


;;============================================================================;;
; draw_file_send_button ;/////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws the send-a-file button, left of Send.                                ;;
;;============================================================================;;
draw_file_send_button:
        pushad
        mov      ecx, [file_btn_x]
        shl      ecx, 16
        add      ecx, CHAT_FILE_BTN_W
        mov      edx, [send_btn_y]
        shl      edx, 16
        add      edx, CHAT_SEND_BTN_H
        mcall    SF_DEFINE_BUTTON, ecx, edx, BTN_FILE_ID, [color_btn]

        mov      edx, [file_btn_x]
        add      edx, (CHAT_FILE_BTN_W - FILE_ICON_SIZE) / 2
        shl      edx, 16
        add      edx, [send_btn_y]
        add      edx, (CHAT_SEND_BTN_H - FILE_ICON_SIZE) / 2
        mov      eax, [color_btn_text]
        and      eax, 0x00FFFFFF
        mov      esi, icon_upload
        call     draw_mono_icon_bits
        popad
        ret


;;============================================================================;;
; file_send_clicked ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? The send-a-file button: asks which file, checks it can be sent, then asks  ;;
;? whether to send it to the open room.                                       ;;
;;----------------------------------------------------------------------------;;
;? Event handler, entered with jmp; it never returns.                         ;;
;;============================================================================;;
file_send_clicked:
        call     file_pick
        test     eax, eax
        jz       redraw

; a copy of the room ID: the sync worker may move the room meanwhile
        call     acquire_state_lock
        mov      esi, [active_room_ptr]
        test     esi, esi
        jz       .unlock
        lea      esi, [esi + Room.id]
        mov      edi, upload_room_id
        call     copy_asciiz
        call     release_state_lock

        call     dialog_path_to_utf8
        call     path_name
        sub      edi, ebx
        cmp      edi, FILE_NAME_MAX
        ja       .long_name
        mov      eax, DLG_SEND_FILE
        call     dialog_open
        jmp      redraw

.long_name:
        DEBUGF   1, " !Error: send file: the name is over %u bytes\n", FILE_NAME_MAX
        mov      esi, str_send_err_name
        mov      eax, 1
        call     send_error_open
        jmp      redraw

.unlock:
        call     release_state_lock
        jmp      redraw


;;============================================================================;;
; send_file_do_it ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? The send-file dialog's Send: queues the upload.                            ;;
;;----------------------------------------------------------------------------;;
;? Event handler, entered with jmp; it never returns.                         ;;
;;============================================================================;;
send_file_do_it:
        call     dialog_close
        call     upload_send
        jmp      redraw


;;============================================================================;;
; upload_send ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Queues the picked file's upload and shows it in its room at once, as a     ;;
;? pending local echo with its card.                                          ;;
;;============================================================================;;
upload_send:
        pushad
        inc      dword [send_txn_counter]
        mov      eax, [send_txn_counter]
        mov      [upload_txn], eax
        call     upload_queue
        test     eax, eax
        jnz      @f
        mov      esi, str_send_err_busy
        mov      eax, 1
        call     send_error_open
        jmp      .done

  @@:
        call     path_name
        mov      esi, ebx
        mov      ebp, edi
        sub      ebp, ebx                                       ; ebp = name length
        mov      eax, [file_pick_size]
        mov      edx, str_empty                                 ; no link until uploaded
        call     upload_media_build

        call     acquire_state_lock
        mov      eax, upload_room_id
        call     find_room_by_id
        test     ebx, ebx
        jz       .unlock
        sub      esp, sizeof.Message
        mov      dword [esp + Message.origin_ts], 0
        mov      dword [esp + Message.flags], MESSAGE_FLAG_PENDING or MESSAGE_FLAG_FILE
        mov      dword [esp + Message.edit_ts], 0
        mov      dword [esp + Message.media_ptr], upload_media
        mov      eax, [upload_txn]
        mov      [esp + Message.txn_id], eax
        mov      byte  [esp + Message.event_id], 0
        mov      byte  [esp + Message.reply_to], 0
        mov      dword [esp + Message.sender_ptr], user_id_buf
        mov      eax, [user_id_len]
        mov      [esp + Message.sender_len], eax
        mov      [esp + Message.body_ptr], esi
        mov      dword [esp + Message.body_len], 0              ; no caption: the card shows the name
        mov      esi, esp
        call     append_message_to_room
        add      esp, sizeof.Message
        cmp      ebx, [active_room_ptr]
        jne      .unlock
        mov      dword [chat_scroll_offset], CHAT_SCROLL_BOTTOM

.unlock:
        call     release_state_lock

.done:
        popad
        ret


;;============================================================================;;
; upload_media_build ;////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Builds a local echo's media in upload_media, as map_media does; the kind   ;;
;? by mime_by_name, as it will be sent.                                       ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = name, UTF-8, ASCIIZ                                             ;;
;>      ebp = its length, at most FILE_NAME_MAX                               ;;
;>      eax = size                                                            ;;
;>      edx = "server/id", or "" before the upload                            ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
upload_media_build:
        pushad
        mov      dword [upload_media + MediaInfo.size], eax
        push     esi
        mov      esi, edx
        mov      edi, upload_media + sizeof.MediaInfo
        call     copy_asciiz
        inc      edi
        pop      esi
        mov      ecx, ebp
        cld
        rep      movsb
        mov      byte [edi], 0
        sub      esi, ebp
        call     mime_by_name
        mov      dword [upload_media + MediaInfo.kind], edx
        mov      eax, edx
        call     media_icon
        mov      dword [upload_media + MediaInfo.icon], eax
        popad
        ret


;;============================================================================;;
; mime_by_name ;//////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Picks what a file is sent as, by its extension in mime_types (any case):   ;;
;? its MIME type and kind. Else application/octet-stream, MEDIA_FILE.         ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = name, ASCIIZ                                                    ;;
;< OUT: eax = MIME type, ASCIIZ                                               ;;
;<      edx = MEDIA_*                                                         ;;
;;============================================================================;;
mime_by_name:
        push     ebx ecx esi edi
        cld

; the extension: after the last dot
        xor      edx, edx

.scan:
        lodsb
        test     al, al
        jz       .scanned
        cmp      al, '.'
        jne      .scan
        mov      edx, esi
        jmp      .scan

.scanned:
        test     edx, edx
        jz       .default
        lea      ecx, [esi - 1]
        sub      ecx, edx
        jz       .default
        cmp      ecx, MIME_EXT_MAX
        ja       .default

; lower case, NUL-padded like the table
        sub      esp, MIME_EXT_MAX + 1
        mov      dword [esp], 0
        mov      dword [esp + 4], 0
        xor      edi, edi

.lower:
        mov      al, [edx + edi]
        cmp      al, 'A'
        jb       @f
        cmp      al, 'Z'
        ja       @f
        or       al, 0x20

  @@:
        mov      [esp + edi], al
        inc      edi
        cmp      edi, ecx
        jb       .lower

        mov      ebx, mime_types

.find:
        cmp      dword [ebx + MimeType.mime], 0
        je       .not_found
        mov      eax, [esp]
        cmp      eax, dword [ebx + MimeType.ext]
        jne      .next
        mov      eax, [esp + 4]
        cmp      eax, dword [ebx + MimeType.ext + 4]
        jne      .next
        mov      eax, [ebx + MimeType.mime]
        mov      edx, [ebx + MimeType.kind]
        add      esp, MIME_EXT_MAX + 1
        jmp      .done

.next:
        add      ebx, sizeof.MimeType
        jmp      .find

.not_found:
        add      esp, MIME_EXT_MAX + 1

.default:
        mov      eax, content_type_octet
        mov      edx, MEDIA_FILE

.done:
        pop      edi esi ecx ebx
        ret


;;============================================================================;;
; message_set_media ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Replaces a message's media with a copy of another. The caller holds        ;;
;? state_lock.                                                                ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Message*                                                        ;;
;>      eax = MediaInfo*, with its link and name                              ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
message_set_media:
        pushad
        mov      esi, ebx
        call     free_message_media
        sub      esp, sizeof.Message
        mov      [esp + Message.media_ptr], eax
        mov      esi, esp
        mov      edi, ebx
        call     copy_message_media
        add      esp, sizeof.Message
        popad
        ret


;;============================================================================;;
; dialog_draw_send_file_body ;////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws the send-file dialog's body: the file's name, then its size and the  ;;
;? room it goes to. Called under the lock by draw_main_window.                ;;
;;============================================================================;;
dialog_draw_send_file_body:
        pushad

; the name
        mov      eax, DIALOG_BODY_TOP
        call     dialog_text_pos
        call     dialog_draw_picked_name

; then the size
        add      ecx, DIALOG_LINE2_TOP - DIALOG_BODY_TOP
        mov      eax, [file_pick_size]
        mov      edi, card_line
        call     format_size
        mov      esi, edi
        mov      edx, card_line
        sub      esi, edx
        mov      eax, DIALOG_TEXT_CHARS
        mov      ebx, [color_txt_secondary]
        call     draw_text_ellipsized
        mov      edi, eax                                       ; edi = characters used
        imul     eax, FONT_CHAR_W
        shl      eax, 16
        add      ecx, eax

; " to "
        mov      edx, str_dg_send_file_to
        mov      esi, str_dg_send_file_to.size
        mov      eax, DIALOG_TEXT_CHARS
        sub      eax, edi
        mov      ebx, [color_txt_secondary]
        call     draw_text_ellipsized
        add      edi, eax
        imul     eax, FONT_CHAR_W
        shl      eax, 16
        add      ecx, eax

; the room's name, else its ID
        mov      eax, upload_room_id
        call     find_room_by_id
        mov      edx, upload_room_id
        mov      eax, edx
        call     strlen_asciiz
        mov      esi, eax
        test     ebx, ebx
        jz       .room
        mov      eax, [ebx + Room.name_len]                     ; with its NUL
        cmp      eax, 1
        jbe      .room
        lea      edx, [ebx + Room.name]
        lea      esi, [eax - 1]

.room:
        mov      eax, DIALOG_TEXT_CHARS
        sub      eax, edi
        cmp      eax, ELLIPSIS_CHARS + 1
        jl       .done
        mov      ebx, COLOR_TXT_ACCENT
        mov      dword [dte_bold], 1
        call     draw_text_ellipsized
        mov      dword [dte_bold], 0

.done:
        popad
        ret


;;============================================================================;;
; send_error_open ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Opens the "Can't send file" dialog: the picked file's name, then why.      ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = the reason, ASCIIZ, at most 63 bytes (may be send_error_text)   ;;
;>      eax = 1 to show the picked file's name, 0 if there is none            ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
send_error_open:
        pushad
        mov      [send_error_named], eax
        cmp      esi, send_error_text
        je       @f
        mov      edi, send_error_text
        call     copy_asciiz

  @@:
        test     eax, eax
        jz       @f
        call     dialog_path_to_utf8

  @@:
        mov      eax, DLG_SEND_ERROR
        call     dialog_open
        popad
        ret


;;============================================================================;;
; dialog_draw_send_error_body ;///////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws the send-error dialog's body: the file's name, if any, then why.     ;;
;;============================================================================;;
dialog_draw_send_error_body:
        pushad
        mov      eax, DIALOG_BODY_TOP
        call     dialog_text_pos
        cmp      dword [send_error_named], 0
        je       .reason
        call     dialog_draw_picked_name
        add      ecx, DIALOG_LINE2_TOP - DIALOG_BODY_TOP

.reason:
        mov      edx, send_error_text
        mov      eax, edx
        call     strlen_asciiz
        mov      esi, eax
        mov      eax, DIALOG_TEXT_CHARS
        mov      ebx, [color_txt_secondary]
        call     draw_text_ellipsized
        popad
        ret


;;============================================================================;;
; file_pick ;/////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Asks for a file to send in the Open dialog and checks it: a file, not a    ;;
;? folder, of at most upload_limit bytes. On the UI thread, no state_lock.    ;;
;;----------------------------------------------------------------------------;;
;> IN : none                                                                  ;;
;< OUT: eax = 1 if one was picked: dialog_path, file_pick_size; 0 if not      ;;
;;============================================================================;;
file_pick:
        pushad
        mov      dword [esp + 28], 0
        cmp      dword [file_dialog_ready], 0
        je       .no_dialog

        mov      dword [file_dialog.type], 0                    ; Open
        mov      dword [file_dialog.filename_area], 0           ; no name to suggest
        mov      dword [file_dialog.status], 0
        invoke   OpenDialog_Start, file_dialog
        mov      dword [file_dialog.type], 1
        mov      dword [file_dialog.filename_area], save_name
        mov      eax, [file_dialog.status]
        cmp      eax, 2
        je       .no_dialog
        cmp      eax, 1
        jne      .done                                          ; cancelled

; what it is, and how big
        mov      dword [file_info_req.path], dialog_path
        mcall    SF_FILE, file_info_req
        test     eax, eax
        jnz      .no_info
        test     dword [file_info_buf], FILE_ATTR_FOLDER
        jnz      .folder
        cmp      dword [file_info_buf + 36], 0                  ; size, high dword
        jne      .too_big
        mov      eax, dword [file_info_buf + 32]
        cmp      eax, [upload_limit]
        ja       .too_big
        mov      [file_pick_size], eax
        mov      dword [esp + 28], 1
        jmp      .done

.no_info:
        DEBUGF   1, " !Error: send file: can't read %s (error %d)\n", dialog_path, eax
        mov      esi, str_send_err_read
        jmp      .error

.folder:
        DEBUGF   1, " !Error: send file: %s is a folder\n", dialog_path
        mov      esi, str_send_err_folder
        jmp      .error

.too_big:
        DEBUGF   1, " !Error: send file: %s is over %u bytes\n", dialog_path, [upload_limit]
        mov      esi, str_send_err_big
        mov      edi, send_error_text
        call     copy_asciiz
        mov      eax, [upload_limit]
        call     format_size
        mov      esi, send_error_text

.error:
        mov      eax, 1                                         ; with the name
        call     send_error_open
        jmp      .done

.no_dialog:
        DEBUGF   1, " !Error: can't open the Open dialog\n"
        mov      esi, str_send_err_dialog
        xor      eax, eax
        call     send_error_open

.done:
        popad
        ret
