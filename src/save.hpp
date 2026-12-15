#pragma once

#include "types.hpp"

#include <string>

namespace AF::Save {

uint32_t CalculateCRC32(const SaveData& data);
void Pack(const SimState& sim, SaveData& out_data);
bool Unpack(const SaveData& data, SimState& sim);

std::string GetSlotFilename(int slot, const std::string& dir = ".");
bool WriteSlot(const SimState& sim, int slot, const std::string& dir = ".");
bool ReadSlot(SimState& sim, int slot, const std::string& dir = ".");
bool DeleteSlot(int slot, const std::string& dir = ".");
SaveSlotInfo GetSlotInfo(int slot, const std::string& dir = ".");

}  // namespace AF::Save
