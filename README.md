# Mac Sensors

A GTK 4 application that shows the temperatures and fans of an Intel Mac on
a drawing of the machine, for illumos (OpenIndiana).

| Mac Pro (Late 2013) | iMac (21.5-inch, Late 2013) |
|---|---|
| ![Mac Pro](screenshots/macpro6-1.png) | ![iMac](screenshots/imac14-1.png) |

## Data sources

- The Apple System Management Controller, through `smcstat -p` of the
  illumos `applesmc` driver (temperatures, fans).
- The kernel sensor framework, `/dev/sensors/temperature/*`
  (`SENSOR_IOCTL_SCALAR`): CPU and chipset temperatures on any machine
  (coretemp, pchtemp, amdnbtemp, ...). The nodes are root 0600 and
  `ksensor_open()` requires `sys_devices`, so as a normal user the app
  reads them through a small helper, `/usr/lib/mac-sensors/ksensor-read`,
  run with `pfexec(1)`. The rights profile "Mac Sensors"
  (`/etc/security/exec_attr.d/mac-sensors`) gives the helper only
  `file_dac_read` and `sys_devices`, and `prof_attr.d/mac-sensors` adds
  the profile to "Console User", so the user at the console has it
  without any `usermod`. Other users can get it with
  `usermod -P +"Mac Sensors" <user>`. The helper takes no arguments,
  reads only the nodes under `/dev/sensors/temperature`, and drops its
  privileges once they are read. The GTK app itself runs without
  privileges.

The SMC runs the fans on its own. The presets Auto, Cool, Cooler and Max
are set through `smcfan(8)` with `pfexec(1)` and the rights profile "Apple
SMC Fan Control" (both from the applesmc driver); they are hidden where
`smcfan` cannot set the fans.

Profiles (by SMBIOS product name): Mac Pro (Late 2013, MacPro6,1), the
iMacs of 2011 to 2013 and the MacBook Pros of 2016 and 2017
(MacBookPro13,x and 14,x); the iMac and MacBook Pro cards are chosen from
the keys the SMC offers. Other machines get the cards without a drawing. All drawings are
the project's own.

## Requirements

Python 3, PyGObject with GTK 4, pycairo; a C compiler for the helper.

## Install

    make install DESTDIR=/path/to/proto PREFIX=/usr PYTHON=/usr/bin/python3.9

## Licence

CDDL 1.0, see LICENSE. Copyright 2026 Ignacio Soriano.
