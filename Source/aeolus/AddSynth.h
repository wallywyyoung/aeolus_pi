// ----------------------------------------------------------------------------
//
//  Copyright (C) 2025 Wally Young <wallywyyoung@users.noreply.github.com>
//  Copyright (C) 2021 Arthur Benilov <arthur.benilov@gmail.com>
//  Copyright (C) 2003-2013 Fons Adriaensen <fons@linuxaudio.org>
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
// ---------------------------------------------------------------------------

#pragma once

#include "aeolus/HarmonicRankCurves.h"

#include <string>

class AddSynth final {
  public:
    explicit AddSynth() = default;
    void setStopName(const std::string &n) {
        stopName = n;
    }
    [[nodiscard]] const std::string &getStopName() const noexcept {
        return stopName;
    }
    [[nodiscard]] const std::string &getFileName() const noexcept {
        return fileName;
    }
    [[nodiscard]] const std::string &getCopyright() const noexcept {
        return copyright;
    }
    [[nodiscard]] const std::string &getMnemonic() const noexcept {
        return mnemonic;
    }
    [[nodiscard]] const std::string &getComments() const noexcept {
        return comments;
    }
    [[nodiscard]] uint32_t getNoteMinimum() const noexcept {
        return noteMinimum;
    }
    [[nodiscard]] uint32_t getNoteMaximum() const noexcept {
        return noteMaximum;
    }
    [[nodiscard]] float getNoteVolumeDb(const uint32_t n) const noexcept {
        return noteVolumeDb[n];
    }
    [[nodiscard]] float getNoteFrequencyOffset(const uint32_t n) const noexcept {
        return noteFrequencyOffsetHz[n];
    }
    [[nodiscard]] float getNoteAttackSeconds(const uint32_t n) const noexcept {
        return noteAttackSeconds[n];
    }
    [[nodiscard]] float getNoteRandomisation(const uint32_t n) const noexcept {
        return noteFrequencyRandomisationHz[n];
    }
    [[nodiscard]] float getNoteInstability(const uint32_t n) const noexcept {
        return noteInstability[n];
    }
    [[nodiscard]] float getNoteAttackDetuneCents(const uint32_t n) const noexcept {
        return noteAttackDetuneCents[n];
    }
    [[nodiscard]] float getNoteDecaySeconds(const uint32_t n) const noexcept {
        return noteDecaySeconds[n];
    }
    [[nodiscard]] float getNoteDecayDetuneCents(const uint32_t n) const noexcept {
        return noteDecayDetuneCents[n];
    }
    [[nodiscard]] float getHarmonicLevelDb(const uint32_t h, const uint32_t n) const noexcept {
        return harmonicLevelDb[h][n];
    }
    [[nodiscard]] float getHarmonicAttackSeconds(const uint32_t h, const uint32_t n) const noexcept {
        return harmonicAttackSeconds[h][n];
    }
    [[nodiscard]] float getHarmonicRandomisationDb(const uint32_t h, const uint32_t n) const noexcept {
        return harmonicRandomisationDb[h][n];
    }
    [[nodiscard]] float getHarmonicAttackProfile(const uint32_t h, const uint32_t n) const noexcept {
        return harmonicAttackProfile[h][n];
    }
    [[nodiscard]] uint32_t getFrequencyNumerator() const noexcept {
        return frequencyNumerator;
    } // Frequency ratio numerator.
    [[nodiscard]] uint32_t getFrequencyDenominator() const noexcept {
        return frequencyDenominator;
    } //  Frequency ratio denominator.

  private:
    constexpr static auto   NOTE_MINIMUM     = 36U; // Lowest possible note.
    constexpr static auto   NOTE_MAXIMUM     = 96U; // Highest possible note.
    constexpr static auto   DEFAULT_VERSION  = 2U;
    constexpr static size_t HEADER_LENGTH    = 32U;
    constexpr static size_t STOP_NAME_LENGTH = 32U;
    constexpr static size_t COPYRIGHT_LENGTH = 56U;
    constexpr static size_t MNEMONIC_LENGTH  = 8U;
    constexpr static size_t COMMENTS_LENGTH  = 56U;
    constexpr static size_t RESERVED_LENGTH  = 8U;
    constexpr static size_t DATA_OFFSET      = HEADER_LENGTH + STOP_NAME_LENGTH + COPYRIGHT_LENGTH + MNEMONIC_LENGTH + COMMENTS_LENGTH + RESERVED_LENGTH;

    std::string fileName{};
    std::string stopName{};
    std::string copyright{};
    std::string mnemonic{};
    std::string comments{};

    uint32_t noteMinimum{ NOTE_MINIMUM }; // _n0;
    uint32_t noteMaximum{ NOTE_MAXIMUM }; // _n1;
    uint32_t frequencyNumerator{ 1U };
    uint32_t frequencyDenominator{ 1U };

    RankCurve  noteVolumeDb{ -20.0f };
    RankCurve  noteFrequencyOffsetHz{ 0.0f };
    RankCurve  noteFrequencyRandomisationHz{ 0.0f };
    RankCurve  noteInstability{ 0.0f };         ///< Note instability
    RankCurve  noteAttackSeconds{ 0.01f };      ///< Attack time.
    RankCurve  noteAttackDetuneCents{ 0.0f };   ///< Attack detune.
    RankCurve  noteDecaySeconds{ 0.01f };       ///< Release time.
    RankCurve  noteDecayDetuneCents{ 0.0f };    ///< Release detune.
    HarmonicRankCurves harmonicLevelDb{ -100.0f };      ///< Harmonic level
    HarmonicRankCurves harmonicRandomisationDb{ 0.0f }; ///< Harmonic level randomisation.
    HarmonicRankCurves harmonicAttackSeconds{ 0.05f };  ///< Harmonic attack time
    HarmonicRankCurves harmonicAttackProfile{ 0.0f };   ///< Harmonic attack profile.

    friend class IOManager;
};
