#pragma once
#include "core/Types.hpp"
#include <cstdint>
#include <cstddef>
// DualSense HID report parsing and checksum, kept free of SDL so it can be unit tested.
namespace cp::dualsense {
// Decodes a USB (0x01, 64 bytes), Bluetooth full (0x31, 78 bytes) or Bluetooth simple (0x01, 10 bytes) input report.
bool parseInputReport(const uint8_t* buf,int n,ControllerState& s);
// CRC-32 (IEEE, reflected) without the final inversion, as used for Bluetooth output reports.
uint32_t crc32(const uint8_t* data,std::size_t len,uint32_t seed=0xFFFFFFFFu);
}
