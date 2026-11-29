# ESP32-S3 Firmware

## 1. Overview

The ESP32-S3 is the embedded telemetry node. It acquires sensor measurements, establishes a secure communication session with the Raspberry Pi gateway and periodically transmits encrypted telemetry.

The firmware is developed using ESP-IDF and written in C.

## 2. Firmware modules

The application is divided into several modules:

| File | Responsibility |
|---|---|
| `telemetry.c` | Main application entry point |
| `wifi_connect.c` / `.h` | Wi-Fi connection management |
| `mpu_sensor.c` / `.h` | MPU6050 sensor acquisition |
| `atecc_key.c` / `.h` | ATECC608A initialization and ECDH |
| `encrypt.c` / `.h` | HKDF and AES-GCM operations |
| `udp_client.c` / `.h` | UDP communication and telemetry transmission |
| `self_test.c` / `.h` | Local AES-GCM self-test |

## 3. Initialization

At startup, the firmware initializes the required components:

1. Wi-Fi connection.
2. MPU6050 sensor interface.
3. ATECC608A communication.
4. Cryptographic operations.
5. UDP communication with the gateway.

The Wi-Fi credentials are provided through ESP-IDF project configuration and are not intended to be committed to the repository.

## 4. Sensor acquisition

The MPU6050 communicates with the ESP32-S3 through I²C.

The firmware reads:

- Acceleration on X, Y and Z axes.
- Angular velocity on X, Y and Z axes.
- Temperature.

The measurements are formatted as a JSON payload before encryption.

Example payload structure:

```json
{
  "acce_x": 0.0,
  "acce_y": 0.0,
  "acce_z": 0.0,
  "gyro_x": 0.0,
  "gyro_y": 0.0,
  "gyro_z": 0.0,
  "temp": 0.0
}


The values above are illustrative.
5. Secure session establishment
Before transmitting telemetry, the ESP32-S3 participates in the public-key exchange with the Raspberry Pi.

The firmware:
1. Requests the Raspberry Pi public key.
2. Receives its 64-byte public-key coordinates.
3. Generates or obtains its own public key.
4. Calculates the ECDH shared secret.
5. Derives the directional keys using HKDF-SHA256.
6. Initializes the AES-GCM contexts.
6. Telemetry transmission
Once the secure session is initialized, the firmware periodically:
1. Reads the MPU6050.
2. Formats the measurements as JSON.
3. Encrypts the payload using AES-256-GCM.
4. Constructs the packet containing nonce, ciphertext and authentication tag.
5. Sends the packet to the Raspberry Pi over UDP.
The current transmission interval is approximately two seconds.
7. Cryptographic libraries
The firmware uses:
- ESP-IDF for hardware and network integration.
- FreeRTOS for task management.
- CryptoAuthLib for ATECC608A communication.
- Mbed TLS for HKDF-SHA256 and AES-GCM.
8. Configuration
The project uses ESP-IDF configuration files.

Local configuration files containing Wi-Fi credentials or machine-specific settings must remain outside version control.

The repository includes sdkconfig.defaults for project defaults.
