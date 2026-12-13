// SPDX-License-Identifier: MIT
//
// The keys Keychain Camera listens to. FOUR to EIGHT are the keys 4 to 8 under the five icons
// at the bottom of the screen; what each one does depends on the page. RECORD is the R key,
// which starts and stops a video on the camera page.

#pragma once

namespace viewmodel {

enum class Key { FOUR, FIVE, SIX, SEVEN, EIGHT, RECORD, ESCAPE, HELP, SCREENSHOT };

// PRESS when a key goes down, HOLD once if it stays down long enough, RELEASE when it goes up.
enum class KeyAction { PRESS, HOLD, RELEASE };

}  // namespace viewmodel
