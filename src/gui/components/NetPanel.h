/*
 * This file is part of qZDL
 * Copyright (C) 2026  spacebub
 *
 * qZDL is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */
#pragma once

#include <span>
#include <string>
#include <vector>

#include "ttk/toolkit/controls/Field.h"
#include "ttk/toolkit/controls/GlyphButton.h"
#include "ttk/toolkit/controls/Label.h"
#include "ttk/toolkit/controls/MultistateSwitch.h"
#include "ttk/toolkit/controls/Select.h"
#include "ttk/toolkit/controls/Stepper.h"
#include "ttk/toolkit/controls/Toggle.h"
#include "ttk/toolkit/layout/Box.h"
#include "ttk/toolkit/layout/Collapsible.h"
#include "ttk/toolkit/layout/Wrap.h"

#include "core/config/Profile.h"
#include "gui/components/HostField.h"
#include "gui/components/Reach.h"
#include "gui/components/SummaryPanel.h"

namespace components {

// The side this profile is on, the game it opens, and the connection under both.
class NetPanel : public SummaryPanel {
public:
    explicit NetPanel(Reach *reach);

    void sync();

private:
    // What the heading says when the panel is folded.
    [[nodiscard]] static std::string summary();

    // What the connection heading says while it is folded away.
    [[nodiscard]] static std::string tuningSummary();

    // A field for one of the settings NetTexts lists.
    struct Typed {
        Dialect::Feature feature{};
        ttk::Field *field = nullptr;
    };

    [[nodiscard]] Typed typed(ttk::Widget *row, Dialect::Feature feature, const std::string &label, double share);

    // Shows the settings of the fields whose feature the launch takes.
    static void show(std::span<const Typed> fields, bool wanted = true);

    Reach *_reach;

    ttk::MultistateSwitch *_role = nullptr;
    ttk::GlyphButton *_reset = nullptr;
    ttk::Select *_gameType = nullptr;
    ttk::MultistateSwitch *_weapons = nullptr;
    ttk::Stepper *_players = nullptr;
    ttk::Stepper *_connections = nullptr;
    ttk::Stepper *_playing = nullptr;
    ttk::Field *_netPort = nullptr;
    ttk::Toggle *_listed = nullptr;
    HostField *_address = nullptr;
    std::vector<Typed> _limits;
    std::vector<Typed> _server;
    std::vector<Typed> _answers;

    // On the row of a host that starts no server.
    Typed _hostPassword{};
    ttk::Toggle *_noVerification = nullptr;

    ttk::Toggle *_onMaster = nullptr;
    ttk::Toggle *_onLan = nullptr;
    ttk::Toggle *_upnp = nullptr;
    ttk::Box *_serverRows = nullptr;
    ttk::Field *_savegame = nullptr;
    ttk::Label *_saveClash = nullptr;
    ttk::Label *_note = nullptr;
    ttk::Wrap *_hosting = nullptr;
    ttk::Box *_joining = nullptr;
    ttk::Box *_player = nullptr;
    ttk::Field *_playerName = nullptr;
    ttk::Select *_color = nullptr;
    ttk::Field *_hex = nullptr;
    ttk::Select *_team = nullptr;
    ttk::Box *_rules = nullptr;
    ttk::Box *_tuning = nullptr;
    ttk::DisclosureHeading *_tuningHead = nullptr;
    ttk::MultistateSwitch *_netmode = nullptr;
    ttk::Stepper *_dup = nullptr;
    ttk::MultistateSwitch *_extratic = nullptr;

    std::vector<GameType> _typesOffered;
    bool _customColor = false;
    std::string _colorProfile;
};

}
