// Minimal reader for the entry archives of reeftech-catalog releases:
// finds one file in a zip held in memory and inflates it.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace colorcore {

struct ZipFile {
  uint16_t method = 0;          // 0 stored, 8 deflate
  uint32_t compressed = 0;
  uint32_t uncompressed = 0;
  size_t data_offset = 0;       // first byte of the (compressed) data
};

// Looks the file up in the central directory. False when absent or malformed.
bool zip_find(const uint8_t *zip, size_t len, const char *name, ZipFile &out);

// Extracts a file found by zip_find. False on a corrupt archive or an
// unsupported method. max_size protects the heap of a small device.
bool zip_extract(const uint8_t *zip, size_t len, const ZipFile &file, std::string &out,
                 size_t max_size = 256 * 1024);

// Raw deflate (no zlib header). Implemented with zlib on a computer and with
// the miniz inflater in the ROM of the ESP32.
bool inflate_raw(const uint8_t *src, size_t src_len, uint8_t *dst, size_t dst_len);

}  // namespace colorcore
