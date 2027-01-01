// Serves the page and receives the text from it. Runs in its own task on core 0,
// so that loop() on core 1 can draw without gaps.

#pragma once

#include "Message.h"

// WiFi must be started first
void startWebServer();

// Copies the last text from the page. Returns false if none has arrived yet.
bool receivedMessage(Message &message);
