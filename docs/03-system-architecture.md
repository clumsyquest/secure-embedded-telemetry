# System Architecture

## 1. Overview

The project consists of two main embedded and computing platforms:

- ESP32-S3: sensor acquisition and telemetry transmission.
- Raspberry Pi Zero 2 W: Linux gateway responsible for receiving, authenticating and decrypting telemetry.

The two platforms communicate over Wi-Fi using UDP.

## 2. Hardware architecture

### ESP32-S3 node

The ESP32-S3 is responsible for:

- Acquiring measurements from the MPU6050.
- Communicating with the ATECC608A cryptographic device.
- Establishing a shared secret with the gateway.
- Deriving session encryption keys.
- Encrypting telemetry packets.
- Sending packets over UDP.

### MPU6050

The MPU6050 provides:

- Three-axis acceleration.
- Three-axis angular velocity.
- Temperature measurement.

It communicates with the ESP32-S3 through I²C.

### ATECC608A

The ATECC608A is connected to the ESP32-S3 through I²C.

The firmware uses CryptoAuthLib to initialize and communicate with the device.

### Raspberry Pi Zero 2 W

The Raspberry Pi acts as the Linux gateway.

It is responsible for:

- Receiving UDP packets.
- Participating in ECDH key exchange.
- Deriving session keys using HKDF-SHA256.
- Authenticating and decrypting incoming packets.
- Applying replay protection.
- Displaying the received telemetry.

## 3. Software architecture

### ESP32 firmware

The firmware is organized into modules:

| Module | Responsibility |
|---|---|
| `telemetry.c` | Main firmware entry point |
| `wifi_connect.c` | Wi-Fi connection management |
| `mpu_sensor.c` | MPU6050 sensor acquisition |
| `atecc_key.c` | ATECC608A and ECDH operations |
| `encrypt.c` | HKDF and AES-GCM operations |
| `udp_client.c` | Public-key exchange and telemetry transmission |
| `self_test.c` | Local AES-GCM self-test |

### Raspberry Pi gateway

The gateway is implemented in C:

| File | Responsibility |
|---|---|
| `udp_server.c` | UDP server, key exchange and telemetry reception |
| `rpi_encrypt.c` | HKDF, hashing and replay-protection helpers |
| `rpi_encrypt.h` | Cryptographic helper declarations |

## 4. Communication flow

The system follows this sequence:

1. The ESP32-S3 connects to the Wi-Fi network.
2. The Raspberry Pi starts its UDP server.
3. The ESP32 requests the gateway public key.
4. The two devices exchange their public keys.
5. Both devices calculate the ECDH shared secret.
6. Both devices derive directional session keys using HKDF-SHA256.
7. The ESP32 reads the MPU6050.
8. The firmware serializes the measurements into a JSON payload.
9. The ESP32 encrypts the payload using AES-256-GCM.
10. The encrypted packet is transmitted over UDP.
11. The Raspberry Pi authenticates and decrypts the packet.
12. The gateway checks the packet counter and displays the telemetry.

## 5. Network protocol

The telemetry transport uses UDP.

The Raspberry Pi listens on port `3333`.

The encrypted packet contains:

- A 12-byte nonce.
- A variable-length ciphertext.
- A 16-byte AES-GCM authentication tag.

The initial public-key exchange uses raw 64-byte public-key coordinates.

## 6. Main technologies

- C
- ESP-IDF
- FreeRTOS
- Linux
- POSIX sockets
- I²C
- Wi-Fi
- UDP
- CryptoAuthLib
- Mbed TLS
- ECDH P-256
- HKDF-SHA256
- AES-256-GCM
