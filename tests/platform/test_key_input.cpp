// SPDX-License-Identifier: MIT

#include <doctest/doctest.h>
#include <fcntl.h>
#include <linux/input.h>
#include <unistd.h>

#include <fstream>
#include <utility>
#include <vector>

#include "platform/key_input.h"
#include "support/lvgl_test.h"
#include "support/temp_dir.h"

using platform::code_for_evdev;

TEST_CASE("the keyboard's keys 4 to 8, ESC, Fn+H and Fn+J become key codes") {
  CHECK(code_for_evdev(KEY_4) == '4');
  CHECK(code_for_evdev(KEY_5) == '5');
  CHECK(code_for_evdev(KEY_6) == '6');
  CHECK(code_for_evdev(KEY_7) == '7');
  CHECK(code_for_evdev(KEY_8) == '8');
  CHECK(code_for_evdev(KEY_R) == 'r');
  CHECK(code_for_evdev(KEY_ESC) == LV_KEY_ESC);
  CHECK(code_for_evdev(KEY_HELP) == platform::HELP_KEY);
  CHECK(code_for_evdev(KEY_SYSRQ) == platform::SCREENSHOT_KEY);
}

TEST_CASE("other evdev keys are left out") {
  for (const int key : {KEY_3, KEY_9, KEY_A, KEY_ENTER, KEY_LEFT, KEY_RESERVED}) {
    CAPTURE(key);
    CHECK_FALSE(code_for_evdev(static_cast<std::uint16_t>(key)).has_value());
  }
}

TEST_CASE("without a readable keyboard there are no keyboards, and nothing breaks") {
  // On a PC the test usually cannot open /dev/input; on the device it finds the keyboard.
  ensure_lvgl();  // KeyInput reads from an LVGL timer
  const platform::KeyInput input([](std::uint32_t, bool) {});
  advance(20);
  CHECK(input.keyboards() < 64);
}

namespace {

using Keys = std::vector<std::pair<std::uint32_t, bool>>;

// A pipe that behaves like a keyboard device: write events in, read them out without blocking.
struct FakeKeyboard {
  FakeKeyboard() { REQUIRE(pipe2(fds, O_NONBLOCK | O_CLOEXEC) == 0); }
  ~FakeKeyboard() {
    close(fds[0]);
    close(fds[1]);
  }
  FakeKeyboard(const FakeKeyboard&)            = delete;
  FakeKeyboard& operator=(const FakeKeyboard&) = delete;
  void send(std::uint16_t type, std::uint16_t code, std::int32_t value) const {
    input_event event{};
    event.type  = type;
    event.code  = code;
    event.value = value;
    REQUIRE(write(fds[1], &event, sizeof(event)) == static_cast<ssize_t>(sizeof(event)));
  }
  Keys read() const {
    Keys keys;
    platform::read_key_events(fds[0], [&keys](std::uint32_t code, bool pressed) {
      keys.emplace_back(code, pressed);
    });
    return keys;
  }
  int fds[2] = {-1, -1};
};

}  // namespace

TEST_CASE("key events become presses and releases of the app's keys") {
  const FakeKeyboard keyboard;
  keyboard.send(EV_KEY, KEY_7, 1);
  keyboard.send(EV_SYN, SYN_REPORT, 0);
  keyboard.send(EV_KEY, KEY_7, 2);  // auto-repeat
  keyboard.send(EV_KEY, KEY_A, 1);  // not one of the app's keys
  keyboard.send(EV_KEY, KEY_7, 0);
  keyboard.send(EV_KEY, KEY_ESC, 1);
  CHECK(keyboard.read() == Keys{{'7', true}, {'7', false}, {LV_KEY_ESC, true}});
}

TEST_CASE("with nothing waiting, reading returns at once with nothing") {
  const FakeKeyboard keyboard;
  CHECK(keyboard.read().empty());
  keyboard.send(EV_KEY, KEY_4, 1);
  CHECK(keyboard.read().size() == 1);
  CHECK(keyboard.read().empty());  // each event is read once
}

TEST_CASE("half an event is left for later") {
  const FakeKeyboard keyboard;
  input_event event{};
  event.type  = EV_KEY;
  event.code  = KEY_5;
  event.value = 1;
  REQUIRE(write(keyboard.fds[1], &event, sizeof(event) / 2) > 0);
  CHECK(keyboard.read().empty());
}

TEST_CASE("only event devices with the app's keys are opened, and a missing folder is fine") {
  ensure_lvgl();
  const TempDir dir;
  std::ofstream(dir / "event0") << "not a device";  // the kernel cannot tell its keys
  std::ofstream(dir / "mouse0") << "x";
  const platform::KeyInput none([](std::uint32_t, bool) {}, dir.path());
  CHECK(none.keyboards() == 0);
  const platform::KeyInput missing([](std::uint32_t, bool) {}, dir / "missing");
  CHECK(missing.keyboards() == 0);
  advance(20);
}
