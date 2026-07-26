if tup.getconfig("NO_FASM") ~= "" then return end
tup.rule("matrix.asm", "fasm %f %o " .. tup.getconfig("KPACK_CMD"), "matrix")
