#ifndef RPI_ENCRYPT_H
#define RPI_ENCRYPT_H


int my_hkdf(uint8_t *i_key, uint8_t *o_esp_key, uint8_t *o_rpi_key, uint8_t *esp_rpi_pubkey);

void err_handler(int error, const char *message);

int sha_verif(uint8_t *i_sha_key, size_t len,uint8_t *o_sha_key);

int anti_rejeu(uint64_t *last_nonce, uint8_t *nonce);

#endif


