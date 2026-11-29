#include "net/net.h"

#ifndef KOLEK_ANDROID

namespace kolek {

bool netSupported() { return false; }
bool netHasPermissions() { return false; }
void netRequestPermissions() {}
void netStartHost(const std::string&) {}
void netStartDiscovery() {}
void netStopAdvertising() {}
void netStopDiscovery() {}
void netStop() {}
void netConnect(const std::string&) {}
void netDisconnect(const std::string&) {}
void netSend(const std::string&, const std::string&) {}
void netSendAll(const std::string&) {}
std::vector<NetEvent> netPoll() { return {}; }

} // namespace kolek

#endif // !KOLEK_ANDROID
