# WMM2025

This directory contains selected files from the official NOAA/NCEI
World Magnetic Model 2025 distribution.

Vendored unchanged:
- GeomagnetismLibrary.c
- GeomagnetismHeader.h
- WMM.COF
- WMM2025_TEST_VALUES.txt
- WMM_Readme.txt

The WMM source code states that it is public-domain U.S. Government
material.

`src/navigation/magnetic/Wmm2025Coefficients.h` is generated from the
vendored WMM.COF file and allows the plugin to use the coefficients
without depending on an external runtime data-file path.
