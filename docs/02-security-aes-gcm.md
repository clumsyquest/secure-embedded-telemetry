# Secure Communication and Cryptographic Protection

This document describes the cryptographic mechanisms implemented in the secure telemetry project.

## 1. Overview

The communication between the ESP32-S3 and the Raspberry Pi Zero 2 W is protected using a combination of:

- ECDH with the NIST P-256 curve for shared secret establishment.
- HKDF-SHA256 for session key derivation.
- AES-256-GCM for authenticated encryption.
- A counter-based mechanism for replay protection.

The ATECC608A is integrated into the ESP32 firmware through CryptoAuthLib.

## 2. ECDH key exchange

The two devices exchange their public keys over UDP.

Each device has an elliptic-curve key pair:
- A private key.
- A public key.

The ESP32-S3 and Raspberry Pi use ECDH on the P-256 curve to independently calculate the same shared secret.

The shared secret is never transmitted over the network.

## 3. HKDF-SHA256 key derivation

The ECDH shared secret is used as input to HKDF-SHA256.

The salt is calculated by hashing the concatenation of the two public keys:

```text
salt = SHA256(ESP32_public_key || RPi_public_key)


Two independent encryption keys are derived using different context strings:
my-telemetry v1 esp32_s3->rpi
my-telemetry v1 rpi->esp32_s3


Each derived key is 32 bytes long.

Using separate keys avoids reusing the same AES key in both communication directions.
4. AES-256-GCM encryption
Telemetry payloads are encrypted using AES-256-GCM.

GCM provides:
- Confidentiality through encryption.
- Integrity through authentication.
- Detection of modified or corrupted packets.
The nonce is 12 bytes long and the authentication tag is 16 bytes long.

The transmitted packet is structured as follows:
+----------------+-------------------+----------------+
| Nonce (12 B)   | Ciphertext (N B)  | Tag (16 B)     |
+----------------+-------------------+----------------+


The receiver extracts these fields and verifies the authentication tag during decryption.

A packet is rejected if authentication fails.

No additional authenticated data (AAD) is currently used.
5. Nonce and replay protection
The ESP32 maintains a 64-bit counter initialized to 1.

The counter is copied into the first 8 bytes of the 12-byte nonce. The remaining 4 bytes are zero.

After successful encryption, the counter is incremented.

On the Raspberry Pi, the first 8 bytes of the received nonce are interpreted as the packet counter.

The gateway accepts a packet only if its counter is strictly greater than the last accepted counter for the current session.

This prevents previously accepted packets from being replayed within the same session.

The replay counter is maintained in RAM. It is reset when a new server session starts.
6. Cryptographic implementation
ESP32-S3
The ESP32 firmware uses:
- CryptoAuthLib for ATECC608A communication.
- Mbed TLS for HKDF-SHA256 and AES-256-GCM.
- ECDH through the CryptoAuthLib TempKey interface.
Raspberry Pi Zero 2 W
The gateway uses:
- Mbed TLS for P-256 ECDH.
- Mbed TLS for HKDF-SHA256.
- Mbed TLS for AES-256-GCM.
- POSIX UDP sockets for network communication.
Both devices use the same public-key ordering, salt calculation and HKDF context strings to derive matching session keys.
7. Security limitations
The current implementation is a demonstrator and has several limitations:
- Public-key exchange is not authenticated. A man-in-the-middle attack remains possible.
- Replay protection is not persistent across gateway restarts.
- Secure boot and firmware authenticity verification are not implemented.
- Production key provisioning and device lifecycle management are not implemented.
- The system has not yet been hardened for production deployment.
8. Local AES-GCM self-test
The ESP32 firmware includes a local AES-GCM self-test.

It checks:
1. Encryption of a test payload.
2. Successful decryption of the encrypted payload.
3. Rejection of a modified ciphertext.
The fixed test key used by this self-test is separate from the session keys derived through ECDH and HKDF.
