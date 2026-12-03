if tup.getconfig("NO_FASM") ~= "" then return end
if tup.getconfig("NO_TCC") ~= "" then return end

tup.include(HELPERDIR .. "/use_tcc.lua")

CFLAGS = CFLAGS .. " -I../../include"
CFLAGS = CFLAGS .. " -I../../tf-psa-crypto/include -I../../tf-psa-crypto/drivers/builtin/include"
LFLAGS = "-stack=65536"

tup.rule("load_mbedtls.asm", "fasm %f %o ", "load_mbedtls.o")
link_tcc({"ssl_client1.c", "load_mbedtls.o"}, "ssl_client1")
link_tcc({"rng_test.c", "load_mbedtls.o"}, "rng_test")
