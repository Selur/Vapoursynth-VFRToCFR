Description
===========

Converts Variable Frame Rate (VFR) video to a Constant Frame Rate (CFR) video through the use of Matroska Version 2 Timecodes.

Ported from the Avisynth plugin written by Nicholai Main.

One library serves VapourSynth (API 4, R55 or newer) and AviSynth+ (3.6 or newer). The VapourSynth namespace,
the function and its arguments are unchanged.

The filter only picks source frames and sets their duration properties; it does not touch pixel data, so
there is nothing for SIMD code to speed up.


Usage
=====
::

    vfrtocfr.VFRToCFR(clip clip, string timecodes, int fpsnum, int fpsden[, bint drop = True])

Parameters:
    *clip*
        Input clip.

    *timecodes*
        Name of the Matroska V2 Timecodes file.

    *fpsnum*
        Target output framerate numerator. Must be greater than 0.
        
    *fpsden*
        Target output framerate denominator. Must be greater than 0.
        
    *drop*
        If set to True, allows frame drops to acquire target framerate.
        Otherwise, throws an error if frames are dropped.

AviSynth+
=========
::

    VFRToCFR(clip, string timecodes, int fpsnum, int fpsden[, bool drop = true])

The arguments are those of the VapourSynth function. The video gets the new frame rate and frame count, audio
passes through unchanged. With AviSynth+ 3.7 or newer the frames carry ``_DurationNum``/``_DurationDen`` as in
VapourSynth. Load the library from the ``VFRToCFR-<version>-<platform>.zip`` of a release with ``LoadPlugin`` or
put it into the plugin folder.

Installation
============
Wheels for Windows x64, Linux x86_64 and macOS arm64 are attached to the GitHub releases::

    pip install vapoursynth_vfrtocfr-<version>-py3-none-<platform>.whl

The wheel puts the plugin into ``site-packages/vapoursynth/plugins``, where VapourSynth autoloads it.
The ``VFRToCFR-<version>-<platform>.zip`` files hold the bare library for AviSynth+ and manual installs.

Building from sources
=====================
You need `The Meson Build System <http://mesonbuild.com>`_ installed. Without system VapourSynth headers the
vendored API 4 headers in ``include/vapoursynth`` are used; the AviSynth+ headers are vendored in
``include/avisynth``.
::

    $ meson setup build --buildtype release && ninja -C build

Tests::

    $ python3 test/test_vfrtocfr.py build/libvfrtocfr.so
