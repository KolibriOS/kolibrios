;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;;                                                             ;;
;; Copyright (C) KolibriOS team 2026. All rights reserved.     ;;
;; Distributed under terms of the GNU General Public License   ;;
;;                                                             ;;
;;              GNU GENERAL PUBLIC LICENSE                     ;;
;;                 Version 2, June 1991                        ;;
;;                                                             ;;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;


; up to 24 pixels wide, one bit per pixel, 3 bytes a row: X is the icon colour
macro icon_rows [row]
{
 forward
  local bits, c
  virtual at 0
    db row
    bits = 0
    repeat $
      load c byte from % - 1
      bits = bits shl 1
      if c = 'X'
        bits = bits or 1
      end if
    end repeat
    bits = bits shl (24 - $)
  end virtual
  db bits shr 16, (bits shr 8) and 0xFF, bits and 0xFF
}

; a generic file, when the system icons can't be loaded
icon_fallback:
        icon_rows '..XXXXXXXXX.......', \
                  '..XXXXXXXXXX......', \
                  '..XX......XXX.....', \
                  '..XX......XX.X....', \
                  '..XX......XX..X...', \
                  '..XX......XXXXXX..', \
                  '..XX..........XX..', \
                  '..XX..XXXXXX..XX..', \
                  '..XX..........XX..', \
                  '..XX..XXXXXX..XX..', \
                  '..XX..........XX..', \
                  '..XX..XXXXXX..XX..', \
                  '..XX..........XX..', \
                  '..XX..XXXX....XX..', \
                  '..XX..........XX..', \
                  '..XXXXXXXXXXXXXX..', \
                  '..XXXXXXXXXXXXXX..', \
                  '..................'

; the download button's arrow
icon_download:
        icon_rows '..................', \
                  '........XX........', \
                  '........XX........', \
                  '........XX........', \
                  '........XX........', \
                  '........XX........', \
                  '....XX..XX..XX....', \
                  '.....XX.XX.XX.....', \
                  '......XXXXXX......', \
                  '.......XXXX.......', \
                  '........XX........', \
                  '..................', \
                  '..XX..........XX..', \
                  '..XX..........XX..', \
                  '..XXXXXXXXXXXXXX..', \
                  '..XXXXXXXXXXXXXX..', \
                  '..................', \
                  '..................'


; the send-a-file button: the download arrow, upwards
icon_upload:
        icon_rows '..................', \
                  '........XX........', \
                  '.......XXXX.......', \
                  '......XXXXXX......', \
                  '.....XX.XX.XX.....', \
                  '....XX..XX..XX....', \
                  '........XX........', \
                  '........XX........', \
                  '........XX........', \
                  '........XX........', \
                  '........XX........', \
                  '..................', \
                  '..XX..........XX..', \
                  '..XX..........XX..', \
                  '..XXXXXXXXXXXXXX..', \
                  '..XXXXXXXXXXXXXX..', \
                  '..................', \
                  '..................'

; the history strip: load more
icon_reload:
        icon_rows '..................', \
                  '..................', \
                  '..........X.......', \
                  '..........XX......', \
                  '......XXXXXXX.....', \
                  '....XXXXXXXXXX....', \
                  '...XXX....XX......', \
                  '...XX.....X.......', \
                  '..XX..............', \
                  '..XX..........XX..', \
                  '..XX..........XX..', \
                  '..XX..........XX..', \
                  '...XX........XX...', \
                  '...XXX......XXX...', \
                  '....XXXXXXXXXX....', \
                  '......XXXXXX......', \
                  '..................', \
                  '..................'

; the button while a download waits or runs: cancels it
icon_cancel:
        icon_rows '..................', \
                  '..................', \
                  '..................', \
                  '....XX......XX....', \
                  '.....XX....XX.....', \
                  '......XX..XX......', \
                  '.......XXXX.......', \
                  '........XX........', \
                  '.......XXXX.......', \
                  '......XX..XX......', \
                  '.....XX....XX.....', \
                  '....XX......XX....', \
                  '..................', \
                  '..................', \
                  '..................', \
                  '..................', \
                  '..................', \
                  '..................'


;;============================================================================;;
; icons_load ;////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Loads the system file icons (icons18.png) and their extension map          ;;
;? (icon2ext.ini). Either may fail: then draw_file_icon uses icon_fallback.   ;;
;;----------------------------------------------------------------------------;;
;> IN : none                                                                  ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
icons_load:
        pushad
        stdcall  dll.Load, img_imports
        test     eax, eax
        jnz      .no_lib

; the icon sheet, one 18x18 icon below the other
        mcall    SF_SYS_MISC, SSF_LOAD_FILE, str_icons_path
        test     eax, eax
        jz       .no_file
        mov      esi, eax
        invoke   img_decode, esi, edx, 0
        mov      edi, eax
        mcall    SF_SYS_MISC, SSF_MEM_FREE, esi
        test     edi, edi
        jz       .no_decode
        cmp      [edi + Image.Width], FILE_ICON_SIZE
        jne      .bad_size
        mov      eax, [edi + Image.Height]
        xor      edx, edx
        mov      ecx, FILE_ICON_SIZE
        div      ecx
        mov      ebp, eax                               ; icons
        imul     ecx, [edi + Image.Height], FILE_ICON_SIZE * 3
        add      ecx, 4                                 ; draw_file_icon reads a dword per pixel
        mcall    SF_SYS_MISC, SSF_MEM_ALLOC, ecx
        test     eax, eax
        jz       .destroy
        mov      [icon_sheet], eax
        mov      [icon_count], ebp
        invoke   img_to_rgb2, edi, eax
        DEBUGF   1, " . icons: %u loaded\n", ebp
        jmp      .destroy

.bad_size:
        DEBUGF   1, " !Error: icons18.png is %u pixels wide\n", [edi + Image.Width]

.destroy:
        invoke   img_destroy, edi
        jmp      .ini

.no_file:
        DEBUGF   1, " !Error: can't load icons18.png\n"
        jmp      .ini

.no_decode:
        DEBUGF   1, " !Error: can't decode icons18.png\n"

; the extension map: its [icons18] section
.ini:
        mcall    SF_SYS_MISC, SSF_LOAD_FILE, str_icon_ini_path
        test     eax, eax
        jz       .done
        lea      ebp, [eax + edx]                       ; the file's end
        mov      [icon_ini_end], ebp
        mov      edi, eax

.find:
        lea      eax, [edi + str_icons18_section.size]
        cmp      eax, ebp
        ja       .done
        push     edi
        mov      esi, str_icons18_section
        mov      ecx, str_icons18_section.size
        repe     cmpsb
        je       .found
        pop      edi
        inc      edi
        jmp      .find

.found:
        add      esp, 4
        mov      [icon_ini_section], edi

; it ends at the next section
.section_end:
        cmp      edi, ebp
        jae      .done
        cmp      byte [edi], '['
        je       @f
        inc      edi
        jmp      .section_end

  @@:
        mov      [icon_ini_end], edi
        jmp      .done

.no_lib:
        DEBUGF   1, " !Error: failed to load libimg.obj, no file icons\n"

.done:
        popad
        ret


;;============================================================================;;
; media_icon ;////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Picks a file's icon: by its extension, else by its kind.                   ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = MEDIA_*                                                         ;;
;>      esi = ASCIIZ file name                                                ;;
;< OUT: eax = icon index                                                      ;;
;;============================================================================;;
media_icon:
        push     ebx ecx edx esi
        mov      ebx, eax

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
        jz       .by_kind
        lea      ecx, [esi - 1]
        sub      ecx, edx
        jz       .by_kind
        cmp      ecx, ICON_EXT_MAX
        ja       .by_kind
        mov      esi, edx
        call     icon_lookup
        cmp      eax, -1
        jne      .done

; an image, audio or video without a known extension
.by_kind:
        mov      eax, ICON_UNKNOWN
        mov      esi, [media_kind_exts + ebx * 4]
        test     esi, esi
        jz       .done
        mov      ecx, 3
        call     icon_lookup
        cmp      eax, -1
        jne      .done
        mov      eax, ICON_UNKNOWN

.done:
        pop      esi edx ecx ebx
        ret


;;============================================================================;;
; icon_lookup ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Finds an extension in the [icons18] lines "N=ext,ext,...".                 ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = extension, any case                                             ;;
;>      ecx = its length                                                      ;;
;< OUT: eax = icon index N, or -1 if not listed                               ;;
;;============================================================================;;
icon_lookup:
        push     ebx edx edi ebp
        mov      edi, [icon_ini_section]
        test     edi, edi
        jz       .none
        mov      ebp, [icon_ini_end]

.line:
        xor      ebx, ebx

.number:
        cmp      edi, ebp
        jae      .none
        movzx    eax, byte [edi]
        sub      eax, '0'
        cmp      eax, 9
        ja       .equals
        imul     ebx, 10
        add      ebx, eax
        inc      edi
        jmp      .number

.equals:
        cmp      byte [edi], '='
        jne      .next_line

.item:
        inc      edi                                    ; past '=' or ','
        mov      edx, edi

.item_end:
        cmp      edi, ebp
        jae      .compare
        mov      al, [edi]
        cmp      al, ','
        je       .compare
        cmp      al, 13
        je       .compare
        cmp      al, 10
        je       .compare
        inc      edi
        jmp      .item_end

.compare:
        mov      eax, edi
        sub      eax, edx
        cmp      eax, ecx
        jne      .next_item

; the map is lowercase
        push     ecx esi

.char:
        lodsb
        cmp      al, 'A'
        jb       @f
        cmp      al, 'Z'
        ja       @f
        add      al, 'a' - 'A'

  @@:
        cmp      al, [edx]
        jne      .differ
        inc      edx
        dec      ecx
        jnz      .char
        pop      esi ecx
        mov      eax, ebx
        jmp      .done

.differ:
        pop      esi ecx

.next_item:
        cmp      edi, ebp
        jae      .none
        cmp      byte [edi], ','
        je       .item

.next_line:
        cmp      edi, ebp
        jae      .none
        inc      edi
        cmp      byte [edi - 1], 10
        jne      .next_line
        jmp      .line

.none:
        or       eax, -1

.done:
        pop      ebp edi edx ebx
        ret


;;============================================================================;;
; draw_file_icon ;////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws a file icon on a background: a system icon, or icon_fallback.        ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = icon index                                                      ;;
;>      edx = <x, y>                                                          ;;
;>      ebx = background colour                                               ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
draw_file_icon:
        pushad
        cmp      dword [icon_sheet], 0
        je       .fallback
        cmp      eax, [icon_count]
        jae      .fallback
        mov      ebp, edx
        mov      esi, eax
        imul     esi, FILE_ICON_SIZE * FILE_ICON_SIZE * 3
        add      esi, [icon_sheet]

; its white and shadow pixels take the background, as in Eolite
        mov      eax, ebx
        push     ebx
        xor      ebx, ebx
        mov      ecx, ICON_SHADOW_MIX
        call     mix_color
        pop      ebx
        mov      edx, eax                               ; shadow
        mov      edi, icon_buf
        mov      ecx, FILE_ICON_SIZE * FILE_ICON_SIZE

.pixel:
        mov      eax, [esi]
        and      eax, 0x00FFFFFF
        cmp      eax, ICON_KEY_BG
        jne      @f
        mov      eax, ebx

  @@:
        cmp      eax, ICON_KEY_SHADOW
        jne      @f
        mov      eax, edx

  @@:
        mov      [edi], ax
        shr      eax, 16
        mov      [edi + 2], al
        add      esi, 3
        add      edi, 3
        dec      ecx
        jnz      .pixel

        mcall    SF_PUT_IMAGE, icon_buf, (FILE_ICON_SIZE shl 16) + FILE_ICON_SIZE, ebp
        jmp      .done

.fallback:
        mov      esi, icon_fallback
        mov      eax, COLOR_RAW_ACCENT
        call     draw_mono_icon

.done:
        popad
        ret


;;============================================================================;;
; draw_mono_icon ;////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws a one-bit FILE_ICON_SIZE icon made with icon_rows.                   ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = its rows                                                        ;;
;>      edx = packed <x, y>                                                   ;;
;>      ebx = background (0x00RRGGBB)                                         ;;
;>      eax = icon colour (0x00RRGGBB)                                        ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
draw_mono_icon:
        pushad
        mov      [icon_palette], ebx
        mov      [icon_palette + 4], eax
        mov      ebx, esi
        mov      ecx, (FILE_ICON_SIZE shl 16) + FILE_ICON_SIZE
        mov      esi, 1                                 ; bits per pixel
        mov      edi, icon_palette
        xor      ebp, ebp                               ; rows follow each other
        mcall    SF_PUT_IMAGE_EXT
        popad
        ret


;;============================================================================;;
; draw_mono_icon_bits ;///////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws only the set pixels of a one-bit icon, over whatever is there: on a  ;;
;? system button, whose look depends on the skin.                             ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = its rows (icon_rows)                                            ;;
;>      edx = packed <x, y>                                                   ;;
;>      eax = colour (0x00RRGGBB)                                             ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
draw_mono_icon_bits:
        pushad
        mov      ebx, edx
        shr      ebx, 16                                        ; x
        movzx    ecx, dx                                        ; y
        mov      edx, eax
        mov      edi, FILE_ICON_SIZE

.row:
        movzx    eax, byte [esi]
        shl      eax, 8
        mov      al, [esi + 1]
        shl      eax, 8
        mov      al, [esi + 2]
        shl      eax, 8                                         ; the first pixel in bit 31
        add      esi, 3
        push     ebx
        mov      ebp, FILE_ICON_SIZE

.pixel:
        shl      eax, 1
        jnc      .next
        push     eax
        mcall    SF_PUT_PIXEL                                   ; ebx x, ecx y, edx colour
        pop      eax

.next:
        inc      ebx
        dec      ebp
        jnz      .pixel
        pop      ebx
        inc      ecx
        dec      edi
        jnz      .row
        popad
        ret
