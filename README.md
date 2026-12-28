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

> **SecureKey** is a DIY [hardware password manager](https://en.wikipedia.org/wiki/Password_manager) — a tiny touchscreen "keyboard emulator." Pick an entry, tap a field, and the device types it into whatever it's plugged into (PC over USB‑C) or paired with (phone/laptop over Bluetooth). Because it presents itself as a **HID keyboard**, it works on any OS with zero drivers, zero browser extensions, and zero software installed. The secrets live in flash on the device, behind a PIN — never synced, never uploaded.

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

## 🆚 How it compares

| | **SecureKey** | Cloud manager | Browser autofill |
|---|:---:|:---:|:---:|
| Where the secrets live | 🔒 on the device | ☁️ a company server | 💻 your browser profile |
| Needs an account | ❌ | ✅ | ✅ |
| Needs software on the host | ❌ | ✅ | ✅ |
| Works on any device, no install | ✅ | ❌ | ❌ |
| Usable fully offline | ✅ | ❌ | ❌ |
| Open hardware + firmware | ✅ | ❌ | ❌ |

---

## ✨ Features

| | Feature | What it does |
|---|---|---|
| ⌨️ | **Dual‑transport typing** | Types passwords as real keystrokes over **USB‑C HID** *and* **Bluetooth LE HID** — both can be live at once. |
| 🔢 | **PIN lock + brute‑force backoff** | 4‑digit unlock with escalating lockout (30 s → 60 s → 2 m → 5 m) that survives reboots. |
| 📶 | **On‑device BLE pairing gate** | A connecting phone is *blocked* until you tap **Accept** on the device. Reject, or **Block for 5 min**. Shows the peer's Bluetooth address. |
| 🗂️ | **30,000‑entry vault** | Fixed‑size binary records on FFat, with a PSRAM index so the list scrolls instantly. |
| 🔎 | **Instant search & favorites** | Live filtering with an on‑screen keyboard, plus a ❤️ favorites view. |
| 🌐 | **Wi‑Fi import/export portal** | Spin up a captive‑portal web app to bulk‑import a CSV (Chrome/Google export auto‑detected) or export your vault — code‑protected. |
| ✋ | **Drag‑to‑rearrange home** | Long‑press a home tile and drag it, just like arranging apps on a phone. Order persists. |
| 🅰️ | **Android `@` fix** | One‑tap toggle that fixes the classic US↔UK keycode swap (where `@` types as `"`) on Android hosts. |
| 🔒 | **Auto‑lock, sleep, factory reset** | Idle auto‑lock, double‑tap‑to‑sleep, PIN‑gated factory wipe, change‑PIN flow. |
| 🎨 | **Hand‑drawn AMOLED UI** | A custom, double‑buffered graphics UI (no LVGL) tuned for pure‑black AMOLED — glow effects, color avatars, pill toggles. |

---

## 🧭 Getting around

```mermaid
flowchart LR
    L["Lock"] --> P["PIN"]
    P --> H["Home"]
    H --> List["Passwords"]
    H --> Add["Add new"]
    H --> Fav["Favorites"]
    H --> Set["Settings"]
    List --> D["Detail<br/>tap a field → it types"]
```

> The renders at the top show the Lock, Home, and Detail screens. Real device photos are welcome — drop them in `docs/img/` and link them here.

---

## 🧰 Hardware

| Part | Detail |
|------|--------|
| **Board** | [MaTouch ESP32‑S3 1.8" AMOLED (FT3168)](https://www.makerfabs.com/) — ESP32‑S3 R8 |
| **MCU** | ESP32‑S3, dual‑core, **8 MB OPI PSRAM**, **16 MB flash** |
| **Display** | 1.8" AMOLED, **368 × 448**, SH8601 controller over **QSPI** |
| **Touch** | FT3168 capacitive, I²C |
| **LED** | WS2812 (single RGB pixel) — status feedback |
| **USB** | USB‑C, native ESP32‑S3 (USB‑OTG / TinyUSB) |
| **Power** | USB‑C, optional 3.7 V LiPo |

---

## 🚀 Quick start

### 1. Install the toolchain (use these **exact** versions)

| Tool | Version | Where |
|------|---------|-------|
| Arduino IDE | 2.3.x | [arduino.cc](https://www.arduino.cc/en/software) |
| `esp32` boards core | **2.0.16** | Boards Manager — do **not** use 3.x |
| GFX Library for Arduino | **1.3.7** | Library Manager |
| NimBLE‑Arduino | **1.4.3** | Library Manager — do **not** use 2.x |
| ESP32 BLE Keyboard (T‑vK) | latest | Library Manager *(+ 2 small patches, below)* |
| Adafruit NeoPixel | latest | Library Manager |

Add this Boards Manager URL first (**File → Preferences → Additional URLs**):
```
https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
```

### 2. Patch the BLE keyboard library (two one‑line edits)

The stock **ESP32 BLE Keyboard** ships with the heavyweight Bluedroid backend and MITM‑required pairing, which break USB+BLE coexistence and silent‑fail on Windows/Android. In your `…/Arduino/libraries/ESP32_BLE_Keyboard/` copy:

```diff
// BleKeyboard.h
- // #define USE_NIMBLE
+ #define USE_NIMBLE          // half the RAM; coexists with native USB HID

// BleKeyboard.cpp  (inside begin(), the USE_NIMBLE branch)
- BLEDevice::setSecurityAuth(true, true, true);
+ BLEDevice::setSecurityAuth(true, false, true);   // SC "Just Works" pairing
```

### 3. Arduino IDE board settings (Tools menu)

```
Board:              ESP32S3 Dev Module
PSRAM:              OPI PSRAM                       ← REQUIRED (canvas lives here)
Flash Size:         16MB (128Mb)
Partition Scheme:   16M Flash (3MB APP/9.9MB FATFS)
USB CDC On Boot:    Enabled
USB Mode:           USB-OTG (TinyUSB)               ← REQUIRED for USB HID typing
Upload Mode:        UART0 / Hardware CDC
CPU Frequency:      240MHz
Flash Mode:         QIO 80MHz
```

### 4. Flash

Open `06_PasswordManager/06_PasswordManager.ino` and Upload. First boot seeds a few demo entries so you can see the UI immediately.

<details>
<summary><b>Prefer the command line? (arduino-cli)</b></summary>

```bash
arduino-cli compile \
  --fqbn "esp32:esp32:esp32s3:PartitionScheme=app3M_fat9M_16MB,PSRAM=opi,FlashSize=16M,USBMode=default,CDCOnBoot=cdc" \
  06_PasswordManager
```
(`USBMode=default` is USB‑OTG/TinyUSB.) This is exactly what the [CI workflow](.github/workflows/build.yml) runs on every push.
</details>

### 5. Unlock

Default PIN is **`1234`** — change it in **Settings → Change PIN**.

---

