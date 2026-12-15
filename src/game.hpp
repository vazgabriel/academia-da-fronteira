#pragma once

#include "types.hpp"

#include <string>
#include <vector>

namespace AF::Game {

void InitSim(SimState& sim);
void NewGame(SimState& sim);
void Update(SimState& sim, float dt, const InputState& input);
void ChangeState(SimState& sim, GameStateType new_state);

Entity* GetPlayer(SimState& sim);
const Entity* GetPlayer(const SimState& sim);
void SwitchClass(SimState& sim, PlayerClass new_class);
void SyncClassSkills(SimState& sim);

bool LoadMap(SimState& sim, int map_id, Vector2 spawn_pos);

void AddXP(SimState& sim, int amount);
void AddGold(SimState& sim, int amount);
bool AddItem(SimState& sim, ItemID id, int quantity);
bool RemoveItem(SimState& sim, ItemID id, int quantity);
int CountItem(const SimState& sim, ItemID id);
bool UseInventorySlot(SimState& sim, int slot_index);

void SetFlag(SimState& sim, int flag_id, bool value);
bool GetFlag(const SimState& sim, int flag_id);

void StartDialogue(SimState& sim, int dialogue_id, int speaker_id);
void StartDialogueLines(SimState& sim, const std::vector<std::string>& lines, int speaker_id);

}  // namespace AF::Game
