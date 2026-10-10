if tup.getconfig("NO_GCC") ~= "" or tup.getconfig("NO_FASM") ~= "" then return end
HELPERDIR = (tup.getconfig("HELPERDIR") == "") and "../../../" or tup.getconfig("HELPERDIR")
if HELPERDIR:sub(-1) ~= "/" then
  HELPERDIR = HELPERDIR .. "/"
end
tup.include(HELPERDIR .. "use_gcc.lua")

if HELPERDIR == "./" then
  KLIBC_DIR = "../../../develop/ktcc/libc.obj"
else
  KLIBC_DIR = HELPERDIR .. "develop/ktcc/libc.obj"
end

CFLAGS = CFLAGS .. " -nostdinc -I" .. KLIBC_DIR .. "/include -DGNUC -fno-common -fno-delete-null-pointer-checks -fno-builtin -fno-leading-underscore -D__TINYC__ -D_FILE_OFFSET_BITS=64 -DJSON_TRACK_SOURCE"

JSON_SRC = {
  "json.c",
  "libtcc/libtcc1.c",
  "libtcc/memcpy.c",
  "libtcc/memset.c"
}

compile_gcc(JSON_SRC);

tup.rule("json_export.asm", "fasm %f %o", "json_export.o")
tup.rule("json_init.asm", "fasm %f %o ", "json_init.o");

table.insert(OBJS,"json_export.o");
table.insert(OBJS,"json_init.o");

tup.rule(OBJS, "kos32-ld -r -o %o %f && strip %o --strip-unneeded " .. tup.getconfig("KPACK_CMD"), "json.obj")