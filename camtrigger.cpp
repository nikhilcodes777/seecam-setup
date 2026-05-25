#include <chrono>
#include <fcntl.h>
#include <iostream>
#include <string.h>
#include <sys/select.h>
#include <sys/stat.h>
#include <syslog.h>
#include <thread>
#include <unistd.h>

// Configuration Macro: Set to 1 for ON, 0 for OFF
// Can be overridden at compile time via -DSTROBE=1 or -DSTROBE=0
#ifndef STROBE
#define STROBE 1
#endif

// e-con Systems cameras expect exactly 65 bytes for their HID reports
constexpr int kBufferLength = 65;

// Named Constants
constexpr unsigned char kOsCode = 0x70;
constexpr unsigned char kLinuxOs = 0x01;
constexpr unsigned char kCameraControl24Cug = 0xA8;
constexpr unsigned char kSetStreamMode24Cug = 0x1C;
constexpr unsigned char kModeTrigger = 0x01;
constexpr unsigned char kAutoLockDisabled = 0x00;
constexpr unsigned char kSetStrobe24Cug = 0x16;
constexpr unsigned char kStrobeOff = 0x00;
constexpr unsigned char kStrobeOn = 0x01;

bool send_hid_cmd(int hid_fd, unsigned char *out_buf, unsigned char *in_buf) {
  if (write(hid_fd, out_buf, kBufferLength) < 0) {
    return false;
  }

  fd_set rfds;
  FD_ZERO(&rfds);
  FD_SET(hid_fd, &rfds);

  struct timeval tv;
  tv.tv_sec = 2; // 2-second timeout
  tv.tv_usec = 0;

  if (select(hid_fd + 1, &rfds, nullptr, nullptr, &tv) <= 0) {
    return false;
  }

  return read(hid_fd, in_buf, kBufferLength) >= 0;
}

int main(int argc, char **argv) {
  // Initialize syslog (equivalent to 'logger -t see3cam_wrapper' in bash)
  openlog("see3cam_wrapper", LOG_PID | LOG_CONS, LOG_USER);

  if (argc < 2) {
    syslog(LOG_ERR, "Error: No device path provided by udev.");
    closelog();
    return 1;
  }

  const char *device_path = argv[1];
  syslog(LOG_INFO, "Starting trigger configuration for %s", device_path);

  // Give the kernel a moment to finish creating all sysfs links and permissions
  std::this_thread::sleep_for(std::chrono::milliseconds(500));

  // Check if the device node actually exists and is a character device
  struct stat st;
  if (stat(device_path, &st) != 0 || !S_ISCHR(st.st_mode)) {
    syslog(LOG_ERR,
           "Error: Device node %s not found or not a character device after "
           "delay.",
           device_path);
    closelog();
    return 1;
  }

  int hid_fd = open(device_path, O_RDWR | O_NONBLOCK);
  if (hid_fd < 0) {
    syslog(LOG_ERR, "Error: Could not open %s for read/write.", device_path);
    closelog();
    return 1;
  }

  unsigned char out_buf[kBufferLength];
  unsigned char in_buf[kBufferLength];

  // --- Step 1: Send Linux OS Code ---
  memset(out_buf, 0, sizeof(out_buf));
  memset(in_buf, 0, sizeof(in_buf));
  out_buf[1] = kOsCode;
  out_buf[2] = kLinuxOs;

  if (!send_hid_cmd(hid_fd, out_buf, in_buf)) {
    syslog(LOG_ERR, "Error: Failed to send OS identification to %s",
           device_path);
    close(hid_fd);
    closelog();
    return 1;
  }

  // --- Step 2: Set Stream Mode to Trigger ---
  memset(out_buf, 0, sizeof(out_buf));
  memset(in_buf, 0, sizeof(in_buf));
  out_buf[1] = kCameraControl24Cug;
  out_buf[2] = kSetStreamMode24Cug;
  out_buf[3] = kModeTrigger;
  out_buf[4] = kAutoLockDisabled;

  if (!send_hid_cmd(hid_fd, out_buf, in_buf)) {
    syslog(LOG_ERR, "Error: Failed to set Trigger mode on %s", device_path);
    close(hid_fd);
    closelog();
    return 1;
  }

  // --- Step 3: Set Strobe Mode ---
  memset(out_buf, 0, sizeof(out_buf));
  memset(in_buf, 0, sizeof(in_buf));
  out_buf[1] = kCameraControl24Cug;
  out_buf[2] = kSetStrobe24Cug;
  out_buf[3] = (STROBE == 1) ? kStrobeOn : kStrobeOff;

  if (!send_hid_cmd(hid_fd, out_buf, in_buf)) {
    syslog(LOG_ERR, "Error: Failed to set Strobe mode on %s", device_path);
    close(hid_fd);
    closelog();
    return 1;
  }

  syslog(LOG_INFO, "Successfully executed trigger binary on %s. (Strobe: %s)",
         device_path, (STROBE == 1) ? "ON" : "OFF");

  close(hid_fd);
  closelog();
  return 0; // Success
}
