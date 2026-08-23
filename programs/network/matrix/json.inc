;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;;                                                             ;;
;; Copyright (C) KolibriOS team 2026. All rights reserved.     ;;
;; Distributed under terms of the GNU General Public License   ;;
;;                                                             ;;
;;              Matrix Client for KolibriOS                    ;;
;;                                                             ;;
;;              GNU GENERAL PUBLIC LICENSE                     ;;
;;                 Version 2, June 1991                        ;;
;;                                                             ;;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;


json_none               equ 0
json_object             equ 1
json_array              equ 2
json_integer            equ 3
json_double             equ 4
json_string             equ 5
json_boolean            equ 6
json_null               equ 7


struct json_settings
    max_memory    dd ?
    settings      dd ?
    mem_alloc     dd ?
    mem_free      dd ?
    user_data     dd ?
    value_extra   dd ?
ends


struct json_object_entry
    name         dd ?
    name_length  dd ?
    value        dd ?
ends



struct json_value
   parent        dd ?
   type          dd ?
   
   ; union
   u_length      dd ?
   u_ptr         dd ?

   _reserved     dd ?
ends
