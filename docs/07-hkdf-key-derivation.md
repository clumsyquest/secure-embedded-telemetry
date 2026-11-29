# HKDF Session Key Derivation

## 1. Overview

After the ECDH exchange, both devices possess the same shared secret.

The project uses HKDF-SHA256 to derive the AES session keys from this secret.

HKDF is a key derivation function based on HMAC. It transforms input key material into cryptographically suitable keys.

## 2. Input material

The HKDF input key material is the shared secret produced by ECDH P-256.

Both devices calculate the salt using the same public-key ordering:

```text
public_keys = ESP32_public_key || RPi_public_key
salt = SHA256(public_keys)


The concatenated public-key buffer contains 128 bytes.
3. Directional keys
Two independent 256-bit keys are derived.

The first key is used for ESP32-to-Raspberry Pi communication:
my-telemetry v1 esp32_s3->rpi


The second key is used for Raspberry Pi-to-ESP32 communication:
my-telemetry v1 rpi->esp32_s3


These strings are passed as HKDF context information.

Using different context strings ensures that the two directions do not reuse the same encryption key.
4. Derivation process
The derivation follows this sequence:
1. Calculate the ECDH shared secret.
2. Concatenate the ESP32 and Raspberry Pi public keys.
3. Calculate SHA-256 of the concatenated public keys.
4. Use the resulting hash as the HKDF salt.
5. Derive the ESP32-to-Raspberry Pi key.
6. Derive the Raspberry Pi-to-ESP32 key.
Each output key is 32 bytes.
5. ESP32 implementation
The ESP32 firmware implements the derivation in:
node/main/atecc_key.c


The implementation uses the Mbed TLS HKDF-SHA256 API.
6. Raspberry Pi implementation
The Raspberry Pi implements the same derivation in:
rpi/rpi_encrypt.c


Both implementations use identical:
- Shared-secret input.
- Salt calculation.
- Public-key ordering.
- Context strings.
- Output key length.
This ensures that both devices derive matching directional keys.
7. Result
The derivation produces two independent 256-bit session keys:
Key	Direction
ESP32 key	ESP32-S3 → Raspberry Pi
Raspberry Pi key	Raspberry Pi → ESP32-S3

These keys are used by the AES-256-GCM contexts.
8. Security considerations
The ECDH shared secret is not used directly as an AES key.

HKDF provides a structured derivation process and separates keys by communication direction.

The security of the overall exchange still depends on authenticating the exchanged public keys.
