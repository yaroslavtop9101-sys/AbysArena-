#pragma once
// Minimal line-based TCP client. Kept separate from raylib on purpose:
// winsock headers clash with raylib names on Windows.
bool NetConnect(const char* host, int port);
void NetClose();
bool NetIsConnected();
void NetSend(const char* line);              // adds '\n'
bool NetPoll(char* out, int maxLen);         // true if one full line was read
