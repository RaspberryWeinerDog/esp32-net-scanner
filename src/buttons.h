#pragma once

enum class Key { Up, Down, Open, Back, More, Home };

void beginButtons();
bool readPress(Key& key);
bool keyDown(int index);
