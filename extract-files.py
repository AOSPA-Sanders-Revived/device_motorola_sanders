#!/usr/bin/env -S PYTHONPATH=../../../tools/extract-utils python3
#
# SPDX-FileCopyrightText: 2026-2027 Paranoid Android
# SPDX-License-Identifier: Apache-2.0
#

from pathlib import Path

from extract_utils.tools import (
    DEFAULT_PATCHELF_VERSION,
    patchelf_version_path_map,
)
from extract_utils.utils import run_cmd

from extract_utils.fixups_lib import (
    lib_fixups,
    lib_fixups_user_type,
)
from extract_utils.fixups_blob import (
    blob_fixup,
    blob_fixups_user_type,
)
from extract_utils.main import (
    ExtractUtils,
    ExtractUtilsModule,
)


PPEISCORE_SYMBOL_RENAMES = (
    ("glGetProgramBinary", "glGetProgramBinaryOES"),
    ("glProgramBinary", "glProgramBinaryOES"),
)


# The legacy blob uses core GL names, while the vendor GLES ABI exports OES
# symbols. Keep this map next to the fixup so extraction stays deterministic.
def rename_ppeiscore_symbols(
    _ctx, _file, file_path, *_args, tmp_dir=None, **_kwargs
):
    if tmp_dir is None:
        raise RuntimeError("ppeiscore symbol fixup requires a temporary directory")

    symbol_map = Path(tmp_dir, "ppeiscore-symbols.map")
    symbol_map.write_text(
        "\n".join(
            f"{old} {new}" for old, new in PPEISCORE_SYMBOL_RENAMES
        )
        + "\n",
        encoding="utf-8",
    )
    run_cmd(
        [
            patchelf_version_path_map[DEFAULT_PATCHELF_VERSION],
            "--rename-dynamic-symbols",
            str(symbol_map),
            file_path,
        ]
    )

namespace_imports = [
    'device/motorola/sanders',
    'hardware/motorola',
    'vendor/qcom/common/system/bt',
    'vendor/qcom/common/vendor/adreno/5xx',
    'vendor/qcom/common/vendor/display',
    'vendor/qcom/common/vendor/display/4.9',
    'vendor/qcom/common/vendor/gps-legacy',
]


def lib_fixup_vendor_suffix(lib: str, partition: str, *args, **kwargs):
    return f'{lib}_{partition}' if partition == 'vendor' else None


lib_fixups: lib_fixups_user_type = {
    **lib_fixups,
    (
        'com.qualcomm.qti.imscmservice@2.0',
        'com.qualcomm.qti.imscmservice@2.1',
        'com.qualcomm.qti.imscmservice@2.2',
        'com.qualcomm.qti.uceservice@2.0',
        'com.qualcomm.qti.uceservice@2.1',
        'com.qualcomm.qti.uceservice@2.2',
        'com.qualcomm.qti.uceservice@2.3',
        'vendor.display.color@1.0',
        'vendor.display.postproc@1.0',
        'vendor.qti.data.factory@2.0',
        'vendor.qti.data.factory@2.1',
        'vendor.qti.data.factory@2.2',
        'vendor.qti.data.factory@2.3',
        'vendor.qti.data.mwqem@1.0',
        'vendor.qti.data.slm@1.0',
        'vendor.qti.hardware.data.cne.internal.api@1.0',
        'vendor.qti.hardware.data.cne.internal.constants@1.0',
        'vendor.qti.hardware.data.cne.internal.server@1.0',
        'vendor.qti.hardware.data.connection@1.0',
        'vendor.qti.hardware.data.connection@1.1',
        'vendor.qti.hardware.data.dynamicdds@1.0',
        'vendor.qti.hardware.data.iwlan@1.0',
        'vendor.qti.hardware.data.latency@1.0',
        'vendor.qti.hardware.data.lce@1.0',
        'vendor.qti.hardware.data.qmi@1.0',
        'vendor.qti.hardware.mwqemadapter@1.0',
        'vendor.qti.hardware.radio.am@1.0',
        'vendor.qti.hardware.radio.ims@1.0',
        'vendor.qti.hardware.radio.ims@1.1',
        'vendor.qti.hardware.radio.ims@1.2',
        'vendor.qti.hardware.radio.ims@1.3',
        'vendor.qti.hardware.radio.ims@1.4',
        'vendor.qti.hardware.radio.ims@1.5',
        'vendor.qti.hardware.radio.ims@1.6',
        'vendor.qti.hardware.radio.ims@1.7',
        'vendor.qti.hardware.radio.internal.deviceinfo@1.0',
        'vendor.qti.hardware.radio.lpa@1.0',
        'vendor.qti.hardware.radio.lpa@1.1',
        'vendor.qti.hardware.radio.lpa@1.2',
        'vendor.qti.hardware.radio.qcrilhook@1.0',
        'vendor.qti.hardware.radio.qtiradio@1.0',
        'vendor.qti.hardware.radio.qtiradio@2.0',
        'vendor.qti.hardware.radio.qtiradio@2.1',
        'vendor.qti.hardware.radio.qtiradio@2.2',
        'vendor.qti.hardware.radio.qtiradio@2.3',
        'vendor.qti.hardware.radio.qtiradio@2.4',
        'vendor.qti.hardware.radio.uim@1.0',
        'vendor.qti.hardware.radio.uim@1.1',
        'vendor.qti.hardware.radio.uim@1.2',
        'vendor.qti.hardware.radio.uim_remote_client@1.0',
        'vendor.qti.hardware.radio.uim_remote_client@1.1',
        'vendor.qti.hardware.radio.uim_remote_client@1.2',
        'vendor.qti.hardware.radio.uim_remote_server@1.0',
        'vendor.qti.hardware.slmadapter@1.0',
        'vendor.qti.ims.callcapability@1.0',
        'vendor.qti.ims.callinfo@1.0',
        'vendor.qti.ims.factory@1.0',
        'vendor.qti.ims.factory@1.1',
        'vendor.qti.ims.rcsconfig@1.0',
        'vendor.qti.ims.rcsconfig@1.1',
        'vendor.qti.ims.rcsconfig@2.0',
        'vendor.qti.ims.rcsconfig@2.1',
        'vendor.qti.latency@2.0',
        'vendor.qti.latency@2.1',
    ): lib_fixup_vendor_suffix,
}

blob_fixups: blob_fixups_user_type = {

    'vendor/bin/hw/android.hardware.biometrics.fingerprint@2.1-fpcservice': blob_fixup()
        .binary_regex_replace(b'/firmware/image', b'/vendor/f/image'),

    'vendor/etc/init/android.hardware.biometrics.fingerprint@2.1-service.rc': blob_fixup()
        .regex_replace('group system input 9015', 'group system uhid input 9015'),

    (
        'vendor/bin/hw/android.hardware.biometrics.fingerprint@2.1-fpcservice',
        'vendor/lib/com.fingerprints.extension@1.0_vendor.so',
    ): blob_fixup()
        .replace_needed('libhidlbase.so', 'libhidlbase-v32.so'),

    'vendor/lib/libmmcamera2_sensor_modules.so': blob_fixup()
        .binary_regex_replace(b'/system/etc/camera/', b'/vendor/etc/camera/'),

    'vendor/lib/libmot_gpu_mapper.so': blob_fixup()
        .replace_needed('libgui.so', 'libgui_shim_vendor.so')
        .add_needed('libgui_vendor.so')
        .add_needed('libcamera_graphicbuffer_shim.so')
        .binary_regex_replace(b'(_ZNK?7android13)GraphicBuffer', rb'\1SandersBuffer'),

    (
        'vendor/lib/libmmcamera_pdaf.so',
        'vendor/lib/libmmcamera_pdafcamif.so',
        'vendor/lib/libmmcamera_tintless_bg_pca_algo.so',
    ): blob_fixup()
        .add_needed('liblog.so'),

    'vendor/lib/libllvd_smore.so': blob_fixup()
        .add_needed('liblog.so'),

    'vendor/lib/libmmcamera_hdr_gb_lib.so': blob_fixup()
        .add_needed('liblog.so'),
    'vendor/lib/libmmcamera2_stats_modules.so': blob_fixup()
        .replace_needed('libgui.so', 'libgui_shim_vendor.so')
        .remove_needed('libandroid.so')
        .binary_regex_replace(b'\x60\xf9\x5f\x07', b'\x60\xf9\x4f\x07'),

    'vendor/lib/libmmcamera_vstab_module.so': blob_fixup()
        .replace_needed('libgui.so', 'libgui_shim_vendor.so')
        .remove_needed('libandroid.so'),

    'vendor/lib/libmmcamera_ppeiscore.so': blob_fixup()
        .replace_needed('libgui.so', 'libgui_shim_vendor.so')
        .remove_needed('libandroid.so')
        .call(rename_ppeiscore_symbols)
        .add_needed('libcamera_graphicbuffer_shim.so')
        .binary_regex_replace(b'(_ZNK?7android13)GraphicBuffer', rb'\1SandersBuffer'),

    (
        'vendor/lib/libchromaflash.so',
        'vendor/lib/libmmcamera_hdr_gb_lib.so',
        'vendor/lib/liboptizoom.so',
        'vendor/lib/libseemore.so',
        'vendor/lib/libtrueportrait.so',
        'vendor/lib/libubifocus.so',
    ): blob_fixup()
        .replace_needed('libstdc++.so', 'libstdc++_vendor.so'),
}

module = ExtractUtilsModule(
    'sanders',
    'motorola',
    blob_fixups=blob_fixups,
    lib_fixups=lib_fixups,
    namespace_imports=namespace_imports,
)

if __name__ == '__main__':
    utils = ExtractUtils.device(module)
    utils.run()
