# TamTerm

**A modern, hardware-based serial terminal.**

TamTerm is an independent hardware and software project aimed at recreating the experience of a traditional computer terminal using modern embedded hardware.

Built around an ESP32 microcontroller, TamTerm combines a custom terminal engine, an original IBM Model F 5150 keyboard, and a monochrome e-paper display to create a standalone serial terminal.

Rather than relying on a conventional computer display and terminal emulator, the project aims to implement the functionality of a physical terminal at the hardware and firmware level.

> **Project status:** Active development. Core terminal functionality and serial communication are under development; keyboard and display integration are planned.

---

## Project Objectives

- Build a functional standalone serial terminal.
- Develop a terminal engine in C with ANSI/VT-style escape-sequence support.
- Interface with an original IBM Model F 5150 Type 2 keyboard.
- Implement a monochrome e-paper display renderer.
- Support conventional serial communication with external computers.
- Develop modular firmware that separates terminal logic, hardware interfaces, and communication.

## Hardware

| Component | Purpose | Status |
|---|---|---|
| ESP32-WROOM-32 | Main microcontroller | In use |
| IBM Model F 5150 Type 2 | Physical keyboard | Integration pending |
| 5-pin DIN connector | Keyboard interface | Acquired |
| 10.3-inch monochrome e-paper | Terminal display | Planned |
| Custom enclosure | Physical housing | Planned |

## Software Architecture

TamTerm is designed around a modular architecture, separating terminal behavior from hardware-specific implementation.

### Terminal Core

The terminal core is written in C and maintains the internal state of the terminal.

Its responsibilities include:
- Managing an 80 × 24 character screen buffer.
- Tracking cursor position and saved cursor state.
- Processing terminal control characters.
- Handling ANSI-style cursor movement and screen manipulation.
- Managing scrolling regions and automatic wrapping.
- Applying text attributes through SGR sequences.

The terminal core is designed to remain independent of the ESP32 hardware.

### Communication

The communication layer handles serial data exchange between the host computer and the terminal.

Development has included a custom packet protocol, TTP (TamTerm Transport Protocol), with:
- Packet framing and validation.
- CRC16-CCITT error detection.
- Packet type identification.
- Payload length validation.
- Decoder recovery after malformed packets.

The long-term objective however is conventional raw serial communication compatible with existing host-side serial terminal workflows.

### Keyboard Interface

The keyboard subsystem is being developed around the IBM Model F 5150 Type 2.

Planned responsibilities include:
- Reading keyboard scan codes.
- Detecting key presses and releases.
- Handling modifier keys.
- Translating key events into terminal input.

### Display Renderer

The display subsystem will render the terminal's internal screen buffer onto a monochrome e-paper display.

The renderer is intended to remain separate from the terminal engine so that display hardware can be changed without rewriting terminal logic.

---

## Current Development Status

| Feature | Status |
|---|---|
| Terminal screen buffer | Implemented |
| Terminal state management | Implemented |
| Cursor movement | Implemented |
| Scrolling and screen erasure | Implemented |
| SGR text attributes | Implemented |
| ANSI/VT-style escape processing | Partial |
| Terminal regression tests | Implemented |
| DTP packet encoder/decoder | Implemented and tested |
| ESP32 serial reception | Tested |
| IBM Model F keyboard driver | Planned |
| E-paper renderer | Planned |
| Physical enclosure | Planned |

This project is actively evolving. Features marked as planned or partial should not be considered complete.

## Repository Structure

```text
TamTerm/
├── firmware/
│   ├── DIYTERM.ino
│   ├── terminal_core.c
│   ├── terminal_core.h
│   ├── renderer.h
│   ├── renderer_serial.cpp
│   ├── dtp_protocol.c
│   └── dtp_protocol.h
│
├── keyboard/
│   └── scan_codes.md
│
├── hardware/
│   ├── schematics/
│   ├── pinouts/
│   └── enclosure/
│
├── tests/
│
├── docs/
│   ├── architecture.md
│   ├── protocol.md
│   └── development-log.md
│
├── README.md
└── LICENSE
```

*Repository structure may change as development progresses.*

## Development

The firmware is developed using C/C++ and the Arduino framework for ESP32.

The terminal core is also designed to be compiled and tested independently of the microcontroller.

### Development Priorities

1. Expand terminal escape-sequence compatibility.
2. Implement the IBM Model F keyboard interface.
3. Develop and integrate the e-paper renderer.
4. Establish reliable bidirectional raw serial communication.
5. Design and manufacture the physical enclosure.

## Design Philosophy

TamTerm is an exploration of the intersection between vintage computing and modern embedded systems.

The project emphasizes:
- Hardware-level implementation over software simulation.
- Modular and maintainable firmware.
- Compatibility with established serial communication workflows.
- Reuse of historical computing hardware.
- Thorough testing and technical documentation.

## FAQ

Q. What made you interested in developing a serial terminal?
A. I always had an interest in the lower level aspects of computing, as well as retro computing (mainly Unix machines) and thus always wanted to own a serial terminal. Unfortunately, there are a variety of issues surrounding this. Retro serial terminals often used CRTs, which I am sensitive to the high frequency pitch of the flyback transformer used in them. Teletypes, the precursor to serial terminals, require the use of paper and are often loud due to the printing mechanism. So I decided to develop my own serial terminal using modern components to fit my needs.

Q. Why use a IBM Model F instead of a standard USB keyboard?
A. I was given an IBM Model F by someone and it's been sitting in my closet ever since. I didn't feel like doing something boring such as a XT-protocol to USB adapter so I decided to use it as the keyboard for TamTerm, and learn how Keyboard Interrupts worked, since I'm so used to USB HID.

Q. Why call it TamTerm?
A. It's based on my actual name and adding Term (as in terminal) at the end. I removed the 'h' in my name so that it'll be easier to pronounce.

Q. Why use a much more expensive ePaper display as compared to an LCD (which are typically used for displays)?
A. While I understand the benefits for an LCD such as a higher refresh rate, I felt that ePaper's strengths were better fitting for my needs. The ability for the contents of the screen to stay on, with power only being needed for refreshing is something that I am interested in, as TamTerm isn't meant to be used for daily-driving and instead as a companion piece to someone's workflow. Moreover, the lack of colors on ePaper (I know some are able to do colour but not well) is not much of a concern for me since most serial terminals were monochrome anyways.

---

**TamTerm is a work in progress.** This repository documents the software, hardware, experiments, design decisions, and development process behind the project.
