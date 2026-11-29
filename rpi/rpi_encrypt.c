#include <string.h>
#include <sys/param.h>
#include <stdio.h>
#include <stdbool.h>
#include <unistd.h>
#include <errno.h>

#include "mbedtls/hkdf.h"
#include "mbedtls/md.h"
#include "mbedtls/sha256.h"

#include "rpi_encrypt.h"

#define I_KEY_LEN 32
#define SALT_LEN  32
#define O_KEY_LEN 32
#define ESP_RPI_PUBKEY_LEN 128
#define TAG "ENCRYPT"

static const char *info1= "my-telemetry v1 esp32_s3->rpi";
static const char *info2= "my-telemetry v1 rpi->esp32_s3";


void err_handler(int error, const char *message){
        if (error != 0) {printf("%s: failed %s error code: -0x%04x\n",TAG, message,error);
				return;}
        else printf("%s: succeed %s\n",TAG, message);
        }


int sha_verif(uint8_t *i_sha_key, size_t len,uint8_t *o_sha_key){

		uint8_t sha[32];

		int err;
    		err= mbedtls_sha256(i_sha_key, len, sha, 0);
		err_handler(err, "sha");
		if(o_sha_key != NULL) memcpy(o_sha_key, sha, 32);
    		printf("sha: ");
    		for (int sha_byte= 0; sha_byte<32; sha_byte++){
        		if (sha_byte<31) printf("0x%02x,", sha[sha_byte]);
        		else printf("0x%02x\n", sha[sha_byte]);
        		}

	return 0;
		}




int my_hkdf(uint8_t *i_key, uint8_t *o_esp_key,
		uint8_t *o_rpi_key, uint8_t *esp_rpi_pubkey){
	int err;

	const mbedtls_md_info_t *md_info= mbedtls_md_info_from_type(
                                        MBEDTLS_MD_SHA256);
	uint8_t salt[32];
	sha_verif(esp_rpi_pubkey, ESP_RPI_PUBKEY_LEN, salt);/*le tampon est de 
			128 octets donc va falloir faire un memcpy de esp et rpi
					pukeys*/

       	err= mbedtls_hkdf(md_info, salt, SALT_LEN, i_key, I_KEY_LEN,
			(const unsigned char *)info1, strlen(info1),
				o_esp_key, O_KEY_LEN);
	err_handler(err, " hkdf esp");

        err= mbedtls_hkdf(md_info, salt, SALT_LEN, i_key, I_KEY_LEN,
                        (const unsigned char *)info2, strlen(info2),
			o_rpi_key, O_KEY_LEN);
	err_handler(err, "hkdf rpi");
	return 0;
		}



int anti_rejeu(uint64_t *last_nonce, uint8_t *nonce){

	uint64_t verif;
	memcpy(&verif, nonce, sizeof(verif));
        if (verif > *last_nonce){ *last_nonce= verif;
			return 1;}
	else return 0;}
