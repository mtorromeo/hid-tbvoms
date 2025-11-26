# Turtle Beach VelocityOne Multi-Shift Linux Driver

Native Linux kernel driver for the [Turtle Beach VelocityOne Multi-Shift](https://eu.turtlebeach.com/products/velocity-one-multi-shift) racing shifter.

## Features

- Native HID driver with custom input device
- Supports 8 gear positions
- Shift up/down buttons
- High/Low mode button
- Analog handbrake (16-bit)
- Mode detection (H-Pattern, Sequential, Handbrake)

## Prerequisites

Kernel headers and build tools are required.

On Debian/Ubuntu:
```bash
sudo apt install linux-headers-$(uname -r) build-essential
```
On Fedora:
```bash
sudo dnf install kernel-devel
```
On Arch:
```bash
sudo pacman -S linux-headers
```

## Building and Testing

1.  Build the module:
    ```bash
    make
    ```

2.  Load the module:
    ```bash
    sudo insmod hid-tbvoms.ko
    ```

3.  Check `dmesg` for driver messages:
    ```bash
    sudo dmesg | tail
    ```

4.  Test inputs with `evtest` or `jstest`:
    ```bash
    evtest
    ```

## Installation (DKMS)

To install permanently with automatic rebuild on kernel updates:

1.  Install DKMS:
    ```bash
    sudo apt install dkms  # Debian/Ubuntu
    sudo dnf install dkms  # Fedora
    sudo pacman -S dkms    # Arch
    ```

2.  Copy source to `/usr/src`:
    ```bash
    sudo mkdir -p /usr/src/hid-tbvoms-1.0
    sudo cp hid-tbvoms.c dkms.conf Makefile /usr/src/hid-tbvoms-1.0/
    ```

3.  Install with DKMS:
    ```bash
    sudo dkms add -m hid-tbvoms -v 1.0
    sudo dkms install -m hid-tbvoms -v 1.0
    ```

4.  Install udev rules for proper permissions:
    ```bash
    sudo cp 20-turtlebeach-velocityone-multishift.rules /etc/udev/rules.d/
    sudo udevadm control --reload-rules
    sudo udevadm trigger

## Input Mapping

### Buttons
- BTN_0 through BTN_7: Gear positions 1-8
- BTN_GEAR_UP: Shift up button
- BTN_GEAR_DOWN: Shift down button
- BTN_MODE: High/Low mode button

### Axes
- ABS_Y: Handbrake (0-65535)

## Troubleshooting

### Device permissions
The included udev rules automatically grant access to logged-in users via the `uaccess` tag. If you still have permission issues:
```bash
sudo udevadm control --reload-rules
sudo udevadm trigger --subsystem-match=hidraw --attr-match=idVendor=10f5
```

## License

This project is licensed under the **GPL-2.0-or-later** license. This license was chosen specifically to allow this code to be used as a reference or directly ported for a future upstream Linux kernel driver implementation.

## Affiliate links

Consider using this affiliate links to sponsor the project.

- [amazon.it](https://amzn.to/4rjgJza)
- [amazon.de](https://amzn.to/4og6XLi)
- [amazon.co.uk](https://amzn.to/4rr3gWi)
