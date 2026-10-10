format coff
use32

section '.text'

include '../../../proc32.inc'
include '../../../macros.inc'
include '../../../dll.inc'

extrn json_init
extrn json_parse
extrn json_parse_ex
extrn json_value_free
extrn json_value_free_ex

section '.data'

align 4
public @EXPORT as 'EXPORTS'
@EXPORT:
export \
    json_init,          'json_init',            \
    json_parse,         'json_parse',           \
    json_parse_ex,      'json_parse_ex',        \
    json_value_free,    'json_value_free',      \
    json_value_free_ex, 'json_value_free_ex'