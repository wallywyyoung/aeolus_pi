// ----------------------------------------------------------------------------
//
//  Copyright (C) 2026 Wally Young <wallywyyoung@users.noreply.github.com>
//
//  This program is free software; you can redistribute it and/or modify
//  it under the terms of the GNU General Public License as published by
//  the Free Software Foundation; either version 3 of the License, or
//  (at your option) any later version.
//
//  This program is distributed in the hope that it will be useful,
//  but WITHOUT ANY WARRANTY; without even the implied warranty of
//  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//  GNU General Public License for more details.
//
//  You should have received a copy of the GNU General Public License
//  along with this program.  If not, see <http://www.gnu.org/licenses/>.
//
// ----------------------------------------------------------------------------

#include "AudioInterface.h"
#ifdef LINUX
#include "AlsaAudioInterface.h"
#elifdef MACOS
#include "RtAudioInterface.h"
#else
#error "No audio implementation for this platform."
#endif

AudioInterface::AudioInterface(std::function<void(float (&out)[256])> processAudio)
    :
#ifdef LINUX
      implementation{ std::make_unique<AlsaAudioInterface>(processAudio) }
#elifdef MACOS
      implementation{ std::make_unique<RtAudioInterface>(processAudio) }
#endif
{
}

std::optional<long> AudioInterface::getVolumeMillibel() const {
    return implementation->getVolumeMillibel();
}

std::optional<long> AudioInterface::setVolumeMillibel(long millibel) {
    return implementation->setVolumeMillibel(millibel);
}

std::optional<std::pair<long, long>> AudioInterface::getVolumeRangeMillibel() {
    return implementation->getVolumeRangeMillibel();
}