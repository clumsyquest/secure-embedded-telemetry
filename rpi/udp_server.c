#include <string.h>
#include <sys/param.h>
#include <stdio.h>
#include <stdbool.h>
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <time.h>
#include <sys/time.h>

#include "mbedtls/gcm.h"
#include "mbedtls/ecp.h"
#include "mbedtls/ecdh.h"
#include "mbedtls/ctr_drbg.h"
#include "mbedtls/entropy.h"
#include "mbedtls/sha256.h"

#include "rpi_encrypt.h"

#define PORT 3333
#define PUBKEY_LEN 66
#define MAX_RETRIES 5
#define HANDSHAKE 0x01
#define SENDING_DATA 0x02
static const char *TAG = "udp_server";


static void udp_server_task(void)
{
    char rx_buffer[284];
    char addr_str[128];
    int cipher_len=0;
    uint8_t decrypted[256];
    uint8_t *nonce;
    uint8_t *tag;
    uint8_t *ciphertext;
    uint8_t esp_pubkey[PUBKEY_LEN];
    bool key_received= false;
    size_t olen;

    uint8_t rpi_public_key[PUBKEY_LEN];
    uint8_t ecdh_key[32];
    uint8_t  o_esp_key[32];
    uint8_t o_rpi_key[32];
    uint8_t esp_rpi_pubkey[128];
    int err;

    while (1) {
		uint64_t valeur=0;
		uint64_t *verif= &valeur;

	        mbedtls_gcm_context esp_ctx;
		mbedtls_gcm_context rpi_ctx;
                mbedtls_gcm_init(&esp_ctx);
		mbedtls_gcm_init(&rpi_ctx);

                mbedtls_entropy_context entropy_ctx;
		mbedtls_entropy_init(&entropy_ctx);

		mbedtls_ctr_drbg_context ctr_drbg_ctx;
		mbedtls_ctr_drbg_init(&ctr_drbg_ctx);
		err= mbedtls_ctr_drbg_seed(&ctr_drbg_ctx, mbedtls_entropy_func, &entropy_ctx,
                		           NULL, 0);
		err_handler(err, "ctr_drbg seeding");


		mbedtls_ecdh_context ecdh_ctx;
		mbedtls_ecdh_init(&ecdh_ctx);

		err= mbedtls_ecdh_setup(&ecdh_ctx, MBEDTLS_ECP_DP_SECP256R1);
		err_handler(err, "ecdh setup");

		err= mbedtls_ecdh_make_public(&ecdh_ctx, &olen, rpi_public_key,
                        sizeof(rpi_public_key), mbedtls_ctr_drbg_random,
                         &ctr_drbg_ctx);
		err_handler(err, "ecdh making public key");


	    struct sockaddr_in dest_addr;
            dest_addr.sin_addr.s_addr = htonl(INADDR_ANY);
            dest_addr.sin_family = AF_INET;
            dest_addr.sin_port = htons(PORT);

        int sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);
        if (sock < 0) {
            printf("%s: Unable to create socket: errno %d\n",TAG, errno);
            break;
        }
        printf("%s: Socket created\n",TAG);


        // Set timeout
        struct timeval timeout;
        timeout.tv_sec = 10;
        timeout.tv_usec = 0;
        setsockopt (sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof timeout);

        int err = bind(sock, (struct sockaddr *)&dest_addr, sizeof(dest_addr));
        if (err < 0) {
            printf("%s: Socket unable to bind: errno %d\n",TAG, errno);
        }
        printf("%s: Socket bound, port %d\n",TAG, PORT);



        struct sockaddr_storage source_addr; // Large enough for both IPv4 or IPv6
        socklen_t socklen = sizeof(source_addr);

	for(int attempt= 0; attempt< MAX_RETRIES; attempt ++){
	int len= recvfrom(sock, rx_buffer, sizeof(rx_buffer) - 1, 0,
			 (struct sockaddr *)&source_addr, &socklen);
	if (len < 0) {
        printf("Request reception failed: %d\n", errno);
        continue;
    	}

        if(rx_buffer[0] != HANDSHAKE){printf("received data instead of key request\n");
	uint8_t shake[1];
	shake[0]= HANDSHAKE;
        sendto(sock, shake, 1, 0, (struct sockaddr *)&source_addr,
                        socklen);
			continue; }

	else if (len > 0 && memcmp(rx_buffer + 1, "PUBKEY_REQUEST", 14)==0){

        strcpy(addr_str, inet_ntoa(((struct sockaddr_in *)&source_addr)->sin_addr));
	printf("public key request from: %s\n", addr_str);
        int err= sendto(sock, rpi_public_key + 2, sizeof(rpi_public_key)
		- 2, 0, (struct sockaddr *)&source_addr, socklen);


        if(err< 0){ printf("%s: Sending pubkey failed\n",TAG);
                        return;} else{printf("%s: Sent pubkey\n",TAG);

         int esp_key_len= recvfrom(sock, esp_pubkey + 2, sizeof(esp_pubkey)
			- 2, 0, (struct sockaddr *)&source_addr, &socklen);

        if(esp_key_len==PUBKEY_LEN - 2){ key_received= true; break;}

		sleep(1);}}}

        if(!key_received){printf("%s: pubkey receiving failed", TAG);
        close(sock);
        return;}

	else {
	esp_pubkey[0]= 0x41 ;
        esp_pubkey[1]= 0x04;
	printf("esp_pubkey: ");
	for (int i= 0; i<PUBKEY_LEN; i++){
	if (i<63)
	printf("%.2x,",esp_pubkey[i]);
	else printf("%.2x\n",esp_pubkey[i]);

	}}


    err= mbedtls_ecdh_read_public(&ecdh_ctx, esp_pubkey, sizeof(esp_pubkey));
    err_handler(err, "ecdh reading public key");

    err= mbedtls_ecdh_calc_secret(&ecdh_ctx, &olen, ecdh_key, sizeof(ecdh_key),
                             mbedtls_ctr_drbg_random, &ctr_drbg_ctx);
    err_handler(err, "ecdh calculating secret");
    sha_verif(ecdh_key, 32, NULL);

    mbedtls_ecdh_free(&ecdh_ctx);
    mbedtls_ctr_drbg_free(&ctr_drbg_ctx);
    mbedtls_entropy_free(&entropy_ctx);

    memcpy(esp_rpi_pubkey, esp_pubkey + 2, sizeof(esp_pubkey) - 2);
    memcpy(esp_rpi_pubkey + sizeof(esp_pubkey) - 2, rpi_public_key + 2, sizeof(rpi_public_key) - 2);
    my_hkdf(ecdh_key, o_esp_key, o_rpi_key, esp_rpi_pubkey);

    sha_verif(o_esp_key, 32,NULL);
    sha_verif(o_rpi_key, 32,NULL);

    mbedtls_gcm_setkey(&esp_ctx, MBEDTLS_CIPHER_ID_AES, o_esp_key, 256);
    mbedtls_gcm_setkey(&rpi_ctx, MBEDTLS_CIPHER_ID_AES, o_rpi_key, 256);

        while (1) {
            printf("%s: Waiting for data\n", TAG);
            int len = recvfrom(sock, rx_buffer, sizeof(rx_buffer) - 1, 0, (struct sockaddr *)&source_addr, &socklen);
	    if(len < 1) continue;
	    if(rx_buffer[0] == HANDSHAKE && memcmp(rx_buffer + 1,
			"PUBKEY_REQUEST", 14)==0){
		printf("restarting handshake\n"); break;}

            // Error occurred during receiving
            if (len < 28) {
                printf("%s: recvfrom failed: len %d\n",TAG, len);
                continue;
            }
            // Data received
            else {
                // Get the sender's ip address as string
                strcpy(addr_str, inet_ntoa(((struct sockaddr_in *)&source_addr)->sin_addr));

		cipher_len= len - 12 - 16;
		nonce= (uint8_t *)rx_buffer;
		ciphertext= (uint8_t *)rx_buffer + 12;
		tag=  (uint8_t *)rx_buffer + 12 + cipher_len;



		int ret= mbedtls_gcm_auth_decrypt(&esp_ctx,cipher_len,nonce,12,NULL,0,tag,16,ciphertext,decrypted);
		if( ret != 0){ printf("%s: paquet rejeté (tag invalide)\n", TAG); continue;}
		int check= anti_rejeu(verif, nonce);
                if (check){
		decrypted[cipher_len] = 0; // Null-terminate whatever we received and treat like a string...
                printf("%s: Received %d bytes from %s:\n",TAG, len, addr_str);
                printf("%s: %s\n",TAG, decrypted);}

		FILE *log= fopen("/home/clumsyquest/telemetry/data.log", "a");
		if(log){
			fprintf(log, "{\"tp\":%ld,\"data\":%s}\n",(long)time(NULL), decrypted);
			fclose(log);}

		else printf("%s: paquet rejouer\n", TAG);


                }
            }

        if (sock != -1) {
            printf("%s: Shutting down socket and restarting...\n",TAG);
            shutdown(sock, 0);
            close(sock);
        }
    }
}

int main(void)
{
  setvbuf(stdout, NULL, _IOLBF, 0);
  udp_server_task();
  return 0;
}
