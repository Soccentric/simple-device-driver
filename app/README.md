# simple-device-driver  

## Overview  

`simple-device-driver` is a Linux kernel module that implements a software‑based PWM (Pulse‑Width Modulation) generator for the Raspberry Pi platform. By using GPIO bit‑banging together with high‑resolution kernel timers, the driver can toggle any GPIO pin according to user‑defined frequency and duty‑cycle parameters. The module exposes a clean user‑space interface through **ioctl** calls (and optional **sysfs** attributes) so that ordinary applications can adjust PWM characteristics on the fly, without needing to recompile kernel code or reload the module. This approach bypasses the limited number of hardware PWM channels available on the Pi, making it possible to drive dozens of LEDs, servos, or motor controllers simultaneously—albeit at the cost of higher CPU usage and slightly reduced timing precision compared to dedicated hardware PWM blocks.  

## Purpose & Benefits  

The primary goal of this project is to provide a **flexible, easy‑to‑use PWM solution** for hobbyists, educators, and developers who need more PWM outputs than the Raspberry Pi’s built‑in hardware can supply. Because the driver runs entirely in kernel space, it can achieve sub‑millisecond timing accuracy using the kernel’s high‑resolution timers, which is sufficient for many soft‑real‑time applications such as LED dimming, PWM‑controlled fans, or hobby‑grade servo control.  

Key benefits include:  

* **Pin‑agnostic operation** – any GPIO can become a PWM output, removing the hardware constraints of the native PWM controller.  
* **Dynamic reconfiguration** – change frequency and duty cycle at runtime via a simple ioctl interface, enabling real‑time effects like fading LEDs or variable‑speed motor control.  
* **Zero‑dependency user‑space** – the driver communicates through standard Linux mechanisms, so no special libraries are required; a tiny C or Python wrapper can be written in a few lines.  
* **Open‑source transparency** – the full source is provided under the MIT license, allowing you to study, modify, or extend the implementation for custom needs.  

## Features  

| Feature | Description |
|---------|-------------|
| **Software PWM** | Generates PWM by toggling GPIO pins in a high‑resolution kernel timer callback. |
| **Configurable frequency** | Supports frequencies from a few Hz up to ~10 kHz (limited by CPU load). |
| **Adjustable duty cycle** | Duty cycle can be set with 1 % resolution (0‑100 %). |
| **Multiple channels** | Instantiate the driver on any number of GPIOs simultaneously. |
| **User‑space API** | `ioctl` commands `SET_FREQ`, `SET_DUTY`, `GET_STATUS`; optional sysfs entries for quick debugging. |
| **Runtime safety** | The driver validates parameters and gracefully disables PWM if timing constraints cannot be met. |
| **Debug output** | Kernel log messages (via `pr_debug`) help trace state changes and timing issues. |

## Getting Started  

### Prerequisites  

* Raspberry Pi running a recent 64‑bit Linux kernel (5.10+ recommended).  
* Development tools: `make`, `gcc`, `kernel-headers` (e.g., `raspbian-linux-headers`).  
* Root privileges (required to load kernel modules and access GPIOs).  

### Build & Install  

```bash
# Clone the repository
git clone https://github.com/yourname/simple-device-driver.git
cd simple-device-driver

# Build the kernel module
make

# Install the module (requires sudo)
sudo insmod simple_pwm.ko

# Verify that the module loaded
lsmod | grep simple_pwm
dmesg | tail -n 10
```

### Usage Example  

A tiny C program (`pwm_test.c`) demonstrates how to set a 1 kHz PWM with a 30 % duty cycle on GPIO 18:

```c
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include "simple_pwm.h"   // generated header with ioctl numbers

int main(void)
{
    int fd = open("/dev/simple_pwm0", O_RDWR);
    if (fd < 0) { perror("open"); return 1; }

    struct pwm_cfg cfg = { .frequency = 1000, .duty_cycle = 30 };
    if (ioctl(fd, PWM_IOCTL_SET_CFG, &cfg) < 0) {
        perror("ioctl");
        close(fd);
        return 1;
    }

    /* PWM now runs until the program exits or the driver is unloaded */
    sleep(10);
    close(fd);
    return 0;
}
```

Compile and run:

```bash
gcc -o pwm_test pwm_test.c
sudo ./pwm_test
```

The LED (or whatever device) attached to GPIO 18 will pulse at the configured parameters for ten seconds.

## Uninstall  

```bash
sudo rmmod simple_pwm
make clean
```

## Contributing  

Contributions are welcome! Feel free to open issues, submit pull requests, or propose enhancements such as:

* Adding a Python wrapper using `ctypes` or `cffi`.  
* Implementing a higher‑resolution busy‑wait loop for frequencies >10 kHz.  
* Providing a `devfs` character device per channel for easier multi‑channel handling.  

Please follow the standard GitHub workflow: fork, create a feature branch, commit, and open a PR.

## License  

This project is released under the **MIT License** – see the `LICENSE` file for details.  

---  

*Happy hacking, and enjoy the flexibility of software PWM on your Raspberry Pi!*