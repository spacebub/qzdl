/*
 * This file is part of qZDL
 * Copyright (C) 2007-2010  Cody Harris
 * Copyright (C) 2018-2019  Lcferrum
 * Copyright (C) 2023-2026  spacebub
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

#include <filesystem>
#include <string>
#include <utility>
#include <vector>

#include "core/launch/Addons.h"
#include "core/launch/Patches.h"
#include "core/launch/arguments/Line.h"

namespace Arguments {

using Dialect::Feature;

namespace {

void addPatches(std::vector<std::string> &args,
                std::vector<Reached> *reached,
                const ClassifiedFiles &files,
                const Dialect::Traits &traits) {
    if (files.patches.empty()) {
        return;
    }

    Dialect::add(args, traits, Feature::deh);

    for (const Patch &patch : files.patches) {
        reads(reached, patch.file);

        if (reached != nullptr && traits.has(Feature::writesPatches)) {
            reached->push_back({.path = patch.file, .access = Access::writes});
        }

        args.push_back(patch.file);
    }
}

}

ClassifiedFiles classifyFiles(const std::vector<FileEntry> &files,
                              const Dialect::Traits &traits,
                              const std::filesystem::path &directory) {
    ClassifiedFiles out;

    for (const FileEntry &entry : files) {
        // Most ports stop at startup on a file they cannot open.
        if (!Dialect::loads(traits, entry)) {
            continue;
        }

        const Addons::Type type = Addons::typeOf(entry.file, entry.folder);
        std::string file = beside(entry.file, directory);

        if (Addons::has(Addons::PATCHES, type)) {
            out.patches.push_back({.file = std::move(file), .listed = entry.file});
        } else if (type == Addons::Type::config) {
            out.autoexecs.push_back(std::move(file));
        } else if (type == Addons::Type::demo) {
            out.demos.push_back(std::move(file));
        } else {
            out.pwads.push_back(std::move(file));
        }
    }

    return out;
}

std::vector<std::string> addFiles(std::vector<std::string> &args,
                                  std::vector<Reached> *reached,
                                  ClassifiedFiles files,
                                  const Dialect::Traits &traits,
                                  const std::filesystem::path &demo) {
    // A port only plays the first demo it is handed, so the profile's own wins.
    if (!demo.empty()) {
        files.demos.clear();
    }

    std::vector<std::string> refused;

    std::erase_if(files.patches, [&traits, &refused](const Patch &patch) {
        if (Patches::refused(traits, patch.file)) {
            refused.push_back(patch.listed);

            return true;
        }

        return false;
    });

    // The port loads the first patch in the list and drops the rest without a word.
    if (traits.has(Feature::onePatch) && files.patches.size() > 1) {
        files.patches.resize(1);
    }

    if (!files.pwads.empty() && Dialect::add(args, traits, Feature::pwads)) {
        reads(reached, files.pwads);
        append(args, std::move(files.pwads));
    }

    addPatches(args, reached, files, traits);

    for (const std::string &file : files.autoexecs) {
        if (Dialect::add(args, traits, Feature::exec, file)) {
            reads(reached, file);
        }
    }

    for (const std::string &file : files.demos) {
        if (Dialect::add(args, traits, Feature::playdemo, file)) {
            reads(reached, file);
        }
    }

    return refused;
}

void noteLeftOut(Notes &notes, std::vector<std::string> &&refused, const Dialect::Traits &traits) {
    if (refused.empty()) {
        return;
    }

    std::vector<std::string> names;

    names.reserve(refused.size());

    for (const std::string &file : refused) {
        names.push_back(std::filesystem::path(file).filename().string());
    }

    notes.patchWarning = Patches::warning(traits, names);
    notes.leftOutPatches = std::move(refused);
}

}
