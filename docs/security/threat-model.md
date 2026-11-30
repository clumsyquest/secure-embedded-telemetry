# Threat Model — Secure Embedded Telemetry

## 1. Project Overview

The project implements a secure telemetry communication system between an ESP32-based sensor node and a Raspberry Pi Zero 2 W acting as a Linux gateway.

The ESP32 collects sensor data, processes the cryptographic operations and transmits telemetry packets over Wi-Fi using UDP.

The Raspberry Pi receives the packets, verifies their authenticity, decrypts the telemetry data and processes incoming messages.

The security architecture is designed to protect telemetry against interception, tampering and replay attacks.

## 2. System Architecture

### Components

| Component | Role |
|---|---|
| ESP32 | Sensor acquisition, cryptographic operations and UDP transmission |
| Raspberry Pi Zero 2 W | UDP reception, authentication, decryption and replay protection |
| Wi-Fi network | Communication medium |
| ATECC608A | Secure element integrated on the ESP32, currently under investigation |

### Communication Flow

1. The ESP32 acquires sensor measurements.
2. The two devices exchange their ephemeral public keys.
3. Both devices derive a shared secret using ECDH.
4. HKDF-SHA256 derives session encryption keys.
5. The ESP32 encrypts telemetry using AES-GCM.
6. The encrypted packet is transmitted over UDP.
7. The Raspberry Pi verifies the authentication tag and decrypts the payload.
8. The Raspberry Pi checks the packet counter to prevent replay attacks.

## 3. Assets to Protect

| Asset | Security Requirement |
|---|---|
| Telemetry data | Confidentiality and integrity |
| Session encryption keys | Confidentiality |
| Ephemeral private keys | Confidentiality |
| Device identity | Authenticity |
| Packet counter | Integrity and replay protection |
| Raspberry Pi | System integrity and availability |

## 4. Threat Actors

The threat model considers the following potential attackers:

- A passive attacker capable of monitoring Wi-Fi traffic.
- An active attacker capable of intercepting, modifying, injecting or replaying UDP packets.
- An attacker attempting to impersonate a legitimate device.
- An attacker with physical access to one of the devices.

## 5. Threat Analysis

| Threat | Description | Security Measure |
|---|---|---|
| Eavesdropping | An attacker captures telemetry packets | AES-GCM encryption |
| Packet modification | An attacker modifies transmitted data | AES-GCM authentication tag |
| Replay attack | An attacker retransmits a previously valid packet | Authenticated packet counter |
| Man-in-the-middle | An attacker intercepts and manipulates key exchange | Device identity authentication required |
| Device impersonation | An attacker pretends to be a legitimate node | Cryptographic identity authentication required |
| Private key extraction | An attacker attempts to recover private keys | Ephemeral keys and investigation of secure-element integration |
| Denial of Service | An attacker floods the gateway with UDP packets | Input validation and future rate limiting |

## 6. Existing Security Mechanisms

The following mechanisms have been implemented and tested during development:

- ECDH key agreement using ephemeral key pairs.
- HKDF-SHA256 for session key derivation.
- Separate directional keys derived using distinct context information.
- AES-GCM authenticated encryption.
- Authentication-tag verification before accepting decrypted telemetry.
- Packet counter verification to detect replayed messages.

The key exchange currently relies on exchanged public keys. Without device identity authentication, an active attacker may still perform a man-in-the-middle attack.

## 7. Known Limitations

The current architecture has several limitations:

- Public keys exchanged during the handshake are not yet authenticated.
- Device identity authentication using a mechanism such as ECDSA is not yet implemented.
- The security of private-key storage and execution within the ATECC608A is still under investigation.
- Physical attacks against the ESP32 and Raspberry Pi are outside the current protection scope.
- Denial-of-service protection is not yet implemented.
- The security of the Wi-Fi network is not guaranteed by the application protocol.

## 8. Planned Security Improvements

The following improvements are planned:

1. Implement device identity authentication using digital signatures.
2. Authenticate exchanged ephemeral public keys.
3. Investigate secure private-key storage and cryptographic operations using the ATECC608A.
4. Harden the Raspberry Pi Linux environment.
5. Restrict network services and access permissions.
6. Implement logging and monitoring of security-related events.
7. Evaluate the system against additional attack scenarios.

## 9. Security Objectives

The main security objectives are:

- Confidentiality of telemetry data.
- Integrity and authenticity of transmitted packets.
- Protection against replay attacks.
- Secure establishment of session keys.
- Authentication of communicating devices.
- Reduction of the attack surface of the Linux gateway.

The project follows an incremental security approach: each mechanism is implemented, tested and documented before introducing additional security features.
