/*
 * Fooyin
 * Copyright © 2026, Luke Taylor <luket@pm.me>
 *
 * Fooyin is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Fooyin is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with Fooyin.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "asapsettings.h"

#include <core/coresettings.h>

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QRadioButton>
#include <QSpinBox>

#include <algorithm>
#include <array>
#include <atomic>

using namespace Qt::StringLiterals;

constexpr auto SampleRate     = "Asap/SampleRate";
constexpr auto MuteMask       = "Asap/MuteMask";
constexpr auto LimitLength    = "Asap/LimitLength";
constexpr auto LengthSeconds  = "Asap/LengthSeconds";
constexpr auto DetectSilence  = "Asap/DetectSilence";
constexpr auto SilenceSeconds = "Asap/SilenceSeconds";
constexpr auto PlayLoops      = "Asap/PlayLoops";

constexpr std::array SampleRates = {44100, 48000, 96000, 192000};
constexpr auto MaxLength         = 3600;
constexpr auto MaxSilence        = 60;

namespace Fooyin::Asap {
namespace {
std::atomic<int>& channelMask()
{
    static std::atomic mask{FySettings{}.value(MuteMask, 0).toInt() & 0xFF};
    return mask;
}
} // namespace

PlaybackSettings playbackSettings()
{
    const FySettings settings;
    constexpr PlaybackSettings defaults{};
    const int rate = settings.value(SampleRate, defaults.sampleRate).toInt();
    return {.sampleRate    = std::ranges::contains(SampleRates, rate) ? rate : defaults.sampleRate,
            .limitLength   = settings.value(LimitLength, defaults.limitLength).toBool(),
            .lengthSeconds = std::clamp(settings.value(LengthSeconds, defaults.lengthSeconds).toInt(), 1, MaxLength),
            .detectSilence = settings.value(DetectSilence, defaults.detectSilence).toBool(),
            .silenceSeconds
            = std::clamp(settings.value(SilenceSeconds, defaults.silenceSeconds).toInt(), 1, MaxSilence),
            .playLoops = settings.value(PlayLoops, defaults.playLoops).toBool()};
}

int mutedChannels()
{
    return channelMask().load(std::memory_order_relaxed);
}

AsapSettings::AsapSettings(QWidget* parent)
    : QDialog{parent}
    , m_sampleRate{new QComboBox(this)}
    , m_limitLength{new QRadioButton(tr("Stop after") + u":"_s, this)}
    , m_length{new QSpinBox(this)}
    , m_detectSilence{new QCheckBox(tr("Stop after silence") + u":"_s, this)}
    , m_silence{new QSpinBox(this)}
    , m_playLoops{new QRadioButton(tr("Use the same playback limit"), this)}
    , m_initialMask{mutedChannels()}
{
    setWindowTitle(tr("ASAP Settings"));

    const auto options = playbackSettings();

    auto* rateLabel = new QLabel(tr("Output sample rate") + u":"_s, this);
    for(const int hz : SampleRates) {
        m_sampleRate->addItem(locale().toString(hz / 1000.0, 'g', 3) + u" kHz"_s, hz);
    }
    m_sampleRate->setCurrentIndex(m_sampleRate->findData(options.sampleRate));
    m_sampleRate->setToolTip(tr("The new sample rate takes effect when playback starts."));

    auto* lengthGroup  = new QGroupBox(tr("Tracks with unknown duration"), this);
    auto* lengthLayout = new QGridLayout(lengthGroup);
    auto* unlimited    = new QRadioButton(tr("Play endlessly"), lengthGroup);

    int row{0};
    lengthLayout->addWidget(unlimited, row++, 0, 1, 2);
    lengthLayout->addWidget(m_limitLength, row, 0);
    lengthLayout->addWidget(m_length, row++, 1);
    lengthLayout->addWidget(m_detectSilence, row, 0);
    lengthLayout->addWidget(m_silence, row++, 1);
    lengthLayout->setColumnStretch(2, 1);

    unlimited->setChecked(!options.limitLength);
    m_length->setRange(1, MaxLength);
    m_length->setSuffix(u" s"_s);
    m_length->setValue(options.lengthSeconds);
    m_length->setEnabled(options.limitLength);
    m_limitLength->setChecked(options.limitLength);
    QObject::connect(m_limitLength, &QRadioButton::toggled, m_length, &QSpinBox::setEnabled);

    m_detectSilence->setToolTip(tr("Silence detection also works during endless playback."));
    m_silence->setRange(1, MaxSilence);
    m_silence->setSuffix(u" s"_s);
    m_silence->setValue(options.silenceSeconds);
    m_silence->setEnabled(options.detectSilence);
    m_detectSilence->setChecked(options.detectSilence);
    QObject::connect(m_detectSilence, &QCheckBox::toggled, m_silence, &QSpinBox::setEnabled);

    auto* loopGroup  = new QGroupBox(tr("Looping tracks"), this);
    auto* loopLayout = new QGridLayout(loopGroup);
    auto* playOnce   = new QRadioButton(tr("Play once"), loopGroup);

    row = 0;
    loopLayout->addWidget(playOnce, row++, 0);
    loopLayout->addWidget(m_playLoops, row++, 0);
    loopLayout->setRowStretch(row, 1);

    playOnce->setChecked(!options.playLoops);
    m_playLoops->setToolTip(tr("Use the time limit for tracks with unknown duration or play endlessly.\nSilence "
                               "detection only applies to tracks with unknown duration."));
    m_playLoops->setChecked(options.playLoops);

    auto* layout = new QGridLayout(this);
    layout->setSizeConstraint(QLayout::SetFixedSize);

    auto* rateLayout = new QGridLayout();
    rateLayout->addWidget(rateLabel, 0, 0);
    rateLayout->addWidget(m_sampleRate, 0, 1);
    rateLayout->setColumnStretch(2, 1);

    row = 0;
    layout->addLayout(rateLayout, row++, 0, 1, 2);
    layout->addWidget(lengthGroup, row, 0);
    layout->addWidget(loopGroup, row++, 1);

    for(int chip{0}; chip < 2; ++chip) {
        auto* group = new QGroupBox(chip == 0 ? tr("Mute base POKEY") : tr("Mute extra POKEY"), this);
        auto* grid  = new QGridLayout(group);

        for(int channel{0}; channel < 4; ++channel) {
            const int bit = 1 << ((chip * 4) + channel);

            auto* check = new QCheckBox(tr("Channel %1").arg(channel + 1), group);
            check->setChecked(m_initialMask & bit);

            QObject::connect(check, &QCheckBox::toggled, this, [bit](bool muted) {
                if(muted) {
                    channelMask().fetch_or(bit, std::memory_order_relaxed);
                }
                else {
                    channelMask().fetch_and(~bit, std::memory_order_relaxed);
                }
            });

            grid->addWidget(check, channel, 0);
        }

        layout->addWidget(group, row, chip);
    }
    ++row;

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    QObject::connect(buttons, &QDialogButtonBox::accepted, this, &AsapSettings::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, this, &AsapSettings::reject);

    layout->addWidget(buttons, row++, 0, 1, 2);
}

void AsapSettings::accept()
{
    FySettings settings;
    settings.setValue(SampleRate, m_sampleRate->currentData());
    settings.setValue(MuteMask, mutedChannels());
    settings.setValue(LimitLength, m_limitLength->isChecked());
    settings.setValue(LengthSeconds, m_length->value());
    settings.setValue(DetectSilence, m_detectSilence->isChecked());
    settings.setValue(SilenceSeconds, m_silence->value());
    settings.setValue(PlayLoops, m_playLoops->isChecked());

    QDialog::accept();
}

void AsapSettings::reject()
{
    channelMask().store(m_initialMask, std::memory_order_relaxed);
    QDialog::reject();
}
} // namespace Fooyin::Asap
