# Development Notes

## 1. Development environment

The project was developed using:

- ESP-IDF for ESP32-S3 firmware development.
- Linux and WSL for development and compilation.
- Raspberry Pi OS on the Raspberry Pi Zero 2 W.
- GCC for Raspberry Pi C applications.
- Mbed TLS for cryptographic operations.
- CryptoAuthLib for ATECC608A integration.

## 2. Hardware integration

The development involved integrating several hardware components:

- ESP32-S3 microcontroller.
- MPU6050 inertial measurement sensor.
- ATECC608A hardware security device.
- Raspberry Pi Zero 2 W Linux gateway.

The MPU6050 and ATECC608A communicate with the ESP32 through I²C.

## 3. Sensor acquisition

The MPU6050 integration required configuring the I²C interface and reading accelerometer, gyroscope and temperature measurements.

The sensor data is formatted as JSON before being encrypted and transmitted.

## 4. ATECC608A investigation

The ATECC608A configuration zone and slot permissions were inspected during development.

Several configuration experiments were performed to understand:

- Slot configuration.
- ChipOptions.
- ECDH operation behavior.
- TempKey usage.
- CryptoAuthLib return statuses.

This work helped determine the ECDH operation used by the firmware.

Configuration changes on the ATECC608A require particular care because locking operations and some configuration changes can be irreversible.

## 5. Cryptographic integration

The cryptographic implementation was developed in several stages:

1. ECDH key exchange between the ESP32 and Raspberry Pi.
2. HKDF-SHA256 integration on both platforms.
3. Matching salt and context information between implementations.
4. AES-256-GCM encryption and decryption.
5. UDP packet construction and parsing.
6. Authentication tag verification.
7. Counter-based replay protection.

## 6. Cross-platform interoperability

The ESP32 and Raspberry Pi use different software environments.

The ESP32 uses ESP-IDF, FreeRTOS, CryptoAuthLib and Mbed TLS.

The Raspberry Pi uses Linux, POSIX sockets, GCC and Mbed TLS.

Particular attention was given to keeping the cryptographic parameters identical across both implementations:

- P-256 curve.
- Public-key representation.
- Public-key ordering.
- HKDF salt calculation.
- HKDF context strings.
- AES key length.
- Nonce length.
- Authentication tag length.

## 7. Network communication

UDP was selected for telemetry transport.

The implementation includes:
- Public-key exchange.
- Periodic sensor transmission.
- Encrypted packet reception.
- Authentication and decryption.
- Replay-counter validation.

## 8. Lessons learned

The project provided practical experience in:

- Embedded C development.
- ESP-IDF and FreeRTOS.
- Linux gateway development.
- Hardware security device integration.
- Elliptic-curve cryptography.
- Key derivation.
- Authenticated encryption.
- Network protocol implementation.
- Cross-platform debugging and interoperability.

## 9. Future improvements

Possible improvements include:

- Authenticated public-key exchange.
- Persistent replay protection.
- Secure boot.
- Firmware update verification.
- Hardened Linux gateway configuration.
- Automated build and deployment.
- Production-grade key provisioning.
