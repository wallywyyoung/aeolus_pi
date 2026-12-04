##  Copyright (C) 2025 Wally Young <wallywyyoung@users.noreply.github.com>
##  Copyright (C) 2021 Arthur Benilov <arthur.benilov@gmail.com>
##
##  This program is free software; you can redistribute it and/or modify
##  it under the terms of the GNU General Public License as published by
##  the Free Software Foundation; either version 3 of the License, or
##  (at your option) any later version.
##
##  This program is distributed in the hope that it will be useful,
##  but WITHOUT ANY WARRANTY; without even the implied warranty of
##  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
##  GNU General Public License for more details.
##
##  You should have received a copy of the GNU General Public License
##  along with this program.  If not, see <http://www.gnu.org/licenses/>.

cmake_minimum_required(VERSION 3.25)

project(aeolus_pi)

include(GNUInstallDirs)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3 -ffast-math")

include_directories(Source)

add_executable(aeolus_pi
        Source/EngineGlobal.cpp
        Source/EngineGlobal.h
        Source/main.cpp
        Source/MemoryConstants.h
        Source/MidiData.cpp
        Source/MidiData.h
        Source/ObjectBuffer.h
        Source/StaticAudioBuffer.h
        Source/AudioBuffer.cpp
        Source/AudioBuffer.h
        Source/IOManager.cpp
        Source/IOManager.h
        Source/aeolus/AddSynth.h
        Source/aeolus/SmoothFloat.cpp
        Source/aeolus/SmoothFloat.h
        Source/aeolus/Division.cpp
        Source/aeolus/Division.h
        Source/aeolus/DivisionFactory.cpp
        Source/aeolus/DivisionFactory.h
        Source/aeolus/HarmonicRankCurves.cpp
        Source/aeolus/HarmonicRankCurves.h
        Source/aeolus/Model.cpp
        Source/aeolus/Model.h
        Source/aeolus/RankCurve.cpp
        Source/aeolus/RankCurve.h
        Source/aeolus/Organ.cpp
        Source/aeolus/StaticPipe.cpp
        Source/aeolus/StaticPipe.h
        Source/aeolus/RankWave.cpp
        Source/aeolus/RankWave.h
        Source/aeolus/Scale.cpp
        Source/aeolus/Scale.h
        Source/aeolus/Semaphore.cpp
        Source/aeolus/Semaphore.h
        Source/aeolus/Sequencer.cpp
        Source/aeolus/Stop.h
        Source/aeolus/Voice.cpp
        Source/aeolus/VoicePool.cpp
        Source/aeolus/Worker.cpp
        Source/aeolus/Worker.h
        Source/aeolus/utilities/Range.cpp
        Source/aeolus/dsp/Envelope.cpp
        Source/aeolus/dsp/Envelope.h
        Source/aeolus/dsp/Chiff.cpp
        Source/aeolus/dsp/Chiff.h
        Source/aeolus/dsp/SpatialSource.cpp
        Source/aeolus/StopFactory.cpp
        Source/aeolus/utilities/SimdUtilities.cpp
        Source/aeolus/utilities/SimdUtilities.h
        Source/aeolus/dsp/DelayLineStatic.h
        Source/RestManager.h
        Source/RestManager.cpp
        Source/aeolus/PipeState.h
        Source/aeolus/WavetableMemoryManager.h
        Source/aeolus/WavetableMemoryManager.cpp
        Source/aeolus/PipeState.cpp
        Source/aeolus/dsp/LowPassFilter.h
        Source/aeolus/dsp/LowPassFilter.cpp
        Source/aeolus/dsp/StereoPartitionedConvolver.h
        Source/aeolus/dsp/StereoPartitionedConvolver.cpp
        Source/aeolus/dsp/Convolver.h
        Source/aeolus/dsp/DelayLegacy.h
        Source/ObjectBuffer.h
        Source/IMidiInterface.h
        Source/MidiInterface.cpp
        Source/MidiInterface.h
        Source/AudioInterface.cpp
        Source/AudioInterface.h
        Source/IAudioInterface.h
        Source/RealtimeHelpers.h
        Source/RealtimeWorker.cpp
        Source/RealtimeWorker.h
        Source/DivisionRenderer.cpp
        Source/DivisionRenderer.h
)

find_package(AudioFile CONFIG REQUIRED)
target_link_libraries(aeolus_pi PRIVATE AudioFile::AudioFile)

find_package(httplib CONFIG QUIET)
if(httplib_FOUND)
    target_link_libraries(aeolus_pi PRIVATE httplib::httplib)
else()
    find_package(Threads REQUIRED)
    find_path(HTTPLIB_INCLUDE_DIRECTORY httplib.h REQUIRED)
    target_include_directories(aeolus_pi SYSTEM PRIVATE ${HTTPLIB_INCLUDE_DIRECTORY})
    target_link_libraries(aeolus_pi PRIVATE Threads::Threads)
endif()

find_package(nlohmann_json CONFIG REQUIRED)
target_link_libraries(aeolus_pi PRIVATE nlohmann_json::nlohmann_json)

set(CMSIS_DSP_DIR ${CMAKE_SOURCE_DIR}/External/CMSIS-DSP)
include_directories(SYSTEM ${CMSIS_DSP_DIR}/include)
add_compile_definitions(ARM_MATH_NEON __GNUC_PYTHON__)

if(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    find_package(RtAudio CONFIG REQUIRED)
    target_link_libraries(aeolus_pi PRIVATE RtAudio::rtaudio)

    find_package(rtmidi CONFIG REQUIRED)
    target_link_libraries(aeolus_pi PRIVATE RtMidi::rtmidi)

    target_sources(aeolus_pi PRIVATE
            Source/RtMidiInterface.cpp
            Source/RtMidiInterface.h
            Source/RtAudioInterface.h
            Source/RtAudioInterface.cpp)

    target_compile_definitions(aeolus_pi PRIVATE MACOS)

    target_link_libraries(aeolus_pi PRIVATE ${CMSIS_DSP_DIR}/lib/macOS/libCMSISDSP.a)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_sources(aeolus_pi PRIVATE
            Source/AlsaAudioInterface.cpp
            Source/AlsaAudioInterface.h
            Source/AlsaMidiInterface.h
            Source/AlsaMidiInterface.cpp)
    find_package(ALSA REQUIRED)
    target_link_libraries(aeolus_pi PRIVATE ALSA::ALSA ${CMSIS_DSP_DIR}/lib/Linux/libCMSISDSP.a)
    target_compile_definitions(aeolus_pi PRIVATE LINUX AEOLUS_DATA_DIRECTORY="${CMAKE_INSTALL_FULL_DATADIR}/aeolus_pi")
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64|arm64")
        target_compile_options(aeolus_pi PRIVATE -mcpu=cortex-a72)
    endif()
endif()

target_compile_definitions(aeolus_pi PRIVATE $<$<CONFIG:Debug>:DEBUG>)
target_compile_options(aeolus_pi PRIVATE -Wall -Wextra -Wconversion -Wsign-conversion -Wdouble-promotion)

file(COPY Resources DESTINATION ${CMAKE_BINARY_DIR})

install(TARGETS aeolus_pi RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY Resources DESTINATION ${CMAKE_INSTALL_DATADIR}/aeolus_pi PATTERN "44100" EXCLUDE PATTERN "*.md" EXCLUDE PATTERN ".DS_Store" EXCLUDE)
