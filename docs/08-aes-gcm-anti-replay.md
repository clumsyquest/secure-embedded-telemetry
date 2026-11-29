# AES-GCM Encryption and Replay Protection

## 1. Overview

The telemetry communication uses AES-256-GCM to protect sensor data transmitted from the ESP32-S3 to the Raspberry Pi Zero 2 W.

GCM provides authenticated encryption: the receiver can detect modifications to encrypted packets.

A counter-based mechanism is also used to reject previously accepted packets.

## 2. Encryption

The ESP32 uses the 32-byte session key derived through ECDH and HKDF.

For each telemetry message:

1. The firmware prepares the JSON payload.
2. It generates a 12-byte nonce from the packet counter.
3. It encrypts the payload using AES-256-GCM.
4. It obtains a 16-byte authentication tag.
5. It constructs the UDP packet.

The packet format is:

```text
+----------------+-------------------+----------------+
| Nonce (12 B)   | Ciphertext (N B)  | Tag (16 B)     |
+----------------+-------------------+----------------+


No additional authenticated data (AAD) is currently supplied.
3. Nonce generation
The ESP32 maintains a 64-bit counter initialized to 1.

The counter is copied into the first 8 bytes of the nonce. The remaining 4 bytes are set to zero.

After successful encryption, the counter is incremented.

The counter ensures that successive telemetry packets use different nonces within the session.
4. Authentication and decryption
The Raspberry Pi extracts the nonce, ciphertext and authentication tag from the received UDP packet.

It then uses AES-256-GCM to authenticate and decrypt the ciphertext.

If authentication fails, the packet is rejected.

The plaintext is processed only after successful authentication.
5. Replay protection
After successful authentication and decryption, the gateway extracts the 64-bit counter from the first 8 bytes of the nonce.

It compares the received value with the last accepted counter.

The packet is accepted only when:
received_counter > last_accepted_counter


Otherwise, it is rejected as a replay or an out-of-order packet.

The last accepted counter is maintained in RAM for the current server session.
6. Implementation
ESP32-S3
The encryption and nonce generation are implemented in:
node/main/encrypt.c


The UDP packet is assembled and transmitted in:
node/main/udp_client.c


Raspberry Pi
The gateway receives and decrypts packets in:
rpi/udp_server.c


The replay-protection helper is implemented in:
rpi/rpi_encrypt.c


7. Limitations
The current replay-protection implementation has several limitations:
- The counter state is stored in RAM.
- The state is reset when a new server session starts.
- Packets arriving out of order are rejected.
- The public-key exchange is not authenticated.
Persistent replay state and authenticated key exchange would be required for a stronger production implementation.
