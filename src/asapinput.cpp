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

#include "asapinput.h"

#include "asapsettings.h"

#include <QFile>
#include <QFileInfo>

extern "C"
{
#include <asap-stdio.h>
}

#include <algorithm>
#include <bit>
#include <limits>

using namespace Qt::StringLiterals;

namespace Fooyin::Asap {
namespace {
QStringList supportedExtensions()
{
    return {u"sap"_s, u"cmc"_s, u"cm3"_s, u"cmr"_s, u"cms"_s, u"dmc"_s, u"dlt"_s, u"mpt"_s, u"md1"_s,
            u"md2"_s, u"mpd"_s, u"rmt"_s, u"tmc"_s, u"tm8"_s, u"tm2"_s, u"fc"_s,  u"d8"_s,  u"d15"_s};
}

QByteArray readModule(const AudioSource& source)
{
    if(!source.device) {
        return {};
    }

    auto data = source.device->peek(ASAPInfo_MAX_MODULE_LENGTH + 1);
    if(data.isEmpty() || data.size() > ASAPInfo_MAX_MODULE_LENGTH) {
        return {};
    }

    if(source.filepath.endsWith(u".d8"_s, Qt::CaseInsensitive)
       || source.filepath.endsWith(u".d15"_s, Qt::CaseInsensitive)) {
        // ASAP copies the entire bank, including its 32-byte header
        const int start = (static_cast<unsigned char>(data.front()) * 256) - 32;
        if(start < 0 || start + data.size() > 65536) {
            return {};
        }
    }
    return data;
}

int songDuration(const ASAPInfo* info, int song, const PlaybackSettings& settings, AudioDecoder::DecoderOptions options)
{
    const int duration = ASAPInfo_GetDuration(info, song);
    const bool loop    = settings.playLoops && ASAPInfo_GetLoop(info, song) && !(options & AudioDecoder::NoLooping);
    if(duration > 0 && !loop) {
        return duration;
    }

    const bool bounded
        = options & (AudioDecoder::NoLooping | AudioDecoder::NoInfiniteLooping | AudioDecoder::ForConversion);
    return settings.limitLength || bounded ? settings.lengthSeconds * 1000 : -1;
}
} // namespace

QStringList AsapDecoder::extensions() const
{
    return supportedExtensions();
}

bool AsapDecoder::isSeekable() const
{
    return true;
}

bool AsapDecoder::trackHasChanged() const
{
    return m_changedTrack.isValid();
}

Track AsapDecoder::changedTrack() const
{
    return m_changedTrack;
}

std::optional<AudioFormat> AsapDecoder::init(const AudioSource& source, const Track& track, DecoderOptions options)
{
    const auto data = readModule(source);
    if(data.isEmpty()) {
        return {};
    }

    AsapPtr player{ASAP_New(), ASAP_Delete};
    const auto filename = QFile::encodeName(source.filepath);
    const auto* loader  = source.archiveReader ? nullptr : ASAPFileLoader_GetStdio();
    if(!player
       || !ASAP_LoadWithExtraFiles(player.get(), filename.constData(),
                                   reinterpret_cast<const uint8_t*>(data.constData()), static_cast<int>(data.size()),
                                   loader)) {
        return {};
    }

    const auto* info = ASAP_GetInfo(player.get());
    const int song   = track.subsong();
    if(song < 0 || song >= ASAPInfo_GetSongs(info)) {
        return {};
    }

    const auto settings = playbackSettings();

    ASAP_SetSampleRate(player.get(), settings.sampleRate);

    m_duration = songDuration(info, song, settings, options);
    if(settings.detectSilence && ASAPInfo_GetDuration(info, song) <= 0) {
        ASAP_DetectSilence(player.get(), settings.silenceSeconds);
    }
    if(!ASAP_PlaySong(player.get(), song, m_duration)) {
        return {};
    }

    m_muteMask = mutedChannels();
    ASAP_MutePokeyChannels(player.get(), m_muteMask);

    const auto duration = static_cast<uint64_t>(std::max(0, m_duration));
    if((options & UpdateTracks) && (track.duration() != duration || track.sampleRate() != settings.sampleRate)) {
        m_changedTrack = track;
        m_changedTrack.setDuration(duration);
        m_changedTrack.setSampleRate(settings.sampleRate);
    }

    m_format = AudioFormat{SampleFormat::S16, ASAP_GetSampleRate(player.get()), ASAPInfo_GetChannels(info)};
    m_player = std::move(player);
    return m_format;
}

void AsapDecoder::stop()
{
    m_player.reset();
}

void AsapDecoder::seek(uint64_t pos)
{
    if(!m_player) {
        return;
    }

    if(m_duration > 0) {
        pos = std::min<uint64_t>(pos, m_duration);
    }
    const int frame = m_format.framesForDuration(pos);
    if(frame < std::numeric_limits<int>::max() && !ASAP_SeekSample(m_player.get(), frame)) {
        stop();
    }
}

AudioBuffer AsapDecoder::readBuffer(size_t bytes)
{
    if(!m_player || bytes == 0) {
        return {};
    }

    if(const int mask = mutedChannels(); mask != m_muteMask) {
        ASAP_MutePokeyChannels(m_player.get(), mask);
        m_muteMask = mask;
    }

    static constexpr auto Format
        = std::endian::native == std::endian::little ? ASAPSampleFormat_S16_L_E : ASAPSampleFormat_S16_B_E;

    const auto frameSize = static_cast<size_t>(m_format.bytesPerFrame());
    const auto requested = std::clamp<size_t>(bytes, frameSize, std::numeric_limits<int>::max());
    const auto size      = requested - (requested % frameSize);

    AudioBuffer buffer{m_format, m_format.durationForFrames(ASAP_GetBlocksPlayed(m_player.get()))};
    buffer.resize(size);

    const int written
        = ASAP_Generate(m_player.get(), reinterpret_cast<uint8_t*>(buffer.data()), static_cast<int>(size), Format);
    if(written <= 0) {
        return {};
    }

    buffer.resize(written);
    return buffer;
}

QStringList AsapReader::extensions() const
{
    return supportedExtensions();
}

bool AsapReader::canReadCover() const
{
    return false;
}

bool AsapReader::canWriteMetaData() const
{
    return false;
}

int AsapReader::subsongCount() const
{
    return m_info ? ASAPInfo_GetSongs(m_info.get()) : 0;
}

bool AsapReader::init(const AudioSource& source)
{
    const auto data = readModule(source);
    m_info.reset(ASAPInfo_New());
    if(!m_info || data.isEmpty()
       || !ASAPInfo_Load(m_info.get(), source.filepath.toUtf8().constData(),
                         reinterpret_cast<const uint8_t*>(data.constData()), static_cast<int>(data.size()))) {
        m_info.reset();
        return false;
    }
    return true;
}

bool AsapReader::readTrack(const AudioSource& source, Track& track)
{
    const int song = track.subsong();
    if(song < 0 || song >= subsongCount()) {
        return false;
    }

    const auto* info    = m_info.get();
    const auto settings = playbackSettings();

    track.setDuration(std::max(0, songDuration(info, song, settings, {})));
    track.setSampleRate(settings.sampleRate);
    track.setChannels(ASAPInfo_GetChannels(info));
    track.setBitDepth(16);
    track.setEncoding(u"Synthesized"_s);
    track.setCodec(QFileInfo{source.filepath}.suffix().toUpper());
    track.setExtraProperty(u"ASAP_VIDEO_STANDARD"_s, ASAPInfo_IsNtsc(info) ? u"NTSC"_s : u"PAL"_s);
    track.setExtraProperty(u"ASAP_PLAYER_RATE"_s, QString::number(ASAPInfo_GetPlayerRateHz(info)));

    if(const auto* ext = ASAPInfo_GetOriginalModuleExt(info)) {
        track.setExtraProperty(u"ASAP_ORIGINAL_FORMAT"_s, QString::fromLatin1(ext).toUpper());
    }

    if(const auto* title = ASAPInfo_GetTitle(info); *title) {
        track.setTitle(QString::fromUtf8(title));
    }
    if(const auto* author = ASAPInfo_GetAuthor(info); *author) {
        track.setArtists({QString::fromUtf8(author)});
    }
    if(const auto* date = ASAPInfo_GetDate(info); *date) {
        track.setDate(QString::fromUtf8(date));
    }
    if(subsongCount() > 1) {
        track.setTrackNumber(QString::number(song + 1));
        track.setTrackTotal(QString::number(subsongCount()));
    }

    return true;
}
} // namespace Fooyin::Asap
