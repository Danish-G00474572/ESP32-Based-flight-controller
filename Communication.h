#pragma once // Include this header only once in each source file.

#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <cstring>
#include <cstddef>

// Requires Arduino-ESP32 3.x or later. No additional Arduino libraries are needed.
// Keep an identical copy of this header in both sketch folders.
namespace Communication {

// The two examples use different roles so each ignores its own kind of packet.
enum class Role : uint8_t { Transmitter = 1, FlightController = 2 };

// The values that your main code can send and receive.
// Each board sends the same structure; unused fields can stay zero.
struct DataPacket {
  uint16_t leftX = 0;  // Joystick values, for example raw ADC readings from 0 to 4095.
  uint16_t leftY = 0;
  uint16_t rightX = 0;
  uint16_t rightY = 0;
  uint8_t switch1 = 0; // switch/switch states: 0 or 1.
  uint8_t switch2 = 0;
  uint8_t switch3 = 0;
  uint8_t switch4 = 0;
  float temperatureC = 0; // Sensor readings are supplied by YOUR sensor code.
  float pressureHpa = 0;
  float accelerationX = 0; // Acceleration in g.
  float accelerationY = 0;
  float accelerationZ = 0;
  float gyroX = 0; // Angular rate in degrees per second, not an angle.
  float gyroY = 0;
  float gyroZ = 0;
  float magneticX = 0; // Magnetic field in microtesla, if your sensor code provides it.
  float magneticY = 0;
  float magneticZ = 0;
};

// Internal details stay in this namespace. Main code only uses the public functions below.
namespace Detail {
inline constexpr uint8_t CHANNEL = 6; // Both boards must use this channel.
inline constexpr uint8_t BROADCAST[6] = {255, 255, 255, 255, 255, 255};

// A small header identifies packets from this example and the sending board's role.
struct RadioPacket {
  uint16_t signature = 0xD641;
  uint8_t version = 1; // Change this on BOTH boards if you change DataPacket.
  uint8_t sender = 0;
  DataPacket data;
};

// Store the arrival time alongside the data, not the time main code finally reads it.
struct ReceivedPacket {
  DataPacket data;
  uint32_t arrivedAt;
};

// Catch accidental layout changes. Both ESP32 boards use 32-bit floats.
static_assert(sizeof(DataPacket) == 56, "Update the packet layout on both boards");
static_assert(sizeof(RadioPacket) == 60, "Unexpected radio packet layout");
static_assert(offsetof(RadioPacket, data) == 4, "Unexpected data offset");

inline QueueHandle_t inbox = nullptr; // One-packet mailbox shared with the Wi-Fi callback.
inline Role localRole = Role::Transmitter;
inline bool started = false;
inline bool receivedOnce = false;
inline uint32_t lastReceivedAt = 0;

// ESP-NOW calls this automatically from the Wi-Fi task. Do not put servo/sensor code here.
inline void onReceive(const esp_now_recv_info_t *info, const uint8_t *bytes, int length) {
  if (!info || !bytes || length != sizeof(RadioPacket)) return; // Reject wrong-sized data.
  RadioPacket packet;
  std::memcpy(&packet, bytes, sizeof(packet)); // Copy bytes before examining the fields.
  if (packet.signature != 0xD641 || packet.version != 1) return;
  const uint8_t expectedRole = localRole == Role::Transmitter ? 2 : 1;
  if (packet.sender != expectedRole) return; // Only accept the opposite role.
  ReceivedPacket received = {packet.data, millis()};
  xQueueOverwrite(inbox, &received); // Keep the latest packet; queue access is thread safe.
}
} // namespace Detail

// Call once in setup(). Returns false if network setup fails.
inline bool beginCommunication(Role role) {
  using namespace Detail;
  if (started || inbox) return false; // This example starts communication once per boot.
  localRole = role;
  inbox = xQueueCreate(1, sizeof(ReceivedPacket)); // Allocate the one-packet mailbox.
  if (!inbox) return false;

  // Station mode enables the radio without joining a router or creating a web access point.
  if (!WiFi.mode(WIFI_STA)) {
    vQueueDelete(inbox); inbox = nullptr;
    return false;
  }
  WiFi.disconnect(); // Do not join a saved Wi-Fi network on a different channel.
  WiFi.setSleep(false); // Disable radio power saving for this demo.
  if (esp_wifi_set_channel(CHANNEL, WIFI_SECOND_CHAN_NONE) != ESP_OK ||
      esp_now_init() != ESP_OK) {
    vQueueDelete(inbox); inbox = nullptr;
    return false;
  }

  // Register broadcast so sendData() needs no individual receiver MAC address.
  esp_now_peer_info_t peer = {};
  std::memcpy(peer.peer_addr, BROADCAST, sizeof(BROADCAST));
  peer.channel = CHANNEL;
  peer.ifidx = WIFI_IF_STA;
  peer.encrypt = false; // Broadcast is unencrypted and is not exclusive pairing.
  if (esp_now_add_peer(&peer) != ESP_OK ||
      esp_now_register_recv_cb(onReceive) != ESP_OK) {
    esp_now_deinit();
    vQueueDelete(inbox); inbox = nullptr;
    return false;
  }
  started = true;
  return true;
}

// Call from loop() with the values you want to send. True means queued, NOT confirmed delivery.
// Send periodically (the examples use 100 ms), rather than on every fast pass through loop().
inline bool sendData(const DataPacket &outgoing) {
  if (!Detail::started) return false;
  Detail::RadioPacket packet;
  packet.sender = static_cast<uint8_t>(Detail::localRole);
  packet.data = outgoing;
  return esp_now_send(Detail::BROADCAST, reinterpret_cast<const uint8_t *>(&packet),
                      sizeof(packet)) == ESP_OK;
}

// Call regularly from loop(). True means incoming was updated with a new packet.
// If nothing new arrived, returns false immediately and leaves incoming unchanged.
inline bool receiveData(DataPacket &incoming) {
  if (!Detail::started) return false;
  Detail::ReceivedPacket received;
  if (xQueueReceive(Detail::inbox, &received, 0) != pdTRUE) return false;
  incoming = received.data; // Your main code now owns a consistent copy of all values.
  Detail::lastReceivedAt = received.arrivedAt;
  Detail::receivedOnce = true;
  return true;
}

Void CommunicationInat(){
  if (!beginCommunication(Role::FlightController)) { // One call starts ESP-NOW.
    Serial.println("Communication setup failed.");
    while (true) delay(1000); // Stop if setup failed.
  }
  Serial.println("Flight controller ready.");
  LeftAileron.attach(4);   //attaches the respective pin to the servo objects
  RightAileron.attach(6);
  Elevator.attach(7);
  ESC.attach(10);
}

// Call AFTER receiveData(). False means no packet yet, or the latest one is too old.
// This reports freshness only; your own main logic decides what to do when stale.
inline bool communicationFresh(uint32_t timeoutMs = 500) {
  return Detail::receivedOnce && millis() - Detail::lastReceivedAt < timeoutMs;
}
} // namespace Communication
