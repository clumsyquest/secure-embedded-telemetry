#include <string.h>
#include <stdio.h>
#include <sys/param.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "esp_system.h"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "esp_netif.h"

#include "udp_client.h"
#include "mpu_sensor.h"
#include "encrypt.h"
#include "atecc_key.h"


#include "lwip/err.h"
#include "lwip/sockets.h"
#include "lwip/sys.h"
#include <lwip/netdb.h>


#define HOST_IP_ADDR CONFIG_EXAMPLE_IPV4_ADDR
#define REQUEST "PUBKEY_REQUEST"
#define PUBKEY_LEN 64
#define MAX_RETRIES 5
#define HANDSHAKE 0x01
#define SENDING_DATA 0x02
#define PORT CONFIG_EXAMPLE_PORT

static const char *TAG = "UDP Protocol";
static uint8_t payload[256];
static uint8_t buffer[284];
static uint8_t tag[16];
static uint8_t ciphertext[256];
static uint8_t nonce[12];
static uint8_t request[15];
uint8_t public_key[PUBKEY_LEN];
uint8_t esp_rpi_pubkey[128];
uint8_t o_esp_key[32];
uint8_t o_rpi_key[32];
uint8_t hand_shake[1];
static void udp_client_task(void *pvParameters)
{

    int addr_family = 0;
    int ip_protocol = 0;
    mpu6050_acce_value_t acce;
    mpu6050_gyro_value_t gyro;
    mpu6050_temp_value_t temp;
    mpu6050_handle_t sensor= mpu6050_init();
    static uint8_t rpi_pubkey[PUBKEY_LEN];
    static bool key_received;
    static uint8_t ecdh_k[32];

    atecc_init();
    atecc_get_pubkey(public_key);

    while (1) {
        struct sockaddr_storage source_addr;
        socklen_t addr_len = sizeof(source_addr);
        struct sockaddr_in dest_addr;
        dest_addr.sin_addr.s_addr = inet_addr(HOST_IP_ADDR);
        dest_addr.sin_family = AF_INET;
        dest_addr.sin_port = htons(PORT);
        addr_family = AF_INET;
        ip_protocol = IPPROTO_IP;

        uint8_t packet[1];
        packet[0]= HANDSHAKE;

        int sock = socket(addr_family, SOCK_DGRAM, ip_protocol);
        if (sock < 0) {
            ESP_LOGE(TAG, "Unable to create socket: errno %d", errno);
            break;
        }

        // Set timeout
        struct timeval timeout;
        timeout.tv_sec = 10;
        timeout.tv_usec = 0;
        setsockopt (sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof timeout);

        ESP_LOGI(TAG, "Socket created, sending to %s:%d", HOST_IP_ADDR, PORT);
	request[0]= HANDSHAKE;

	memcpy(request + 1, REQUEST,14);
	for(int i= 0; i<MAX_RETRIES; i++){

	int err= sendto(sock, request, sizeof(request), 0, (struct sockaddr *)&dest_addr, sizeof(dest_addr));
	if(err< 0){ ESP_LOGE(TAG,"Sending pubkey request failed");
			return;} else{ESP_LOGI(TAG,"Sent pubkey request");}


	 int rpi_key_len= recvfrom(sock, rpi_pubkey, sizeof(rpi_pubkey), 0,
			   (struct sockaddr *)&source_addr, &addr_len);

	if(rpi_key_len==PUBKEY_LEN){ key_received= true; break;}

	vTaskDelay(pdMS_TO_TICKS(1000));

	  }
	if(!key_received){ESP_LOGI(TAG,"pubkey receiving failed");
	close(sock);
	return;}

	else{

	int err= sendto(sock, public_key, PUBKEY_LEN, 0, (struct sockaddr *)&dest_addr, sizeof(dest_addr));
        if(err< 0){ ESP_LOGE(TAG,"Sending esp pubkey  failed");
                        return;} else{ESP_LOGI(TAG,"esp pubkey sent");}
}


	atecc_ecdh(rpi_pubkey, ecdh_k);
	sha_verif(ecdh_k, 32, NULL);

        memcpy(esp_rpi_pubkey, public_key, PUBKEY_LEN);
        memcpy(esp_rpi_pubkey + PUBKEY_LEN, rpi_pubkey, PUBKEY_LEN);
        my_hkdf(ecdh_k, o_esp_key, o_rpi_key, esp_rpi_pubkey);
	sha_verif(o_esp_key, 32, NULL);
	sha_verif(o_rpi_key, 32, NULL);

	encrypt_init(o_esp_key, o_rpi_key);


        while (1) {
	    int len= recvfrom(sock, hand_shake, 1, 0,
                           (struct sockaddr *)&source_addr, &addr_len);
	    if(len == 1 && !memcmp(hand_shake,packet, 1)){
			printf("restarting handshake\n");
			break;}
            mpu6050_read(sensor, &acce, &gyro, &temp);

            len= snprintf((char *)payload, sizeof(payload),
                     "{\"acce_x\":%.2f,\"acce_y\":%.2f,\"acce_z\":%.2f,"
                     "\"gyro_x\":%.2f,\"gyro_y\":%.2f,\"gyro_z\":%.2f,"
                     "\"temp\":%.2f}",
                     acce.acce_x, acce.acce_y, acce.acce_z,
                     gyro.gyro_x, gyro.gyro_y, gyro.gyro_z,
                     temp.temp);

            if (len>=sizeof(payload)) {
                ESP_LOGW(TAG, "payload troncated ! need %d octets", len);
            }




	    gcm_encrypt(payload, len, ciphertext, tag, nonce);

	    memcpy(buffer ,nonce,sizeof(nonce));
	    memcpy(buffer + sizeof(nonce) ,ciphertext,len);
	    memcpy(buffer + len + sizeof(nonce) ,tag,sizeof(tag));

           int buffer_len= sizeof(nonce) + sizeof(tag) + len;

            int err = sendto(sock, buffer, buffer_len, 0, (struct sockaddr *)&dest_addr, sizeof(dest_addr));
            if (err < 0) {
                ESP_LOGE(TAG, "Error occurred during sending: errno %d", errno);
                break;
            }
            ESP_LOGI(TAG, "Message sent");

            vTaskDelay(2000 / portTICK_PERIOD_MS);
        }

        if (sock != -1) {
            ESP_LOGE(TAG, "Shutting down socket and restarting...");
            shutdown(sock, 0);
            close(sock);
        }
    }
    vTaskDelete(NULL);
}


void udp_client_start(void)
{
    xTaskCreate(udp_client_task,"udp_client",4096,NULL,5,NULL);
}
