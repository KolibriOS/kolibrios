; The target of RDsave and End, shown before any save, the first of:
; - the path kept in app.ini, if the image can be saved there: a file,
;   or a floppy drive there as /fd/1 for A, /fd/2 for B, as RDsave of
;   old named them; RDsave keeps it only when the user asks. The key
;   "path" of older versions was a default, not a choice of the user: it
;   is not read
;     [RDSave]
;     file=/hd0/1/kolibri.img
; - the first floppy drive, A, else B
; - the first system image found, in the order of device_types
;
; Then the drawing both use, in the colours of the skin: button_box,
; define_button, draw_checkbox, sunken_box, mix, frame.
;
; The program defines sc system_colors, puts save_data in its
; uninitialised data and imports ini_get_str of libini

PATH_MAX      = 4096

TARGET_NONE   = 0
TARGET_FLOPPY = 1
TARGET_FILE   = 2

FLOPPY_A      = 1                               ; SF 16 and /fd/N: the first drive
FLOPPY_B      = 2                               ; the second one
FLOPPY_PREFIX = '/fd/'                          ; /fd/N, N the drive
FLOPPY_DIGIT  = 4                               ; the place of N
ERR_DEVICE    = 11                              ; file system error 11, also for SF 16

; SF 70.1: a folder read an entry at a time, its name in the default
; encoding: asked for cp866, the kernel names the CD drives of / in UTF-16
; (fs_lfn.inc .rootdirCD)
FOLDER_HEADER = 32
FOLDER_DEFAULT = 0
BDFE_NAME     = 40
BDFE_SIZE     = 304
ATTR_READ_ONLY = 1                              ; a file that cannot be written
ATTR_VOLUME   = 8                               ; a partition root on FAT, NTFS
ATTR_FOLDER   = 0x10

; SF 18.11: the short table, its first byte the floppy drives, the first
; one in the high nibble, the second in the low one
DISC_INFO_SHORT = 1
DISC_INFO_SIZE  = 16
FLOPPY_A_DRIVE  = 0xF0
FLOPPY_B_DRIVE  = 0x0F

; the system images found, PATH_MAX apart in rd_images
IMAGES_MAX    = 4

BLACK         = 0x000000
SHADE         = 16                              ; the lines of sunken_box from the field

; a checkbox as one of SETUP; its tick 9 x 7 pixels centred in it, from
; TICK_X1, TICK_Y1 down to TICK_X2, TICK_Y2, then up to TICK_X3, TICK_Y3,
; from the top left corner of the box
CHECK_SIZE    = 15
TICK_X        = (CHECK_SIZE - 9)/2
TICK_Y        = (CHECK_SIZE - 7)/2
TICK_X1       = TICK_X
TICK_X2       = TICK_X + 3
TICK_X3       = TICK_X + 8
TICK_Y1       = TICK_Y + 3
TICK_Y2       = TICK_Y + 6
TICK_Y3       = TICK_Y + 1

; [target], fname_buf <- the target, as above, a floppy also [rd_drive];
; none: TARGET_NONE. Also [rd_kept] = 1 if it is the kept path; the
; floppy drives there, as the kernel makes them (blkdev/flp_drv.inc):
; [rd_floppies] of them from [rd_first_floppy] on, A, B or both; rd_images
; and [rd_image_count] the images found
rd_read_target:
        mcall   SF_SYSTEM, SSF_INFO_DISC_SYS, DISC_INFO_SHORT, rd_disc_info
        mov     [rd_floppies], 0
        mov     [rd_first_floppy], FLOPPY_B
        test    byte [rd_disc_info], FLOPPY_B_DRIVE
        jz      .floppy_a
        inc     [rd_floppies]

.floppy_a:
        test    byte [rd_disc_info], FLOPPY_A_DRIVE
        jz      .images
        mov     [rd_first_floppy], FLOPPY_A
        inc     [rd_floppies]

.images:
        call    rd_find_images

        ; the kept path: a floppy drive there, or a file the image can be
        ; saved to
        mov     [rd_kept], 1
        invoke  ini_get_str, ini_file, ini_sec, key_file, fname_buf, PATH_MAX, ini_no_path
        cmp     byte [fname_buf], 0
        je      .default
        cmp     dword [fname_buf], FLOPPY_PREFIX
        je      .kept_floppy
        mov     [target], TARGET_FILE
        call    rd_check_path
        jnc     .done
        jmp     .default

.kept_floppy:
        ; /fd/1 for floppy A, /fd/2 for B, if the drive is there
        cmp     byte [fname_buf + FLOPPY_DIGIT + 1], 0
        jne     .default
        mov     eax, FLOPPY_A
        mov     cl, FLOPPY_A_DRIVE
        cmp     byte [fname_buf + FLOPPY_DIGIT], '0' + FLOPPY_A
        je      .drive
        mov     eax, FLOPPY_B
        mov     cl, FLOPPY_B_DRIVE
        cmp     byte [fname_buf + FLOPPY_DIGIT], '0' + FLOPPY_B
        jne     .default

.drive:
        test    [rd_disc_info], cl
        jnz     rd_floppy_target

        ; else the first floppy drive, the first image
.default:
        mov     [rd_kept], 0
        mov     eax, [rd_first_floppy]
        cmp     [rd_floppies], 0
        jne     rd_floppy_target

        mov     [target], TARGET_NONE
        cmp     [rd_image_count], 0
        je      .done
        mov     [target], TARGET_FILE
        mov     esi, rd_images
        mov     edi, fname_buf
        call    rd_append

.done:
        ret

; eax = a floppy drive, FLOPPY_A or FLOPPY_B: the target, [rd_drive] and
; fname_buf = /fd/N
rd_floppy_target:
        mov     [target], TARGET_FLOPPY
        mov     [rd_drive], eax
        mov     dword [fname_buf], FLOPPY_PREFIX
        add     al, '0'
        mov     [fname_buf + FLOPPY_DIGIT], al
        mov     byte [fname_buf + FLOPPY_DIGIT + 1], 0
        ret

; CF = 0 if the image can be saved to fname_buf: a file that can be
; written, or a new one in a folder that is there, as RDsave picks it; else
; CF = 1, as for a path on a disk that is not there now
rd_check_path:
        mcall   SF_FILE, rd_info
        test    eax, eax
        jnz     .new
        test    byte [rd_info_buf], ATTR_FOLDER or ATTR_VOLUME or ATTR_READ_ONLY
        jnz     .no
        clc
        ret

        ; edi -> the last '/', 0 without one: the path cut there names the
        ; folder, the root of a partition too
.new:
        mov     esi, fname_buf
        xor     edi, edi

.char:
        lodsb
        cmp     al, '/'
        jne     .not_slash
        lea     edi, [esi - 1]

.not_slash:
        test    al, al
        jnz     .char
        test    edi, edi
        jz      .no

        mov     byte [edi], 0
        mcall   SF_FILE, rd_info
        mov     byte [edi], '/'
        test    eax, eax
        jnz     .no
        clc
        ret

.no:
        stc
        ret

; rd_images <- the system images on the disks, the first IMAGES_MAX of
; them: /<device>/<partition>/ and one of image_names, files that can be
; written; [rd_image_count] of them. The devices of each type of
; device_types in turn, each type in the order of /. Uses fname_buf for
; the paths
rd_find_images:
        mov     [rd_image_count], 0
        mov     [rd_type], device_types

.type:
        mov     edi, [rd_type]
        cmp     byte [edi], 0
        je      .done
        mov     [rd_device], 0

.device:
        mov     byte [fname_buf], '/'
        mov     byte [fname_buf + 1], 0
        mov     eax, [rd_device]
        call    rd_read_entry
        test    esi, esi
        jz      .next_type
        inc     [rd_device]

        mov     edi, [rd_type]
        call    has_prefix
        test    eax, eax
        jz      .device                 ; a device of another type

        ; fname_buf = /<device>, its entries the partitions
        mov     edi, fname_buf + 1
        call    rd_append
        mov     [rd_device_end], edi
        mov     [rd_partition], 0

.partition:
        mov     edi, [rd_device_end]
        mov     byte [edi], 0           ; fname_buf = /<device> again
        mov     eax, [rd_partition]
        call    rd_read_entry
        test    esi, esi
        jz      .device
        inc     [rd_partition]

        ; fname_buf = /<device>/<partition>/, then each image name
        mov     edi, [rd_device_end]
        mov     byte [edi], '/'
        inc     edi
        call    rd_append
        mov     byte [edi], '/'
        inc     edi
        mov     [rd_name_at], edi
        mov     [rd_name], image_names

.name:
        mov     esi, [rd_name]
        mov     edi, [rd_name_at]
        call    rd_append
        inc     esi                     ; past the zero: the next name
        mov     [rd_name], esi

        mcall   SF_FILE, rd_info
        test    eax, eax
        jnz     .next_name
        test    byte [rd_info_buf], ATTR_FOLDER or ATTR_READ_ONLY
        jnz     .next_name              ; not a file that can be written

        ; into rd_images; IMAGES_MAX of them are enough
        imul    edi, [rd_image_count], PATH_MAX
        add     edi, rd_images
        mov     esi, fname_buf
        call    rd_append
        inc     [rd_image_count]
        cmp     [rd_image_count], IMAGES_MAX
        je      .done

        ; the list ends with an empty name
.next_name:
        mov     esi, [rd_name]
        cmp     byte [esi], 0
        jne     .name
        jmp     .partition

        ; past the zero of this type; the list ends with an empty one
.next_type:
        mov     edi, [rd_type]

.type_char:
        inc     edi
        cmp     byte [edi - 1], 0
        jne     .type_char
        mov     [rd_type], edi
        jmp     .type

.done:
        ret

; eax = an index: esi -> the name of entry eax of the folder fname_buf; 0
; past its last entry or on an error
rd_read_entry:
        mov     [rd_folder.index], eax
        mcall   SF_FILE, rd_folder
        xor     esi, esi
        test    eax, eax
        jnz     .done
        mov     esi, rd_entry + FOLDER_HEADER + BDFE_NAME

.done:
        ret

; esi -> a zero terminated text: copied to edi with its zero; esi, edi ->
; that zero
rd_append:
        mov     al, [esi]
        mov     [edi], al
        test    al, al
        jz      .done
        inc     esi
        inc     edi
        jmp     rd_append

.done:
        ret

; edx -> a zero terminated text, ecx = the most characters to keep:
; esi = its length, at most ecx, edx -> its last esi characters
rd_text_end:
        mov     esi, edx

.byte:
        cmp     byte [esi], 0
        je      .length
        inc     esi
        jmp     .byte

.length:
        sub     esi, edx
        cmp     esi, ecx
        jbe     .done
        add     edx, esi
        sub     edx, ecx
        mov     esi, ecx

.done:
        ret

; esi -> a text, edi -> a zero terminated lower case prefix: eax = 1 if
; the text starts with it, in any case, else 0; keeps esi, edi
has_prefix:
        mov     edx, esi
        mov     ecx, edi

.char:
        cmp     byte [ecx], 0
        je      .found                  ; the whole prefix matched
        mov     al, [edx]
        call    to_lower
        cmp     al, [ecx]
        jne     .differ
        inc     ecx
        inc     edx
        jmp     .char

.found:
        mov     eax, 1
        ret

.differ:
        xor     eax, eax
        ret

; esi -> a text, edi -> a list of zero terminated lower case prefixes
; ending with an empty one: eax = 1 if the text starts with one of them,
; in any case, else 0; keeps esi
starts_with:
        call    has_prefix
        test    eax, eax
        jnz     .done

        ; past the zero of this prefix; the list ends with an empty one
.skip:
        inc     edi
        cmp     byte [edi - 1], 0
        jne     .skip
        cmp     byte [edi], 0
        jne     starts_with

.done:
        ret

; al = a character: in lower case if it is a Latin capital
to_lower:
        cmp     al, 'A'
        jb      .done
        cmp     al, 'Z'
        ja      .done
        add     al, 'a' - 'A'

.done:
        ret

; [target] = TARGET_FLOPPY or TARGET_FILE: eax = 0 or an error code
rd_save:
        cmp     [target], TARGET_FLOPPY
        jne     .file

        mcall   SF_RD_TO_FLOPPY, [rd_drive]
        test    eax, eax
        jz      .done
        mov     eax, ERR_DEVICE
        ret

.file:
        mcall   SF_SYSTEM, SSF_RD_TO_HDD, fname_buf

.done:
        ret

; ====================================================================

; ebx = x shl 16 + width, ecx = y shl 16 + height, edx = the id, esi =
; the colour: a kernel button with a square frame, halfway from its
; colour to black, over the corners the kernel leaves out; keeps ebx, ecx,
; edi, ebp
button_box:
        call    define_button
        mov     eax, esi
        mov     edx, BLACK
        xor     esi, esi                ; no step
        call    mix
        mov     edx, eax
        jmp     frame

; ebx = x shl 16 + width, ecx = y shl 16 + height, edx = the id and the
; flags, esi = the colour: a kernel button of this size; keeps all but eax
define_button:
        dec     ebx                     ; the kernel makes the button a pixel bigger
        dec     ecx
        mcall   SF_DEFINE_BUTTON
        inc     ebx
        inc     ecx
        ret

; ebx = x shl 16 + CHECK_SIZE, ecx = y shl 16 + CHECK_SIZE, edx = the id,
; eax = 1 if it is set: a checkbox. Set, a button with a tick; not set, a
; sunken field under a hidden button inside its frame, as the kernel
; inverts the press frame on the field; keeps edi, ebp
draw_checkbox:
        test    eax, eax
        jnz     .set

        push    edx
        mov     edx, [sc.work_graph]
        call    sunken_box
        pop     edx
        add     ebx, (1 shl 16) - 2
        add     ecx, (1 shl 16) - 2
        or      edx, BT_HIDE
        jmp     define_button

.set:
        mov     esi, [sc.work_button]
        call    button_box

        ; the tick: two strokes, each two lines a pixel apart; esi = x shl
        ; 16 + x, edi = y shl 16 + y of the box, the ends of a line from them
        push    edi
        shr     ebx, 16
        imul    esi, ebx, 0x10001
        shr     ecx, 16
        imul    edi, ecx, 0x10001
        mov     edx, [sc.work_button_text]
        lea     ebx, [esi + (TICK_X1 shl 16) + TICK_X2]
        lea     ecx, [edi + (TICK_Y1 shl 16) + TICK_Y2]
        mcall   SF_DRAW_LINE
        lea     ecx, [edi + ((TICK_Y1 - 1) shl 16) + TICK_Y2 - 1]
        mcall   SF_DRAW_LINE
        lea     ebx, [esi + (TICK_X2 shl 16) + TICK_X3]
        lea     ecx, [edi + (TICK_Y2 shl 16) + TICK_Y3]
        mcall   SF_DRAW_LINE
        lea     ecx, [edi + ((TICK_Y2 - 1) shl 16) + TICK_Y3 - 1]
        mcall   SF_DRAW_LINE
        pop     edi
        ret

; ebx = x shl 16 + width, ecx = y shl 16 + height, edx = the colour of the
; frame: a field in work_light, sunken in the frame: inside it a line of
; shadow at the left and the top, SHADE darker, and one of light at the
; right and the bottom, SHADE lighter; keeps ebx, ecx
sunken_box:
        push    ebx ecx
        call    frame
        add     ebx, (1 shl 16) - 2
        add     ecx, (1 shl 16) - 2
        mov     esi, -SHADE
        call    shade_field
        mcall   SF_DRAW_RECT

        add     ebx, (1 shl 16) - 1
        add     ecx, (1 shl 16) - 1
        mov     esi, SHADE
        call    shade_field
        mcall   SF_DRAW_RECT

        dec     ebx
        dec     ecx
        mcall   SF_DRAW_RECT, , , [sc.work_light]
        pop     ecx ebx
        ret

; esi = a step: edx = work_light, the step added to each channel, kept in
; 0..255; keeps ebx, ecx, esi, edi
shade_field:
        mov     eax, [sc.work_light]
        mov     edx, eax
        call    mix
        mov     edx, eax
        ret

; eax, edx = colours, esi = a step: eax = the one halfway between them,
; the step added, each channel kept in 0..255; keeps ebx, ecx, edx, esi, edi
mix:
        push    ecx edx
        mov     [rd_mix], eax
        mov     [rd_mix + 4], edx
        xor     ecx, ecx

.channel:
        movzx   eax, byte [rd_mix + ecx]
        movzx   edx, byte [rd_mix + 4 + ecx]
        add     eax, edx
        shr     eax, 1
        add     eax, esi
        jns     .not_below
        xor     eax, eax

.not_below:
        cmp     eax, 255
        jbe     .in_range
        mov     eax, 255

.in_range:
        mov     byte [rd_mix + ecx], al
        inc     ecx
        cmp     ecx, 3                  ; blue, green, red
        jb      .channel

        mov     eax, [rd_mix]
        pop     edx ecx
        ret

; ebx = x shl 16 + width, ecx = y shl 16 + height, edx = the colour: a
; line of a pixel round the box; keeps ebx, ecx, edx
frame:
        push    ebx ecx

        ; the top and the bottom line, the bottom one height - 1 lower
        movzx   esi, cx                 ; the height
        and     ecx, 0xFFFF0000         ; y shl 16
        inc     ecx                     ; a line high
        mcall   SF_DRAW_RECT
        lea     eax, [esi - 1]
        shl     eax, 16
        add     ecx, eax
        mcall   SF_DRAW_RECT
        pop     ecx

        ; the left and the right line, the right one width - 1 further
        movzx   esi, bx                 ; the width
        and     ebx, 0xFFFF0000         ; x shl 16
        inc     ebx                     ; a pixel wide
        mcall   SF_DRAW_RECT
        lea     eax, [esi - 1]
        shl     eax, 16
        add     ebx, eax
        mcall   SF_DRAW_RECT
        pop     ebx
        ret

; where the installations keep the system image: the root of a partition
; (mtldr, GRUB, the HD option of the kernel), KOLIBRI/, the ESP for UEFI
image_names     db "KOLIBRI.IMG", 0
                db "KOLIBRI/KOLIBRI.IMG", 0
                db "EFI/KOLIBRIOS/KOLIBRI.IMG", 0
                db 0

; the devices rd_find_images asks, by the start of their names, the first
; type first. Not asked: optical drives (cd, sr), floppies (fd), the
; RAM-disk (rd)
device_types    db "usbhd", 0           ; USB sticks, the system likely started from one
                db "nvme", 0            ; NVMe disks
                db "sd", 0              ; SATA disks (AHCI)
                db "hd", 0              ; IDE disks
                db "bd", 0              ; disks through the BIOS
                db "vd", 0              ; virtual disks
                db "tmp", 0             ; disks in memory
                db 0

rd_folder:
        dd      SSF_READ_FOLDER
.index  dd      0
        dd      FOLDER_DEFAULT
        dd      1                       ; one entry
        dd      rd_entry
        db      0
        dd      fname_buf               ; the path by a pointer

rd_info:
        dd      SSF_GET_INFO
        dd      0, 0, 0
        dd      rd_info_buf
        db      0
        dd      fname_buf

; End runs "rdsave -then N" to ask for the target, N a digit,
; SSSF_SHUTDOWN_*: after the save, or without it, RDsave does the
; shutdown N
then_key        db "-then "
.len = $ - then_key
.action         db ?, 0                         ; End: the digit N

; End runs "rdsave -pick " for its Change and closes, "rdsave -pick -save"
; with its checkbox on: RDsave only picks the path, OK keeps it in
; app.ini by Remember, without a save; then RDsave runs End with what
; follows "-pick ", so the checkbox stays as it was
pick_key        db "-pick "
.len = $ - pick_key
                db 0

ini_file        db "/sys/settings/app.ini", 0
ini_sec         db "RDSave", 0
key_file        db "file", 0
ini_no_path     db 0

; the variables above, in the uninitialised data of the program
macro save_data
{
align 4
target          dd ?                    ; TARGET_*
rd_floppies     dd ?                    ; the floppy drives there, 0..2
rd_first_floppy dd ?                    ; FLOPPY_A, else FLOPPY_B
rd_drive        dd ?                    ; the floppy of TARGET_FLOPPY
rd_kept         dd ?                    ; 1 if the target is the kept path
rd_image_count  dd ?                    ; in rd_images
rd_type         dd ?                    ; -> the type in device_types
rd_device       dd ?                    ; the index of the device in /
rd_partition    dd ?                    ; the index of the partition
rd_device_end   dd ?                    ; -> the end of /<device> in fname_buf
rd_name         dd ?                    ; -> the next of image_names
rd_name_at      dd ?                    ; -> its place in fname_buf
rd_disc_info    rb DISC_INFO_SIZE
rd_entry        rb FOLDER_HEADER + BDFE_SIZE
rd_info_buf     rb BDFE_NAME
rd_mix          rd 2                    ; the colours of mix
fname_buf       rb PATH_MAX             ; the target path
rd_images       rb IMAGES_MAX*PATH_MAX  ; the images found
}
