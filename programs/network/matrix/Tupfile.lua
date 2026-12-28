if tup.getconfig("NO_FASM") ~= "" then return end
tup.rule("matrix.asm", "fasm -m 32768 %f %o " .. tup.getconfig("KPACK_CMD"), "matrix")
