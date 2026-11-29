#include <stdio.h>
#include <string.h>

#include "mbedtls/gcm.h"

#include "encrypt.h"
#define KEY_LEN 32


static uint8_t iv[12];
static uint64_t counter=1;

mbedtls_gcm_context esp_ctx;
mbedtls_gcm_context rpi_ctx;

void encrypt_init(uint8_t *i_esp_key, uint8_t *i_rpi_key){
	mbedtls_gcm_init(&esp_ctx);
	mbedtls_gcm_setkey(&esp_ctx,MBEDTLS_CIPHER_ID_AES,i_esp_key,
				KEY_LEN*8);
        mbedtls_gcm_init(&rpi_ctx);
        mbedtls_gcm_setkey(&rpi_ctx,MBEDTLS_CIPHER_ID_AES,i_rpi_key,
                                KEY_LEN*8);

	}

void gcm_encrypt(uint8_t *payload, size_t len, uint8_t *ciphertext,
					uint8_t *tag, uint8_t *nonce){

	memset(iv,0,sizeof(iv));
	memcpy(iv,&counter,sizeof(counter));
	int ret= mbedtls_gcm_crypt_and_tag(&esp_ctx,MBEDTLS_GCM_ENCRYPT,
			len,iv,12,NULL,0,payload,ciphertext,16,tag);
	if(ret!=0)
	      printf("chiffremant échoué: -0x%04x\n", -ret);
    	else {
	      memcpy(nonce,iv,sizeof(iv));
	      counter++;}
	}


int gcm_decrypt(uint8_t *ciphertext,size_t len, uint8_t *decrypted,
			uint8_t *nonce, uint8_t *tag){

	int ret= mbedtls_gcm_auth_decrypt(&rpi_ctx,len, nonce, 12, NULL, 0, tag, 16,ciphertext, decrypted);
	return ret; }
