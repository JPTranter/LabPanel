#pragma once


#include <string>
#include <vector>
#include <cstdio>
#include <cstdint>
#include <cstddef>

#include "esphome/core/component.h"
#include "esphome/core/log.h"

namespace esphome {
namespace sd_raw {

// Raw file storage for the LabPanel art cache: a FAT32 microSD card on the shared display SPI
// bus (CLK GPIO7, MOSI GPIO6, MISO GPIO5, CS GPIO4 - ESP32-C6 has no SDMMC host, SPI mode only).
// Files live in <mount_point>/art/ (e.g. /sd/art/2026-12-26.rgb, 320x172 RGB565 little-endian).
class SdRawComponent : public Component {
 public:
  void set_mount_point(const std::string &mp) { this->mount_point_ = mp; }
  float get_setup_priority() const override { return setup_priority::IO; }  // after the spi bus (BUS)

  void setup() override;
  void dump_config() override;
  // Log a quick filesystem self-test (stat/mkdir/fopen of /sd and /sd/art); call from on_boot.
  void self_test();

  bool ready() const { return this->mounted_; }
  bool exists(const std::string &name);
  bool save(const std::string &name, const uint8_t *data, size_t len);
  bool remove_file(const std::string &name);

  // Decode <jpg> (in art/) with the JPEGDEC library and write the 320x172 RGB565 little-endian
  // result to <rgb> (in art/). Streams MCU blocks straight to the file: no 110 kB frame buffer.
  bool import_jpeg(const std::string &jpg, const std::string &rgb);

  // Sequential read: begin_read(name) -> read_bytes(...) ... -> end_read()
  bool begin_read(const std::string &name);
  size_t read_bytes(uint8_t *dst, size_t len);
  void end_read();

  // Card usage in percent (0..100), -1 when not mounted.
  float used_pct();
  // Bytes used on the mounted card (0 when not mounted / unavailable).
  uint64_t used_bytes();
  // Size in bytes of <name> in art/, 0 when missing.
  size_t file_size(const std::string &name);
  // Delete the oldest dated files (.rgb + .jpg pairs, lexicographic = chronological) until the
  // card has at least min_free_pct percent free. Returns the number of files removed.
  int ensure_free(float min_free_pct);
  // Average colour (0-255 RGB) of a cached .rgb picture (sampled: every 4th row), for the 'art'
  // LED ambient scene. Returns false when the file is missing.
  bool avg_color(const std::string &name, uint8_t *r, uint8_t *g, uint8_t *b);

  // List the *.rgb files in art/ (names only). Returns the count.
  int list_files(std::vector<std::string> *out);
  // Pick one *.rgb name pseudo-randomly from the directory, avoiding `avoid` when there is more
  // than one file. Writes the chosen name to *out and returns 1 on success, 0 when none exists.
  int pick(int64_t seed, const std::string &avoid, std::string *out);
  int pick(int64_t seed, const std::string &avoid, const std::string &avoid2, std::string *out);

 protected:
  std::string dir_() const { return this->mount_point_ + "/art"; }
  std::string path_(const std::string &name) const { return this->dir_() + "/" + name; }
  bool ensure_dir_();

  std::string mount_point_{"/sd"};
  bool mounted_{false};
  FILE *fp_{nullptr};
};

}  // namespace sd_raw
}  // namespace esphome
