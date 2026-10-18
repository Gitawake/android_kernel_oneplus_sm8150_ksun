# hotdog KSU Next 3.4.2: first-install seccomp fix

ROM baseline: official LOS23.2-20261009, kernel 0521dc291cf10bd754fb5ff385e74875c406d577.

A clean device can detect the built-in KSU driver in the manager but cannot start its root shell. The manager launches ksud after exec, losing its CLOEXEC driver fd; ksud's fallback reboot-based fd-install request is rejected by the Android app seccomp filter. The previous 4.14 compatibility port correctly avoided interpreting the unavailable 5.11 action cache, but omitted equivalent admission for the bootstrap request. Existing installations could hide this via the su-compatible fallback and an already installed daemon.

For this built-in 4.14 port, kernel/seccomp.c consults a KSU helper for the exact native reboot fd-install protocol. The helper requires the two KSU magic values, command zero, native architecture, and KSU authorization of current. Unauthorized UIDs, compat calls, ordinary reboot calls, and other syscalls retain their original filtering. No global seccomp/SELinux change is made.

Build includes integration/ksu_seccomp_probe.c. On device, test ordinary reboot denial under an explicit BPF filter, allowed driver's fd retrieval for the already authorized ADB shell, and continued denial after dropping to nobody. Then temporarily remove only the installed daemon while retaining a root rescue shell; restart the official manager with LOS Root debugging disabled and verify it can bootstrap ksud through its packaged binary. Restore the backup if it fails. Permanent flashing requires these checks plus normal boot, Root, SELinux, Wi-Fi and stock module ABI checks.

Do not claim this source fix is device-tested until recorded validation completes. Existing working boot and /data/adb backups are kept locally and are not committed.
