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

#include "asapplugin.h"

#include "asapinput.h"
#include "asapsettings.h"

using namespace Qt::StringLiterals;

namespace Fooyin::Asap {
namespace {
class AsapSettingsProvider : public PluginSettingsProvider
{
protected:
    QDialog* createSettings(QWidget* parent) override
    {
        return new AsapSettings(parent);
    }
};
} // namespace

QString AsapPlugin::inputName() const
{
    return u"ASAP"_s;
}

InputCreator AsapPlugin::inputCreator() const
{
    InputCreator creator;
    creator.priority = 10;
    creator.decoder  = [] {
        return std::make_unique<AsapDecoder>();
    };
    creator.reader = [] {
        return std::make_unique<AsapReader>();
    };
    return creator;
}

std::unique_ptr<PluginSettingsProvider> AsapPlugin::settingsProvider() const
{
    return std::make_unique<AsapSettingsProvider>();
}
} // namespace Fooyin::Asap

#include "moc_asapplugin.cpp"
