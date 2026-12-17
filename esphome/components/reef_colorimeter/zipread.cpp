#include "zipread.h"

#include <cstring>

#if defined(ARDUINO) || defined(ESP_PLATFORM)
#if __has_include("rom/miniz.h")
#include "rom/miniz.h"
#elif __has_include("esp32s3/rom/miniz.h")
#include "esp32s3/rom/miniz.h"
#else
#include "miniz.h"
#endif
#else
#include <zlib.h>
#endif

namespace colorcore {

namespace {

uint16_t le16(const uint8_t *p) { return static_cast<uint16_t>(p[0] | (p[1] << 8)); }
uint32_t le32(const uint8_t *p) {
  return static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8) | (static_cast<uint32_t>(p[2]) << 16) |
         (static_cast<uint32_t>(p[3]) << 24);
}

constexpr uint32_t kEocd = 0x06054b50;
constexpr uint32_t kCentral = 0x02014b50;
constexpr uint32_t kLocal = 0x04034b50;

}  // namespace

bool zip_find(const uint8_t *zip, size_t len, const char *name, ZipFile &out) {
  if (!zip || len < 22) return false;
  // End of central directory: last 22 bytes plus a comment of up to 64 KiB
  size_t eocd = len - 22;
  const size_t stop = len > 22 + 0xffff ? len - 22 - 0xffff : 0;
  while (le32(zip + eocd) != kEocd) {
    if (eocd == stop) return false;
    --eocd;
  }
  const uint16_t count = le16(zip + eocd + 10);
  size_t pos = le32(zip + eocd + 16);
  const size_t name_len = std::strlen(name);
  for (uint16_t i = 0; i < count; ++i) {
    if (pos + 46 > len || le32(zip + pos) != kCentral) return false;
    const uint16_t method = le16(zip + pos + 10);
    const uint32_t csize = le32(zip + pos + 20);
    const uint32_t usize = le32(zip + pos + 24);
    const uint16_t n = le16(zip + pos + 28);
    const uint16_t extra = le16(zip + pos + 30);
    const uint16_t comment = le16(zip + pos + 32);
    const uint32_t local = le32(zip + pos + 42);
    if (pos + 46 + n > len) return false;
    if (n == name_len && std::memcmp(zip + pos + 46, name, n) == 0) {
      if (local + 30 > len || le32(zip + local) != kLocal) return false;
      const size_t data = local + 30 + le16(zip + local + 26) + le16(zip + local + 28);
      if (data + csize > len) return false;
      out.method = method;
      out.compressed = csize;
      out.uncompressed = usize;
      out.data_offset = data;
      return true;
    }
    pos += 46 + n + extra + comment;
  }
  return false;
}

bool zip_extract(const uint8_t *zip, size_t len, const ZipFile &file, std::string &out, size_t max_size) {
  if (file.uncompressed > max_size || file.data_offset + file.compressed > len) return false;
  out.assign(file.uncompressed, '\0');
  if (file.uncompressed == 0) return true;
  const uint8_t *src = zip + file.data_offset;
  if (file.method == 0) {
    if (file.compressed != file.uncompressed) return false;
    std::memcpy(&out[0], src, file.uncompressed);
    return true;
  }
  if (file.method != 8) return false;
  return inflate_raw(src, file.compressed, reinterpret_cast<uint8_t *>(&out[0]), file.uncompressed);
}

#if defined(ARDUINO) || defined(ESP_PLATFORM)
bool inflate_raw(const uint8_t *src, size_t src_len, uint8_t *dst, size_t dst_len) {
  const size_t n = tinfl_decompress_mem_to_mem(dst, dst_len, src, src_len, 0);
  return n == dst_len;
}
#else
bool inflate_raw(const uint8_t *src, size_t src_len, uint8_t *dst, size_t dst_len) {
  z_stream zs{};
  if (inflateInit2(&zs, -15) != Z_OK) return false;
  zs.next_in = const_cast<Bytef *>(src);
  zs.avail_in = static_cast<uInt>(src_len);
  zs.next_out = dst;
  zs.avail_out = static_cast<uInt>(dst_len);
  const int rc = inflate(&zs, Z_FINISH);
  const bool ok = rc == Z_STREAM_END && zs.total_out == dst_len;
  inflateEnd(&zs);
  return ok;
}
#endif

}  // namespace colorcore
