# ECDH Key Exchange

## 1. Overview

The ESP32-S3 and Raspberry Pi Zero 2 W use Elliptic Curve Diffie-Hellman (ECDH) to establish a shared secret without transmitting that secret over the network.

The implementation uses the NIST P-256 elliptic curve.

## 2. Key pairs

Each device has an elliptic-curve key pair:

- A private key, kept on the device.
- A public key, exchanged with the peer.

The public keys are represented by their X and Y coordinates.

Each coordinate is 32 bytes, resulting in a 64-byte public-key representation.

## 3. Exchange protocol

The exchange takes place over UDP.

The sequence is:

1. The ESP32 sends the `PUBKEY_REQUEST` message.
2. The Raspberry Pi generates its ECDH key pair.
3. The Raspberry Pi sends its 64-byte public key.
4. The ESP32 receives the Raspberry Pi public key.
5. The ESP32 obtains its own public key.
6. The ESP32 sends its public key to the Raspberry Pi.
7. Both devices calculate the shared secret.

The UDP server listens on port `3333`.

## 4. Shared secret calculation

Each device performs the ECDH operation using:

- Its own private key.
- The peer's public key.

The mathematical operation is equivalent on both sides:

```text
ESP32: ECDH(ESP32_private_key, RPi_public_key)
RPi:   ECDH(RPi_private_key, ESP32_public_key)


Both operations produce the same shared secret.

The shared secret is not transmitted over UDP.
5. ESP32 implementation
The ESP32 implementation uses CryptoAuthLib.

The ECDH operation is performed through the TempKey interface:
atecc_ecdh(rpi_pubkey, ecdh_k);


The peer public key is provided as a buffer containing its 64-byte coordinates.
6. Raspberry Pi implementation
The Raspberry Pi uses Mbed TLS.

The relevant operations include:
- ECDH context initialization.
- P-256 group selection.
- Public-key generation.
- Peer public-key import.
- Shared-secret calculation.
The implementation is located in:
rpi/udp_server.c


7. Transition to key derivation
The raw ECDH shared secret is not used directly as an AES key.

Both devices pass it to HKDF-SHA256 to derive the session encryption keys.

The next document describes this derivation process.
8. Security limitation
The current public-key exchange does not authenticate the identity of the peer.

An attacker capable of intercepting and modifying the exchange could perform a man-in-the-middle attack.

Authenticating public keys is therefore required before using this protocol in a production environment.
