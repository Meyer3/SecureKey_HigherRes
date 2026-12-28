<div align="center">

# 🔐 SecureKey

### An offline, hardware password manager that **types your passwords for you** — over USB‑C *and* Bluetooth.

Built on a 1.8" AMOLED touchscreen ESP32‑S3. No cloud. No app account. Your vault never leaves the device.

[![Platform](https://img.shields.io/badge/platform-ESP32--S3-E7352C?logo=espressif&logoColor=white)](https://www.espressif.com/en/products/socs/esp32-s3)
[![Framework](https://img.shields.io/badge/framework-Arduino-00979D?logo=arduino&logoColor=white)](https://github.com/espressif/arduino-esp32)
[![Language](https://img.shields.io/badge/language-C%2B%2B-00599C?logo=cplusplus&logoColor=white)](#)
[![Build](https://github.com/Shubhjaiswal408/SecureKey/actions/workflows/build.yml/badge.svg)](https://github.com/Shubhjaiswal408/SecureKey/actions/workflows/build.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-yellow.svg)](LICENSE)
[![PRs Welcome](https://img.shields.io/badge/PRs-welcome-brightgreen.svg)](CONTRIBUTING.md)
[![Capacity](https://img.shields.io/badge/vault-30%2C000%20entries-blueviolet)](#-storage--data-model)

</div>

> The same thing, only with fonts that are not upscaled. Now it actually looks like the rendering below.

<p align="center">
  <img src="docs/img/showcase.svg" alt="SecureKey on-device screens — Lock, Home, and password Detail" width="100%">
  <br><sub><i>Illustrative renders of the on‑device UI · 368 × 448 AMOLED</i></sub>
</p>

---

## 🔑 What it does, in one picture

```mermaid
flowchart LR
    V["Your vault<br/>lives on the device"] --> P["Pick an entry,<br/>tap a field"]
    P --> Q{"Connected<br/>how?"}
    Q -->|USB-C cable| U["Types into your<br/>PC / Mac as a keyboard"]
    Q -->|Bluetooth| W["Types into your phone<br/>or laptop, wirelessly"]
```

To the computer it just looks like someone typing — **no app, no browser extension, no account.**

---
 Build is ready for compiling, but poerdormance is not tested with a large number of passwords. 

---

