# Secure Embedded Telemetry

Secure embedded telemetry system based on an ESP32-S3 and a Raspberry Pi Zero 2 W.

The project implements a secure communication channel between an embedded sensor node and a Linux gateway. It combines elliptic-curve key exchange, symmetric key derivation, authenticated encryption and replay protection.

## Architecture

```text
                  ESP32-S3
        ┌──────────────────────────┐
        │       MPU6050            │
        │     Sensor data          │
        ├──────────────────────────┤
        │     ATECC608A            │
        │   Cryptographic device   │
        ├──────────────────────────┤
        │       ECDH P-256         │
        │       HKDF-SHA256        │
        │       AES-256-GCM        │
        └────────────┬─────────────┘
                     │
                  Wi-Fi / UDP
                     │
        ┌────────────▼─────────────┐
        │    Raspberry Pi Zero 2 W │
        │                          │
        │       ECDH P-256         │
        │       HKDF-SHA256        │
        │       AES-256-GCM        │
        │       Anti-replay        │
        │                          │
        │   Telemetry reception    │
        │   Authentication        │
        │   Decryption             │
        └──────────────────────────┘


Features
- Sensor data acquisition using an MPU6050.
- Wi-Fi communication between the ESP32-S3 and Raspberry Pi.
- UDP-based telemetry transport.
- ECDH key exchange using the NIST P-256 elliptic curve.
- HKDF-SHA256 for session key derivation.
- Separate directional keys for ESP32-to-Raspberry Pi and Raspberry Pi-to-ESP32 communication.
- AES-256-GCM authenticated encryption.
- Authentication tag verification.
- Counter-based replay protection on the gateway.
- ATECC608A integration through CryptoAuthLib.
Cryptographic workflow
1. Key exchange
The ESP32-S3 and Raspberry Pi exchange their public keys.

Both devices use ECDH with the P-256 curve to derive the same shared secret.
2. Key derivation
The shared secret is processed by HKDF-SHA256.

The derivation uses:
- A salt derived from the SHA-256 hash of the concatenated public keys.
- Different context strings for each communication direction.
This produces separate 256-bit encryption keys.
3. Authenticated encryption
Telemetry data is encrypted using AES-256-GCM.

The UDP packet has the following structure:
Field	Size
Nonce	12 bytes
Ciphertext	Variable
Authentication tag	16 bytes

The Raspberry Pi verifies the authentication tag before accepting the decrypted telemetry.
4. Replay protection
A counter is incorporated into the nonce.

The Raspberry Pi extracts the counter and checks that it is greater than the last accepted value for the current session.

Packets with an old or repeated counter are rejected.
Hardware
Component	Role
ESP32-S3	Embedded telemetry node
MPU6050	Accelerometer and gyroscope
ATECC608A	Hardware cryptographic device
Raspberry Pi Zero 2 W	Linux gateway

Software and technologies
ESP32-S3
- ESP-IDF
- C
- FreeRTOS
- Mbed TLS
- CryptoAuthLib
- I²C
- Wi-Fi and UDP
Raspberry Pi
- Linux
- C
- GCC
- POSIX sockets
- Mbed TLS
- UDP
Repository structure
secure-embedded-telemetry/
├── README.md
├── docs/
│   ├── 00-headless-pi-setup.md
│   ├── 01-telemetry-link.md
│   ├── 02-security-aes-gcm.md
│   └── images/
├── node/
│   ├── components/
│   └── main/
│       ├── atecc_key.c
│       ├── encrypt.c
│       ├── mpu_sensor.c
│       ├── self_test.c
│       ├── telemetry.c
│       ├── udp_client.c
│       └── wifi_connect.c
└── rpi/
    ├── udp_server.c
    ├── rpi_encrypt.c
    └── rpi_encrypt.h


Documentation
The docs/ directory contains the project documentation, including:
- Raspberry Pi headless setup.
- Initial telemetry communication.
- Cryptographic protection and secure communication.
Security considerations
This project is a technical demonstrator, not a production-ready security solution.

Known limitations:
- The public-key exchange is not authenticated, so it remains vulnerable to man-in-the-middle attacks.
- Replay protection state is stored in RAM and is not persistent across gateway restarts.
- Secure boot and firmware update verification are not implemented.
- Production key provisioning and device lifecycle management are outside the current scope.
Project objective
The objective is to develop and understand a secure embedded communication chain, from sensor acquisition and firmware implementation to cryptographic protection and Linux gateway integration.
