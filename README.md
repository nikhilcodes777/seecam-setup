# e-con Systems See3CAM Trigger Automator

This project provides a lightweight, automated way to configure an e-con Systems camera (e.g., See3CAM_24CUG) into hardware trigger mode with strobe output as soon as it is plugged into a Linux system via USB. 

It eliminates the need for manual script wrappers by compiling a standalone C++ binary and hooking it directly into Linux `udev` events. This is highly optimized for edge devices like the NVIDIA Jetson Orin.

## Building the Tool

Run make to compile the binary. By default, the strobe output is turned ON.
```bash
make
```

If you want to compile it with the strobe output turned OFF, you can override the macro at build time:
```bash
make STROBE=0
```

## Installation

To install the binary and the udev rule to your system, run the following command. This will place the binary in /usr/local/bin, copy the .rules file to /etc/udev/rules.d/, and automatically reload the udev daemon.

```bash
sudo make install
```

Once installed, simply unplug and replug your camera. The rule will trigger, and the camera will instantly be configured for hardware trigger mode.
Uninstallation

To completely remove the binary and the udev rules from your system, run:
``bash
sudo make uninstall
```

## Troubleshooting & Reading Logs

This program writes directly to the Linux system journal using syslog.

You can view the logs in real-time or check past events using journalctl.

To see the most recent logs:
```bash
sudo journalctl -t see3cam_wrapper
```

To "follow" the logs in real-time (useful while plugging/unplugging the camera):

```bash
sudo journalctl -f -t see3cam_wrapper
```

Expected Success Output:
Plaintext

May 25 15:14:30 orin-desktop see3cam_wrapper[1234]: Starting trigger configuration for /dev/hidraw1
May 25 15:14:31 orin-desktop see3cam_wrapper[1234]: Successfully executed trigger binary on /dev/hidraw1. (Strobe: ON)

If something goes wrong (e.g., device not ready):
Plaintext

May 25 15:15:00 orin-desktop see3cam_wrapper[1250]: Error: Device node /dev/hidraw1 not found or not a character device after delay.

(If you see this error, you may need to increase the std::this_thread::sleep_for delay in camtrigger.cpp to give the Jetson kernel more time to mount the HID node).
