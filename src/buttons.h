#pragma once

enum class Key { Up, Down, Open, Back };

void beginButtons();
bool readPress(Key& key);