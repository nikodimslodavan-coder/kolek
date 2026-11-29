#pragma once

// ---------------------------------------------------------------------------
//  Сетевой слой. На Android используется Google Nearby Connections
//  (Java-мост com.kolek.diamond.NearbyBridge), на настольных платформах
//  сеть недоступна: все функции возвращают заглушки.
// ---------------------------------------------------------------------------

#include <cstdint>
#include <string>
#include <vector>

namespace kolek {

enum NetEventType {
    NET_EV_FOUND = 1,          // обнаружен хост; endpoint в event.endpoint
    NET_EV_LOST = 2,           // хост пропал из зоны видимости
    NET_EV_CONNECTED = 3,      // соединение установлено
    NET_EV_DISCONNECTED = 4,   // соединение разорвано
    NET_EV_PAYLOAD = 5,        // пришли данные; event.endpoint + event.data
    NET_EV_ERROR = 6,          // текст ошибки в event.data
    NET_EV_HOST_STARTED = 7,   // реклама лобби запущена
    NET_EV_DISCOVERY_STARTED = 8,
    NET_EV_STOPPED = 9,
    NET_EV_CONNECTION_INIT = 10,
    NET_EV_PERMISSIONS_GRANTED = 11
};

struct NetEvent {
    int type = 0;
    std::string endpoint;
    std::string data;
};

bool netSupported();
bool netHasPermissions();
void netRequestPermissions();

void netStartHost(const std::string& localName);
void netStartDiscovery();
void netStopAdvertising();
void netStopDiscovery();
void netStop();
void netConnect(const std::string& endpoint);
void netDisconnect(const std::string& endpoint);

void netSend(const std::string& endpoint, const std::string& data);
void netSendAll(const std::string& data);

std::vector<NetEvent> netPoll();

} // namespace kolek
