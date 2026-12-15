#pragma once

#include "types.hpp"

namespace AF::UI {

void UpdateTitle(SimState& sim, const InputState& input);
void UpdateDialog(SimState& sim, float dt, const InputState& input);
void UpdateMenu(SimState& sim, const InputState& input);
void UpdateGameOver(SimState& sim, const InputState& input);

void Draw(const SimState& sim);

}  // namespace AF::UI
