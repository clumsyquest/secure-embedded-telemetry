#ifndef ATECC_KEY_H
#define ATECC_KEY_H

#include "atca_basic.h"

void err_hand(ATCA_STATUS err, const char *message);
int sha_verif(uint8_t *i_sha_key, size_t len,uint8_t *o_sha_key);
void atecc_init(void );
void atecc_get_pubkey(uint8_t *o_pubkey );
void atecc_ecdh(uint8_t *in_pubkey, uint8_t *o_secret);
int my_hkdf(uint8_t *i_key, uint8_t *o_esp_key,
		uint8_t *o_rpi_key, uint8_t *esp_rpi_pubkey);

#endif
