#
# SPDX-FileCopyrightText: 2026-2027 Paranoid Android
# SPDX-License-Identifier: Apache-2.0
#

def FullOTA_InstallEnd(info):
  OTA_InstallEnd(info)

def IncrementalOTA_InstallEnd(info):
  OTA_InstallEnd(info)

def OTA_InstallEnd(info):
  info.script.Print("Configuring device-specific features...")
  info.script.AppendExtra('package_extract_file("install/bin/check_device.sh", "/tmp/check_device.sh");')
  info.script.AppendExtra('run_program("/system/bin/sh", "/tmp/check_device.sh");')
