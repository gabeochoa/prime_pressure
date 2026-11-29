#include "test_input.h"

namespace test_input {
std::queue<KeyPress> input_queue;
bool test_mode = false;
bool slow_test_mode = false;
std::set<int> held_keys;

void push_key(int key) {
  KeyPress press;
  press.key = key;
  press.is_char = false;
  input_queue.push(press);
}

void push_char(char c) {
  KeyPress press;
  press.key = 0;
  press.is_char = true;
  press.char_value = c;
  input_queue.push(press);
}

void clear_queue() {
  while (!input_queue.empty()) {
    input_queue.pop();
  }
}

void hold_key(int key) { held_keys.insert(key); }

void release_key(int key) { held_keys.erase(key); }

bool is_key_held(int key) { return held_keys.count(key) != 0; }

void clear_held_keys() { held_keys.clear(); }

bool key_consumed_this_frame = false;
bool char_consumed_this_frame = false;

void reset_frame() {
  key_consumed_this_frame = false;
  char_consumed_this_frame = false;
}
} // namespace test_input
