format coff
use32

public @EXPORT as 'EXPORTS'

section '.text'

include '../../../../proc32.inc'
include '../../../../macros.inc'
include '../../../../dll.inc'

extrn mbedtls_aes_cmac_prf_128
extrn mbedtls_aes_crypt_cbc
extrn mbedtls_aes_crypt_cfb128
extrn mbedtls_aes_crypt_cfb8
extrn mbedtls_aes_crypt_ctr
extrn mbedtls_aes_crypt_ecb
extrn mbedtls_aes_crypt_ofb
extrn mbedtls_aes_free
extrn mbedtls_aes_get_implementation
extrn mbedtls_aes_init
extrn mbedtls_aes_setkey_dec
extrn mbedtls_aes_setkey_enc
extrn mbedtls_aria_crypt_cbc
extrn mbedtls_aria_crypt_cfb128
extrn mbedtls_aria_crypt_ctr
extrn mbedtls_aria_crypt_ecb
extrn mbedtls_aria_free
extrn mbedtls_aria_init
extrn mbedtls_aria_setkey_dec
extrn mbedtls_aria_setkey_enc
extrn mbedtls_asn1_find_named_data
extrn mbedtls_asn1_free_named_data_list
extrn mbedtls_asn1_free_named_data_list_shallow
extrn mbedtls_asn1_get_alg
extrn mbedtls_asn1_get_alg_null
extrn mbedtls_asn1_get_bitstring
extrn mbedtls_asn1_get_bitstring_null
extrn mbedtls_asn1_get_bool
extrn mbedtls_asn1_get_enum
extrn mbedtls_asn1_get_int
extrn mbedtls_asn1_get_integer
extrn mbedtls_asn1_get_len
extrn mbedtls_asn1_get_mpi
extrn mbedtls_asn1_get_sequence_of
extrn mbedtls_asn1_get_tag
extrn mbedtls_asn1_sequence_free
extrn mbedtls_asn1_store_named_data
extrn mbedtls_asn1_traverse_sequence_of
extrn mbedtls_asn1_write_algorithm_identifier
extrn mbedtls_asn1_write_algorithm_identifier_ext
extrn mbedtls_asn1_write_bitstring
extrn mbedtls_asn1_write_bool
extrn mbedtls_asn1_write_enum
extrn mbedtls_asn1_write_ia5_string
extrn mbedtls_asn1_write_int
extrn mbedtls_asn1_write_integer
extrn mbedtls_asn1_write_len
extrn mbedtls_asn1_write_mpi
extrn mbedtls_asn1_write_named_bitstring
extrn mbedtls_asn1_write_null
extrn mbedtls_asn1_write_octet_string
extrn mbedtls_asn1_write_oid
extrn mbedtls_asn1_write_printable_string
extrn mbedtls_asn1_write_raw_buffer
extrn mbedtls_asn1_write_tag
extrn mbedtls_asn1_write_tagged_string
extrn mbedtls_asn1_write_utf8_string
extrn mbedtls_base64_decode
extrn mbedtls_base64_encode
extrn mbedtls_camellia_crypt_cbc
extrn mbedtls_camellia_crypt_cfb128
extrn mbedtls_camellia_crypt_ctr
extrn mbedtls_camellia_crypt_ecb
extrn mbedtls_camellia_free
extrn mbedtls_camellia_init
extrn mbedtls_camellia_setkey_dec
extrn mbedtls_camellia_setkey_enc
extrn mbedtls_ccm_auth_decrypt
extrn mbedtls_ccm_encrypt_and_tag
extrn mbedtls_ccm_finish
extrn mbedtls_ccm_free
extrn mbedtls_ccm_init
extrn mbedtls_ccm_setkey
extrn mbedtls_ccm_set_lengths
extrn mbedtls_ccm_star_auth_decrypt
extrn mbedtls_ccm_star_encrypt_and_tag
extrn mbedtls_ccm_starts
extrn mbedtls_ccm_update
extrn mbedtls_ccm_update_ad
extrn mbedtls_chacha20_crypt
extrn mbedtls_chacha20_free
extrn mbedtls_chacha20_init
extrn mbedtls_chacha20_setkey
extrn mbedtls_chacha20_starts
extrn mbedtls_chacha20_update
extrn mbedtls_chachapoly_auth_decrypt
extrn mbedtls_chachapoly_encrypt_and_tag
extrn mbedtls_chachapoly_finish
extrn mbedtls_chachapoly_free
extrn mbedtls_chachapoly_init
extrn mbedtls_chachapoly_setkey
extrn mbedtls_chachapoly_starts
extrn mbedtls_chachapoly_update
extrn mbedtls_chachapoly_update_aad
extrn mbedtls_cipher_auth_decrypt_ext
extrn mbedtls_cipher_auth_encrypt_ext
extrn mbedtls_cipher_check_tag
extrn mbedtls_cipher_cmac
extrn mbedtls_cipher_cmac_finish
extrn mbedtls_cipher_cmac_reset
extrn mbedtls_cipher_cmac_starts
extrn mbedtls_cipher_cmac_update
extrn mbedtls_cipher_crypt
extrn mbedtls_cipher_finish
extrn mbedtls_cipher_finish_padded
extrn mbedtls_cipher_free
extrn mbedtls_cipher_info_from_psa
extrn mbedtls_cipher_info_from_string
extrn mbedtls_cipher_info_from_type
extrn mbedtls_cipher_info_from_values
extrn mbedtls_cipher_init
extrn mbedtls_cipher_list
extrn mbedtls_cipher_reset
extrn mbedtls_cipher_set_iv
extrn mbedtls_cipher_setkey
extrn mbedtls_cipher_set_padding_mode
extrn mbedtls_cipher_setup
extrn mbedtls_cipher_update
extrn mbedtls_cipher_update_ad
extrn mbedtls_cipher_values_from_psa
extrn mbedtls_cipher_write_tag
extrn mbedtls_ct_memcmp
extrn mbedtls_ct_memcmp_partial
extrn mbedtls_ct_memcpy_if
extrn mbedtls_ct_memcpy_offset
extrn mbedtls_ct_memmove_left
extrn mbedtls_ctr_drbg_free
extrn mbedtls_ctr_drbg_init
extrn mbedtls_ctr_drbg_random
extrn mbedtls_ctr_drbg_random_with_add
extrn mbedtls_ctr_drbg_reseed
extrn mbedtls_ctr_drbg_seed
extrn mbedtls_ctr_drbg_set_entropy_len
extrn mbedtls_ctr_drbg_set_nonce_len
extrn mbedtls_ctr_drbg_set_prediction_resistance
extrn mbedtls_ctr_drbg_set_reseed_interval
extrn mbedtls_ctr_drbg_update
extrn mbedtls_ct_zeroize_if
extrn mbedtls_debug_print_buf
extrn mbedtls_debug_print_crt
extrn mbedtls_debug_print_msg
extrn mbedtls_debug_print_ret
extrn mbedtls_debug_set_threshold
extrn mbedtls_debug_snprintf
extrn mbedtls_ecc_group_from_psa
extrn mbedtls_ecc_group_to_psa
extrn mbedtls_ecdsa_can_do
extrn mbedtls_ecdsa_der_to_raw
extrn mbedtls_ecdsa_free
extrn mbedtls_ecdsa_from_keypair
extrn mbedtls_ecdsa_genkey
extrn mbedtls_ecdsa_init
extrn mbedtls_ecdsa_raw_to_der
extrn mbedtls_ecdsa_read_signature
extrn mbedtls_ecdsa_read_signature_restartable
extrn mbedtls_ecdsa_sign
extrn mbedtls_ecdsa_sign_det_ext
extrn mbedtls_ecdsa_sign_det_restartable
extrn mbedtls_ecdsa_sign_restartable
extrn mbedtls_ecdsa_verify
extrn mbedtls_ecdsa_verify_restartable
extrn mbedtls_ecdsa_write_signature
extrn mbedtls_ecdsa_write_signature_restartable
extrn mbedtls_ecjpake_check
extrn mbedtls_ecjpake_derive_secret
extrn mbedtls_ecjpake_free
extrn mbedtls_ecjpake_init
extrn mbedtls_ecjpake_read_round_one
extrn mbedtls_ecjpake_read_round_two
extrn mbedtls_ecjpake_set_point_format
extrn mbedtls_ecjpake_setup
extrn mbedtls_ecjpake_write_round_one
extrn mbedtls_ecjpake_write_round_two
extrn mbedtls_ecjpake_write_shared_key
extrn mbedtls_ecp_check_privkey
extrn mbedtls_ecp_check_pubkey
extrn mbedtls_ecp_check_pub_priv
extrn mbedtls_ecp_copy
extrn mbedtls_ecp_curve_info_from_grp_id
extrn mbedtls_ecp_curve_info_from_name
extrn mbedtls_ecp_curve_info_from_tls_id
extrn mbedtls_ecp_curve_list
extrn mbedtls_ecp_export
extrn mbedtls_ecp_gen_key
extrn mbedtls_ecp_gen_keypair
extrn mbedtls_ecp_gen_keypair_base
extrn mbedtls_ecp_gen_privkey
extrn mbedtls_ecp_get_type
extrn mbedtls_ecp_group_copy
extrn mbedtls_ecp_group_free
extrn mbedtls_ecp_group_init
extrn mbedtls_ecp_group_load
extrn mbedtls_ecp_grp_id_list
extrn mbedtls_ecp_is_zero
extrn mbedtls_ecp_keypair_calc_public
extrn mbedtls_ecp_keypair_free
extrn mbedtls_ecp_keypair_get_group_id
extrn mbedtls_ecp_keypair_init
extrn mbedtls_ecp_mul
extrn mbedtls_ecp_muladd
extrn mbedtls_ecp_muladd_restartable
extrn mbedtls_ecp_mul_restartable
extrn mbedtls_ecp_point_cmp
extrn mbedtls_ecp_point_free
extrn mbedtls_ecp_point_init
extrn mbedtls_ecp_point_read_binary
extrn mbedtls_ecp_point_read_string
extrn mbedtls_ecp_point_write_binary
extrn mbedtls_ecp_read_key
extrn mbedtls_ecp_set_public_key
extrn mbedtls_ecp_set_zero
extrn mbedtls_ecp_tls_read_group
extrn mbedtls_ecp_tls_read_group_id
extrn mbedtls_ecp_tls_read_point
extrn mbedtls_ecp_tls_write_group
extrn mbedtls_ecp_tls_write_point
extrn mbedtls_ecp_write_key_ext
extrn mbedtls_ecp_write_public_key
extrn mbedtls_gcm_auth_decrypt
extrn mbedtls_gcm_crypt_and_tag
extrn mbedtls_gcm_finish
extrn mbedtls_gcm_free
extrn mbedtls_gcm_init
extrn mbedtls_gcm_setkey
extrn mbedtls_gcm_starts
extrn mbedtls_gcm_update
extrn mbedtls_gcm_update_ad
extrn mbedtls_hmac_drbg_free
extrn mbedtls_hmac_drbg_init
extrn mbedtls_hmac_drbg_random
extrn mbedtls_hmac_drbg_random_with_add
extrn mbedtls_hmac_drbg_reseed
extrn mbedtls_hmac_drbg_seed
extrn mbedtls_hmac_drbg_seed_buf
extrn mbedtls_hmac_drbg_set_entropy_len
extrn mbedtls_hmac_drbg_set_prediction_resistance
extrn mbedtls_hmac_drbg_set_reseed_interval
extrn mbedtls_hmac_drbg_update
extrn mbedtls_init
extrn mbedtls_lmots_calculate_public_key_candidate
extrn mbedtls_lmots_export_public_key
extrn mbedtls_lmots_import_public_key
extrn mbedtls_lmots_public_free
extrn mbedtls_lmots_public_init
extrn mbedtls_lmots_verify
extrn mbedtls_lms_export_public_key
extrn mbedtls_lms_import_public_key
extrn mbedtls_lms_public_free
extrn mbedtls_lms_public_init
extrn mbedtls_lms_verify
extrn mbedtls_md
extrn mbedtls_md5
extrn mbedtls_md5_clone
extrn mbedtls_md5_finish
extrn mbedtls_md5_free
extrn mbedtls_md5_init
extrn mbedtls_md5_starts
extrn mbedtls_md5_update
extrn mbedtls_md_clone
extrn mbedtls_md_error_from_psa
extrn mbedtls_md_finish
extrn mbedtls_md_free
extrn mbedtls_md_get_name
extrn mbedtls_md_get_size
extrn mbedtls_md_get_type
extrn mbedtls_md_hmac
extrn mbedtls_md_hmac_finish
extrn mbedtls_md_hmac_reset
extrn mbedtls_md_hmac_setup
extrn mbedtls_md_hmac_starts
extrn mbedtls_md_hmac_update
extrn mbedtls_md_info_from_ctx
extrn mbedtls_md_info_from_string
extrn mbedtls_md_info_from_type
extrn mbedtls_md_init
extrn mbedtls_md_list
extrn mbedtls_md_setup
extrn mbedtls_md_starts
extrn mbedtls_md_update
extrn mbedtls_mpi_add_abs
extrn mbedtls_mpi_add_int
extrn mbedtls_mpi_add_mpi
extrn mbedtls_mpi_bitlen
extrn mbedtls_mpi_cmp_abs
extrn mbedtls_mpi_cmp_int
extrn mbedtls_mpi_cmp_mpi
extrn mbedtls_mpi_copy
extrn mbedtls_mpi_core_add
extrn mbedtls_mpi_core_add_if
extrn mbedtls_mpi_core_bigendian_to_host
extrn mbedtls_mpi_core_bitlen
extrn mbedtls_mpi_core_check_zero_ct
extrn mbedtls_mpi_core_clz
extrn mbedtls_mpi_core_cond_assign
extrn mbedtls_mpi_core_cond_swap
extrn mbedtls_mpi_core_exp_mod
extrn mbedtls_mpi_core_exp_mod_unsafe
extrn mbedtls_mpi_core_exp_mod_working_limbs
extrn mbedtls_mpi_core_fill_random
extrn mbedtls_mpi_core_from_mont_rep
extrn mbedtls_mpi_core_gcd_modinv_odd
extrn mbedtls_mpi_core_get_mont_r2_unsafe
extrn mbedtls_mpi_core_lt_ct
extrn mbedtls_mpi_core_mla
extrn mbedtls_mpi_core_montmul
extrn mbedtls_mpi_core_montmul_init
extrn mbedtls_mpi_core_mul
extrn mbedtls_mpi_core_random
extrn mbedtls_mpi_core_read_be
extrn mbedtls_mpi_core_read_le
extrn mbedtls_mpi_core_shift_l
extrn mbedtls_mpi_core_shift_r
extrn mbedtls_mpi_core_sub
extrn mbedtls_mpi_core_sub_int
extrn mbedtls_mpi_core_to_mont_rep
extrn mbedtls_mpi_core_uint_le_mpi
extrn mbedtls_mpi_core_write_be
extrn mbedtls_mpi_core_write_le
extrn mbedtls_mpi_div_int
extrn mbedtls_mpi_div_mpi
extrn mbedtls_mpi_exp_mod
extrn mbedtls_mpi_exp_mod_unsafe
extrn mbedtls_mpi_fill_random
extrn mbedtls_mpi_free
extrn mbedtls_mpi_gcd
extrn mbedtls_mpi_gcd_modinv_odd
extrn mbedtls_mpi_gen_prime
extrn mbedtls_mpi_get_bit
extrn mbedtls_mpi_grow
extrn mbedtls_mpi_init
extrn mbedtls_mpi_inv_mod
extrn mbedtls_mpi_inv_mod_even_in_range
extrn mbedtls_mpi_inv_mod_odd
extrn mbedtls_mpi_is_prime_ext
extrn mbedtls_mpi_lsb
extrn mbedtls_mpi_lset
extrn mbedtls_mpi_lt_mpi_ct
extrn mbedtls_mpi_mod_int
extrn mbedtls_mpi_mod_mpi
extrn mbedtls_mpi_mul_int
extrn mbedtls_mpi_mul_mpi
extrn mbedtls_mpi_random
extrn mbedtls_mpi_read_binary
extrn mbedtls_mpi_read_binary_le
extrn mbedtls_mpi_read_string
extrn mbedtls_mpi_safe_cond_assign
extrn mbedtls_mpi_safe_cond_swap
extrn mbedtls_mpi_set_bit
extrn mbedtls_mpi_shift_l
extrn mbedtls_mpi_shift_r
extrn mbedtls_mpi_shrink
extrn mbedtls_mpi_size
extrn mbedtls_mpi_sub_abs
extrn mbedtls_mpi_sub_int
extrn mbedtls_mpi_sub_mpi
extrn mbedtls_mpi_swap
extrn mbedtls_mpi_write_binary
extrn mbedtls_mpi_write_binary_le
extrn mbedtls_mpi_write_string
extrn mbedtls_mps_reader_commit
extrn mbedtls_mps_reader_feed
extrn mbedtls_mps_reader_free
extrn mbedtls_mps_reader_get
extrn mbedtls_mps_reader_init
extrn mbedtls_mps_reader_reclaim
extrn mbedtls_ms_time
extrn mbedtls_net_connect
extrn mbedtls_net_free
extrn mbedtls_net_init
extrn mbedtls_net_recv
extrn mbedtls_net_send
extrn mbedtls_nist_kw_unwrap
extrn mbedtls_nist_kw_wrap
extrn mbedtls_oid_from_numeric_string
extrn mbedtls_oid_get_cipher_alg
extrn mbedtls_oid_get_ec_grp
extrn mbedtls_oid_get_ec_grp_algid
extrn mbedtls_oid_get_md_hmac
extrn mbedtls_oid_get_numeric_string
extrn mbedtls_oid_get_oid_by_ec_grp
extrn mbedtls_oid_get_oid_by_ec_grp_algid
extrn mbedtls_oid_get_oid_by_md
extrn mbedtls_oid_get_oid_by_pk_alg
extrn mbedtls_oid_get_pk_alg
extrn mbedtls_pem_free
extrn mbedtls_pem_init
extrn mbedtls_pem_read_buffer
extrn mbedtls_pem_write_buffer
extrn mbedtls_pk_can_do
extrn mbedtls_pk_can_do_ext
extrn mbedtls_pk_can_do_psa
extrn mbedtls_pk_check_pair
extrn mbedtls_pk_copy_from_psa
extrn mbedtls_pk_copy_public_from_psa
extrn mbedtls_pkcs5_pbes2_ext
extrn mbedtls_pkcs5_pbkdf2_hmac_ext
extrn mbedtls_pk_ecc_set_group
extrn mbedtls_pk_ecc_set_key
extrn mbedtls_pk_ecc_set_pubkey
extrn mbedtls_pk_free
extrn mbedtls_pk_get_bitlen
extrn mbedtls_pk_get_key_type
extrn mbedtls_pk_get_psa_attributes
extrn mbedtls_pk_get_type
extrn mbedtls_pk_import_into_psa
extrn mbedtls_pk_info_from_type
extrn mbedtls_pk_init
extrn mbedtls_pk_parse_key
extrn mbedtls_pk_parse_public_key
extrn mbedtls_pk_parse_subpubkey
extrn mbedtls_pk_psa_rsa_sign_ext
extrn mbedtls_pk_rsa_set_key
extrn mbedtls_pk_rsa_set_pubkey
extrn mbedtls_pk_set_pubkey_from_prv
extrn mbedtls_pk_setup
extrn mbedtls_pk_sign
extrn mbedtls_pk_sign_ext
extrn mbedtls_pk_sign_restartable
extrn mbedtls_pk_verify
extrn mbedtls_pk_verify_ext
extrn mbedtls_pk_verify_restartable
extrn mbedtls_pk_wrap_psa
extrn mbedtls_pk_write_key_der
extrn mbedtls_pk_write_key_pem
extrn mbedtls_pk_write_pubkey
extrn mbedtls_pk_write_pubkey_der
extrn mbedtls_pk_write_pubkey_pem
extrn mbedtls_pk_write_pubkey_psa
extrn mbedtls_platform_gmtime_r
extrn mbedtls_platform_setup
extrn mbedtls_platform_teardown
extrn mbedtls_platform_zeroize
extrn mbedtls_poly1305_finish
extrn mbedtls_poly1305_free
extrn mbedtls_poly1305_init
extrn mbedtls_poly1305_mac
extrn mbedtls_poly1305_starts
extrn mbedtls_poly1305_update
extrn mbedtls_psa_aead_abort
extrn mbedtls_psa_aead_decrypt
extrn mbedtls_psa_aead_decrypt_setup
extrn mbedtls_psa_aead_encrypt
extrn mbedtls_psa_aead_encrypt_setup
extrn mbedtls_psa_aead_finish
extrn mbedtls_psa_aead_set_lengths
extrn mbedtls_psa_aead_set_nonce
extrn mbedtls_psa_aead_update
extrn mbedtls_psa_aead_update_ad
extrn mbedtls_psa_asymmetric_decrypt
extrn mbedtls_psa_asymmetric_encrypt
extrn mbedtls_psa_cipher_abort
extrn mbedtls_psa_cipher_decrypt
extrn mbedtls_psa_cipher_decrypt_setup
extrn mbedtls_psa_cipher_encrypt
extrn mbedtls_psa_cipher_encrypt_setup
extrn mbedtls_psa_cipher_finish
extrn mbedtls_psa_cipher_set_iv
extrn mbedtls_psa_cipher_update
extrn mbedtls_psa_crypto_free
extrn mbedtls_psa_ecdsa_sign_hash
extrn mbedtls_psa_ecdsa_verify_hash
extrn mbedtls_psa_ecp_export_key
extrn mbedtls_psa_ecp_export_public_key
extrn mbedtls_psa_ecp_generate_key
extrn mbedtls_psa_ecp_import_key
extrn mbedtls_psa_ecp_load_public_part
extrn mbedtls_psa_ecp_load_representation
extrn mbedtls_psa_ffdh_export_public_key
extrn mbedtls_psa_ffdh_generate_key
extrn mbedtls_psa_ffdh_import_key
extrn mbedtls_psa_ffdh_key_agreement
extrn mbedtls_psa_get_random
extrn mbedtls_psa_get_stats
extrn mbedtls_psa_hash_abort
extrn mbedtls_psa_hash_clone
extrn mbedtls_psa_hash_compute
extrn mbedtls_psa_hash_finish
extrn mbedtls_psa_hash_setup
extrn mbedtls_psa_hash_update
extrn mbedtls_psa_interruptible_set_max_ops
extrn mbedtls_psa_key_agreement_ecdh
extrn mbedtls_psa_mac_abort
extrn mbedtls_psa_mac_compute
extrn mbedtls_psa_mac_sign_finish
extrn mbedtls_psa_mac_sign_setup
extrn mbedtls_psa_mac_update
extrn mbedtls_psa_mac_verify_finish
extrn mbedtls_psa_mac_verify_setup
extrn mbedtls_psa_pake_abort
extrn mbedtls_psa_pake_get_implicit_key
extrn mbedtls_psa_pake_input
extrn mbedtls_psa_pake_output
extrn mbedtls_psa_pake_setup
extrn mbedtls_psa_rsa_export_key
extrn mbedtls_psa_rsa_export_public_key
extrn mbedtls_psa_rsa_generate_key
extrn mbedtls_psa_rsa_import_key
extrn mbedtls_psa_rsa_load_representation
extrn mbedtls_psa_rsa_sign_hash
extrn mbedtls_psa_rsa_verify_hash
extrn mbedtls_psa_sign_hash_abort
extrn mbedtls_psa_sign_hash_complete
extrn mbedtls_psa_sign_hash_get_num_ops
extrn mbedtls_psa_sign_hash_start
extrn mbedtls_psa_verify_hash_abort
extrn mbedtls_psa_verify_hash_complete
extrn mbedtls_psa_verify_hash_get_num_ops
extrn mbedtls_psa_verify_hash_start
extrn mbedtls_psa_xof_abort
extrn mbedtls_psa_xof_output
extrn mbedtls_psa_xof_set_context
extrn mbedtls_psa_xof_setup
extrn mbedtls_psa_xof_update
extrn mbedtls_ripemd160
extrn mbedtls_ripemd160_clone
extrn mbedtls_ripemd160_finish
extrn mbedtls_ripemd160_free
extrn mbedtls_ripemd160_init
extrn mbedtls_ripemd160_starts
extrn mbedtls_ripemd160_update
extrn mbedtls_rsa_check_privkey
extrn mbedtls_rsa_check_pubkey
extrn mbedtls_rsa_check_pub_priv
extrn mbedtls_rsa_copy
extrn mbedtls_rsa_deduce_crt
extrn mbedtls_rsa_deduce_private_exponent
extrn mbedtls_rsa_free
extrn mbedtls_rsa_gen_key
extrn mbedtls_rsa_get_bitlen
extrn mbedtls_rsa_get_len
extrn mbedtls_rsa_get_md_alg
extrn mbedtls_rsa_get_padding_mode
extrn mbedtls_rsa_init
extrn mbedtls_rsa_parse_key
extrn mbedtls_rsa_parse_pubkey
extrn mbedtls_rsa_pkcs1_decrypt
extrn mbedtls_rsa_pkcs1_encrypt
extrn mbedtls_rsa_pkcs1_sign
extrn mbedtls_rsa_pkcs1_verify
extrn mbedtls_rsa_private
extrn mbedtls_rsa_public
extrn mbedtls_rsa_rsaes_oaep_decrypt
extrn mbedtls_rsa_rsaes_oaep_encrypt
extrn mbedtls_rsa_rsaes_pkcs1_v15_decrypt
extrn mbedtls_rsa_rsaes_pkcs1_v15_encrypt
extrn mbedtls_rsa_rsassa_pkcs1_v15_sign
extrn mbedtls_rsa_rsassa_pkcs1_v15_verify
extrn mbedtls_rsa_rsassa_pss_sign_ext
extrn mbedtls_rsa_rsassa_pss_sign_no_mode_check
extrn mbedtls_rsa_rsassa_pss_verify_ext
extrn mbedtls_rsa_set_padding
extrn mbedtls_rsa_validate_crt
extrn mbedtls_rsa_validate_params
extrn mbedtls_rsa_write_key
extrn mbedtls_rsa_write_pubkey
extrn mbedtls_sha1
extrn mbedtls_sha1_clone
extrn mbedtls_sha1_finish
extrn mbedtls_sha1_free
extrn mbedtls_sha1_init
extrn mbedtls_sha1_starts
extrn mbedtls_sha1_update
extrn mbedtls_sha256
extrn mbedtls_sha256_clone
extrn mbedtls_sha256_finish
extrn mbedtls_sha256_free
extrn mbedtls_sha256_init
extrn mbedtls_sha256_starts
extrn mbedtls_sha256_update
extrn mbedtls_sha3
extrn mbedtls_sha3_clone
extrn mbedtls_sha3_finish
extrn mbedtls_sha3_free
extrn mbedtls_sha3_init
extrn mbedtls_sha3_starts
extrn mbedtls_sha3_update
extrn mbedtls_sha512
extrn mbedtls_sha512_clone
extrn mbedtls_sha512_finish
extrn mbedtls_sha512_free
extrn mbedtls_sha512_init
extrn mbedtls_sha512_starts
extrn mbedtls_sha512_update
extrn mbedtls_ssl_add_hs_hdr_to_checksum
extrn mbedtls_ssl_add_hs_msg_to_checksum
extrn mbedtls_ssl_buffering_free
extrn mbedtls_ssl_cache_free
extrn mbedtls_ssl_cache_get
extrn mbedtls_ssl_cache_init
extrn mbedtls_ssl_cache_remove
extrn mbedtls_ssl_cache_set
extrn mbedtls_ssl_cache_set_max_entries
extrn mbedtls_ssl_cache_set_timeout
extrn mbedtls_ssl_check_cert_usage
extrn mbedtls_ssl_check_curve
extrn mbedtls_ssl_check_curve_tls_id
extrn mbedtls_ssl_check_pending
extrn mbedtls_ssl_check_record
extrn mbedtls_ssl_check_timer
extrn mbedtls_ssl_ciphersuite_from_id
extrn mbedtls_ssl_ciphersuite_from_string
extrn mbedtls_ssl_ciphersuite_get_cipher_key_bitlen
extrn mbedtls_ssl_ciphersuite_uses_ec
extrn mbedtls_ssl_ciphersuite_uses_psk
extrn mbedtls_ssl_cipher_to_psa
extrn mbedtls_ssl_close_notify
extrn mbedtls_ssl_conf_alpn_protocols
extrn mbedtls_ssl_conf_authmode
extrn mbedtls_ssl_conf_ca_chain
extrn mbedtls_ssl_conf_cert_profile
extrn mbedtls_ssl_conf_cert_req_ca_list
extrn mbedtls_ssl_conf_cid
extrn mbedtls_ssl_conf_ciphersuites
extrn mbedtls_ssl_conf_dbg
extrn mbedtls_ssl_conf_dtls_anti_replay
extrn mbedtls_ssl_conf_dtls_badmac_limit
extrn mbedtls_ssl_conf_dtls_cookies
extrn mbedtls_ssl_conf_encrypt_then_mac
extrn mbedtls_ssl_conf_endpoint
extrn mbedtls_ssl_conf_extended_master_secret
extrn mbedtls_ssl_conf_groups
extrn mbedtls_ssl_conf_handshake_timeout
extrn mbedtls_ssl_conf_has_static_psk
extrn mbedtls_ssl_config_defaults
extrn mbedtls_ssl_config_free
extrn mbedtls_ssl_config_init
extrn mbedtls_ssl_conf_legacy_renegotiation
extrn mbedtls_ssl_conf_max_frag_len
extrn mbedtls_ssl_conf_new_session_tickets
extrn mbedtls_ssl_conf_own_cert
extrn mbedtls_ssl_conf_preference_order
extrn mbedtls_ssl_conf_psk
extrn mbedtls_ssl_conf_psk_cb
extrn mbedtls_ssl_conf_psk_opaque
extrn mbedtls_ssl_conf_read_timeout
extrn mbedtls_ssl_conf_renegotiation
extrn mbedtls_ssl_conf_renegotiation_enforced
extrn mbedtls_ssl_conf_renegotiation_period
extrn mbedtls_ssl_conf_session_cache
extrn mbedtls_ssl_conf_session_tickets
extrn mbedtls_ssl_conf_session_tickets_cb
extrn mbedtls_ssl_conf_sig_algs
extrn mbedtls_ssl_conf_sni
extrn mbedtls_ssl_conf_tls13_key_exchange_modes
extrn mbedtls_ssl_conf_transport
extrn mbedtls_ssl_conf_verify
extrn mbedtls_ssl_context_load
extrn mbedtls_ssl_context_save
extrn mbedtls_ssl_cookie_check
extrn mbedtls_ssl_cookie_free
extrn mbedtls_ssl_cookie_init
extrn mbedtls_ssl_cookie_set_timeout
extrn mbedtls_ssl_cookie_setup
extrn mbedtls_ssl_cookie_write
extrn mbedtls_ssl_decrypt_buf
extrn mbedtls_ssl_derive_keys
extrn mbedtls_ssl_dtls_replay_check
extrn mbedtls_ssl_dtls_replay_reset
extrn mbedtls_ssl_dtls_replay_update
extrn mbedtls_ssl_encrypt_buf
extrn mbedtls_ssl_export_keying_material
extrn mbedtls_ssl_fetch_input
extrn mbedtls_ssl_finish_handshake_msg
extrn mbedtls_ssl_flight_free
extrn mbedtls_ssl_flight_transmit
extrn mbedtls_ssl_flush_output
extrn mbedtls_ssl_free
extrn mbedtls_ssl_get_alpn_protocol
extrn mbedtls_ssl_get_bytes_avail
extrn mbedtls_ssl_get_ciphersuite
extrn mbedtls_ssl_get_ciphersuite_id
extrn mbedtls_ssl_get_ciphersuite_id_from_ssl
extrn mbedtls_ssl_get_ciphersuite_name
extrn mbedtls_ssl_get_ciphersuite_sig_alg
extrn mbedtls_ssl_get_ciphersuite_sig_pk_alg
extrn mbedtls_ssl_get_ciphersuite_sig_pk_psa_alg
extrn mbedtls_ssl_get_ciphersuite_sig_pk_psa_usage
extrn mbedtls_ssl_get_current_mtu
extrn mbedtls_ssl_get_curve_name_from_tls_id
extrn mbedtls_ssl_get_ecp_group_id_from_tls_id
extrn mbedtls_ssl_get_extension_id
extrn mbedtls_ssl_get_extension_mask
extrn mbedtls_ssl_get_extension_name
extrn mbedtls_ssl_get_fatal_alert
extrn mbedtls_ssl_get_handshake_transcript
extrn mbedtls_ssl_get_hs_msg_name
extrn mbedtls_ssl_get_hs_sni
extrn mbedtls_ssl_get_input_max_frag_len
extrn mbedtls_ssl_get_key_exchange_md_tls1_2
extrn mbedtls_ssl_get_max_in_record_payload
extrn mbedtls_ssl_get_max_out_record_payload
extrn mbedtls_ssl_get_mode_from_ciphersuite
extrn mbedtls_ssl_get_mode_from_transform
extrn mbedtls_ssl_get_output_max_frag_len
extrn mbedtls_ssl_get_own_cid
extrn mbedtls_ssl_get_peer_cert
extrn mbedtls_ssl_get_peer_cid
extrn mbedtls_ssl_get_psa_curve_info_from_tls_id
extrn mbedtls_ssl_get_record_expansion
extrn mbedtls_ssl_get_session
extrn mbedtls_ssl_get_supported_group_list
extrn mbedtls_ssl_get_tls_id_from_ecp_group_id
extrn mbedtls_ssl_get_verify_result
extrn mbedtls_ssl_get_version
extrn mbedtls_ssl_handle_message_type
extrn mbedtls_ssl_handle_pending_alert
extrn mbedtls_ssl_handshake
extrn mbedtls_ssl_handshake_client_step
extrn mbedtls_ssl_handshake_free
extrn mbedtls_ssl_handshake_server_step
extrn mbedtls_ssl_handshake_step
extrn mbedtls_ssl_handshake_wrapup
extrn mbedtls_ssl_handshake_wrapup_free_hs_transform
extrn mbedtls_ssl_hash_from_md_alg
extrn mbedtls_ssl_init
extrn mbedtls_ssl_key_export_type_str
extrn mbedtls_ssl_list_ciphersuites
extrn mbedtls_ssl_md_alg_from_hash
extrn mbedtls_ssl_named_group_to_str
extrn mbedtls_ssl_optimize_checksum
extrn mbedtls_ssl_parse_alpn_ext
extrn mbedtls_ssl_parse_certificate
extrn mbedtls_ssl_parse_change_cipher_spec
extrn mbedtls_ssl_parse_finished
extrn mbedtls_ssl_parse_server_name_ext
extrn mbedtls_ssl_parse_sig_alg_ext
extrn mbedtls_ssl_pend_fatal_alert
extrn mbedtls_ssl_pk_sig_alg_from_sig
extrn mbedtls_ssl_prepare_handshake_record
extrn mbedtls_ssl_print_extension
extrn mbedtls_ssl_print_extensions
extrn mbedtls_ssl_print_ticket_flags
extrn mbedtls_ssl_protocol_version_str
extrn mbedtls_ssl_read
extrn mbedtls_ssl_read_record
extrn mbedtls_ssl_read_version
extrn mbedtls_ssl_recv_flight_completed
extrn mbedtls_ssl_renegotiate
extrn mbedtls_ssl_resend
extrn mbedtls_ssl_resend_hello_request
extrn mbedtls_ssl_reset_checksum
extrn mbedtls_ssl_reset_in_pointers
extrn mbedtls_ssl_reset_out_pointers
extrn mbedtls_ssl_reset_transcript_for_hrr
extrn mbedtls_ssl_send_alert_message
extrn mbedtls_ssl_send_fatal_handshake_failure
extrn mbedtls_ssl_send_flight_completed
extrn mbedtls_ssl_session_copy
extrn mbedtls_ssl_session_free
extrn mbedtls_ssl_session_init
extrn mbedtls_ssl_session_load
extrn mbedtls_ssl_session_reset
extrn mbedtls_ssl_session_reset_int
extrn mbedtls_ssl_session_reset_msg_layer
extrn mbedtls_ssl_session_save
extrn mbedtls_ssl_session_set_hostname
extrn mbedtls_ssl_set_bio
extrn mbedtls_ssl_set_calc_verify_md
extrn mbedtls_ssl_set_cid
extrn mbedtls_ssl_set_client_transport_id
extrn mbedtls_ssl_set_datagram_packing
extrn mbedtls_ssl_set_export_keys_cb
extrn mbedtls_ssl_set_hostname
extrn mbedtls_ssl_set_hs_authmode
extrn mbedtls_ssl_set_hs_ca_chain
extrn mbedtls_ssl_set_hs_dn_hints
extrn mbedtls_ssl_set_hs_own_cert
extrn mbedtls_ssl_set_hs_psk
extrn mbedtls_ssl_set_hs_psk_opaque
extrn mbedtls_ssl_set_inbound_transform
extrn mbedtls_ssl_set_mtu
extrn mbedtls_ssl_set_outbound_transform
extrn mbedtls_ssl_set_session
extrn mbedtls_ssl_set_timer
extrn mbedtls_ssl_set_timer_cb
extrn mbedtls_ssl_setup
extrn mbedtls_ssl_set_verify
extrn mbedtls_ssl_sig_alg_to_str
extrn mbedtls_ssl_sig_from_pk
extrn mbedtls_ssl_sig_from_pk_alg
extrn mbedtls_ssl_start_handshake_msg
extrn mbedtls_ssl_start_renegotiation
extrn mbedtls_ssl_states_str
extrn mbedtls_ssl_ticket_free
extrn mbedtls_ssl_ticket_init
extrn mbedtls_ssl_ticket_parse
extrn mbedtls_ssl_ticket_rotate
extrn mbedtls_ssl_ticket_setup
extrn mbedtls_ssl_ticket_write
extrn mbedtls_ssl_tls12_get_preferred_hash_for_sig_alg
extrn mbedtls_ssl_tls12_write_client_hello_exts
extrn mbedtls_ssl_tls13_calculate_verify_data
extrn mbedtls_ssl_tls13_check_received_extension
extrn mbedtls_ssl_tls13_check_sig_alg_cert_key_match
extrn mbedtls_ssl_tls13_compute_application_transform
extrn mbedtls_ssl_tls13_compute_handshake_transform
extrn mbedtls_ssl_tls13_compute_resumption_master_secret
extrn mbedtls_ssl_tls13_create_psk_binder
extrn mbedtls_ssl_tls13_derive_application_secrets
extrn mbedtls_ssl_tls13_derive_early_secrets
extrn mbedtls_ssl_tls13_derive_handshake_secrets
extrn mbedtls_ssl_tls13_derive_resumption_master_secret
extrn mbedtls_ssl_tls13_derive_secret
extrn mbedtls_ssl_tls13_evolve_secret
extrn mbedtls_ssl_tls13_exporter
extrn mbedtls_ssl_tls13_export_handshake_psk
extrn mbedtls_ssl_tls13_fetch_handshake_msg
extrn mbedtls_ssl_tls13_finalize_client_hello
extrn mbedtls_ssl_tls13_generate_and_write_xxdh_key_exchange
extrn mbedtls_ssl_tls13_handshake_client_step
extrn mbedtls_ssl_tls13_handshake_server_step
extrn mbedtls_ssl_tls13_handshake_wrapup
extrn mbedtls_ssl_tls13_hkdf_expand_label
extrn mbedtls_ssl_tls13_is_supported_versions_ext_present_in_exts
extrn mbedtls_ssl_tls13_key_schedule_stage_early
extrn mbedtls_ssl_tls13_make_traffic_keys
extrn mbedtls_ssl_tls13_populate_transform
extrn mbedtls_ssl_tls13_process_certificate
extrn mbedtls_ssl_tls13_process_certificate_verify
extrn mbedtls_ssl_tls13_process_finished_message
extrn mbedtls_ssl_tls13_read_public_xxdhe_share
extrn mbedtls_ssl_tls13_write_binders_of_pre_shared_key_ext
extrn mbedtls_ssl_tls13_write_certificate
extrn mbedtls_ssl_tls13_write_certificate_verify
extrn mbedtls_ssl_tls13_write_change_cipher_spec
extrn mbedtls_ssl_tls13_write_client_hello_exts
extrn mbedtls_ssl_tls13_write_finished_message
extrn mbedtls_ssl_tls13_write_identities_of_pre_shared_key_ext
extrn mbedtls_ssl_tls_prf
extrn mbedtls_ssl_transform_free
extrn mbedtls_ssl_transform_init
extrn mbedtls_ssl_update_handshake_status
extrn mbedtls_ssl_update_in_pointers
extrn mbedtls_ssl_update_out_pointers
extrn mbedtls_ssl_validate_ciphersuite
extrn mbedtls_ssl_verify_certificate
extrn mbedtls_ssl_write
extrn mbedtls_ssl_write_alpn_ext
extrn mbedtls_ssl_write_certificate
extrn mbedtls_ssl_write_change_cipher_spec
extrn mbedtls_ssl_write_client_hello
extrn mbedtls_ssl_write_finished
extrn mbedtls_ssl_write_handshake_msg_ext
extrn mbedtls_ssl_write_record
extrn mbedtls_ssl_write_sig_alg_ext
extrn mbedtls_ssl_write_version
extrn mbedtls_strerror
extrn mbedtls_tls_prf_types_str
extrn mbedtls_to_psa_error
extrn mbedtls_version_check_feature
extrn mbedtls_version_get_number
extrn mbedtls_version_get_string
extrn mbedtls_version_get_string_full
extrn mbedtls_x509_crl_free
extrn mbedtls_x509_crl_info
extrn mbedtls_x509_crl_init
extrn mbedtls_x509_crl_parse
extrn mbedtls_x509_crl_parse_der
extrn mbedtls_x509_crt_check_extended_key_usage
extrn mbedtls_x509_crt_check_key_usage
extrn mbedtls_x509_crt_free
extrn mbedtls_x509_crt_get_ca_istrue
extrn mbedtls_x509_crt_info
extrn mbedtls_x509_crt_init
extrn mbedtls_x509_crt_is_revoked
extrn mbedtls_x509_crt_parse
extrn mbedtls_x509_crt_parse_cn_inet_pton
extrn mbedtls_x509_crt_parse_der
extrn mbedtls_x509_crt_parse_der_nocopy
extrn mbedtls_x509_crt_parse_der_with_ext_cb
extrn mbedtls_x509_crt_verify
extrn mbedtls_x509_crt_verify_info
extrn mbedtls_x509_crt_verify_restartable
extrn mbedtls_x509_crt_verify_with_profile
extrn mbedtls_x509_csr_free
extrn mbedtls_x509_csr_info
extrn mbedtls_x509_csr_init
extrn mbedtls_x509_csr_parse
extrn mbedtls_x509_csr_parse_der
extrn mbedtls_x509_csr_parse_der_with_ext_cb
extrn mbedtls_x509_dn_gets
extrn mbedtls_x509_free_subject_alt_name
extrn mbedtls_x509_get_alg
extrn mbedtls_x509_get_alg_null
extrn mbedtls_x509_get_ext
extrn mbedtls_x509_get_key_usage
extrn mbedtls_x509_get_name
extrn mbedtls_x509_get_ns_cert_type
extrn mbedtls_x509_get_rsassa_pss_params
extrn mbedtls_x509_get_serial
extrn mbedtls_x509_get_sig
extrn mbedtls_x509_get_sig_alg
extrn mbedtls_x509_get_subject_alt_name
extrn mbedtls_x509_get_subject_alt_name_ext
extrn mbedtls_x509_get_time
extrn mbedtls_x509_info_cert_type
extrn mbedtls_x509_info_key_usage
extrn mbedtls_x509_info_subject_alt_name
extrn mbedtls_x509_key_size_helper
extrn mbedtls_x509_oid_get_attr_short_name
extrn mbedtls_x509_oid_get_certificate_policies
extrn mbedtls_x509_oid_get_extended_key_usage
extrn mbedtls_x509_oid_get_md_alg
extrn mbedtls_x509_oid_get_oid_by_sig_alg
extrn mbedtls_x509_oid_get_sig_alg
extrn mbedtls_x509_oid_get_sig_alg_desc
extrn mbedtls_x509_oid_get_x509_ext_type
extrn mbedtls_x509_parse_subject_alt_name
extrn mbedtls_x509_pk_type_as_string
extrn mbedtls_x509_serial_gets
extrn mbedtls_x509_set_extension
extrn mbedtls_x509_sig_alg_gets
extrn mbedtls_x509_string_to_names
extrn mbedtls_x509_time_cmp
extrn mbedtls_x509_time_gmtime
extrn mbedtls_x509_time_is_future
extrn mbedtls_x509_time_is_past
extrn mbedtls_x509write_crt_der
extrn mbedtls_x509write_crt_free
extrn mbedtls_x509write_crt_init
extrn mbedtls_x509write_crt_pem
extrn mbedtls_x509write_crt_set_authority_key_identifier
extrn mbedtls_x509write_crt_set_basic_constraints
extrn mbedtls_x509write_crt_set_extension
extrn mbedtls_x509write_crt_set_ext_key_usage
extrn mbedtls_x509write_crt_set_issuer_key
extrn mbedtls_x509write_crt_set_issuer_name
extrn mbedtls_x509write_crt_set_key_usage
extrn mbedtls_x509write_crt_set_md_alg
extrn mbedtls_x509write_crt_set_ns_cert_type
extrn mbedtls_x509write_crt_set_serial_raw
extrn mbedtls_x509write_crt_set_subject_alternative_name
extrn mbedtls_x509write_crt_set_subject_key
extrn mbedtls_x509write_crt_set_subject_key_identifier
extrn mbedtls_x509write_crt_set_subject_name
extrn mbedtls_x509write_crt_set_validity
extrn mbedtls_x509write_crt_set_version
extrn mbedtls_x509write_csr_der
extrn mbedtls_x509write_csr_free
extrn mbedtls_x509write_csr_init
extrn mbedtls_x509write_csr_pem
extrn mbedtls_x509write_csr_set_extension
extrn mbedtls_x509write_csr_set_key
extrn mbedtls_x509write_csr_set_key_usage
extrn mbedtls_x509write_csr_set_md_alg
extrn mbedtls_x509write_csr_set_ns_cert_type
extrn mbedtls_x509write_csr_set_subject_alternative_name
extrn mbedtls_x509write_csr_set_subject_name
extrn mbedtls_x509_write_extensions
extrn mbedtls_x509_write_names
extrn mbedtls_x509_write_set_san_common
extrn mbedtls_x509_write_sig
extrn mbedtls_zeroize_and_free
extrn psa_aead_abort
extrn psa_aead_decrypt
extrn psa_aead_decrypt_setup
extrn psa_aead_encrypt
extrn psa_aead_encrypt_setup
extrn psa_aead_finish
extrn psa_aead_generate_nonce
extrn psa_aead_set_lengths
extrn psa_aead_set_nonce
extrn psa_aead_update
extrn psa_aead_update_ad
extrn psa_aead_verify
extrn psa_allocate_buffer_to_slot
extrn psa_asymmetric_decrypt
extrn psa_asymmetric_encrypt
extrn psa_can_do_hash
extrn psa_cipher_abort
extrn psa_cipher_decrypt
extrn psa_cipher_decrypt_setup
extrn psa_cipher_encrypt
extrn psa_cipher_encrypt_setup
extrn psa_cipher_finish
extrn psa_cipher_generate_iv
extrn psa_cipher_set_iv
extrn psa_cipher_update
extrn psa_copy_key
extrn psa_copy_key_material_into_slot
extrn psa_crypto_driver_pake_get_cipher_suite
extrn psa_crypto_driver_pake_get_password
extrn psa_crypto_driver_pake_get_password_len
extrn psa_crypto_driver_pake_get_peer
extrn psa_crypto_driver_pake_get_peer_len
extrn psa_crypto_driver_pake_get_user
extrn psa_crypto_driver_pake_get_user_len
extrn psa_crypto_init
extrn psa_crypto_local_input_alloc
extrn psa_crypto_local_input_free
extrn psa_crypto_local_output_alloc
extrn psa_crypto_local_output_free
extrn psa_custom_key_parameters_are_default
extrn psa_destroy_key
extrn psa_driver_wrapper_export_public_key
extrn psa_driver_wrapper_get_builtin_key
extrn psa_driver_wrapper_get_key_buffer_size
extrn psa_export_key
extrn psa_export_key_internal
extrn psa_export_public_key
extrn psa_export_public_key_internal
extrn psa_export_public_key_iop_abort
extrn psa_export_public_key_iop_complete
extrn psa_export_public_key_iop_get_num_ops
extrn psa_export_public_key_iop_setup
extrn psa_free_key_slot
extrn psa_generate_key
extrn psa_generate_key_custom
extrn psa_generate_key_internal
extrn psa_generate_key_iop_abort
extrn psa_generate_key_iop_complete
extrn psa_generate_key_iop_get_num_ops
extrn psa_generate_key_iop_setup
extrn psa_generate_random
extrn psa_generic_status_to_mbedtls
extrn psa_get_and_lock_key_slot
extrn psa_get_key_attributes
extrn psa_hash_abort
extrn psa_hash_clone
extrn psa_hash_compare
extrn psa_hash_compute
extrn psa_hash_finish
extrn psa_hash_setup
extrn psa_hash_update
extrn psa_hash_verify
extrn psa_import_key
extrn psa_import_key_into_slot
extrn psa_initialize_key_slots
extrn psa_interruptible_get_max_ops
extrn psa_interruptible_set_max_ops
extrn psa_is_ready_for_cipher
extrn psa_key_agreement
extrn psa_key_agreement_iop_abort
extrn psa_key_agreement_iop_complete
extrn psa_key_agreement_iop_get_num_ops
extrn psa_key_agreement_iop_setup
extrn psa_key_agreement_raw_builtin
extrn psa_key_derivation_abort
extrn psa_key_derivation_get_capacity
extrn psa_key_derivation_input_bytes
extrn psa_key_derivation_input_integer
extrn psa_key_derivation_input_key
extrn psa_key_derivation_key_agreement
extrn psa_key_derivation_output_bytes
extrn psa_key_derivation_output_key
extrn psa_key_derivation_output_key_custom
extrn psa_key_derivation_set_capacity
extrn psa_key_derivation_setup
extrn psa_key_derivation_verify_bytes
extrn psa_key_derivation_verify_key
extrn psa_mac_abort
extrn psa_mac_compute
extrn psa_mac_sign_finish
extrn psa_mac_sign_setup
extrn psa_mac_update
extrn psa_mac_verify
extrn psa_mac_verify_finish
extrn psa_mac_verify_setup
extrn psa_pake_abort
extrn psa_pake_get_shared_key
extrn psa_pake_input
extrn psa_pake_output
extrn psa_pake_set_context
extrn psa_pake_set_peer
extrn psa_pake_set_role
extrn psa_pake_setup
extrn psa_pake_set_user
extrn psa_pk_status_to_mbedtls
extrn psa_purge_key
extrn psa_random_deplete
extrn psa_random_reseed
extrn psa_random_set_prediction_resistance
extrn psa_raw_key_agreement
extrn psa_remove_key_data_from_memory
extrn psa_reserve_free_key_slot
extrn psa_reset_key_attributes
extrn psa_sign_hash
extrn psa_sign_hash_abort
extrn psa_sign_hash_builtin
extrn psa_sign_hash_complete
extrn psa_sign_hash_get_num_ops
extrn psa_sign_hash_start
extrn psa_sign_message
extrn psa_sign_message_builtin
extrn psa_status_to_mbedtls
extrn psa_unregister_read
extrn psa_unregister_read_under_mutex
extrn psa_validate_key_persistence
extrn psa_validate_unstructured_key_bit_size
extrn psa_verify_hash
extrn psa_verify_hash_abort
extrn psa_verify_hash_builtin
extrn psa_verify_hash_complete
extrn psa_verify_hash_get_num_ops
extrn psa_verify_hash_start
extrn psa_verify_message
extrn psa_verify_message_builtin
extrn psa_wipe_all_key_slots
extrn psa_wipe_key_slot
extrn psa_xof_abort
extrn psa_xof_output
extrn psa_xof_set_context
extrn psa_xof_setup
extrn psa_xof_update
extrn tf_psa_crypto_version_get_number
extrn tf_psa_crypto_version_get_string
extrn tf_psa_crypto_version_get_string_full

section '.data'

align 4
@EXPORT:
export \
    mbedtls_aes_cmac_prf_128,                                      'mbedtls_aes_cmac_prf_128',                                      \
    mbedtls_aes_crypt_cbc,                                         'mbedtls_aes_crypt_cbc',                                         \
    mbedtls_aes_crypt_cfb128,                                      'mbedtls_aes_crypt_cfb128',                                      \
    mbedtls_aes_crypt_cfb8,                                        'mbedtls_aes_crypt_cfb8',                                        \
    mbedtls_aes_crypt_ctr,                                         'mbedtls_aes_crypt_ctr',                                         \
    mbedtls_aes_crypt_ecb,                                         'mbedtls_aes_crypt_ecb',                                         \
    mbedtls_aes_crypt_ofb,                                         'mbedtls_aes_crypt_ofb',                                         \
    mbedtls_aes_free,                                              'mbedtls_aes_free',                                              \
    mbedtls_aes_get_implementation,                                'mbedtls_aes_get_implementation',                                \
    mbedtls_aes_init,                                              'mbedtls_aes_init',                                              \
    mbedtls_aes_setkey_dec,                                        'mbedtls_aes_setkey_dec',                                        \
    mbedtls_aes_setkey_enc,                                        'mbedtls_aes_setkey_enc',                                        \
    mbedtls_aria_crypt_cbc,                                        'mbedtls_aria_crypt_cbc',                                        \
    mbedtls_aria_crypt_cfb128,                                     'mbedtls_aria_crypt_cfb128',                                     \
    mbedtls_aria_crypt_ctr,                                        'mbedtls_aria_crypt_ctr',                                        \
    mbedtls_aria_crypt_ecb,                                        'mbedtls_aria_crypt_ecb',                                        \
    mbedtls_aria_free,                                             'mbedtls_aria_free',                                             \
    mbedtls_aria_init,                                             'mbedtls_aria_init',                                             \
    mbedtls_aria_setkey_dec,                                       'mbedtls_aria_setkey_dec',                                       \
    mbedtls_aria_setkey_enc,                                       'mbedtls_aria_setkey_enc',                                       \
    mbedtls_asn1_find_named_data,                                  'mbedtls_asn1_find_named_data',                                  \
    mbedtls_asn1_free_named_data_list,                             'mbedtls_asn1_free_named_data_list',                             \
    mbedtls_asn1_free_named_data_list_shallow,                     'mbedtls_asn1_free_named_data_list_shallow',                     \
    mbedtls_asn1_get_alg,                                          'mbedtls_asn1_get_alg',                                          \
    mbedtls_asn1_get_alg_null,                                     'mbedtls_asn1_get_alg_null',                                     \
    mbedtls_asn1_get_bitstring,                                    'mbedtls_asn1_get_bitstring',                                    \
    mbedtls_asn1_get_bitstring_null,                               'mbedtls_asn1_get_bitstring_null',                               \
    mbedtls_asn1_get_bool,                                         'mbedtls_asn1_get_bool',                                         \
    mbedtls_asn1_get_enum,                                         'mbedtls_asn1_get_enum',                                         \
    mbedtls_asn1_get_int,                                          'mbedtls_asn1_get_int',                                          \
    mbedtls_asn1_get_integer,                                      'mbedtls_asn1_get_integer',                                      \
    mbedtls_asn1_get_len,                                          'mbedtls_asn1_get_len',                                          \
    mbedtls_asn1_get_mpi,                                          'mbedtls_asn1_get_mpi',                                          \
    mbedtls_asn1_get_sequence_of,                                  'mbedtls_asn1_get_sequence_of',                                  \
    mbedtls_asn1_get_tag,                                          'mbedtls_asn1_get_tag',                                          \
    mbedtls_asn1_sequence_free,                                    'mbedtls_asn1_sequence_free',                                    \
    mbedtls_asn1_store_named_data,                                 'mbedtls_asn1_store_named_data',                                 \
    mbedtls_asn1_traverse_sequence_of,                             'mbedtls_asn1_traverse_sequence_of',                             \
    mbedtls_asn1_write_algorithm_identifier,                       'mbedtls_asn1_write_algorithm_identifier',                       \
    mbedtls_asn1_write_algorithm_identifier_ext,                   'mbedtls_asn1_write_algorithm_identifier_ext',                   \
    mbedtls_asn1_write_bitstring,                                  'mbedtls_asn1_write_bitstring',                                  \
    mbedtls_asn1_write_bool,                                       'mbedtls_asn1_write_bool',                                       \
    mbedtls_asn1_write_enum,                                       'mbedtls_asn1_write_enum',                                       \
    mbedtls_asn1_write_ia5_string,                                 'mbedtls_asn1_write_ia5_string',                                 \
    mbedtls_asn1_write_int,                                        'mbedtls_asn1_write_int',                                        \
    mbedtls_asn1_write_integer,                                    'mbedtls_asn1_write_integer',                                    \
    mbedtls_asn1_write_len,                                        'mbedtls_asn1_write_len',                                        \
    mbedtls_asn1_write_mpi,                                        'mbedtls_asn1_write_mpi',                                        \
    mbedtls_asn1_write_named_bitstring,                            'mbedtls_asn1_write_named_bitstring',                            \
    mbedtls_asn1_write_null,                                       'mbedtls_asn1_write_null',                                       \
    mbedtls_asn1_write_octet_string,                               'mbedtls_asn1_write_octet_string',                               \
    mbedtls_asn1_write_oid,                                        'mbedtls_asn1_write_oid',                                        \
    mbedtls_asn1_write_printable_string,                           'mbedtls_asn1_write_printable_string',                           \
    mbedtls_asn1_write_raw_buffer,                                 'mbedtls_asn1_write_raw_buffer',                                 \
    mbedtls_asn1_write_tag,                                        'mbedtls_asn1_write_tag',                                        \
    mbedtls_asn1_write_tagged_string,                              'mbedtls_asn1_write_tagged_string',                              \
    mbedtls_asn1_write_utf8_string,                                'mbedtls_asn1_write_utf8_string',                                \
    mbedtls_base64_decode,                                         'mbedtls_base64_decode',                                         \
    mbedtls_base64_encode,                                         'mbedtls_base64_encode',                                         \
    mbedtls_camellia_crypt_cbc,                                    'mbedtls_camellia_crypt_cbc',                                    \
    mbedtls_camellia_crypt_cfb128,                                 'mbedtls_camellia_crypt_cfb128',                                 \
    mbedtls_camellia_crypt_ctr,                                    'mbedtls_camellia_crypt_ctr',                                    \
    mbedtls_camellia_crypt_ecb,                                    'mbedtls_camellia_crypt_ecb',                                    \
    mbedtls_camellia_free,                                         'mbedtls_camellia_free',                                         \
    mbedtls_camellia_init,                                         'mbedtls_camellia_init',                                         \
    mbedtls_camellia_setkey_dec,                                   'mbedtls_camellia_setkey_dec',                                   \
    mbedtls_camellia_setkey_enc,                                   'mbedtls_camellia_setkey_enc',                                   \
    mbedtls_ccm_auth_decrypt,                                      'mbedtls_ccm_auth_decrypt',                                      \
    mbedtls_ccm_encrypt_and_tag,                                   'mbedtls_ccm_encrypt_and_tag',                                   \
    mbedtls_ccm_finish,                                            'mbedtls_ccm_finish',                                            \
    mbedtls_ccm_free,                                              'mbedtls_ccm_free',                                              \
    mbedtls_ccm_init,                                              'mbedtls_ccm_init',                                              \
    mbedtls_ccm_setkey,                                            'mbedtls_ccm_setkey',                                            \
    mbedtls_ccm_set_lengths,                                       'mbedtls_ccm_set_lengths',                                       \
    mbedtls_ccm_star_auth_decrypt,                                 'mbedtls_ccm_star_auth_decrypt',                                 \
    mbedtls_ccm_star_encrypt_and_tag,                              'mbedtls_ccm_star_encrypt_and_tag',                              \
    mbedtls_ccm_starts,                                            'mbedtls_ccm_starts',                                            \
    mbedtls_ccm_update,                                            'mbedtls_ccm_update',                                            \
    mbedtls_ccm_update_ad,                                         'mbedtls_ccm_update_ad',                                         \
    mbedtls_chacha20_crypt,                                        'mbedtls_chacha20_crypt',                                        \
    mbedtls_chacha20_free,                                         'mbedtls_chacha20_free',                                         \
    mbedtls_chacha20_init,                                         'mbedtls_chacha20_init',                                         \
    mbedtls_chacha20_setkey,                                       'mbedtls_chacha20_setkey',                                       \
    mbedtls_chacha20_starts,                                       'mbedtls_chacha20_starts',                                       \
    mbedtls_chacha20_update,                                       'mbedtls_chacha20_update',                                       \
    mbedtls_chachapoly_auth_decrypt,                               'mbedtls_chachapoly_auth_decrypt',                               \
    mbedtls_chachapoly_encrypt_and_tag,                            'mbedtls_chachapoly_encrypt_and_tag',                            \
    mbedtls_chachapoly_finish,                                     'mbedtls_chachapoly_finish',                                     \
    mbedtls_chachapoly_free,                                       'mbedtls_chachapoly_free',                                       \
    mbedtls_chachapoly_init,                                       'mbedtls_chachapoly_init',                                       \
    mbedtls_chachapoly_setkey,                                     'mbedtls_chachapoly_setkey',                                     \
    mbedtls_chachapoly_starts,                                     'mbedtls_chachapoly_starts',                                     \
    mbedtls_chachapoly_update,                                     'mbedtls_chachapoly_update',                                     \
    mbedtls_chachapoly_update_aad,                                 'mbedtls_chachapoly_update_aad',                                 \
    mbedtls_cipher_auth_decrypt_ext,                               'mbedtls_cipher_auth_decrypt_ext',                               \
    mbedtls_cipher_auth_encrypt_ext,                               'mbedtls_cipher_auth_encrypt_ext',                               \
    mbedtls_cipher_check_tag,                                      'mbedtls_cipher_check_tag',                                      \
    mbedtls_cipher_cmac,                                           'mbedtls_cipher_cmac',                                           \
    mbedtls_cipher_cmac_finish,                                    'mbedtls_cipher_cmac_finish',                                    \
    mbedtls_cipher_cmac_reset,                                     'mbedtls_cipher_cmac_reset',                                     \
    mbedtls_cipher_cmac_starts,                                    'mbedtls_cipher_cmac_starts',                                    \
    mbedtls_cipher_cmac_update,                                    'mbedtls_cipher_cmac_update',                                    \
    mbedtls_cipher_crypt,                                          'mbedtls_cipher_crypt',                                          \
    mbedtls_cipher_finish,                                         'mbedtls_cipher_finish',                                         \
    mbedtls_cipher_finish_padded,                                  'mbedtls_cipher_finish_padded',                                  \
    mbedtls_cipher_free,                                           'mbedtls_cipher_free',                                           \
    mbedtls_cipher_info_from_psa,                                  'mbedtls_cipher_info_from_psa',                                  \
    mbedtls_cipher_info_from_string,                               'mbedtls_cipher_info_from_string',                               \
    mbedtls_cipher_info_from_type,                                 'mbedtls_cipher_info_from_type',                                 \
    mbedtls_cipher_info_from_values,                               'mbedtls_cipher_info_from_values',                               \
    mbedtls_cipher_init,                                           'mbedtls_cipher_init',                                           \
    mbedtls_cipher_list,                                           'mbedtls_cipher_list',                                           \
    mbedtls_cipher_reset,                                          'mbedtls_cipher_reset',                                          \
    mbedtls_cipher_set_iv,                                         'mbedtls_cipher_set_iv',                                         \
    mbedtls_cipher_setkey,                                         'mbedtls_cipher_setkey',                                         \
    mbedtls_cipher_set_padding_mode,                               'mbedtls_cipher_set_padding_mode',                               \
    mbedtls_cipher_setup,                                          'mbedtls_cipher_setup',                                          \
    mbedtls_cipher_update,                                         'mbedtls_cipher_update',                                         \
    mbedtls_cipher_update_ad,                                      'mbedtls_cipher_update_ad',                                      \
    mbedtls_cipher_values_from_psa,                                'mbedtls_cipher_values_from_psa',                                \
    mbedtls_cipher_write_tag,                                      'mbedtls_cipher_write_tag',                                      \
    mbedtls_ct_memcmp,                                             'mbedtls_ct_memcmp',                                             \
    mbedtls_ct_memcmp_partial,                                     'mbedtls_ct_memcmp_partial',                                     \
    mbedtls_ct_memcpy_if,                                          'mbedtls_ct_memcpy_if',                                          \
    mbedtls_ct_memcpy_offset,                                      'mbedtls_ct_memcpy_offset',                                      \
    mbedtls_ct_memmove_left,                                       'mbedtls_ct_memmove_left',                                       \
    mbedtls_ctr_drbg_free,                                         'mbedtls_ctr_drbg_free',                                         \
    mbedtls_ctr_drbg_init,                                         'mbedtls_ctr_drbg_init',                                         \
    mbedtls_ctr_drbg_random,                                       'mbedtls_ctr_drbg_random',                                       \
    mbedtls_ctr_drbg_random_with_add,                              'mbedtls_ctr_drbg_random_with_add',                              \
    mbedtls_ctr_drbg_reseed,                                       'mbedtls_ctr_drbg_reseed',                                       \
    mbedtls_ctr_drbg_seed,                                         'mbedtls_ctr_drbg_seed',                                         \
    mbedtls_ctr_drbg_set_entropy_len,                              'mbedtls_ctr_drbg_set_entropy_len',                              \
    mbedtls_ctr_drbg_set_nonce_len,                                'mbedtls_ctr_drbg_set_nonce_len',                                \
    mbedtls_ctr_drbg_set_prediction_resistance,                    'mbedtls_ctr_drbg_set_prediction_resistance',                    \
    mbedtls_ctr_drbg_set_reseed_interval,                          'mbedtls_ctr_drbg_set_reseed_interval',                          \
    mbedtls_ctr_drbg_update,                                       'mbedtls_ctr_drbg_update',                                       \
    mbedtls_ct_zeroize_if,                                         'mbedtls_ct_zeroize_if',                                         \
    mbedtls_debug_print_buf,                                       'mbedtls_debug_print_buf',                                       \
    mbedtls_debug_print_crt,                                       'mbedtls_debug_print_crt',                                       \
    mbedtls_debug_print_msg,                                       'mbedtls_debug_print_msg',                                       \
    mbedtls_debug_print_ret,                                       'mbedtls_debug_print_ret',                                       \
    mbedtls_debug_set_threshold,                                   'mbedtls_debug_set_threshold',                                   \
    mbedtls_debug_snprintf,                                        'mbedtls_debug_snprintf',                                        \
    mbedtls_ecc_group_from_psa,                                    'mbedtls_ecc_group_from_psa',                                    \
    mbedtls_ecc_group_to_psa,                                      'mbedtls_ecc_group_to_psa',                                      \
    mbedtls_ecdsa_can_do,                                          'mbedtls_ecdsa_can_do',                                          \
    mbedtls_ecdsa_der_to_raw,                                      'mbedtls_ecdsa_der_to_raw',                                      \
    mbedtls_ecdsa_free,                                            'mbedtls_ecdsa_free',                                            \
    mbedtls_ecdsa_from_keypair,                                    'mbedtls_ecdsa_from_keypair',                                    \
    mbedtls_ecdsa_genkey,                                          'mbedtls_ecdsa_genkey',                                          \
    mbedtls_ecdsa_init,                                            'mbedtls_ecdsa_init',                                            \
    mbedtls_ecdsa_raw_to_der,                                      'mbedtls_ecdsa_raw_to_der',                                      \
    mbedtls_ecdsa_read_signature,                                  'mbedtls_ecdsa_read_signature',                                  \
    mbedtls_ecdsa_read_signature_restartable,                      'mbedtls_ecdsa_read_signature_restartable',                      \
    mbedtls_ecdsa_sign,                                            'mbedtls_ecdsa_sign',                                            \
    mbedtls_ecdsa_sign_det_ext,                                    'mbedtls_ecdsa_sign_det_ext',                                    \
    mbedtls_ecdsa_sign_det_restartable,                            'mbedtls_ecdsa_sign_det_restartable',                            \
    mbedtls_ecdsa_sign_restartable,                                'mbedtls_ecdsa_sign_restartable',                                \
    mbedtls_ecdsa_verify,                                          'mbedtls_ecdsa_verify',                                          \
    mbedtls_ecdsa_verify_restartable,                              'mbedtls_ecdsa_verify_restartable',                              \
    mbedtls_ecdsa_write_signature,                                 'mbedtls_ecdsa_write_signature',                                 \
    mbedtls_ecdsa_write_signature_restartable,                     'mbedtls_ecdsa_write_signature_restartable',                     \
    mbedtls_ecjpake_check,                                         'mbedtls_ecjpake_check',                                         \
    mbedtls_ecjpake_derive_secret,                                 'mbedtls_ecjpake_derive_secret',                                 \
    mbedtls_ecjpake_free,                                          'mbedtls_ecjpake_free',                                          \
    mbedtls_ecjpake_init,                                          'mbedtls_ecjpake_init',                                          \
    mbedtls_ecjpake_read_round_one,                                'mbedtls_ecjpake_read_round_one',                                \
    mbedtls_ecjpake_read_round_two,                                'mbedtls_ecjpake_read_round_two',                                \
    mbedtls_ecjpake_set_point_format,                              'mbedtls_ecjpake_set_point_format',                              \
    mbedtls_ecjpake_setup,                                         'mbedtls_ecjpake_setup',                                         \
    mbedtls_ecjpake_write_round_one,                               'mbedtls_ecjpake_write_round_one',                               \
    mbedtls_ecjpake_write_round_two,                               'mbedtls_ecjpake_write_round_two',                               \
    mbedtls_ecjpake_write_shared_key,                              'mbedtls_ecjpake_write_shared_key',                              \
    mbedtls_ecp_check_privkey,                                     'mbedtls_ecp_check_privkey',                                     \
    mbedtls_ecp_check_pubkey,                                      'mbedtls_ecp_check_pubkey',                                      \
    mbedtls_ecp_check_pub_priv,                                    'mbedtls_ecp_check_pub_priv',                                    \
    mbedtls_ecp_copy,                                              'mbedtls_ecp_copy',                                              \
    mbedtls_ecp_curve_info_from_grp_id,                            'mbedtls_ecp_curve_info_from_grp_id',                            \
    mbedtls_ecp_curve_info_from_name,                              'mbedtls_ecp_curve_info_from_name',                              \
    mbedtls_ecp_curve_info_from_tls_id,                            'mbedtls_ecp_curve_info_from_tls_id',                            \
    mbedtls_ecp_curve_list,                                        'mbedtls_ecp_curve_list',                                        \
    mbedtls_ecp_export,                                            'mbedtls_ecp_export',                                            \
    mbedtls_ecp_gen_key,                                           'mbedtls_ecp_gen_key',                                           \
    mbedtls_ecp_gen_keypair,                                       'mbedtls_ecp_gen_keypair',                                       \
    mbedtls_ecp_gen_keypair_base,                                  'mbedtls_ecp_gen_keypair_base',                                  \
    mbedtls_ecp_gen_privkey,                                       'mbedtls_ecp_gen_privkey',                                       \
    mbedtls_ecp_get_type,                                          'mbedtls_ecp_get_type',                                          \
    mbedtls_ecp_group_copy,                                        'mbedtls_ecp_group_copy',                                        \
    mbedtls_ecp_group_free,                                        'mbedtls_ecp_group_free',                                        \
    mbedtls_ecp_group_init,                                        'mbedtls_ecp_group_init',                                        \
    mbedtls_ecp_group_load,                                        'mbedtls_ecp_group_load',                                        \
    mbedtls_ecp_grp_id_list,                                       'mbedtls_ecp_grp_id_list',                                       \
    mbedtls_ecp_is_zero,                                           'mbedtls_ecp_is_zero',                                           \
    mbedtls_ecp_keypair_calc_public,                               'mbedtls_ecp_keypair_calc_public',                               \
    mbedtls_ecp_keypair_free,                                      'mbedtls_ecp_keypair_free',                                      \
    mbedtls_ecp_keypair_get_group_id,                              'mbedtls_ecp_keypair_get_group_id',                              \
    mbedtls_ecp_keypair_init,                                      'mbedtls_ecp_keypair_init',                                      \
    mbedtls_ecp_mul,                                               'mbedtls_ecp_mul',                                               \
    mbedtls_ecp_muladd,                                            'mbedtls_ecp_muladd',                                            \
    mbedtls_ecp_muladd_restartable,                                'mbedtls_ecp_muladd_restartable',                                \
    mbedtls_ecp_mul_restartable,                                   'mbedtls_ecp_mul_restartable',                                   \
    mbedtls_ecp_point_cmp,                                         'mbedtls_ecp_point_cmp',                                         \
    mbedtls_ecp_point_free,                                        'mbedtls_ecp_point_free',                                        \
    mbedtls_ecp_point_init,                                        'mbedtls_ecp_point_init',                                        \
    mbedtls_ecp_point_read_binary,                                 'mbedtls_ecp_point_read_binary',                                 \
    mbedtls_ecp_point_read_string,                                 'mbedtls_ecp_point_read_string',                                 \
    mbedtls_ecp_point_write_binary,                                'mbedtls_ecp_point_write_binary',                                \
    mbedtls_ecp_read_key,                                          'mbedtls_ecp_read_key',                                          \
    mbedtls_ecp_set_public_key,                                    'mbedtls_ecp_set_public_key',                                    \
    mbedtls_ecp_set_zero,                                          'mbedtls_ecp_set_zero',                                          \
    mbedtls_ecp_tls_read_group,                                    'mbedtls_ecp_tls_read_group',                                    \
    mbedtls_ecp_tls_read_group_id,                                 'mbedtls_ecp_tls_read_group_id',                                 \
    mbedtls_ecp_tls_read_point,                                    'mbedtls_ecp_tls_read_point',                                    \
    mbedtls_ecp_tls_write_group,                                   'mbedtls_ecp_tls_write_group',                                   \
    mbedtls_ecp_tls_write_point,                                   'mbedtls_ecp_tls_write_point',                                   \
    mbedtls_ecp_write_key_ext,                                     'mbedtls_ecp_write_key_ext',                                     \
    mbedtls_ecp_write_public_key,                                  'mbedtls_ecp_write_public_key',                                  \
    mbedtls_gcm_auth_decrypt,                                      'mbedtls_gcm_auth_decrypt',                                      \
    mbedtls_gcm_crypt_and_tag,                                     'mbedtls_gcm_crypt_and_tag',                                     \
    mbedtls_gcm_finish,                                            'mbedtls_gcm_finish',                                            \
    mbedtls_gcm_free,                                              'mbedtls_gcm_free',                                              \
    mbedtls_gcm_init,                                              'mbedtls_gcm_init',                                              \
    mbedtls_gcm_setkey,                                            'mbedtls_gcm_setkey',                                            \
    mbedtls_gcm_starts,                                            'mbedtls_gcm_starts',                                            \
    mbedtls_gcm_update,                                            'mbedtls_gcm_update',                                            \
    mbedtls_gcm_update_ad,                                         'mbedtls_gcm_update_ad',                                         \
    mbedtls_hmac_drbg_free,                                        'mbedtls_hmac_drbg_free',                                        \
    mbedtls_hmac_drbg_init,                                        'mbedtls_hmac_drbg_init',                                        \
    mbedtls_hmac_drbg_random,                                      'mbedtls_hmac_drbg_random',                                      \
    mbedtls_hmac_drbg_random_with_add,                             'mbedtls_hmac_drbg_random_with_add',                             \
    mbedtls_hmac_drbg_reseed,                                      'mbedtls_hmac_drbg_reseed',                                      \
    mbedtls_hmac_drbg_seed,                                        'mbedtls_hmac_drbg_seed',                                        \
    mbedtls_hmac_drbg_seed_buf,                                    'mbedtls_hmac_drbg_seed_buf',                                    \
    mbedtls_hmac_drbg_set_entropy_len,                             'mbedtls_hmac_drbg_set_entropy_len',                             \
    mbedtls_hmac_drbg_set_prediction_resistance,                   'mbedtls_hmac_drbg_set_prediction_resistance',                   \
    mbedtls_hmac_drbg_set_reseed_interval,                         'mbedtls_hmac_drbg_set_reseed_interval',                         \
    mbedtls_hmac_drbg_update,                                      'mbedtls_hmac_drbg_update',                                      \
    mbedtls_init,                                                  'mbedtls_init',                                                  \
    mbedtls_lmots_calculate_public_key_candidate,                  'mbedtls_lmots_calculate_public_key_candidate',                  \
    mbedtls_lmots_export_public_key,                               'mbedtls_lmots_export_public_key',                               \
    mbedtls_lmots_import_public_key,                               'mbedtls_lmots_import_public_key',                               \
    mbedtls_lmots_public_free,                                     'mbedtls_lmots_public_free',                                     \
    mbedtls_lmots_public_init,                                     'mbedtls_lmots_public_init',                                     \
    mbedtls_lmots_verify,                                          'mbedtls_lmots_verify',                                          \
    mbedtls_lms_export_public_key,                                 'mbedtls_lms_export_public_key',                                 \
    mbedtls_lms_import_public_key,                                 'mbedtls_lms_import_public_key',                                 \
    mbedtls_lms_public_free,                                       'mbedtls_lms_public_free',                                       \
    mbedtls_lms_public_init,                                       'mbedtls_lms_public_init',                                       \
    mbedtls_lms_verify,                                            'mbedtls_lms_verify',                                            \
    mbedtls_md,                                                    'mbedtls_md',                                                    \
    mbedtls_md5,                                                   'mbedtls_md5',                                                   \
    mbedtls_md5_clone,                                             'mbedtls_md5_clone',                                             \
    mbedtls_md5_finish,                                            'mbedtls_md5_finish',                                            \
    mbedtls_md5_free,                                              'mbedtls_md5_free',                                              \
    mbedtls_md5_init,                                              'mbedtls_md5_init',                                              \
    mbedtls_md5_starts,                                            'mbedtls_md5_starts',                                            \
    mbedtls_md5_update,                                            'mbedtls_md5_update',                                            \
    mbedtls_md_clone,                                              'mbedtls_md_clone',                                              \
    mbedtls_md_error_from_psa,                                     'mbedtls_md_error_from_psa',                                     \
    mbedtls_md_finish,                                             'mbedtls_md_finish',                                             \
    mbedtls_md_free,                                               'mbedtls_md_free',                                               \
    mbedtls_md_get_name,                                           'mbedtls_md_get_name',                                           \
    mbedtls_md_get_size,                                           'mbedtls_md_get_size',                                           \
    mbedtls_md_get_type,                                           'mbedtls_md_get_type',                                           \
    mbedtls_md_hmac,                                               'mbedtls_md_hmac',                                               \
    mbedtls_md_hmac_finish,                                        'mbedtls_md_hmac_finish',                                        \
    mbedtls_md_hmac_reset,                                         'mbedtls_md_hmac_reset',                                         \
    mbedtls_md_hmac_setup,                                         'mbedtls_md_hmac_setup',                                         \
    mbedtls_md_hmac_starts,                                        'mbedtls_md_hmac_starts',                                        \
    mbedtls_md_hmac_update,                                        'mbedtls_md_hmac_update',                                        \
    mbedtls_md_info_from_ctx,                                      'mbedtls_md_info_from_ctx',                                      \
    mbedtls_md_info_from_string,                                   'mbedtls_md_info_from_string',                                   \
    mbedtls_md_info_from_type,                                     'mbedtls_md_info_from_type',                                     \
    mbedtls_md_init,                                               'mbedtls_md_init',                                               \
    mbedtls_md_list,                                               'mbedtls_md_list',                                               \
    mbedtls_md_setup,                                              'mbedtls_md_setup',                                              \
    mbedtls_md_starts,                                             'mbedtls_md_starts',                                             \
    mbedtls_md_update,                                             'mbedtls_md_update',                                             \
    mbedtls_mpi_add_abs,                                           'mbedtls_mpi_add_abs',                                           \
    mbedtls_mpi_add_int,                                           'mbedtls_mpi_add_int',                                           \
    mbedtls_mpi_add_mpi,                                           'mbedtls_mpi_add_mpi',                                           \
    mbedtls_mpi_bitlen,                                            'mbedtls_mpi_bitlen',                                            \
    mbedtls_mpi_cmp_abs,                                           'mbedtls_mpi_cmp_abs',                                           \
    mbedtls_mpi_cmp_int,                                           'mbedtls_mpi_cmp_int',                                           \
    mbedtls_mpi_cmp_mpi,                                           'mbedtls_mpi_cmp_mpi',                                           \
    mbedtls_mpi_copy,                                              'mbedtls_mpi_copy',                                              \
    mbedtls_mpi_core_add,                                          'mbedtls_mpi_core_add',                                          \
    mbedtls_mpi_core_add_if,                                       'mbedtls_mpi_core_add_if',                                       \
    mbedtls_mpi_core_bigendian_to_host,                            'mbedtls_mpi_core_bigendian_to_host',                            \
    mbedtls_mpi_core_bitlen,                                       'mbedtls_mpi_core_bitlen',                                       \
    mbedtls_mpi_core_check_zero_ct,                                'mbedtls_mpi_core_check_zero_ct',                                \
    mbedtls_mpi_core_clz,                                          'mbedtls_mpi_core_clz',                                          \
    mbedtls_mpi_core_cond_assign,                                  'mbedtls_mpi_core_cond_assign',                                  \
    mbedtls_mpi_core_cond_swap,                                    'mbedtls_mpi_core_cond_swap',                                    \
    mbedtls_mpi_core_exp_mod,                                      'mbedtls_mpi_core_exp_mod',                                      \
    mbedtls_mpi_core_exp_mod_unsafe,                               'mbedtls_mpi_core_exp_mod_unsafe',                               \
    mbedtls_mpi_core_exp_mod_working_limbs,                        'mbedtls_mpi_core_exp_mod_working_limbs',                        \
    mbedtls_mpi_core_fill_random,                                  'mbedtls_mpi_core_fill_random',                                  \
    mbedtls_mpi_core_from_mont_rep,                                'mbedtls_mpi_core_from_mont_rep',                                \
    mbedtls_mpi_core_gcd_modinv_odd,                               'mbedtls_mpi_core_gcd_modinv_odd',                               \
    mbedtls_mpi_core_get_mont_r2_unsafe,                           'mbedtls_mpi_core_get_mont_r2_unsafe',                           \
    mbedtls_mpi_core_lt_ct,                                        'mbedtls_mpi_core_lt_ct',                                        \
    mbedtls_mpi_core_mla,                                          'mbedtls_mpi_core_mla',                                          \
    mbedtls_mpi_core_montmul,                                      'mbedtls_mpi_core_montmul',                                      \
    mbedtls_mpi_core_montmul_init,                                 'mbedtls_mpi_core_montmul_init',                                 \
    mbedtls_mpi_core_mul,                                          'mbedtls_mpi_core_mul',                                          \
    mbedtls_mpi_core_random,                                       'mbedtls_mpi_core_random',                                       \
    mbedtls_mpi_core_read_be,                                      'mbedtls_mpi_core_read_be',                                      \
    mbedtls_mpi_core_read_le,                                      'mbedtls_mpi_core_read_le',                                      \
    mbedtls_mpi_core_shift_l,                                      'mbedtls_mpi_core_shift_l',                                      \
    mbedtls_mpi_core_shift_r,                                      'mbedtls_mpi_core_shift_r',                                      \
    mbedtls_mpi_core_sub,                                          'mbedtls_mpi_core_sub',                                          \
    mbedtls_mpi_core_sub_int,                                      'mbedtls_mpi_core_sub_int',                                      \
    mbedtls_mpi_core_to_mont_rep,                                  'mbedtls_mpi_core_to_mont_rep',                                  \
    mbedtls_mpi_core_uint_le_mpi,                                  'mbedtls_mpi_core_uint_le_mpi',                                  \
    mbedtls_mpi_core_write_be,                                     'mbedtls_mpi_core_write_be',                                     \
    mbedtls_mpi_core_write_le,                                     'mbedtls_mpi_core_write_le',                                     \
    mbedtls_mpi_div_int,                                           'mbedtls_mpi_div_int',                                           \
    mbedtls_mpi_div_mpi,                                           'mbedtls_mpi_div_mpi',                                           \
    mbedtls_mpi_exp_mod,                                           'mbedtls_mpi_exp_mod',                                           \
    mbedtls_mpi_exp_mod_unsafe,                                    'mbedtls_mpi_exp_mod_unsafe',                                    \
    mbedtls_mpi_fill_random,                                       'mbedtls_mpi_fill_random',                                       \
    mbedtls_mpi_free,                                              'mbedtls_mpi_free',                                              \
    mbedtls_mpi_gcd,                                               'mbedtls_mpi_gcd',                                               \
    mbedtls_mpi_gcd_modinv_odd,                                    'mbedtls_mpi_gcd_modinv_odd',                                    \
    mbedtls_mpi_gen_prime,                                         'mbedtls_mpi_gen_prime',                                         \
    mbedtls_mpi_get_bit,                                           'mbedtls_mpi_get_bit',                                           \
    mbedtls_mpi_grow,                                              'mbedtls_mpi_grow',                                              \
    mbedtls_mpi_init,                                              'mbedtls_mpi_init',                                              \
    mbedtls_mpi_inv_mod,                                           'mbedtls_mpi_inv_mod',                                           \
    mbedtls_mpi_inv_mod_even_in_range,                             'mbedtls_mpi_inv_mod_even_in_range',                             \
    mbedtls_mpi_inv_mod_odd,                                       'mbedtls_mpi_inv_mod_odd',                                       \
    mbedtls_mpi_is_prime_ext,                                      'mbedtls_mpi_is_prime_ext',                                      \
    mbedtls_mpi_lsb,                                               'mbedtls_mpi_lsb',                                               \
    mbedtls_mpi_lset,                                              'mbedtls_mpi_lset',                                              \
    mbedtls_mpi_lt_mpi_ct,                                         'mbedtls_mpi_lt_mpi_ct',                                         \
    mbedtls_mpi_mod_int,                                           'mbedtls_mpi_mod_int',                                           \
    mbedtls_mpi_mod_mpi,                                           'mbedtls_mpi_mod_mpi',                                           \
    mbedtls_mpi_mul_int,                                           'mbedtls_mpi_mul_int',                                           \
    mbedtls_mpi_mul_mpi,                                           'mbedtls_mpi_mul_mpi',                                           \
    mbedtls_mpi_random,                                            'mbedtls_mpi_random',                                            \
    mbedtls_mpi_read_binary,                                       'mbedtls_mpi_read_binary',                                       \
    mbedtls_mpi_read_binary_le,                                    'mbedtls_mpi_read_binary_le',                                    \
    mbedtls_mpi_read_string,                                       'mbedtls_mpi_read_string',                                       \
    mbedtls_mpi_safe_cond_assign,                                  'mbedtls_mpi_safe_cond_assign',                                  \
    mbedtls_mpi_safe_cond_swap,                                    'mbedtls_mpi_safe_cond_swap',                                    \
    mbedtls_mpi_set_bit,                                           'mbedtls_mpi_set_bit',                                           \
    mbedtls_mpi_shift_l,                                           'mbedtls_mpi_shift_l',                                           \
    mbedtls_mpi_shift_r,                                           'mbedtls_mpi_shift_r',                                           \
    mbedtls_mpi_shrink,                                            'mbedtls_mpi_shrink',                                            \
    mbedtls_mpi_size,                                              'mbedtls_mpi_size',                                              \
    mbedtls_mpi_sub_abs,                                           'mbedtls_mpi_sub_abs',                                           \
    mbedtls_mpi_sub_int,                                           'mbedtls_mpi_sub_int',                                           \
    mbedtls_mpi_sub_mpi,                                           'mbedtls_mpi_sub_mpi',                                           \
    mbedtls_mpi_swap,                                              'mbedtls_mpi_swap',                                              \
    mbedtls_mpi_write_binary,                                      'mbedtls_mpi_write_binary',                                      \
    mbedtls_mpi_write_binary_le,                                   'mbedtls_mpi_write_binary_le',                                   \
    mbedtls_mpi_write_string,                                      'mbedtls_mpi_write_string',                                      \
    mbedtls_mps_reader_commit,                                     'mbedtls_mps_reader_commit',                                     \
    mbedtls_mps_reader_feed,                                       'mbedtls_mps_reader_feed',                                       \
    mbedtls_mps_reader_free,                                       'mbedtls_mps_reader_free',                                       \
    mbedtls_mps_reader_get,                                        'mbedtls_mps_reader_get',                                        \
    mbedtls_mps_reader_init,                                       'mbedtls_mps_reader_init',                                       \
    mbedtls_mps_reader_reclaim,                                    'mbedtls_mps_reader_reclaim',                                    \
    mbedtls_ms_time,                                               'mbedtls_ms_time',                                               \
    mbedtls_net_connect,                                           'mbedtls_net_connect',                                           \
    mbedtls_net_free,                                              'mbedtls_net_free',                                              \
    mbedtls_net_init,                                              'mbedtls_net_init',                                              \
    mbedtls_net_recv,                                              'mbedtls_net_recv',                                              \
    mbedtls_net_send,                                              'mbedtls_net_send',                                              \
    mbedtls_nist_kw_unwrap,                                        'mbedtls_nist_kw_unwrap',                                        \
    mbedtls_nist_kw_wrap,                                          'mbedtls_nist_kw_wrap',                                          \
    mbedtls_oid_from_numeric_string,                               'mbedtls_oid_from_numeric_string',                               \
    mbedtls_oid_get_cipher_alg,                                    'mbedtls_oid_get_cipher_alg',                                    \
    mbedtls_oid_get_ec_grp,                                        'mbedtls_oid_get_ec_grp',                                        \
    mbedtls_oid_get_ec_grp_algid,                                  'mbedtls_oid_get_ec_grp_algid',                                  \
    mbedtls_oid_get_md_hmac,                                       'mbedtls_oid_get_md_hmac',                                       \
    mbedtls_oid_get_numeric_string,                                'mbedtls_oid_get_numeric_string',                                \
    mbedtls_oid_get_oid_by_ec_grp,                                 'mbedtls_oid_get_oid_by_ec_grp',                                 \
    mbedtls_oid_get_oid_by_ec_grp_algid,                           'mbedtls_oid_get_oid_by_ec_grp_algid',                           \
    mbedtls_oid_get_oid_by_md,                                     'mbedtls_oid_get_oid_by_md',                                     \
    mbedtls_oid_get_oid_by_pk_alg,                                 'mbedtls_oid_get_oid_by_pk_alg',                                 \
    mbedtls_oid_get_pk_alg,                                        'mbedtls_oid_get_pk_alg',                                        \
    mbedtls_pem_free,                                              'mbedtls_pem_free',                                              \
    mbedtls_pem_init,                                              'mbedtls_pem_init',                                              \
    mbedtls_pem_read_buffer,                                       'mbedtls_pem_read_buffer',                                       \
    mbedtls_pem_write_buffer,                                      'mbedtls_pem_write_buffer',                                      \
    mbedtls_pk_can_do,                                             'mbedtls_pk_can_do',                                             \
    mbedtls_pk_can_do_ext,                                         'mbedtls_pk_can_do_ext',                                         \
    mbedtls_pk_can_do_psa,                                         'mbedtls_pk_can_do_psa',                                         \
    mbedtls_pk_check_pair,                                         'mbedtls_pk_check_pair',                                         \
    mbedtls_pk_copy_from_psa,                                      'mbedtls_pk_copy_from_psa',                                      \
    mbedtls_pk_copy_public_from_psa,                               'mbedtls_pk_copy_public_from_psa',                               \
    mbedtls_pkcs5_pbes2_ext,                                       'mbedtls_pkcs5_pbes2_ext',                                       \
    mbedtls_pkcs5_pbkdf2_hmac_ext,                                 'mbedtls_pkcs5_pbkdf2_hmac_ext',                                 \
    mbedtls_pk_ecc_set_group,                                      'mbedtls_pk_ecc_set_group',                                      \
    mbedtls_pk_ecc_set_key,                                        'mbedtls_pk_ecc_set_key',                                        \
    mbedtls_pk_ecc_set_pubkey,                                     'mbedtls_pk_ecc_set_pubkey',                                     \
    mbedtls_pk_free,                                               'mbedtls_pk_free',                                               \
    mbedtls_pk_get_bitlen,                                         'mbedtls_pk_get_bitlen',                                         \
    mbedtls_pk_get_key_type,                                       'mbedtls_pk_get_key_type',                                       \
    mbedtls_pk_get_psa_attributes,                                 'mbedtls_pk_get_psa_attributes',                                 \
    mbedtls_pk_get_type,                                           'mbedtls_pk_get_type',                                           \
    mbedtls_pk_import_into_psa,                                    'mbedtls_pk_import_into_psa',                                    \
    mbedtls_pk_info_from_type,                                     'mbedtls_pk_info_from_type',                                     \
    mbedtls_pk_init,                                               'mbedtls_pk_init',                                               \
    mbedtls_pk_parse_key,                                          'mbedtls_pk_parse_key',                                          \
    mbedtls_pk_parse_public_key,                                   'mbedtls_pk_parse_public_key',                                   \
    mbedtls_pk_parse_subpubkey,                                    'mbedtls_pk_parse_subpubkey',                                    \
    mbedtls_pk_psa_rsa_sign_ext,                                   'mbedtls_pk_psa_rsa_sign_ext',                                   \
    mbedtls_pk_rsa_set_key,                                        'mbedtls_pk_rsa_set_key',                                        \
    mbedtls_pk_rsa_set_pubkey,                                     'mbedtls_pk_rsa_set_pubkey',                                     \
    mbedtls_pk_set_pubkey_from_prv,                                'mbedtls_pk_set_pubkey_from_prv',                                \
    mbedtls_pk_setup,                                              'mbedtls_pk_setup',                                              \
    mbedtls_pk_sign,                                               'mbedtls_pk_sign',                                               \
    mbedtls_pk_sign_ext,                                           'mbedtls_pk_sign_ext',                                           \
    mbedtls_pk_sign_restartable,                                   'mbedtls_pk_sign_restartable',                                   \
    mbedtls_pk_verify,                                             'mbedtls_pk_verify',                                             \
    mbedtls_pk_verify_ext,                                         'mbedtls_pk_verify_ext',                                         \
    mbedtls_pk_verify_restartable,                                 'mbedtls_pk_verify_restartable',                                 \
    mbedtls_pk_wrap_psa,                                           'mbedtls_pk_wrap_psa',                                           \
    mbedtls_pk_write_key_der,                                      'mbedtls_pk_write_key_der',                                      \
    mbedtls_pk_write_key_pem,                                      'mbedtls_pk_write_key_pem',                                      \
    mbedtls_pk_write_pubkey,                                       'mbedtls_pk_write_pubkey',                                       \
    mbedtls_pk_write_pubkey_der,                                   'mbedtls_pk_write_pubkey_der',                                   \
    mbedtls_pk_write_pubkey_pem,                                   'mbedtls_pk_write_pubkey_pem',                                   \
    mbedtls_pk_write_pubkey_psa,                                   'mbedtls_pk_write_pubkey_psa',                                   \
    mbedtls_platform_gmtime_r,                                     'mbedtls_platform_gmtime_r',                                     \
    mbedtls_platform_setup,                                        'mbedtls_platform_setup',                                        \
    mbedtls_platform_teardown,                                     'mbedtls_platform_teardown',                                     \
    mbedtls_platform_zeroize,                                      'mbedtls_platform_zeroize',                                      \
    mbedtls_poly1305_finish,                                       'mbedtls_poly1305_finish',                                       \
    mbedtls_poly1305_free,                                         'mbedtls_poly1305_free',                                         \
    mbedtls_poly1305_init,                                         'mbedtls_poly1305_init',                                         \
    mbedtls_poly1305_mac,                                          'mbedtls_poly1305_mac',                                          \
    mbedtls_poly1305_starts,                                       'mbedtls_poly1305_starts',                                       \
    mbedtls_poly1305_update,                                       'mbedtls_poly1305_update',                                       \
    mbedtls_psa_aead_abort,                                        'mbedtls_psa_aead_abort',                                        \
    mbedtls_psa_aead_decrypt,                                      'mbedtls_psa_aead_decrypt',                                      \
    mbedtls_psa_aead_decrypt_setup,                                'mbedtls_psa_aead_decrypt_setup',                                \
    mbedtls_psa_aead_encrypt,                                      'mbedtls_psa_aead_encrypt',                                      \
    mbedtls_psa_aead_encrypt_setup,                                'mbedtls_psa_aead_encrypt_setup',                                \
    mbedtls_psa_aead_finish,                                       'mbedtls_psa_aead_finish',                                       \
    mbedtls_psa_aead_set_lengths,                                  'mbedtls_psa_aead_set_lengths',                                  \
    mbedtls_psa_aead_set_nonce,                                    'mbedtls_psa_aead_set_nonce',                                    \
    mbedtls_psa_aead_update,                                       'mbedtls_psa_aead_update',                                       \
    mbedtls_psa_aead_update_ad,                                    'mbedtls_psa_aead_update_ad',                                    \
    mbedtls_psa_asymmetric_decrypt,                                'mbedtls_psa_asymmetric_decrypt',                                \
    mbedtls_psa_asymmetric_encrypt,                                'mbedtls_psa_asymmetric_encrypt',                                \
    mbedtls_psa_cipher_abort,                                      'mbedtls_psa_cipher_abort',                                      \
    mbedtls_psa_cipher_decrypt,                                    'mbedtls_psa_cipher_decrypt',                                    \
    mbedtls_psa_cipher_decrypt_setup,                              'mbedtls_psa_cipher_decrypt_setup',                              \
    mbedtls_psa_cipher_encrypt,                                    'mbedtls_psa_cipher_encrypt',                                    \
    mbedtls_psa_cipher_encrypt_setup,                              'mbedtls_psa_cipher_encrypt_setup',                              \
    mbedtls_psa_cipher_finish,                                     'mbedtls_psa_cipher_finish',                                     \
    mbedtls_psa_cipher_set_iv,                                     'mbedtls_psa_cipher_set_iv',                                     \
    mbedtls_psa_cipher_update,                                     'mbedtls_psa_cipher_update',                                     \
    mbedtls_psa_crypto_free,                                       'mbedtls_psa_crypto_free',                                       \
    mbedtls_psa_ecdsa_sign_hash,                                   'mbedtls_psa_ecdsa_sign_hash',                                   \
    mbedtls_psa_ecdsa_verify_hash,                                 'mbedtls_psa_ecdsa_verify_hash',                                 \
    mbedtls_psa_ecp_export_key,                                    'mbedtls_psa_ecp_export_key',                                    \
    mbedtls_psa_ecp_export_public_key,                             'mbedtls_psa_ecp_export_public_key',                             \
    mbedtls_psa_ecp_generate_key,                                  'mbedtls_psa_ecp_generate_key',                                  \
    mbedtls_psa_ecp_import_key,                                    'mbedtls_psa_ecp_import_key',                                    \
    mbedtls_psa_ecp_load_public_part,                              'mbedtls_psa_ecp_load_public_part',                              \
    mbedtls_psa_ecp_load_representation,                           'mbedtls_psa_ecp_load_representation',                           \
    mbedtls_psa_ffdh_export_public_key,                            'mbedtls_psa_ffdh_export_public_key',                            \
    mbedtls_psa_ffdh_generate_key,                                 'mbedtls_psa_ffdh_generate_key',                                 \
    mbedtls_psa_ffdh_import_key,                                   'mbedtls_psa_ffdh_import_key',                                   \
    mbedtls_psa_ffdh_key_agreement,                                'mbedtls_psa_ffdh_key_agreement',                                \
    mbedtls_psa_get_random,                                        'mbedtls_psa_get_random',                                        \
    mbedtls_psa_get_stats,                                         'mbedtls_psa_get_stats',                                         \
    mbedtls_psa_hash_abort,                                        'mbedtls_psa_hash_abort',                                        \
    mbedtls_psa_hash_clone,                                        'mbedtls_psa_hash_clone',                                        \
    mbedtls_psa_hash_compute,                                      'mbedtls_psa_hash_compute',                                      \
    mbedtls_psa_hash_finish,                                       'mbedtls_psa_hash_finish',                                       \
    mbedtls_psa_hash_setup,                                        'mbedtls_psa_hash_setup',                                        \
    mbedtls_psa_hash_update,                                       'mbedtls_psa_hash_update',                                       \
    mbedtls_psa_interruptible_set_max_ops,                         'mbedtls_psa_interruptible_set_max_ops',                         \
    mbedtls_psa_key_agreement_ecdh,                                'mbedtls_psa_key_agreement_ecdh',                                \
    mbedtls_psa_mac_abort,                                         'mbedtls_psa_mac_abort',                                         \
    mbedtls_psa_mac_compute,                                       'mbedtls_psa_mac_compute',                                       \
    mbedtls_psa_mac_sign_finish,                                   'mbedtls_psa_mac_sign_finish',                                   \
    mbedtls_psa_mac_sign_setup,                                    'mbedtls_psa_mac_sign_setup',                                    \
    mbedtls_psa_mac_update,                                        'mbedtls_psa_mac_update',                                        \
    mbedtls_psa_mac_verify_finish,                                 'mbedtls_psa_mac_verify_finish',                                 \
    mbedtls_psa_mac_verify_setup,                                  'mbedtls_psa_mac_verify_setup',                                  \
    mbedtls_psa_pake_abort,                                        'mbedtls_psa_pake_abort',                                        \
    mbedtls_psa_pake_get_implicit_key,                             'mbedtls_psa_pake_get_implicit_key',                             \
    mbedtls_psa_pake_input,                                        'mbedtls_psa_pake_input',                                        \
    mbedtls_psa_pake_output,                                       'mbedtls_psa_pake_output',                                       \
    mbedtls_psa_pake_setup,                                        'mbedtls_psa_pake_setup',                                        \
    mbedtls_psa_rsa_export_key,                                    'mbedtls_psa_rsa_export_key',                                    \
    mbedtls_psa_rsa_export_public_key,                             'mbedtls_psa_rsa_export_public_key',                             \
    mbedtls_psa_rsa_generate_key,                                  'mbedtls_psa_rsa_generate_key',                                  \
    mbedtls_psa_rsa_import_key,                                    'mbedtls_psa_rsa_import_key',                                    \
    mbedtls_psa_rsa_load_representation,                           'mbedtls_psa_rsa_load_representation',                           \
    mbedtls_psa_rsa_sign_hash,                                     'mbedtls_psa_rsa_sign_hash',                                     \
    mbedtls_psa_rsa_verify_hash,                                   'mbedtls_psa_rsa_verify_hash',                                   \
    mbedtls_psa_sign_hash_abort,                                   'mbedtls_psa_sign_hash_abort',                                   \
    mbedtls_psa_sign_hash_complete,                                'mbedtls_psa_sign_hash_complete',                                \
    mbedtls_psa_sign_hash_get_num_ops,                             'mbedtls_psa_sign_hash_get_num_ops',                             \
    mbedtls_psa_sign_hash_start,                                   'mbedtls_psa_sign_hash_start',                                   \
    mbedtls_psa_verify_hash_abort,                                 'mbedtls_psa_verify_hash_abort',                                 \
    mbedtls_psa_verify_hash_complete,                              'mbedtls_psa_verify_hash_complete',                              \
    mbedtls_psa_verify_hash_get_num_ops,                           'mbedtls_psa_verify_hash_get_num_ops',                           \
    mbedtls_psa_verify_hash_start,                                 'mbedtls_psa_verify_hash_start',                                 \
    mbedtls_psa_xof_abort,                                         'mbedtls_psa_xof_abort',                                         \
    mbedtls_psa_xof_output,                                        'mbedtls_psa_xof_output',                                        \
    mbedtls_psa_xof_set_context,                                   'mbedtls_psa_xof_set_context',                                   \
    mbedtls_psa_xof_setup,                                         'mbedtls_psa_xof_setup',                                         \
    mbedtls_psa_xof_update,                                        'mbedtls_psa_xof_update',                                        \
    mbedtls_ripemd160,                                             'mbedtls_ripemd160',                                             \
    mbedtls_ripemd160_clone,                                       'mbedtls_ripemd160_clone',                                       \
    mbedtls_ripemd160_finish,                                      'mbedtls_ripemd160_finish',                                      \
    mbedtls_ripemd160_free,                                        'mbedtls_ripemd160_free',                                        \
    mbedtls_ripemd160_init,                                        'mbedtls_ripemd160_init',                                        \
    mbedtls_ripemd160_starts,                                      'mbedtls_ripemd160_starts',                                      \
    mbedtls_ripemd160_update,                                      'mbedtls_ripemd160_update',                                      \
    mbedtls_rsa_check_privkey,                                     'mbedtls_rsa_check_privkey',                                     \
    mbedtls_rsa_check_pubkey,                                      'mbedtls_rsa_check_pubkey',                                      \
    mbedtls_rsa_check_pub_priv,                                    'mbedtls_rsa_check_pub_priv',                                    \
    mbedtls_rsa_copy,                                              'mbedtls_rsa_copy',                                              \
    mbedtls_rsa_deduce_crt,                                        'mbedtls_rsa_deduce_crt',                                        \
    mbedtls_rsa_deduce_private_exponent,                           'mbedtls_rsa_deduce_private_exponent',                           \
    mbedtls_rsa_free,                                              'mbedtls_rsa_free',                                              \
    mbedtls_rsa_gen_key,                                           'mbedtls_rsa_gen_key',                                           \
    mbedtls_rsa_get_bitlen,                                        'mbedtls_rsa_get_bitlen',                                        \
    mbedtls_rsa_get_len,                                           'mbedtls_rsa_get_len',                                           \
    mbedtls_rsa_get_md_alg,                                        'mbedtls_rsa_get_md_alg',                                        \
    mbedtls_rsa_get_padding_mode,                                  'mbedtls_rsa_get_padding_mode',                                  \
    mbedtls_rsa_init,                                              'mbedtls_rsa_init',                                              \
    mbedtls_rsa_parse_key,                                         'mbedtls_rsa_parse_key',                                         \
    mbedtls_rsa_parse_pubkey,                                      'mbedtls_rsa_parse_pubkey',                                      \
    mbedtls_rsa_pkcs1_decrypt,                                     'mbedtls_rsa_pkcs1_decrypt',                                     \
    mbedtls_rsa_pkcs1_encrypt,                                     'mbedtls_rsa_pkcs1_encrypt',                                     \
    mbedtls_rsa_pkcs1_sign,                                        'mbedtls_rsa_pkcs1_sign',                                        \
    mbedtls_rsa_pkcs1_verify,                                      'mbedtls_rsa_pkcs1_verify',                                      \
    mbedtls_rsa_private,                                           'mbedtls_rsa_private',                                           \
    mbedtls_rsa_public,                                            'mbedtls_rsa_public',                                            \
    mbedtls_rsa_rsaes_oaep_decrypt,                                'mbedtls_rsa_rsaes_oaep_decrypt',                                \
    mbedtls_rsa_rsaes_oaep_encrypt,                                'mbedtls_rsa_rsaes_oaep_encrypt',                                \
    mbedtls_rsa_rsaes_pkcs1_v15_decrypt,                           'mbedtls_rsa_rsaes_pkcs1_v15_decrypt',                           \
    mbedtls_rsa_rsaes_pkcs1_v15_encrypt,                           'mbedtls_rsa_rsaes_pkcs1_v15_encrypt',                           \
    mbedtls_rsa_rsassa_pkcs1_v15_sign,                             'mbedtls_rsa_rsassa_pkcs1_v15_sign',                             \
    mbedtls_rsa_rsassa_pkcs1_v15_verify,                           'mbedtls_rsa_rsassa_pkcs1_v15_verify',                           \
    mbedtls_rsa_rsassa_pss_sign_ext,                               'mbedtls_rsa_rsassa_pss_sign_ext',                               \
    mbedtls_rsa_rsassa_pss_sign_no_mode_check,                     'mbedtls_rsa_rsassa_pss_sign_no_mode_check',                     \
    mbedtls_rsa_rsassa_pss_verify_ext,                             'mbedtls_rsa_rsassa_pss_verify_ext',                             \
    mbedtls_rsa_set_padding,                                       'mbedtls_rsa_set_padding',                                       \
    mbedtls_rsa_validate_crt,                                      'mbedtls_rsa_validate_crt',                                      \
    mbedtls_rsa_validate_params,                                   'mbedtls_rsa_validate_params',                                   \
    mbedtls_rsa_write_key,                                         'mbedtls_rsa_write_key',                                         \
    mbedtls_rsa_write_pubkey,                                      'mbedtls_rsa_write_pubkey',                                      \
    mbedtls_sha1,                                                  'mbedtls_sha1',                                                  \
    mbedtls_sha1_clone,                                            'mbedtls_sha1_clone',                                            \
    mbedtls_sha1_finish,                                           'mbedtls_sha1_finish',                                           \
    mbedtls_sha1_free,                                             'mbedtls_sha1_free',                                             \
    mbedtls_sha1_init,                                             'mbedtls_sha1_init',                                             \
    mbedtls_sha1_starts,                                           'mbedtls_sha1_starts',                                           \
    mbedtls_sha1_update,                                           'mbedtls_sha1_update',                                           \
    mbedtls_sha256,                                                'mbedtls_sha256',                                                \
    mbedtls_sha256_clone,                                          'mbedtls_sha256_clone',                                          \
    mbedtls_sha256_finish,                                         'mbedtls_sha256_finish',                                         \
    mbedtls_sha256_free,                                           'mbedtls_sha256_free',                                           \
    mbedtls_sha256_init,                                           'mbedtls_sha256_init',                                           \
    mbedtls_sha256_starts,                                         'mbedtls_sha256_starts',                                         \
    mbedtls_sha256_update,                                         'mbedtls_sha256_update',                                         \
    mbedtls_sha3,                                                  'mbedtls_sha3',                                                  \
    mbedtls_sha3_clone,                                            'mbedtls_sha3_clone',                                            \
    mbedtls_sha3_finish,                                           'mbedtls_sha3_finish',                                           \
    mbedtls_sha3_free,                                             'mbedtls_sha3_free',                                             \
    mbedtls_sha3_init,                                             'mbedtls_sha3_init',                                             \
    mbedtls_sha3_starts,                                           'mbedtls_sha3_starts',                                           \
    mbedtls_sha3_update,                                           'mbedtls_sha3_update',                                           \
    mbedtls_sha512,                                                'mbedtls_sha512',                                                \
    mbedtls_sha512_clone,                                          'mbedtls_sha512_clone',                                          \
    mbedtls_sha512_finish,                                         'mbedtls_sha512_finish',                                         \
    mbedtls_sha512_free,                                           'mbedtls_sha512_free',                                           \
    mbedtls_sha512_init,                                           'mbedtls_sha512_init',                                           \
    mbedtls_sha512_starts,                                         'mbedtls_sha512_starts',                                         \
    mbedtls_sha512_update,                                         'mbedtls_sha512_update',                                         \
    mbedtls_ssl_add_hs_hdr_to_checksum,                            'mbedtls_ssl_add_hs_hdr_to_checksum',                            \
    mbedtls_ssl_add_hs_msg_to_checksum,                            'mbedtls_ssl_add_hs_msg_to_checksum',                            \
    mbedtls_ssl_buffering_free,                                    'mbedtls_ssl_buffering_free',                                    \
    mbedtls_ssl_cache_free,                                        'mbedtls_ssl_cache_free',                                        \
    mbedtls_ssl_cache_get,                                         'mbedtls_ssl_cache_get',                                         \
    mbedtls_ssl_cache_init,                                        'mbedtls_ssl_cache_init',                                        \
    mbedtls_ssl_cache_remove,                                      'mbedtls_ssl_cache_remove',                                      \
    mbedtls_ssl_cache_set,                                         'mbedtls_ssl_cache_set',                                         \
    mbedtls_ssl_cache_set_max_entries,                             'mbedtls_ssl_cache_set_max_entries',                             \
    mbedtls_ssl_cache_set_timeout,                                 'mbedtls_ssl_cache_set_timeout',                                 \
    mbedtls_ssl_check_cert_usage,                                  'mbedtls_ssl_check_cert_usage',                                  \
    mbedtls_ssl_check_curve,                                       'mbedtls_ssl_check_curve',                                       \
    mbedtls_ssl_check_curve_tls_id,                                'mbedtls_ssl_check_curve_tls_id',                                \
    mbedtls_ssl_check_pending,                                     'mbedtls_ssl_check_pending',                                     \
    mbedtls_ssl_check_record,                                      'mbedtls_ssl_check_record',                                      \
    mbedtls_ssl_check_timer,                                       'mbedtls_ssl_check_timer',                                       \
    mbedtls_ssl_ciphersuite_from_id,                               'mbedtls_ssl_ciphersuite_from_id',                               \
    mbedtls_ssl_ciphersuite_from_string,                           'mbedtls_ssl_ciphersuite_from_string',                           \
    mbedtls_ssl_ciphersuite_get_cipher_key_bitlen,                 'mbedtls_ssl_ciphersuite_get_cipher_key_bitlen',                 \
    mbedtls_ssl_ciphersuite_uses_ec,                               'mbedtls_ssl_ciphersuite_uses_ec',                               \
    mbedtls_ssl_ciphersuite_uses_psk,                              'mbedtls_ssl_ciphersuite_uses_psk',                              \
    mbedtls_ssl_cipher_to_psa,                                     'mbedtls_ssl_cipher_to_psa',                                     \
    mbedtls_ssl_close_notify,                                      'mbedtls_ssl_close_notify',                                      \
    mbedtls_ssl_conf_alpn_protocols,                               'mbedtls_ssl_conf_alpn_protocols',                               \
    mbedtls_ssl_conf_authmode,                                     'mbedtls_ssl_conf_authmode',                                     \
    mbedtls_ssl_conf_ca_chain,                                     'mbedtls_ssl_conf_ca_chain',                                     \
    mbedtls_ssl_conf_cert_profile,                                 'mbedtls_ssl_conf_cert_profile',                                 \
    mbedtls_ssl_conf_cert_req_ca_list,                             'mbedtls_ssl_conf_cert_req_ca_list',                             \
    mbedtls_ssl_conf_cid,                                          'mbedtls_ssl_conf_cid',                                          \
    mbedtls_ssl_conf_ciphersuites,                                 'mbedtls_ssl_conf_ciphersuites',                                 \
    mbedtls_ssl_conf_dbg,                                          'mbedtls_ssl_conf_dbg',                                          \
    mbedtls_ssl_conf_dtls_anti_replay,                             'mbedtls_ssl_conf_dtls_anti_replay',                             \
    mbedtls_ssl_conf_dtls_badmac_limit,                            'mbedtls_ssl_conf_dtls_badmac_limit',                            \
    mbedtls_ssl_conf_dtls_cookies,                                 'mbedtls_ssl_conf_dtls_cookies',                                 \
    mbedtls_ssl_conf_encrypt_then_mac,                             'mbedtls_ssl_conf_encrypt_then_mac',                             \
    mbedtls_ssl_conf_endpoint,                                     'mbedtls_ssl_conf_endpoint',                                     \
    mbedtls_ssl_conf_extended_master_secret,                       'mbedtls_ssl_conf_extended_master_secret',                       \
    mbedtls_ssl_conf_groups,                                       'mbedtls_ssl_conf_groups',                                       \
    mbedtls_ssl_conf_handshake_timeout,                            'mbedtls_ssl_conf_handshake_timeout',                            \
    mbedtls_ssl_conf_has_static_psk,                               'mbedtls_ssl_conf_has_static_psk',                               \
    mbedtls_ssl_config_defaults,                                   'mbedtls_ssl_config_defaults',                                   \
    mbedtls_ssl_config_free,                                       'mbedtls_ssl_config_free',                                       \
    mbedtls_ssl_config_init,                                       'mbedtls_ssl_config_init',                                       \
    mbedtls_ssl_conf_legacy_renegotiation,                         'mbedtls_ssl_conf_legacy_renegotiation',                         \
    mbedtls_ssl_conf_max_frag_len,                                 'mbedtls_ssl_conf_max_frag_len',                                 \
    mbedtls_ssl_conf_new_session_tickets,                          'mbedtls_ssl_conf_new_session_tickets',                          \
    mbedtls_ssl_conf_own_cert,                                     'mbedtls_ssl_conf_own_cert',                                     \
    mbedtls_ssl_conf_preference_order,                             'mbedtls_ssl_conf_preference_order',                             \
    mbedtls_ssl_conf_psk,                                          'mbedtls_ssl_conf_psk',                                          \
    mbedtls_ssl_conf_psk_cb,                                       'mbedtls_ssl_conf_psk_cb',                                       \
    mbedtls_ssl_conf_psk_opaque,                                   'mbedtls_ssl_conf_psk_opaque',                                   \
    mbedtls_ssl_conf_read_timeout,                                 'mbedtls_ssl_conf_read_timeout',                                 \
    mbedtls_ssl_conf_renegotiation,                                'mbedtls_ssl_conf_renegotiation',                                \
    mbedtls_ssl_conf_renegotiation_enforced,                       'mbedtls_ssl_conf_renegotiation_enforced',                       \
    mbedtls_ssl_conf_renegotiation_period,                         'mbedtls_ssl_conf_renegotiation_period',                         \
    mbedtls_ssl_conf_session_cache,                                'mbedtls_ssl_conf_session_cache',                                \
    mbedtls_ssl_conf_session_tickets,                              'mbedtls_ssl_conf_session_tickets',                              \
    mbedtls_ssl_conf_session_tickets_cb,                           'mbedtls_ssl_conf_session_tickets_cb',                           \
    mbedtls_ssl_conf_sig_algs,                                     'mbedtls_ssl_conf_sig_algs',                                     \
    mbedtls_ssl_conf_sni,                                          'mbedtls_ssl_conf_sni',                                          \
    mbedtls_ssl_conf_tls13_key_exchange_modes,                     'mbedtls_ssl_conf_tls13_key_exchange_modes',                     \
    mbedtls_ssl_conf_transport,                                    'mbedtls_ssl_conf_transport',                                    \
    mbedtls_ssl_conf_verify,                                       'mbedtls_ssl_conf_verify',                                       \
    mbedtls_ssl_context_load,                                      'mbedtls_ssl_context_load',                                      \
    mbedtls_ssl_context_save,                                      'mbedtls_ssl_context_save',                                      \
    mbedtls_ssl_cookie_check,                                      'mbedtls_ssl_cookie_check',                                      \
    mbedtls_ssl_cookie_free,                                       'mbedtls_ssl_cookie_free',                                       \
    mbedtls_ssl_cookie_init,                                       'mbedtls_ssl_cookie_init',                                       \
    mbedtls_ssl_cookie_set_timeout,                                'mbedtls_ssl_cookie_set_timeout',                                \
    mbedtls_ssl_cookie_setup,                                      'mbedtls_ssl_cookie_setup',                                      \
    mbedtls_ssl_cookie_write,                                      'mbedtls_ssl_cookie_write',                                      \
    mbedtls_ssl_decrypt_buf,                                       'mbedtls_ssl_decrypt_buf',                                       \
    mbedtls_ssl_derive_keys,                                       'mbedtls_ssl_derive_keys',                                       \
    mbedtls_ssl_dtls_replay_check,                                 'mbedtls_ssl_dtls_replay_check',                                 \
    mbedtls_ssl_dtls_replay_reset,                                 'mbedtls_ssl_dtls_replay_reset',                                 \
    mbedtls_ssl_dtls_replay_update,                                'mbedtls_ssl_dtls_replay_update',                                \
    mbedtls_ssl_encrypt_buf,                                       'mbedtls_ssl_encrypt_buf',                                       \
    mbedtls_ssl_export_keying_material,                            'mbedtls_ssl_export_keying_material',                            \
    mbedtls_ssl_fetch_input,                                       'mbedtls_ssl_fetch_input',                                       \
    mbedtls_ssl_finish_handshake_msg,                              'mbedtls_ssl_finish_handshake_msg',                              \
    mbedtls_ssl_flight_free,                                       'mbedtls_ssl_flight_free',                                       \
    mbedtls_ssl_flight_transmit,                                   'mbedtls_ssl_flight_transmit',                                   \
    mbedtls_ssl_flush_output,                                      'mbedtls_ssl_flush_output',                                      \
    mbedtls_ssl_free,                                              'mbedtls_ssl_free',                                              \
    mbedtls_ssl_get_alpn_protocol,                                 'mbedtls_ssl_get_alpn_protocol',                                 \
    mbedtls_ssl_get_bytes_avail,                                   'mbedtls_ssl_get_bytes_avail',                                   \
    mbedtls_ssl_get_ciphersuite,                                   'mbedtls_ssl_get_ciphersuite',                                   \
    mbedtls_ssl_get_ciphersuite_id,                                'mbedtls_ssl_get_ciphersuite_id',                                \
    mbedtls_ssl_get_ciphersuite_id_from_ssl,                       'mbedtls_ssl_get_ciphersuite_id_from_ssl',                       \
    mbedtls_ssl_get_ciphersuite_name,                              'mbedtls_ssl_get_ciphersuite_name',                              \
    mbedtls_ssl_get_ciphersuite_sig_alg,                           'mbedtls_ssl_get_ciphersuite_sig_alg',                           \
    mbedtls_ssl_get_ciphersuite_sig_pk_alg,                        'mbedtls_ssl_get_ciphersuite_sig_pk_alg',                        \
    mbedtls_ssl_get_ciphersuite_sig_pk_psa_alg,                    'mbedtls_ssl_get_ciphersuite_sig_pk_psa_alg',                    \
    mbedtls_ssl_get_ciphersuite_sig_pk_psa_usage,                  'mbedtls_ssl_get_ciphersuite_sig_pk_psa_usage',                  \
    mbedtls_ssl_get_current_mtu,                                   'mbedtls_ssl_get_current_mtu',                                   \
    mbedtls_ssl_get_curve_name_from_tls_id,                        'mbedtls_ssl_get_curve_name_from_tls_id',                        \
    mbedtls_ssl_get_ecp_group_id_from_tls_id,                      'mbedtls_ssl_get_ecp_group_id_from_tls_id',                      \
    mbedtls_ssl_get_extension_id,                                  'mbedtls_ssl_get_extension_id',                                  \
    mbedtls_ssl_get_extension_mask,                                'mbedtls_ssl_get_extension_mask',                                \
    mbedtls_ssl_get_extension_name,                                'mbedtls_ssl_get_extension_name',                                \
    mbedtls_ssl_get_fatal_alert,                                   'mbedtls_ssl_get_fatal_alert',                                   \
    mbedtls_ssl_get_handshake_transcript,                          'mbedtls_ssl_get_handshake_transcript',                          \
    mbedtls_ssl_get_hs_msg_name,                                   'mbedtls_ssl_get_hs_msg_name',                                   \
    mbedtls_ssl_get_hs_sni,                                        'mbedtls_ssl_get_hs_sni',                                        \
    mbedtls_ssl_get_input_max_frag_len,                            'mbedtls_ssl_get_input_max_frag_len',                            \
    mbedtls_ssl_get_key_exchange_md_tls1_2,                        'mbedtls_ssl_get_key_exchange_md_tls1_2',                        \
    mbedtls_ssl_get_max_in_record_payload,                         'mbedtls_ssl_get_max_in_record_payload',                         \
    mbedtls_ssl_get_max_out_record_payload,                        'mbedtls_ssl_get_max_out_record_payload',                        \
    mbedtls_ssl_get_mode_from_ciphersuite,                         'mbedtls_ssl_get_mode_from_ciphersuite',                         \
    mbedtls_ssl_get_mode_from_transform,                           'mbedtls_ssl_get_mode_from_transform',                           \
    mbedtls_ssl_get_output_max_frag_len,                           'mbedtls_ssl_get_output_max_frag_len',                           \
    mbedtls_ssl_get_own_cid,                                       'mbedtls_ssl_get_own_cid',                                       \
    mbedtls_ssl_get_peer_cert,                                     'mbedtls_ssl_get_peer_cert',                                     \
    mbedtls_ssl_get_peer_cid,                                      'mbedtls_ssl_get_peer_cid',                                      \
    mbedtls_ssl_get_psa_curve_info_from_tls_id,                    'mbedtls_ssl_get_psa_curve_info_from_tls_id',                    \
    mbedtls_ssl_get_record_expansion,                              'mbedtls_ssl_get_record_expansion',                              \
    mbedtls_ssl_get_session,                                       'mbedtls_ssl_get_session',                                       \
    mbedtls_ssl_get_supported_group_list,                          'mbedtls_ssl_get_supported_group_list',                          \
    mbedtls_ssl_get_tls_id_from_ecp_group_id,                      'mbedtls_ssl_get_tls_id_from_ecp_group_id',                      \
    mbedtls_ssl_get_verify_result,                                 'mbedtls_ssl_get_verify_result',                                 \
    mbedtls_ssl_get_version,                                       'mbedtls_ssl_get_version',                                       \
    mbedtls_ssl_handle_message_type,                               'mbedtls_ssl_handle_message_type',                               \
    mbedtls_ssl_handle_pending_alert,                              'mbedtls_ssl_handle_pending_alert',                              \
    mbedtls_ssl_handshake,                                         'mbedtls_ssl_handshake',                                         \
    mbedtls_ssl_handshake_client_step,                             'mbedtls_ssl_handshake_client_step',                             \
    mbedtls_ssl_handshake_free,                                    'mbedtls_ssl_handshake_free',                                    \
    mbedtls_ssl_handshake_server_step,                             'mbedtls_ssl_handshake_server_step',                             \
    mbedtls_ssl_handshake_step,                                    'mbedtls_ssl_handshake_step',                                    \
    mbedtls_ssl_handshake_wrapup,                                  'mbedtls_ssl_handshake_wrapup',                                  \
    mbedtls_ssl_handshake_wrapup_free_hs_transform,                'mbedtls_ssl_handshake_wrapup_free_hs_transform',                \
    mbedtls_ssl_hash_from_md_alg,                                  'mbedtls_ssl_hash_from_md_alg',                                  \
    mbedtls_ssl_init,                                              'mbedtls_ssl_init',                                              \
    mbedtls_ssl_key_export_type_str,                               'mbedtls_ssl_key_export_type_str',                               \
    mbedtls_ssl_list_ciphersuites,                                 'mbedtls_ssl_list_ciphersuites',                                 \
    mbedtls_ssl_md_alg_from_hash,                                  'mbedtls_ssl_md_alg_from_hash',                                  \
    mbedtls_ssl_named_group_to_str,                                'mbedtls_ssl_named_group_to_str',                                \
    mbedtls_ssl_optimize_checksum,                                 'mbedtls_ssl_optimize_checksum',                                 \
    mbedtls_ssl_parse_alpn_ext,                                    'mbedtls_ssl_parse_alpn_ext',                                    \
    mbedtls_ssl_parse_certificate,                                 'mbedtls_ssl_parse_certificate',                                 \
    mbedtls_ssl_parse_change_cipher_spec,                          'mbedtls_ssl_parse_change_cipher_spec',                          \
    mbedtls_ssl_parse_finished,                                    'mbedtls_ssl_parse_finished',                                    \
    mbedtls_ssl_parse_server_name_ext,                             'mbedtls_ssl_parse_server_name_ext',                             \
    mbedtls_ssl_parse_sig_alg_ext,                                 'mbedtls_ssl_parse_sig_alg_ext',                                 \
    mbedtls_ssl_pend_fatal_alert,                                  'mbedtls_ssl_pend_fatal_alert',                                  \
    mbedtls_ssl_pk_sig_alg_from_sig,                               'mbedtls_ssl_pk_sig_alg_from_sig',                               \
    mbedtls_ssl_prepare_handshake_record,                          'mbedtls_ssl_prepare_handshake_record',                          \
    mbedtls_ssl_print_extension,                                   'mbedtls_ssl_print_extension',                                   \
    mbedtls_ssl_print_extensions,                                  'mbedtls_ssl_print_extensions',                                  \
    mbedtls_ssl_print_ticket_flags,                                'mbedtls_ssl_print_ticket_flags',                                \
    mbedtls_ssl_protocol_version_str,                              'mbedtls_ssl_protocol_version_str',                              \
    mbedtls_ssl_read,                                              'mbedtls_ssl_read',                                              \
    mbedtls_ssl_read_record,                                       'mbedtls_ssl_read_record',                                       \
    mbedtls_ssl_read_version,                                      'mbedtls_ssl_read_version',                                      \
    mbedtls_ssl_recv_flight_completed,                             'mbedtls_ssl_recv_flight_completed',                             \
    mbedtls_ssl_renegotiate,                                       'mbedtls_ssl_renegotiate',                                       \
    mbedtls_ssl_resend,                                            'mbedtls_ssl_resend',                                            \
    mbedtls_ssl_resend_hello_request,                              'mbedtls_ssl_resend_hello_request',                              \
    mbedtls_ssl_reset_checksum,                                    'mbedtls_ssl_reset_checksum',                                    \
    mbedtls_ssl_reset_in_pointers,                                 'mbedtls_ssl_reset_in_pointers',                                 \
    mbedtls_ssl_reset_out_pointers,                                'mbedtls_ssl_reset_out_pointers',                                \
    mbedtls_ssl_reset_transcript_for_hrr,                          'mbedtls_ssl_reset_transcript_for_hrr',                          \
    mbedtls_ssl_send_alert_message,                                'mbedtls_ssl_send_alert_message',                                \
    mbedtls_ssl_send_fatal_handshake_failure,                      'mbedtls_ssl_send_fatal_handshake_failure',                      \
    mbedtls_ssl_send_flight_completed,                             'mbedtls_ssl_send_flight_completed',                             \
    mbedtls_ssl_session_copy,                                      'mbedtls_ssl_session_copy',                                      \
    mbedtls_ssl_session_free,                                      'mbedtls_ssl_session_free',                                      \
    mbedtls_ssl_session_init,                                      'mbedtls_ssl_session_init',                                      \
    mbedtls_ssl_session_load,                                      'mbedtls_ssl_session_load',                                      \
    mbedtls_ssl_session_reset,                                     'mbedtls_ssl_session_reset',                                     \
    mbedtls_ssl_session_reset_int,                                 'mbedtls_ssl_session_reset_int',                                 \
    mbedtls_ssl_session_reset_msg_layer,                           'mbedtls_ssl_session_reset_msg_layer',                           \
    mbedtls_ssl_session_save,                                      'mbedtls_ssl_session_save',                                      \
    mbedtls_ssl_session_set_hostname,                              'mbedtls_ssl_session_set_hostname',                              \
    mbedtls_ssl_set_bio,                                           'mbedtls_ssl_set_bio',                                           \
    mbedtls_ssl_set_calc_verify_md,                                'mbedtls_ssl_set_calc_verify_md',                                \
    mbedtls_ssl_set_cid,                                           'mbedtls_ssl_set_cid',                                           \
    mbedtls_ssl_set_client_transport_id,                           'mbedtls_ssl_set_client_transport_id',                           \
    mbedtls_ssl_set_datagram_packing,                              'mbedtls_ssl_set_datagram_packing',                              \
    mbedtls_ssl_set_export_keys_cb,                                'mbedtls_ssl_set_export_keys_cb',                                \
    mbedtls_ssl_set_hostname,                                      'mbedtls_ssl_set_hostname',                                      \
    mbedtls_ssl_set_hs_authmode,                                   'mbedtls_ssl_set_hs_authmode',                                   \
    mbedtls_ssl_set_hs_ca_chain,                                   'mbedtls_ssl_set_hs_ca_chain',                                   \
    mbedtls_ssl_set_hs_dn_hints,                                   'mbedtls_ssl_set_hs_dn_hints',                                   \
    mbedtls_ssl_set_hs_own_cert,                                   'mbedtls_ssl_set_hs_own_cert',                                   \
    mbedtls_ssl_set_hs_psk,                                        'mbedtls_ssl_set_hs_psk',                                        \
    mbedtls_ssl_set_hs_psk_opaque,                                 'mbedtls_ssl_set_hs_psk_opaque',                                 \
    mbedtls_ssl_set_inbound_transform,                             'mbedtls_ssl_set_inbound_transform',                             \
    mbedtls_ssl_set_mtu,                                           'mbedtls_ssl_set_mtu',                                           \
    mbedtls_ssl_set_outbound_transform,                            'mbedtls_ssl_set_outbound_transform',                            \
    mbedtls_ssl_set_session,                                       'mbedtls_ssl_set_session',                                       \
    mbedtls_ssl_set_timer,                                         'mbedtls_ssl_set_timer',                                         \
    mbedtls_ssl_set_timer_cb,                                      'mbedtls_ssl_set_timer_cb',                                      \
    mbedtls_ssl_setup,                                             'mbedtls_ssl_setup',                                             \
    mbedtls_ssl_set_verify,                                        'mbedtls_ssl_set_verify',                                        \
    mbedtls_ssl_sig_alg_to_str,                                    'mbedtls_ssl_sig_alg_to_str',                                    \
    mbedtls_ssl_sig_from_pk,                                       'mbedtls_ssl_sig_from_pk',                                       \
    mbedtls_ssl_sig_from_pk_alg,                                   'mbedtls_ssl_sig_from_pk_alg',                                   \
    mbedtls_ssl_start_handshake_msg,                               'mbedtls_ssl_start_handshake_msg',                               \
    mbedtls_ssl_start_renegotiation,                               'mbedtls_ssl_start_renegotiation',                               \
    mbedtls_ssl_states_str,                                        'mbedtls_ssl_states_str',                                        \
    mbedtls_ssl_ticket_free,                                       'mbedtls_ssl_ticket_free',                                       \
    mbedtls_ssl_ticket_init,                                       'mbedtls_ssl_ticket_init',                                       \
    mbedtls_ssl_ticket_parse,                                      'mbedtls_ssl_ticket_parse',                                      \
    mbedtls_ssl_ticket_rotate,                                     'mbedtls_ssl_ticket_rotate',                                     \
    mbedtls_ssl_ticket_setup,                                      'mbedtls_ssl_ticket_setup',                                      \
    mbedtls_ssl_ticket_write,                                      'mbedtls_ssl_ticket_write',                                      \
    mbedtls_ssl_tls12_get_preferred_hash_for_sig_alg,              'mbedtls_ssl_tls12_get_preferred_hash_for_sig_alg',              \
    mbedtls_ssl_tls12_write_client_hello_exts,                     'mbedtls_ssl_tls12_write_client_hello_exts',                     \
    mbedtls_ssl_tls13_calculate_verify_data,                       'mbedtls_ssl_tls13_calculate_verify_data',                       \
    mbedtls_ssl_tls13_check_received_extension,                    'mbedtls_ssl_tls13_check_received_extension',                    \
    mbedtls_ssl_tls13_check_sig_alg_cert_key_match,                'mbedtls_ssl_tls13_check_sig_alg_cert_key_match',                \
    mbedtls_ssl_tls13_compute_application_transform,               'mbedtls_ssl_tls13_compute_application_transform',               \
    mbedtls_ssl_tls13_compute_handshake_transform,                 'mbedtls_ssl_tls13_compute_handshake_transform',                 \
    mbedtls_ssl_tls13_compute_resumption_master_secret,            'mbedtls_ssl_tls13_compute_resumption_master_secret',            \
    mbedtls_ssl_tls13_create_psk_binder,                           'mbedtls_ssl_tls13_create_psk_binder',                           \
    mbedtls_ssl_tls13_derive_application_secrets,                  'mbedtls_ssl_tls13_derive_application_secrets',                  \
    mbedtls_ssl_tls13_derive_early_secrets,                        'mbedtls_ssl_tls13_derive_early_secrets',                        \
    mbedtls_ssl_tls13_derive_handshake_secrets,                    'mbedtls_ssl_tls13_derive_handshake_secrets',                    \
    mbedtls_ssl_tls13_derive_resumption_master_secret,             'mbedtls_ssl_tls13_derive_resumption_master_secret',             \
    mbedtls_ssl_tls13_derive_secret,                               'mbedtls_ssl_tls13_derive_secret',                               \
    mbedtls_ssl_tls13_evolve_secret,                               'mbedtls_ssl_tls13_evolve_secret',                               \
    mbedtls_ssl_tls13_exporter,                                    'mbedtls_ssl_tls13_exporter',                                    \
    mbedtls_ssl_tls13_export_handshake_psk,                        'mbedtls_ssl_tls13_export_handshake_psk',                        \
    mbedtls_ssl_tls13_fetch_handshake_msg,                         'mbedtls_ssl_tls13_fetch_handshake_msg',                         \
    mbedtls_ssl_tls13_finalize_client_hello,                       'mbedtls_ssl_tls13_finalize_client_hello',                       \
    mbedtls_ssl_tls13_generate_and_write_xxdh_key_exchange,        'mbedtls_ssl_tls13_generate_and_write_xxdh_key_exchange',        \
    mbedtls_ssl_tls13_handshake_client_step,                       'mbedtls_ssl_tls13_handshake_client_step',                       \
    mbedtls_ssl_tls13_handshake_server_step,                       'mbedtls_ssl_tls13_handshake_server_step',                       \
    mbedtls_ssl_tls13_handshake_wrapup,                            'mbedtls_ssl_tls13_handshake_wrapup',                            \
    mbedtls_ssl_tls13_hkdf_expand_label,                           'mbedtls_ssl_tls13_hkdf_expand_label',                           \
    mbedtls_ssl_tls13_is_supported_versions_ext_present_in_exts,   'mbedtls_ssl_tls13_is_supported_versions_ext_present_in_exts',   \
    mbedtls_ssl_tls13_key_schedule_stage_early,                    'mbedtls_ssl_tls13_key_schedule_stage_early',                    \
    mbedtls_ssl_tls13_make_traffic_keys,                           'mbedtls_ssl_tls13_make_traffic_keys',                           \
    mbedtls_ssl_tls13_populate_transform,                          'mbedtls_ssl_tls13_populate_transform',                          \
    mbedtls_ssl_tls13_process_certificate,                         'mbedtls_ssl_tls13_process_certificate',                         \
    mbedtls_ssl_tls13_process_certificate_verify,                  'mbedtls_ssl_tls13_process_certificate_verify',                  \
    mbedtls_ssl_tls13_process_finished_message,                    'mbedtls_ssl_tls13_process_finished_message',                    \
    mbedtls_ssl_tls13_read_public_xxdhe_share,                     'mbedtls_ssl_tls13_read_public_xxdhe_share',                     \
    mbedtls_ssl_tls13_write_binders_of_pre_shared_key_ext,         'mbedtls_ssl_tls13_write_binders_of_pre_shared_key_ext',         \
    mbedtls_ssl_tls13_write_certificate,                           'mbedtls_ssl_tls13_write_certificate',                           \
    mbedtls_ssl_tls13_write_certificate_verify,                    'mbedtls_ssl_tls13_write_certificate_verify',                    \
    mbedtls_ssl_tls13_write_change_cipher_spec,                    'mbedtls_ssl_tls13_write_change_cipher_spec',                    \
    mbedtls_ssl_tls13_write_client_hello_exts,                     'mbedtls_ssl_tls13_write_client_hello_exts',                     \
    mbedtls_ssl_tls13_write_finished_message,                      'mbedtls_ssl_tls13_write_finished_message',                      \
    mbedtls_ssl_tls13_write_identities_of_pre_shared_key_ext,      'mbedtls_ssl_tls13_write_identities_of_pre_shared_key_ext',      \
    mbedtls_ssl_tls_prf,                                           'mbedtls_ssl_tls_prf',                                           \
    mbedtls_ssl_transform_free,                                    'mbedtls_ssl_transform_free',                                    \
    mbedtls_ssl_transform_init,                                    'mbedtls_ssl_transform_init',                                    \
    mbedtls_ssl_update_handshake_status,                           'mbedtls_ssl_update_handshake_status',                           \
    mbedtls_ssl_update_in_pointers,                                'mbedtls_ssl_update_in_pointers',                                \
    mbedtls_ssl_update_out_pointers,                               'mbedtls_ssl_update_out_pointers',                               \
    mbedtls_ssl_validate_ciphersuite,                              'mbedtls_ssl_validate_ciphersuite',                              \
    mbedtls_ssl_verify_certificate,                                'mbedtls_ssl_verify_certificate',                                \
    mbedtls_ssl_write,                                             'mbedtls_ssl_write',                                             \
    mbedtls_ssl_write_alpn_ext,                                    'mbedtls_ssl_write_alpn_ext',                                    \
    mbedtls_ssl_write_certificate,                                 'mbedtls_ssl_write_certificate',                                 \
    mbedtls_ssl_write_change_cipher_spec,                          'mbedtls_ssl_write_change_cipher_spec',                          \
    mbedtls_ssl_write_client_hello,                                'mbedtls_ssl_write_client_hello',                                \
    mbedtls_ssl_write_finished,                                    'mbedtls_ssl_write_finished',                                    \
    mbedtls_ssl_write_handshake_msg_ext,                           'mbedtls_ssl_write_handshake_msg_ext',                           \
    mbedtls_ssl_write_record,                                      'mbedtls_ssl_write_record',                                      \
    mbedtls_ssl_write_sig_alg_ext,                                 'mbedtls_ssl_write_sig_alg_ext',                                 \
    mbedtls_ssl_write_version,                                     'mbedtls_ssl_write_version',                                     \
    mbedtls_strerror,                                              'mbedtls_strerror',                                              \
    mbedtls_tls_prf_types_str,                                     'mbedtls_tls_prf_types_str',                                     \
    mbedtls_to_psa_error,                                          'mbedtls_to_psa_error',                                          \
    mbedtls_version_check_feature,                                 'mbedtls_version_check_feature',                                 \
    mbedtls_version_get_number,                                    'mbedtls_version_get_number',                                    \
    mbedtls_version_get_string,                                    'mbedtls_version_get_string',                                    \
    mbedtls_version_get_string_full,                               'mbedtls_version_get_string_full',                               \
    mbedtls_x509_crl_free,                                         'mbedtls_x509_crl_free',                                         \
    mbedtls_x509_crl_info,                                         'mbedtls_x509_crl_info',                                         \
    mbedtls_x509_crl_init,                                         'mbedtls_x509_crl_init',                                         \
    mbedtls_x509_crl_parse,                                        'mbedtls_x509_crl_parse',                                        \
    mbedtls_x509_crl_parse_der,                                    'mbedtls_x509_crl_parse_der',                                    \
    mbedtls_x509_crt_check_extended_key_usage,                     'mbedtls_x509_crt_check_extended_key_usage',                     \
    mbedtls_x509_crt_check_key_usage,                              'mbedtls_x509_crt_check_key_usage',                              \
    mbedtls_x509_crt_free,                                         'mbedtls_x509_crt_free',                                         \
    mbedtls_x509_crt_get_ca_istrue,                                'mbedtls_x509_crt_get_ca_istrue',                                \
    mbedtls_x509_crt_info,                                         'mbedtls_x509_crt_info',                                         \
    mbedtls_x509_crt_init,                                         'mbedtls_x509_crt_init',                                         \
    mbedtls_x509_crt_is_revoked,                                   'mbedtls_x509_crt_is_revoked',                                   \
    mbedtls_x509_crt_parse,                                        'mbedtls_x509_crt_parse',                                        \
    mbedtls_x509_crt_parse_cn_inet_pton,                           'mbedtls_x509_crt_parse_cn_inet_pton',                           \
    mbedtls_x509_crt_parse_der,                                    'mbedtls_x509_crt_parse_der',                                    \
    mbedtls_x509_crt_parse_der_nocopy,                             'mbedtls_x509_crt_parse_der_nocopy',                             \
    mbedtls_x509_crt_parse_der_with_ext_cb,                        'mbedtls_x509_crt_parse_der_with_ext_cb',                        \
    mbedtls_x509_crt_verify,                                       'mbedtls_x509_crt_verify',                                       \
    mbedtls_x509_crt_verify_info,                                  'mbedtls_x509_crt_verify_info',                                  \
    mbedtls_x509_crt_verify_restartable,                           'mbedtls_x509_crt_verify_restartable',                           \
    mbedtls_x509_crt_verify_with_profile,                          'mbedtls_x509_crt_verify_with_profile',                          \
    mbedtls_x509_csr_free,                                         'mbedtls_x509_csr_free',                                         \
    mbedtls_x509_csr_info,                                         'mbedtls_x509_csr_info',                                         \
    mbedtls_x509_csr_init,                                         'mbedtls_x509_csr_init',                                         \
    mbedtls_x509_csr_parse,                                        'mbedtls_x509_csr_parse',                                        \
    mbedtls_x509_csr_parse_der,                                    'mbedtls_x509_csr_parse_der',                                    \
    mbedtls_x509_csr_parse_der_with_ext_cb,                        'mbedtls_x509_csr_parse_der_with_ext_cb',                        \
    mbedtls_x509_dn_gets,                                          'mbedtls_x509_dn_gets',                                          \
    mbedtls_x509_free_subject_alt_name,                            'mbedtls_x509_free_subject_alt_name',                            \
    mbedtls_x509_get_alg,                                          'mbedtls_x509_get_alg',                                          \
    mbedtls_x509_get_alg_null,                                     'mbedtls_x509_get_alg_null',                                     \
    mbedtls_x509_get_ext,                                          'mbedtls_x509_get_ext',                                          \
    mbedtls_x509_get_key_usage,                                    'mbedtls_x509_get_key_usage',                                    \
    mbedtls_x509_get_name,                                         'mbedtls_x509_get_name',                                         \
    mbedtls_x509_get_ns_cert_type,                                 'mbedtls_x509_get_ns_cert_type',                                 \
    mbedtls_x509_get_rsassa_pss_params,                            'mbedtls_x509_get_rsassa_pss_params',                            \
    mbedtls_x509_get_serial,                                       'mbedtls_x509_get_serial',                                       \
    mbedtls_x509_get_sig,                                          'mbedtls_x509_get_sig',                                          \
    mbedtls_x509_get_sig_alg,                                      'mbedtls_x509_get_sig_alg',                                      \
    mbedtls_x509_get_subject_alt_name,                             'mbedtls_x509_get_subject_alt_name',                             \
    mbedtls_x509_get_subject_alt_name_ext,                         'mbedtls_x509_get_subject_alt_name_ext',                         \
    mbedtls_x509_get_time,                                         'mbedtls_x509_get_time',                                         \
    mbedtls_x509_info_cert_type,                                   'mbedtls_x509_info_cert_type',                                   \
    mbedtls_x509_info_key_usage,                                   'mbedtls_x509_info_key_usage',                                   \
    mbedtls_x509_info_subject_alt_name,                            'mbedtls_x509_info_subject_alt_name',                            \
    mbedtls_x509_key_size_helper,                                  'mbedtls_x509_key_size_helper',                                  \
    mbedtls_x509_oid_get_attr_short_name,                          'mbedtls_x509_oid_get_attr_short_name',                          \
    mbedtls_x509_oid_get_certificate_policies,                     'mbedtls_x509_oid_get_certificate_policies',                     \
    mbedtls_x509_oid_get_extended_key_usage,                       'mbedtls_x509_oid_get_extended_key_usage',                       \
    mbedtls_x509_oid_get_md_alg,                                   'mbedtls_x509_oid_get_md_alg',                                   \
    mbedtls_x509_oid_get_oid_by_sig_alg,                           'mbedtls_x509_oid_get_oid_by_sig_alg',                           \
    mbedtls_x509_oid_get_sig_alg,                                  'mbedtls_x509_oid_get_sig_alg',                                  \
    mbedtls_x509_oid_get_sig_alg_desc,                             'mbedtls_x509_oid_get_sig_alg_desc',                             \
    mbedtls_x509_oid_get_x509_ext_type,                            'mbedtls_x509_oid_get_x509_ext_type',                            \
    mbedtls_x509_parse_subject_alt_name,                           'mbedtls_x509_parse_subject_alt_name',                           \
    mbedtls_x509_pk_type_as_string,                                'mbedtls_x509_pk_type_as_string',                                \
    mbedtls_x509_serial_gets,                                      'mbedtls_x509_serial_gets',                                      \
    mbedtls_x509_set_extension,                                    'mbedtls_x509_set_extension',                                    \
    mbedtls_x509_sig_alg_gets,                                     'mbedtls_x509_sig_alg_gets',                                     \
    mbedtls_x509_string_to_names,                                  'mbedtls_x509_string_to_names',                                  \
    mbedtls_x509_time_cmp,                                         'mbedtls_x509_time_cmp',                                         \
    mbedtls_x509_time_gmtime,                                      'mbedtls_x509_time_gmtime',                                      \
    mbedtls_x509_time_is_future,                                   'mbedtls_x509_time_is_future',                                   \
    mbedtls_x509_time_is_past,                                     'mbedtls_x509_time_is_past',                                     \
    mbedtls_x509write_crt_der,                                     'mbedtls_x509write_crt_der',                                     \
    mbedtls_x509write_crt_free,                                    'mbedtls_x509write_crt_free',                                    \
    mbedtls_x509write_crt_init,                                    'mbedtls_x509write_crt_init',                                    \
    mbedtls_x509write_crt_pem,                                     'mbedtls_x509write_crt_pem',                                     \
    mbedtls_x509write_crt_set_authority_key_identifier,            'mbedtls_x509write_crt_set_authority_key_identifier',            \
    mbedtls_x509write_crt_set_basic_constraints,                   'mbedtls_x509write_crt_set_basic_constraints',                   \
    mbedtls_x509write_crt_set_extension,                           'mbedtls_x509write_crt_set_extension',                           \
    mbedtls_x509write_crt_set_ext_key_usage,                       'mbedtls_x509write_crt_set_ext_key_usage',                       \
    mbedtls_x509write_crt_set_issuer_key,                          'mbedtls_x509write_crt_set_issuer_key',                          \
    mbedtls_x509write_crt_set_issuer_name,                         'mbedtls_x509write_crt_set_issuer_name',                         \
    mbedtls_x509write_crt_set_key_usage,                           'mbedtls_x509write_crt_set_key_usage',                           \
    mbedtls_x509write_crt_set_md_alg,                              'mbedtls_x509write_crt_set_md_alg',                              \
    mbedtls_x509write_crt_set_ns_cert_type,                        'mbedtls_x509write_crt_set_ns_cert_type',                        \
    mbedtls_x509write_crt_set_serial_raw,                          'mbedtls_x509write_crt_set_serial_raw',                          \
    mbedtls_x509write_crt_set_subject_alternative_name,            'mbedtls_x509write_crt_set_subject_alternative_name',            \
    mbedtls_x509write_crt_set_subject_key,                         'mbedtls_x509write_crt_set_subject_key',                         \
    mbedtls_x509write_crt_set_subject_key_identifier,              'mbedtls_x509write_crt_set_subject_key_identifier',              \
    mbedtls_x509write_crt_set_subject_name,                        'mbedtls_x509write_crt_set_subject_name',                        \
    mbedtls_x509write_crt_set_validity,                            'mbedtls_x509write_crt_set_validity',                            \
    mbedtls_x509write_crt_set_version,                             'mbedtls_x509write_crt_set_version',                             \
    mbedtls_x509write_csr_der,                                     'mbedtls_x509write_csr_der',                                     \
    mbedtls_x509write_csr_free,                                    'mbedtls_x509write_csr_free',                                    \
    mbedtls_x509write_csr_init,                                    'mbedtls_x509write_csr_init',                                    \
    mbedtls_x509write_csr_pem,                                     'mbedtls_x509write_csr_pem',                                     \
    mbedtls_x509write_csr_set_extension,                           'mbedtls_x509write_csr_set_extension',                           \
    mbedtls_x509write_csr_set_key,                                 'mbedtls_x509write_csr_set_key',                                 \
    mbedtls_x509write_csr_set_key_usage,                           'mbedtls_x509write_csr_set_key_usage',                           \
    mbedtls_x509write_csr_set_md_alg,                              'mbedtls_x509write_csr_set_md_alg',                              \
    mbedtls_x509write_csr_set_ns_cert_type,                        'mbedtls_x509write_csr_set_ns_cert_type',                        \
    mbedtls_x509write_csr_set_subject_alternative_name,            'mbedtls_x509write_csr_set_subject_alternative_name',            \
    mbedtls_x509write_csr_set_subject_name,                        'mbedtls_x509write_csr_set_subject_name',                        \
    mbedtls_x509_write_extensions,                                 'mbedtls_x509_write_extensions',                                 \
    mbedtls_x509_write_names,                                      'mbedtls_x509_write_names',                                      \
    mbedtls_x509_write_set_san_common,                             'mbedtls_x509_write_set_san_common',                             \
    mbedtls_x509_write_sig,                                        'mbedtls_x509_write_sig',                                        \
    mbedtls_zeroize_and_free,                                      'mbedtls_zeroize_and_free',                                      \
    psa_aead_abort,                                                'psa_aead_abort',                                                \
    psa_aead_decrypt,                                              'psa_aead_decrypt',                                              \
    psa_aead_decrypt_setup,                                        'psa_aead_decrypt_setup',                                        \
    psa_aead_encrypt,                                              'psa_aead_encrypt',                                              \
    psa_aead_encrypt_setup,                                        'psa_aead_encrypt_setup',                                        \
    psa_aead_finish,                                               'psa_aead_finish',                                               \
    psa_aead_generate_nonce,                                       'psa_aead_generate_nonce',                                       \
    psa_aead_set_lengths,                                          'psa_aead_set_lengths',                                          \
    psa_aead_set_nonce,                                            'psa_aead_set_nonce',                                            \
    psa_aead_update,                                               'psa_aead_update',                                               \
    psa_aead_update_ad,                                            'psa_aead_update_ad',                                            \
    psa_aead_verify,                                               'psa_aead_verify',                                               \
    psa_allocate_buffer_to_slot,                                   'psa_allocate_buffer_to_slot',                                   \
    psa_asymmetric_decrypt,                                        'psa_asymmetric_decrypt',                                        \
    psa_asymmetric_encrypt,                                        'psa_asymmetric_encrypt',                                        \
    psa_can_do_hash,                                               'psa_can_do_hash',                                               \
    psa_cipher_abort,                                              'psa_cipher_abort',                                              \
    psa_cipher_decrypt,                                            'psa_cipher_decrypt',                                            \
    psa_cipher_decrypt_setup,                                      'psa_cipher_decrypt_setup',                                      \
    psa_cipher_encrypt,                                            'psa_cipher_encrypt',                                            \
    psa_cipher_encrypt_setup,                                      'psa_cipher_encrypt_setup',                                      \
    psa_cipher_finish,                                             'psa_cipher_finish',                                             \
    psa_cipher_generate_iv,                                        'psa_cipher_generate_iv',                                        \
    psa_cipher_set_iv,                                             'psa_cipher_set_iv',                                             \
    psa_cipher_update,                                             'psa_cipher_update',                                             \
    psa_copy_key,                                                  'psa_copy_key',                                                  \
    psa_copy_key_material_into_slot,                               'psa_copy_key_material_into_slot',                               \
    psa_crypto_driver_pake_get_cipher_suite,                       'psa_crypto_driver_pake_get_cipher_suite',                       \
    psa_crypto_driver_pake_get_password,                           'psa_crypto_driver_pake_get_password',                           \
    psa_crypto_driver_pake_get_password_len,                       'psa_crypto_driver_pake_get_password_len',                       \
    psa_crypto_driver_pake_get_peer,                               'psa_crypto_driver_pake_get_peer',                               \
    psa_crypto_driver_pake_get_peer_len,                           'psa_crypto_driver_pake_get_peer_len',                           \
    psa_crypto_driver_pake_get_user,                               'psa_crypto_driver_pake_get_user',                               \
    psa_crypto_driver_pake_get_user_len,                           'psa_crypto_driver_pake_get_user_len',                           \
    psa_crypto_init,                                               'psa_crypto_init',                                               \
    psa_crypto_local_input_alloc,                                  'psa_crypto_local_input_alloc',                                  \
    psa_crypto_local_input_free,                                   'psa_crypto_local_input_free',                                   \
    psa_crypto_local_output_alloc,                                 'psa_crypto_local_output_alloc',                                 \
    psa_crypto_local_output_free,                                  'psa_crypto_local_output_free',                                  \
    psa_custom_key_parameters_are_default,                         'psa_custom_key_parameters_are_default',                         \
    psa_destroy_key,                                               'psa_destroy_key',                                               \
    psa_driver_wrapper_export_public_key,                          'psa_driver_wrapper_export_public_key',                          \
    psa_driver_wrapper_get_builtin_key,                            'psa_driver_wrapper_get_builtin_key',                            \
    psa_driver_wrapper_get_key_buffer_size,                        'psa_driver_wrapper_get_key_buffer_size',                        \
    psa_export_key,                                                'psa_export_key',                                                \
    psa_export_key_internal,                                       'psa_export_key_internal',                                       \
    psa_export_public_key,                                         'psa_export_public_key',                                         \
    psa_export_public_key_internal,                                'psa_export_public_key_internal',                                \
    psa_export_public_key_iop_abort,                               'psa_export_public_key_iop_abort',                               \
    psa_export_public_key_iop_complete,                            'psa_export_public_key_iop_complete',                            \
    psa_export_public_key_iop_get_num_ops,                         'psa_export_public_key_iop_get_num_ops',                         \
    psa_export_public_key_iop_setup,                               'psa_export_public_key_iop_setup',                               \
    psa_free_key_slot,                                             'psa_free_key_slot',                                             \
    psa_generate_key,                                              'psa_generate_key',                                              \
    psa_generate_key_custom,                                       'psa_generate_key_custom',                                       \
    psa_generate_key_internal,                                     'psa_generate_key_internal',                                     \
    psa_generate_key_iop_abort,                                    'psa_generate_key_iop_abort',                                    \
    psa_generate_key_iop_complete,                                 'psa_generate_key_iop_complete',                                 \
    psa_generate_key_iop_get_num_ops,                              'psa_generate_key_iop_get_num_ops',                              \
    psa_generate_key_iop_setup,                                    'psa_generate_key_iop_setup',                                    \
    psa_generate_random,                                           'psa_generate_random',                                           \
    psa_generic_status_to_mbedtls,                                 'psa_generic_status_to_mbedtls',                                 \
    psa_get_and_lock_key_slot,                                     'psa_get_and_lock_key_slot',                                     \
    psa_get_key_attributes,                                        'psa_get_key_attributes',                                        \
    psa_hash_abort,                                                'psa_hash_abort',                                                \
    psa_hash_clone,                                                'psa_hash_clone',                                                \
    psa_hash_compare,                                              'psa_hash_compare',                                              \
    psa_hash_compute,                                              'psa_hash_compute',                                              \
    psa_hash_finish,                                               'psa_hash_finish',                                               \
    psa_hash_setup,                                                'psa_hash_setup',                                                \
    psa_hash_update,                                               'psa_hash_update',                                               \
    psa_hash_verify,                                               'psa_hash_verify',                                               \
    psa_import_key,                                                'psa_import_key',                                                \
    psa_import_key_into_slot,                                      'psa_import_key_into_slot',                                      \
    psa_initialize_key_slots,                                      'psa_initialize_key_slots',                                      \
    psa_interruptible_get_max_ops,                                 'psa_interruptible_get_max_ops',                                 \
    psa_interruptible_set_max_ops,                                 'psa_interruptible_set_max_ops',                                 \
    psa_is_ready_for_cipher,                                       'psa_is_ready_for_cipher',                                       \
    psa_key_agreement,                                             'psa_key_agreement',                                             \
    psa_key_agreement_iop_abort,                                   'psa_key_agreement_iop_abort',                                   \
    psa_key_agreement_iop_complete,                                'psa_key_agreement_iop_complete',                                \
    psa_key_agreement_iop_get_num_ops,                             'psa_key_agreement_iop_get_num_ops',                             \
    psa_key_agreement_iop_setup,                                   'psa_key_agreement_iop_setup',                                   \
    psa_key_agreement_raw_builtin,                                 'psa_key_agreement_raw_builtin',                                 \
    psa_key_derivation_abort,                                      'psa_key_derivation_abort',                                      \
    psa_key_derivation_get_capacity,                               'psa_key_derivation_get_capacity',                               \
    psa_key_derivation_input_bytes,                                'psa_key_derivation_input_bytes',                                \
    psa_key_derivation_input_integer,                              'psa_key_derivation_input_integer',                              \
    psa_key_derivation_input_key,                                  'psa_key_derivation_input_key',                                  \
    psa_key_derivation_key_agreement,                              'psa_key_derivation_key_agreement',                              \
    psa_key_derivation_output_bytes,                               'psa_key_derivation_output_bytes',                               \
    psa_key_derivation_output_key,                                 'psa_key_derivation_output_key',                                 \
    psa_key_derivation_output_key_custom,                          'psa_key_derivation_output_key_custom',                          \
    psa_key_derivation_set_capacity,                               'psa_key_derivation_set_capacity',                               \
    psa_key_derivation_setup,                                      'psa_key_derivation_setup',                                      \
    psa_key_derivation_verify_bytes,                               'psa_key_derivation_verify_bytes',                               \
    psa_key_derivation_verify_key,                                 'psa_key_derivation_verify_key',                                 \
    psa_mac_abort,                                                 'psa_mac_abort',                                                 \
    psa_mac_compute,                                               'psa_mac_compute',                                               \
    psa_mac_sign_finish,                                           'psa_mac_sign_finish',                                           \
    psa_mac_sign_setup,                                            'psa_mac_sign_setup',                                            \
    psa_mac_update,                                                'psa_mac_update',                                                \
    psa_mac_verify,                                                'psa_mac_verify',                                                \
    psa_mac_verify_finish,                                         'psa_mac_verify_finish',                                         \
    psa_mac_verify_setup,                                          'psa_mac_verify_setup',                                          \
    psa_pake_abort,                                                'psa_pake_abort',                                                \
    psa_pake_get_shared_key,                                       'psa_pake_get_shared_key',                                       \
    psa_pake_input,                                                'psa_pake_input',                                                \
    psa_pake_output,                                               'psa_pake_output',                                               \
    psa_pake_set_context,                                          'psa_pake_set_context',                                          \
    psa_pake_set_peer,                                             'psa_pake_set_peer',                                             \
    psa_pake_set_role,                                             'psa_pake_set_role',                                             \
    psa_pake_setup,                                                'psa_pake_setup',                                                \
    psa_pake_set_user,                                             'psa_pake_set_user',                                             \
    psa_pk_status_to_mbedtls,                                      'psa_pk_status_to_mbedtls',                                      \
    psa_purge_key,                                                 'psa_purge_key',                                                 \
    psa_random_deplete,                                            'psa_random_deplete',                                            \
    psa_random_reseed,                                             'psa_random_reseed',                                             \
    psa_random_set_prediction_resistance,                          'psa_random_set_prediction_resistance',                          \
    psa_raw_key_agreement,                                         'psa_raw_key_agreement',                                         \
    psa_remove_key_data_from_memory,                               'psa_remove_key_data_from_memory',                               \
    psa_reserve_free_key_slot,                                     'psa_reserve_free_key_slot',                                     \
    psa_reset_key_attributes,                                      'psa_reset_key_attributes',                                      \
    psa_sign_hash,                                                 'psa_sign_hash',                                                 \
    psa_sign_hash_abort,                                           'psa_sign_hash_abort',                                           \
    psa_sign_hash_builtin,                                         'psa_sign_hash_builtin',                                         \
    psa_sign_hash_complete,                                        'psa_sign_hash_complete',                                        \
    psa_sign_hash_get_num_ops,                                     'psa_sign_hash_get_num_ops',                                     \
    psa_sign_hash_start,                                           'psa_sign_hash_start',                                           \
    psa_sign_message,                                              'psa_sign_message',                                              \
    psa_sign_message_builtin,                                      'psa_sign_message_builtin',                                      \
    psa_status_to_mbedtls,                                         'psa_status_to_mbedtls',                                         \
    psa_unregister_read,                                           'psa_unregister_read',                                           \
    psa_unregister_read_under_mutex,                               'psa_unregister_read_under_mutex',                               \
    psa_validate_key_persistence,                                  'psa_validate_key_persistence',                                  \
    psa_validate_unstructured_key_bit_size,                        'psa_validate_unstructured_key_bit_size',                        \
    psa_verify_hash,                                               'psa_verify_hash',                                               \
    psa_verify_hash_abort,                                         'psa_verify_hash_abort',                                         \
    psa_verify_hash_builtin,                                       'psa_verify_hash_builtin',                                       \
    psa_verify_hash_complete,                                      'psa_verify_hash_complete',                                      \
    psa_verify_hash_get_num_ops,                                   'psa_verify_hash_get_num_ops',                                   \
    psa_verify_hash_start,                                         'psa_verify_hash_start',                                         \
    psa_verify_message,                                            'psa_verify_message',                                            \
    psa_verify_message_builtin,                                    'psa_verify_message_builtin',                                    \
    psa_wipe_all_key_slots,                                        'psa_wipe_all_key_slots',                                        \
    psa_wipe_key_slot,                                             'psa_wipe_key_slot',                                             \
    psa_xof_abort,                                                 'psa_xof_abort',                                                 \
    psa_xof_output,                                                'psa_xof_output',                                                \
    psa_xof_set_context,                                           'psa_xof_set_context',                                           \
    psa_xof_setup,                                                 'psa_xof_setup',                                                 \
    psa_xof_update,                                                'psa_xof_update',                                                \
    tf_psa_crypto_version_get_number,                              'tf_psa_crypto_version_get_number',                              \
    tf_psa_crypto_version_get_string,                              'tf_psa_crypto_version_get_string',                              \
    tf_psa_crypto_version_get_string_full,                         'tf_psa_crypto_version_get_string_full'
