; SPDX-License-Identifier: GPL-2.0-only
;
; BRAINFUCK - Brainfuck interpreter
; Copyright (C) 2026 KolibriOS team
;
; Authors: dannydod, Burer
;
; BRAINFUCK        the REPL: a line is either a command or Brainfuck code
; BRAINFUCK file   run the program of the file, then the REPL

; ====================================================================

include "../../macros.inc"
include "../../KOSfuncs.inc"
include "../../proc32.inc"
include "../../encoding.inc"

format meos KX
entry START

TAPE_SIZE       = 30000                 ; cells, 8 bits each
SOURCE_SIZE     = 64 * 1024             ; the longest program file
LINE_SIZE       = 1024                  ; the longest REPL line
OUT_SIZE        = 256                   ; output is written by lines

; one compiled instruction: the code that runs it and its operand
struct OP
        handler dd ?
        arg     dd ?
ends

; a REPL command: its name and the code that runs it
struct COMMAND
        name    dd ?
        handler dd ?
ends

; ====================================================================

START:
        invoke  con_init, -1, -1, -1, -1, str_title

        GetCommandLine esi
        cmp     byte [esi], 0
        je      repl
        call    run_file

; ====================================================================

repl:
        invoke  con_write_asciiz, str_prompt
        invoke  con_gets, line, LINE_SIZE
        ; the console window was closed
        test    eax, eax
        jz      exit

        ; drop the newline at the end of the line
        mov     esi, line
  .find_end:
        lodsb
        cmp     al, 10
        je      .cut
        test    al, al
        jnz     .find_end
        jmp     .dispatch
  .cut:
        mov     byte [esi - 1], 0

  .dispatch:
        call    find_command
        jc      .code
        jmp     eax
  .code:
        ; a line that is not a command is Brainfuck code
        mov     esi, line
        call    run_source
        jmp     repl

; ====================================================================

; Looks the first word of the line up in the command table.
; out: CF = 0, eax = the command, esi -> the text after the word
;      CF = 1 if the line is not a command
find_command:
        mov     ebx, commands
  .row:
        mov     edi, [ebx + COMMAND.name]
        test    edi, edi
        jz      .not_found
        mov     esi, line
  .compare:
        mov     al, [edi]
        test    al, al
        jz      .word_end
        cmp     al, [esi]
        jne     .next
        inc     esi
        inc     edi
        jmp     .compare
  .word_end:
        ; the whole word must match: "resets" is not "reset"
        cmp     byte [esi], 0
        je      .found
        cmp     byte [esi], ' '
        je      .found
  .next:
        add     ebx, sizeof.COMMAND
        jmp     .row
  .found:
        mov     eax, [ebx + COMMAND.handler]
        clc
        ret
  .not_found:
        stc
        ret

; ====================================================================

; Each command returns to the REPL when it is done.

cmd_help:
        invoke  con_write_asciiz, str_help
        jmp     repl

cmd_clear:
        invoke  con_cls
        jmp     repl

cmd_reset:
        call    clear_tape
        jmp     repl

cmd_exit:
        jmp     exit

; in: esi -> the text after "run"
cmd_run:
        call    run_file
        jmp     repl

; ====================================================================

; Reads the program from the file and runs it on a clean tape.
; in: esi -> the file name, maybe after spaces
run_file:
  .skip_space:
        cmp     byte [esi], ' '
        jne     @f
        inc     esi
        jmp     .skip_space
  @@:
        cmp     byte [esi], 0
        je      .no_file
        mov     [file_info.name], esi
        mcall   SF_FILE, file_info
        ; one byte more than SOURCE_SIZE is asked for: a file that fits
        ; ends before it
        cmp     eax, FSERR_END_OF_FILE
        je      .loaded
        cmp     eax, FSERR_SUCCESS
        je      .too_long
        invoke  con_write_asciiz, str_no_file
        invoke  con_write_asciiz, [file_info.name]
        invoke  con_write_asciiz, str_newline
        ret
  .too_long:
        invoke  con_write_asciiz, str_too_long
        ret
  .no_file:
        invoke  con_write_asciiz, str_run_usage
        ret
  .loaded:
        ; ebx = the number of bytes read
        mov     byte [source + ebx], 0
        call    clear_tape
        mov     esi, source
        call    run_source
        ret

; ====================================================================

clear_tape:
        mov     edi, tape
        mov     ecx, TAPE_SIZE
        xor     eax, eax
        rep stosb
        mov     [tape_pos], 0
        ret

; ====================================================================

; Compiles and runs a Brainfuck program.
; in: esi -> the program text, zero-terminated
run_source:
        mov     [last_char], 10
        call    compile
        jc      .error
        call    execute
        call    flush_output
        ; keep the prompt on a line of its own
        cmp     [last_char], 10
        je      .done
        invoke  con_write_asciiz, str_newline
  .done:
        ret
  .error:
        invoke  con_write_asciiz, eax
        ret

; ====================================================================

; Turns the program text into a list of OP, one OP for a run of the same
; command. Each '[' and ']' gets the address of the OP after its pair.
; The unclosed '[' are chained by their arg, ebp is the last one.
; in:  esi -> the program text, zero-terminated
; out: CF = 0 on success, CF = 1 and eax -> the message on error
compile:
        mov     edi, ops
        xor     ebp, ebp
  .next:
        lodsb
        cmp     al, '+'
        je      .add
        cmp     al, '-'
        je      .add
        cmp     al, '>'
        je      .move
        cmp     al, '<'
        je      .move
        cmp     al, '.'
        je      .output
        cmp     al, ','
        je      .input
        cmp     al, '['
        je      .open
        cmp     al, ']'
        je      .close
        test    al, al
        jz      .end
        ; any other character is a comment
        jmp     .next

  .add:
        ; the sum of a run of '+' and '-', modulo 256 as a cell
        xor     ecx, ecx
        dec     esi
  .add_run:
        cmp     byte [esi], '+'
        je      .plus
        cmp     byte [esi], '-'
        je      .minus
        test    cl, cl
        jz      .next
        mov     [edi + OP.handler], op_add
        mov     [edi + OP.arg], ecx
        add     edi, sizeof.OP
        jmp     .next
  .plus:
        inc     cl
        inc     esi
        jmp     .add_run
  .minus:
        dec     cl
        inc     esi
        jmp     .add_run

  .move:
        ; the sum of a run of '>' and '<'
        xor     ecx, ecx
        dec     esi
  .move_run:
        cmp     byte [esi], '>'
        je      .right
        cmp     byte [esi], '<'
        je      .left
        ; as a step to the right in 0..TAPE_SIZE-1, the tape is a ring
        mov     eax, ecx
        cdq
        mov     ecx, TAPE_SIZE
        idiv    ecx
        test    edx, edx
        jz      .next
        jns     @f
        add     edx, TAPE_SIZE
  @@:
        mov     [edi + OP.handler], op_move
        mov     [edi + OP.arg], edx
        add     edi, sizeof.OP
        jmp     .next
  .right:
        inc     ecx
        inc     esi
        jmp     .move_run
  .left:
        dec     ecx
        inc     esi
        jmp     .move_run

  .output:
        mov     ebx, op_output
        jmp     .count
  .input:
        mov     ebx, op_input
  .count:
        ; the length of a run of the same character
        xor     ecx, ecx
        dec     esi
  .count_run:
        cmp     [esi], al
        jne     .counted
        inc     ecx
        inc     esi
        jmp     .count_run
  .counted:
        mov     [edi + OP.handler], ebx
        mov     [edi + OP.arg], ecx
        add     edi, sizeof.OP
        jmp     .next

  .open:
        mov     [edi + OP.handler], op_open
        mov     [edi + OP.arg], ebp
        mov     ebp, edi
        add     edi, sizeof.OP
        jmp     .next

  .close:
        test    ebp, ebp
        jz      .unmatched
        mov     [edi + OP.handler], op_close
        lea     eax, [ebp + sizeof.OP]
        mov     [edi + OP.arg], eax
        add     edi, sizeof.OP
        ; take the '[' off the chain and point it past this ']'
        mov     eax, [ebp + OP.arg]
        mov     [ebp + OP.arg], edi
        mov     ebp, eax
        jmp     .next

  .end:
        test    ebp, ebp
        jnz     .unclosed
        mov     [edi + OP.handler], op_end
        clc
        ret
  .unmatched:
        mov     eax, str_unmatched
        stc
        ret
  .unclosed:
        mov     eax, str_unclosed
        stc
        ret

; ====================================================================

; Runs the compiled program: each OP ends with a jump to the code of the
; next one, op_end returns to the caller.
; esi -> the current OP, ebx = the tape position
execute:
        mov     esi, ops
        mov     ebx, [tape_pos]
        jmp     [esi + OP.handler]

op_add:
        mov     eax, [esi + OP.arg]
        add     [tape + ebx], al
        add     esi, sizeof.OP
        jmp     [esi + OP.handler]

op_move:
        add     ebx, [esi + OP.arg]
        cmp     ebx, TAPE_SIZE
        jb      @f
        sub     ebx, TAPE_SIZE
  @@:
        add     esi, sizeof.OP
        jmp     [esi + OP.handler]

op_output:
        mov     edi, [esi + OP.arg]
  @@:
        mov     al, [tape + ebx]
        call    put_char
        dec     edi
        jnz     @b
        add     esi, sizeof.OP
        jmp     [esi + OP.handler]

op_input:
        mov     edi, [esi + OP.arg]
  .read:
        ; what the program printed must be seen before it waits
        call    flush_output
        invoke  con_getch2
        ; both bytes are 0 only when the console window was closed
        test    ax, ax
        jz      exit
        ; an arrow or a function key has no ASCII code
        test    al, al
        jz      .read
        ; Enter gives 13, Brainfuck programs expect 10
        cmp     al, 13
        jne     @f
        mov     al, 10
  @@:
        mov     [tape + ebx], al
        ; con_getch2 does not echo the key
        call    put_char
        dec     edi
        jnz     .read
        add     esi, sizeof.OP
        jmp     [esi + OP.handler]

op_open:
        cmp     byte [tape + ebx], 0
        je      .skip
        add     esi, sizeof.OP
        jmp     [esi + OP.handler]
  .skip:
        mov     esi, [esi + OP.arg]
        jmp     [esi + OP.handler]

op_close:
        cmp     byte [tape + ebx], 0
        jne     .repeat
        add     esi, sizeof.OP
        jmp     [esi + OP.handler]
  .repeat:
        mov     esi, [esi + OP.arg]
        jmp     [esi + OP.handler]

op_end:
        mov     [tape_pos], ebx
        ret

; ====================================================================

; Adds the character in al to the output, which is written out by lines.
put_char:
        mov     [last_char], al
        mov     ecx, [out_len]
        mov     [out_buf + ecx], al
        inc     ecx
        mov     [out_len], ecx
        cmp     al, 10
        je      flush_output
        cmp     ecx, OUT_SIZE
        je      flush_output
        ret

flush_output:
        cmp     [out_len], 0
        je      .done
        invoke  con_write_string, out_buf, [out_len]
        mov     [out_len], 0
  .done:
        ret

; ====================================================================

exit:
        invoke  con_exit, 1
        mcall   SF_TERMINATE_PROCESS

; ====================================================================

commands:
        COMMAND cmd_name_help,  cmd_help
        COMMAND cmd_name_run,   cmd_run
        COMMAND cmd_name_reset, cmd_reset
        COMMAND cmd_name_clear, cmd_clear
        COMMAND cmd_name_exit,  cmd_exit
        dd      0

cmd_name_help   db "help", 0
cmd_name_run    db "run", 0
cmd_name_reset  db "reset", 0
cmd_name_clear  db "clear", 0
cmd_name_exit   db "exit", 0

; function 70.0, read the file into source
file_info:
        dd      SSF_READ_FILE
        dq      0                       ; from the start of the file
        dd      SOURCE_SIZE + 1
        dd      source
        db      0
  .name dd      0

tape_pos        dd 0
out_len         dd 0
last_char       db ?

str_title       db "Brainfuck", 0
str_prompt      db "bf> ", 0
str_newline     db 10, 0

if lang eq ru_RU

str_help cp866 \
        "Команды:", 10, \
        "  help        эта справка", 10, \
        "  run <файл>  выполнить программу из файла на чистой ленте", 10, \
        "  reset       обнулить ленту", 10, \
        "  clear       очистить экран", 10, \
        "  exit        выход", 10, \
        "Любая другая строка выполняется как код Brainfuck.", 10, \
        "Лента из 30000 ячеек по 8 бит сохраняется между строками.", 10, \
        "  > <  сдвиг по ленте      + -  изменить ячейку", 10, \
        "  .    вывести ячейку      ,    прочитать символ", 10, \
        "  [ ]  повторять, пока ячейка не 0", 10, 0
str_run_usage   cp866 "Используйте: run <файл>", 10, 0
str_no_file     cp866 "Не удалось открыть файл ", 0
str_too_long    cp866 "Файл длиннее 64 КБ", 10, 0
str_unmatched   cp866 "Ошибка: ] без [", 10, 0
str_unclosed    cp866 "Ошибка: [ без ]", 10, 0

else if lang eq es_ES

str_help cp850 \
        "Comandos:", 10, \
        "  help           esta ayuda", 10, \
        "  run <archivo>  ejecutar el programa del archivo con la cinta limpia", 10, \
        "  reset          poner la cinta a cero", 10, \
        "  clear          limpiar la pantalla", 10, \
        "  exit           salir", 10, \
        "Cualquier otra línea se ejecuta como código Brainfuck.", 10, \
        "La cinta de 30000 celdas de 8 bits se conserva entre líneas.", 10, \
        "  > <  mover por la cinta    + -  cambiar la celda", 10, \
        "  .    mostrar la celda      ,    leer un carácter", 10, \
        "  [ ]  repetir mientras la celda no sea 0", 10, 0
str_run_usage   cp850 "Uso: run <archivo>", 10, 0
str_no_file     cp850 "No se pudo abrir el archivo ", 0
str_too_long    cp850 "El archivo ocupa más de 64 KB", 10, 0
str_unmatched   cp850 "Error: ] sin [", 10, 0
str_unclosed    cp850 "Error: [ sin ]", 10, 0

else

str_help db \
        "Commands:", 10, \
        "  help        this help", 10, \
        "  run <file>  run the program of the file on a clean tape", 10, \
        "  reset       clear the tape", 10, \
        "  clear       clear the screen", 10, \
        "  exit        quit", 10, \
        "Any other line runs as Brainfuck code.", 10, \
        "The tape of 30000 cells of 8 bits is kept between lines.", 10, \
        "  > <  move along the tape   + -  change the cell", 10, \
        "  .    print the cell        ,    read a character", 10, \
        "  [ ]  repeat while the cell is not 0", 10, 0
str_run_usage   db "Usage: run <file>", 10, 0
str_no_file     db "Cannot open the file ", 0
str_too_long    db "The file is longer than 64 KB", 10, 0
str_unmatched   db "Error: ] without [", 10, 0
str_unclosed    db "Error: [ without ]", 10, 0

end if

data import
library console, "console.obj"
import  console, \
        con_init,         "con_init", \
        con_exit,         "con_exit", \
        con_write_asciiz, "con_write_asciiz", \
        con_write_string, "con_write_string", \
        con_gets,         "con_gets", \
        con_getch2,       "con_getch2", \
        con_cls,          "con_cls"
end data

; ====================================================================

line            rb LINE_SIZE
source          rb SOURCE_SIZE + 1      ; the closing zero, or the byte over
out_buf         rb OUT_SIZE
tape            rb TAPE_SIZE

align 4
; a program of n characters compiles to at most n OP and op_end
ops             rb (SOURCE_SIZE + 1) * sizeof.OP
