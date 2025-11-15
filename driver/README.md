# simple-device-driver  

## Overview  

`simple-device-driver` is a Linux kernel module that implements a software‑based PWM (Pulse Width Modulation) generator for Raspberry Pi GPIO pins. By using precise kernel timers and bit‑banging techniques, the driver can toggle any GPIO pin to produce PWM signals without relying on the limited hardware PWM channels built into the SoC. The module presents a clean user‑space interface (via `ioctl` and optional sysfs entries) that lets applications adjust frequency and duty‑cycle parameters on the fly, making it ideal for projects that need many independent PWM outputs—such as LED dimming arrays, motor control, or custom communication protocols.  

## Purpose & Benefits  

The primary goal of this driver is to overcome the hardware PWM constraints of the Raspberry Pi while keeping the implementation entirely within the kernel, ensuring low‑latency timing and consistent behavior across reboots. Because the PWM generation is performed in software, any GPIO pin can become a PWM output, dramatically expanding the number of concurrent signals a developer can manage. While CPU‑intensive and less precise than dedicated hardware PWM, the approach provides unmatched flexibility: users can modify frequency (from a few Hz up to several kHz) and duty‑cycle (0‑100 %) at runtime without recompiling or reloading the module. This makes rapid prototyping and dynamic control loops straightforward, especially in hobbyist or educational environments where hardware resources are scarce.  

## Key Features  

- **Full‑GPIO PWM support** – Any available GPIO pin can be configured as a PWM output.  
- **Dynamic configuration** – Change frequency and duty cycle via `ioctl` calls or by writing to sysfs attributes (`/sys/class/simple_pwm/...`).  
- **Kernel‑timer based timing** – High‑resolution timers guarantee tight control over the on/off periods.  
- **Thread‑safe API** – Multiple processes can safely open the character device (`/dev/simple_pwm`) and issue concurrent configuration commands.  
- **Configurable resolution** – Users can select the timer granularity (nanosecond, microsecond) at module load time.  
- **Debugging aids** – Optional `debug` module parameter prints timing statistics to `dmesg`.  

## Getting Started  

### Prerequisites  

- Raspberry Pi running a recent Linux kernel (5.10+ recommended).  
- Kernel headers installed (`sudo apt-get install raspberrypi-kernel-headers`).  
- Basic development tools (`make`, `gcc`).  

### Build & Install  

```bash
git clone https://github.com/yourname/simple-device-driver.git
cd simple-device-driver
make
sudo insmod simple_pwm.ko   # load the module
sudo mknod /dev/simple_pwm c <major> 0   # replace <major> with the number shown in dmesg
```

### Usage Example  

```c
int fd = open("/dev/simple_pwm", O_RDWR);
struct pwm_cfg cfg = { .gpio = 18, .freq_hz = 1000, .duty_cycle = 45 };
ioctl(fd, SIMPLE_PWM_IOCTL_CONFIG, &cfg);
close(fd);
```

Or via sysfs:

```bash
echo 23 > /sys/class/simple_pwm/gpio      # select GPIO 23
echo 2000 > /sys/class/simple_pwm/frequency
echo 30 > /sys/class/simple_pwm/duty
```

### Uninstall  

```bash
sudo rmmod simple_pwm
sudo rm /dev/simple_pwm
```

## License  

`simple-device-driver` is released under the GPL‑2.0 license. See the `LICENSE` file for details.  

---  

Feel free to open issues, submit pull requests, or ask questions on the repository. Happy PWM hacking!