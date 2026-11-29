# ATECC608A Integration

## 1. Overview

The ATECC608A is a hardware security device integrated into the ESP32-S3 telemetry node.

It provides cryptographic capabilities and communicates with the microcontroller through I²C.

The firmware uses Microchip CryptoAuthLib to interact with the device.

## 2. Hardware communication

The ATECC608A is configured through the I²C interface.

Current interface parameters:

| Parameter | Value |
|---|---|
| Interface | I²C |
| Device address | `0xC0` |
| Bus | I²C bus 1 |
| Baud rate | 100 kHz |
| Wake delay | 1500 µs |
| Receive retries | 20 |

The device is initialized using `atcab_init()`.

## 3. CryptoAuthLib

The firmware uses CryptoAuthLib to perform operations such as:

- Device initialization.
- Reading the device serial number.
- Reading configuration information.
- Public-key generation.
- ECDH operations.

The main implementation is located in:

```text
node/main/atecc_key.c
node/main/atecc_key.h


4. Configuration zone
The ATECC608A contains several memory zones, including:
- Configuration zone.
- OTP zone.
- Data zone.
The configuration zone defines device behavior and access permissions for the cryptographic slots.

During development, the configuration zone was inspected to understand the slot configuration and the ChipOptions settings.

Some configuration experiments were performed to investigate ECDH and TempKey behavior.

These experiments are part of the development process and should not be confused with a production provisioning procedure.
5. ECDH and TempKey
The ESP32 firmware uses the CryptoAuthLib ECDH interface:
atcab_ecdh_tempkey(in_pubkey, o_secret);


This operation performs ECDH using the TempKey mechanism.

The peer public key is supplied to the function, and the resulting shared secret is written to the output buffer.

The resulting secret is then used as input to the HKDF-SHA256 key derivation process.
6. Role in the telemetry project
The ATECC608A is integrated into the ESP32 cryptographic workflow.

The firmware uses it for the device-side cryptographic operations involved in the ECDH exchange.

HKDF-SHA256 and AES-256-GCM are handled by Mbed TLS in the ESP32 firmware.
7. Implementation files
File	Description
atecc_key.c	Device initialization and cryptographic operations
atecc_key.h	Function declarations

8. Development considerations
The ATECC608A configuration is security-sensitive.

Changing the configuration zone or locking memory zones can permanently restrict access to device features.

Configuration changes should therefore be performed only after understanding the relevant configuration bytes, slot permissions and locking behavior.

The development experiments documented here are not a recommendation to reuse the same configuration on production devices.
