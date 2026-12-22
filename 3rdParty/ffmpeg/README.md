# FFmpeg (LGPL shared libraries)

This directory vendors prebuilt **LGPL** shared libraries and headers for
Uniscope-2D's optional video module (`uniscope::video::VideoPlayer`). No FFmpeg
code is compiled into or statically linked into Uniscope-2D: the engine only
links the import libraries (Windows) or the shared objects (Android) at build
time and loads the shared libraries at run time, so the libraries remain
replaceable by the user.

## What is included

| Platform | Directory | ABI | Library files |
| --- | --- | --- | --- |
| Windows x64 | `windows/x64` | x86_64-w64-mingw32 | `bin/avcodec-62.dll`, `bin/avformat-62.dll`, `bin/avutil-60.dll`, `bin/swscale-9.dll`, `bin/swresample-6.dll`; import libs in `lib/` (both `.lib` and `lib*.dll.a`) |
| Windows x86 | `windows/x86` | i686-w64-mingw32 | same layout as x64 |
| Android arm64-v8a | `android/arm64-v8a` | aarch64, API 24+ | `libavcodec.so`, `libavformat.so`, `libavutil.so`, `libswscale.so`, `libswresample.so`, `libc++_shared.so` |
| Android x86_64 | `android/x86_64` | x86_64, API 24+ | same as arm64-v8a |

Headers are the FFmpeg 8.1 public headers shared by all platforms and live in
`include/`. All shipped libraries are FFmpeg 8.1 (libavcodec 62, libavformat 62,
libavutil 60, libswscale 9, libswresample 6).

Android 32-bit ABIs (armeabi-v7a, x86) are **not** shipped. If needed, build
them from FFmpeg 8.1 source with the LGPL configuration below and place the
resulting `.so` files in `android/<abi>/`.

## Provenance

### Windows builds

* Source: <https://github.com/FFmpeg-Builds/FFmpeg-Builds/releases>
  (official BtbN FFmpeg-Builds project)
  * x64: `https://github.com/FFmpeg-Builds/FFmpeg-Builds/releases/download/latest/ffmpeg-n8.1-latest-win64-lgpl-shared-8.1.zip`
    SHA-256 `B04C515E7EEB41DD5D7358E29131DB8C6A93931BE9E60A23DB3AF2F080FFA35B`
  * x86: `https://github.com/defisym/FFmpeg-Builds-Win32/releases/download/latest/ffmpeg-n8.1-latest-win32-lgpl-shared-8.1.zip`
    SHA-256 `DAEF2567FC574AC57198A5A0E74C62D8D9902BCDCE8AF3A8FA935E4F5A249C2B`
    (Win32 builds of the same BtbN build scripts)
* Release: `n8.1.4-43-gfc652537fd-20261221` (FFmpeg 8.1 branch), dated 2026-12-21.
* Configuration: `--enable-shared --disable-static --enable-version3`, with
  neither `--enable-gpl` nor `--enable-nonfree`. GPL-only codecs/encoders
  (x264, x265, xvid, xavs2, ...) are explicitly disabled in the build
  configuration.
* Only the runtime DLLs, import libraries and headers needed by Uniscope-2D are
  copied here (`avdevice`, `avfilter`, `ffmpeg.exe`, `ffplay.exe`, `ffprobe.exe`
  and documentation are omitted). The files themselves are unmodified.

### Android builds

* Source: FFmpegKit (maintained fork) 8.1.9 "full" AAR, LGPL 3.0:
  <https://repo1.maven.org/maven2/dev/ffmpegkit-maintained/ffmpeg-kit-full/8.1.9/ffmpeg-kit-full-8.1.9.aar>
  SHA-256 `40B52770A339AF3BF8C02D8A9808C89B5F0E0E56ECA39C10DC76C01B90F32306`
  * Project: <https://github.com/ffmpegkit-maintained/ffmpeg>
* Underlying FFmpeg: Android 8.1 LTS branch, configuration includes
  `--enable-version3 --enable-shared --disable-static`, no `--enable-gpl`
  and no `--enable-nonfree`.
* Only the `libavcodec`, `libavformat`, `libavutil`, `libswscale`,
  `libswresample` shared objects and the NDK `libc++_shared.so` runtime
  dependency are extracted from the AAR (the FFmpegKit wrapper JNI libraries
  are not used). The files themselves are unmodified.
* Built for `aarch64-linux-android24` / `x86_64-linux-android24`, so the
  minimum supported Android API level is 24.

## License

FFmpeg is licensed under the GNU Lesser General Public License (LGPL). The
builds shipped here use `--enable-version3`, so the applicable text is
**LGPL v3**, included verbatim as `LICENSE.txt` (FFmpeg builds) and
`LICENSE.ffmpeg-kit.txt` (FFmpegKit).

LGPL obligations for dynamic linking are met by:

1. **Dynamic linking only.** Uniscope-2D links FFmpeg at run time through the
   DLLs on Windows and the `.so` files on Android. No FFmpeg object code is
   incorporated into `uniscope-2d`. The static-engine (`uniscope-2d`) links
   only import stubs; the final executable/shared library depends on the
   separate FFmpeg shared libraries.
2. **Replaceable library.** Users may replace the files in `windows/*/bin`
   or `android/<abi>` with their own (possibly modified) FFmpeg 8.1 libraries
   built with the same ABI/soname (`avcodec-62`, `avformat-62`, `avutil-60`,
   `swscale-9`, `swresample-6` on Windows; unversioned `lib*.so` sonames on
   Android) without rebuilding Uniscope-2D.
3. **Source availability.** Corresponding FFmpeg source code is available from
   <https://ffmpeg.org/download.html> (FFmpeg 8.1 / 8.1.4 and later 8.1.x
   releases) and <https://github.com/FFmpeg/FFmpeg>. Android build scripts are
   at <https://github.com/ffmpegkit-maintained/ffmpeg>; Windows build scripts
   are at <https://github.com/BtbN/FFmpeg-Builds>.
4. **No additional restrictions.** No GPL or nonfree components are enabled,
   and Uniscope-2D does not impose license terms on the FFmpeg libraries.

The license texts must be redistributed alongside any application that ships
these shared libraries. Keep this directory (or at least the license files,
this notice, and the source offer above) in your distribution.

## Linking notes

* Windows: copy the five DLLs (`avcodec-62.dll`, `avformat-62.dll`,
  `avutil-60.dll`, `swscale-9.dll`, `swresample-6.dll`) next to the
  application executable. The DLLs depend only on system DLLs and each other.
* Android: package `libavcodec.so`, `libavformat.so`, `libavutil.so`,
  `libswscale.so`, `libswresample.so` **and** `libc++_shared.so` in the APK's
  `lib/<abi>/` directory. Every `.so` advertises the unversioned soname
  (`libavcodec.so`, etc.), so packaging the files under those exact names is
  sufficient.
