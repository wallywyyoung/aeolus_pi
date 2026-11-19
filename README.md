Pipe organ emulator using additive synthesis as a macOS or Linux stand-alone executable. Also contains tooling to generate a Raspberry Pi 4B Buildroot image with shairport-sync to function both as an organ and an AirPlay speaker.

Aeolus was originally developed by Fons Adriaensen and presented in 2004. The original implementation is for Linux and can be found [here](https://kokkinizita.linuxaudio.org/linuxaudio/aeolus/).  This project leverages the original Aeolus, as well as Arthur Benilov's [JUCE](https://github.com/juce-framework/JUCE) fork, [aeolus_plugin](https://github.com/Archie3d/aeolus_plugin).

This implementation has been hyper-optimized for the Raspberry Pi 4B with the Apple 3.5mm USB-C adapter to deliver the best sound with the lowest latency. JUCE was removed in favor of ALSA with CMSIS-DSP.

This implementation runs headless with a REST API to control stops settings.