/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */


// Widescreen mod: combat pause. A button left of the inventory bar (drawn in
// invpanel_lol.cpp) turns it on and off. While it is on and monsters fight
// the party, the game world (all game timers: monsters, missiles, cooldowns)
// stops whenever a party member becomes ready to attack or cast. Actions
// picked while paused happen at once; time runs again when every member has
// acted, on Space or Enter, or when the party moves.

#ifdef ENABLE_LOL

#include "kyra/engine/lol.h"
#include "kyra/engine/timer.h"
#include "kyra/graphics/screen_lol.h"
#include "kyra/gui/gui_lol.h"
#include "kyra/text/text_lol.h"

#include "common/config-manager.h"

namespace Kyra {

namespace {

const int kFightRange = 3;		// blocks

} // End of anonymous namespace

// 0 off, 1 on, 2 holding the game right now.
int LoLEngine::combatPauseButtonState() const {
	return !_combatPauseEnabled ? 0 : (_combatPaused ? 2 : 1);
}

void LoLEngine::combatPauseToggle() {
	_combatPauseEnabled = !_combatPauseEnabled;
	ConfMan.setBool("lol_combat_pause", _combatPauseEnabled);
	if (!_combatPauseEnabled)
		combatPauseSet(false);
	_txt->printMessage(0, "%s", _combatPauseEnabled ? "Combat pause is on." : "Combat pause is off.");
}

// Party members who could attack or cast right now (as clickedAttackButton
// and clickedMagicButton decide it).
uint8 LoLEngine::combatPauseReadyMask() const {
	uint8 mask = 0;
	for (int i = 0; i < 4; ++i) {
		const LoLCharacter &c = _characters[i];
		if ((c.flags & 1) && c.hitPointsCur > 0 && !(c.flags & 0x314C))
			mask |= (1 << i);
	}
	return mask;
}

// A monster close to the party that is chasing, attacking or recovering
// from an attack (modes 5 to 9, see updateMonster).
bool LoLEngine::combatPauseInCombat() const {
	const int px = _currentBlock & 0x1F, py = _currentBlock >> 5;
	for (int i = 0; i < 30; ++i) {
		const LoLMonster &m = _monsters[i];
		if (!m.block || m.mode < 5 || m.mode > 9 || m.hitPoints <= 0)
			continue;
		if (ABS((m.block & 0x1F) - px) <= kFightRange && ABS((m.block >> 5) - py) <= kFightRange)
			return true;
	}
	return false;
}

void LoLEngine::combatPauseSet(bool paused) {
	if (paused == _combatPaused)
		return;
	_combatPaused = paused;
	_timer->pause(paused);
	if (paused) {
		_combatPauseActed = false;
		_txt->printMessage(0, "%s", "Paused: pick actions, Space resumes.");
	} else if (_combatPauseActed) {
		// An action taken while paused asked timer 3 to run at once
		// (setCharacterUpdateEvent); resuming moved that past the pause.
		_timer->setNextRun(3, _system->getMillis());
		_timer->resetNextRun();
	}
}

void LoLEngine::combatPauseUpdate() {
	const bool fight = _combatPauseEnabled && combatPauseInCombat();
	const uint8 ready = combatPauseReadyMask();

	if (_combatPaused) {
		if (ready != _combatPauseReady)
			_combatPauseActed = true;
		if (!fight || !ready)
			combatPauseSet(false);
	} else if (fight && _invPanelButtonShown && !_gui->_displayMenu) {
		// Hold when a member becomes ready, or as the fight starts.
		const uint8 fresh = _combatPauseInFight ? (ready & ~_combatPauseReady) : ready;
		if (fresh)
			combatPauseSet(true);
	}

	_combatPauseInFight = fight;
	_combatPauseReady = ready;
}

void LoLEngine::combatPauseResume() {
	combatPauseSet(false);
}

} // End of namespace Kyra

#endif // ENABLE_LOL
