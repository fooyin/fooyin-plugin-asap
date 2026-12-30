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

#pragma once

#include <QDialog>

class QCheckBox;
class QComboBox;
class QRadioButton;
class QSpinBox;

namespace Fooyin::Asap {
struct PlaybackSettings
{
    int sampleRate{44100};
    bool limitLength{false};
    int lengthSeconds{180};
    bool detectSilence{false};
    int silenceSeconds{2};
    bool playLoops{false};
};

PlaybackSettings playbackSettings();
int mutedChannels();

class AsapSettings : public QDialog
{
    Q_OBJECT

public:
    explicit AsapSettings(QWidget* parent);

    void accept() override;
    void reject() override;

private:
    QComboBox* m_sampleRate;
    QRadioButton* m_limitLength;
    QSpinBox* m_length;
    QCheckBox* m_detectSilence;
    QSpinBox* m_silence;
    QRadioButton* m_playLoops;
    int m_initialMask;
};
} // namespace Fooyin::Asap
