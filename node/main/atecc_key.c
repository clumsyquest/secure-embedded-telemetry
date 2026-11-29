#include <stdio.h>
#include "esp_system.h"
#include "esp_log.h"
#include "atca_basic.h"

#include "atecc_key.h"
#include "mbedtls/sha256.h"
#include "mbedtls/hkdf.h"

#define TAG "atecc608a"
#define SLOT 0
#define ESP_RPI_PUBKEY_LEN 128
#define SALT_LEN 32
#define I_KEY_LEN 32
#define O_KEY_LEN 32


void err_hand(ATCA_STATUS err, const char *message){
	if(err != 0) {ESP_LOGE(TAG, " failed %s error code: -0x%04x",message, err);
			return;}
	else  ESP_LOGI(TAG, "succeed %s", message);
	}



int sha_verif(uint8_t *i_sha_key, size_t len,uint8_t *o_sha_key){

		uint8_t sha[32];
                int err;
                err= mbedtls_sha256(i_sha_key, len, sha, 0);
                err_hand(err, "sha");
		if(o_sha_key != NULL) memcpy(o_sha_key, sha, 32);
                printf("sha: ");
                for (int sha_byte= 0; sha_byte<32; sha_byte++){
                        if (sha_byte<31) printf("0x%02x,", sha[sha_byte]);
                        else printf("0x%02x\n", sha[sha_byte]);
                        }

        return 0;
                }



void atecc_init(void){

ATCA_STATUS status;
/*uint8_t random_number[32];
uint8_t config_data[128];
uint8_t slot_config[4]={
	0x84, 0x20,
	0x84, 0x20  };*/ /* desactivation  signature externe et interne du slot
			et pas de redirction de  la sortie de l'operation ECDH 
			vers le slot N+1*/
/*uint8_t chip_option_config[4]={
	0xFF, 0xFF,
	0x00, 0x0A};*/ /* modifiaction de la config de la puce de sorte que les 
			resultats des opérations ECDH et HKDF soient rédirigés 
			vers tempKey */
//uint8_t public_key[64]; /* public key of the ECC will be returned here*/

//uint8_t nonce[20];

/*configuraton de l'interface atecc608a sur le bus I2C 1 de l'esp32 S3*/
static ATCAIfaceCfg cfg={

 .iface_type= ATCA_I2C_IFACE,
 .devtype= ATECC608A,
 .atcai2c.address= 0xC0,
 .atcai2c.bus= 1,
 .atcai2c.baud= 100000,
 .wake_delay= 1500,
 .rx_retries= 20};

/*initialisation de l'interface*/
status=atcab_init(&cfg);
if (status!=0){
        ESP_LOGI(TAG,"ATECC608A configuration failed");
	return;
}
ESP_LOGI(TAG,"ATECC608A configured"); }

/*configuration de la config Zone pour modifier la config du slot et rediriger 
les sortie des operations ECDH et HKDF vers tempKey(une case mémoire temporaire pour stocker
les données) à désactiver si vous voulez modifier les config*/ 

/*status= atcab_write_zone(ATCA_ZONE_CONFIG,0,0,6,slot_config,sizeof(slot_config));
if (status!=0){
	ESP_LOGI(TAG,"slot  configuration failed");
	vTaskDelete(NULL);
	return;
} else {ESP_LOGI(TAG, "slot configuration succeed");}

status= atcab_write_zone(ATCA_ZONE_CONFIG,0,2,6,chip_option_config,sizeof(chip_option_config));

if (status!=0){
        ESP_LOGI(TAG,"chip option configuration failed");
        vTaskDelete(NULL);
        return;
} else {ESP_LOGI(TAG, "chip option configuration succeed");}*/



/* ECC  P256 curve operation */
void atecc_get_pubkey(uint8_t *public_key){
ATCA_STATUS status;
status= atcab_genkey(0xFFFF,public_key);
if (status!=0){
        ESP_LOGI(TAG,"ECC operation failed");
	ESP_LOGE(TAG, "GenKey status = 0x%08X", (unsigned int)status);
        return;}
else {ESP_LOGI(TAG, "keys generated succeed");
/*	printf("public_key: ");
	for (int i= 0; i<64; i++){
	  if (i<63)  printf("%.2x,",public_key[i]);
	  else  printf("%.2x\n",public_key[i]);
 */}
}



void atecc_ecdh(uint8_t *in_pubkey, uint8_t *o_secret){
	ATCA_STATUS status= atcab_ecdh_tempkey(in_pubkey, o_secret);
	err_hand(status, "ECDH");
}







int my_hkdf(uint8_t *i_key, uint8_t *o_esp_key,
                uint8_t *o_rpi_key, uint8_t *esp_rpi_pubkey){
        int err;
	static const char *info1= "my-telemetry v1 esp32_s3->rpi";
	static const char *info2= "my-telemetry v1 rpi->esp32_s3";

        const mbedtls_md_info_t *md_info= mbedtls_md_info_from_type(
                                        MBEDTLS_MD_SHA256);
        uint8_t salt[32];
        sha_verif(esp_rpi_pubkey, ESP_RPI_PUBKEY_LEN, salt);/*le tampon est de
                        128 octets donc va falloir faire un memcpy de esp et rpi
                                        pukeys*/

        err= mbedtls_hkdf(md_info, salt, SALT_LEN, i_key, I_KEY_LEN,
                        (const unsigned char *)info1, strlen(info1),
                                o_esp_key, O_KEY_LEN);
        err_hand(err, " hkdf esp");

        err= mbedtls_hkdf(md_info, salt, SALT_LEN, i_key, I_KEY_LEN,
                        (const unsigned char *)info2, strlen(info2),
                        o_rpi_key, O_KEY_LEN);
        err_hand(err, "hkdf rpi");
        return 0;
                }
