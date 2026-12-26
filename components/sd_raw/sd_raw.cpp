#include "sd_raw.h"

#include <cstring>
#include <algorithm>
#include <cerrno>
#include <dirent.h>
#include <sys/stat.h>

#include "esp_vfs_fat.h"
#include "driver/sdspi_host.h"
#include "driver/spi_common.h"
#include "sdmmc_cmd.h"
#include <JPEGDEC.h>

namespace esphome {
namespace sd_raw {

static const char *const TAG = "sd_raw";

static constexpr int ART_W = 320;
static constexpr int ART_H = 172;
static constexpr size_t ART_RAW_BYTES = (size_t) ART_W * ART_H * 2;

// JPEGDEC block callback: write each decoded MCU block at its position in the output .rgb file.
static FILE *g_jpeg_out = nullptr;
static bool g_jpeg_err = false;
static int jpeg_draw_cb(JPEGDRAW *pDraw) {
  if (g_jpeg_out == nullptr)
    return 0;
  if (pDraw->iBpp != 16) {
    g_jpeg_err = true;
    return 0;
  }
  for (int r = 0; r < pDraw->iHeight; r++) {
    long off = (long) ((pDraw->y + r) * ART_W + pDraw->x) * 2;
    if (fseek(g_jpeg_out, off, SEEK_SET) != 0 || fwrite(pDraw->pPixels + r * pDraw->iWidth, 2, pDraw->iWidthUsed, g_jpeg_out) == 0) {
      g_jpeg_err = true;
      return 0;
    }
  }
  return 1;
}

// The TF slot shares the display SPI bus. These pins are fixed by the Waveshare board.
static constexpr int PIN_CLK = 7;
static constexpr int PIN_MOSI = 6;
static constexpr int PIN_MISO = 5;
static constexpr int PIN_CS = 4;
// SPI2_HOST is the general-purpose SPI host the display spi: component uses on the ESP32-C6.
static constexpr spi_host_device_t SD_SPI_HOST = SPI2_HOST;

void SdRawComponent::setup() {
  sdmmc_host_t host = SDSPI_HOST_DEFAULT();
  host.slot = SD_SPI_HOST;
  host.max_freq_khz = 20000;

  sdspi_device_config_t slot = SDSPI_DEVICE_CONFIG_DEFAULT();
  slot.host_id = SD_SPI_HOST;
  slot.gpio_cs = static_cast<gpio_num_t>(PIN_CS);

  esp_vfs_fat_mount_config_t mcfg = {};
  mcfg.format_if_mount_failed = false;
  mcfg.max_files = 4;
  mcfg.allocation_unit_size = 16 * 1024;

  sdmmc_card_t *card = nullptr;
  esp_err_t err = esp_vfs_fat_sdspi_mount(this->mount_point_.c_str(), &host, &slot, &mcfg, &card);
  if (err != ESP_OK) {
    ESP_LOGW(TAG, "SD mount failed at %s (err 0x%x) - art cache disabled", this->mount_point_.c_str(), (unsigned) err);
    // undo a partial mount so a later attempt/other code sees a clean state
    esp_vfs_fat_sdcard_unmount(this->mount_point_.c_str(), card);
    this->mounted_ = false;
    return;
  }
  this->mounted_ = true;
  if (card != nullptr) {
    ESP_LOGI(TAG, "SD mounted at %s: %s, %llu MB, bus %d kHz", this->mount_point_.c_str(), card->cid.name,
             (unsigned long long) card->csd.capacity / 2 / 1024, card->host.max_freq_khz);
  }
  this->ensure_dir_();
  if (this->mounted_) {
    // self-test: directory + a short test file, logged so a read-only / LFN problem is obvious
    ESP_LOGI(TAG, "art dir present: %d, used %.1f%%", (int) this->ensure_dir_(), this->used_pct());
    FILE *tf = fopen("/sd/LPTEST.TXT", "wb");
    if (tf != nullptr) {
      fwrite("ok", 1, 2, tf);
      fclose(tf);
      ESP_LOGI(TAG, "root write test: ok");
      ::remove("/sd/LPTEST.TXT");
    } else {
      ESP_LOGW(TAG, "root write test: FAILED errno %d", errno);
    }
  }
}

void SdRawComponent::self_test() {
  ESP_LOGI(TAG, "self_test: mounted=%d used=%.1f%%", (int) this->mounted_, this->used_pct());
  struct stat st;
  int rs = stat("/sd", &st);
  int es = errno;
  ESP_LOGI(TAG, "self_test: stat /sd -> %d (errno %d)", rs, es);
  rs = stat("/sd/art", &st);
  es = errno;
  ESP_LOGI(TAG, "self_test: stat /sd/art -> %d (errno %d, isdir=%d)", rs, es, rs == 0 ? (int) S_ISDIR(st.st_mode) : -1);
  errno = 0;
  int rm = mkdir("/sd/art", 0775);
  es = errno;
  ESP_LOGI(TAG, "self_test: mkdir /sd/art -> %d (errno %d)", rm, es);
  FILE *f = fopen("/sd/T.TXT", "wb");
  es = errno;
  ESP_LOGI(TAG, "self_test: fopen /sd/T.TXT -> %s (errno %d)", f ? "ok" : "FAIL", es);
  if (f) {
    fwrite("x", 1, 1, f);
    fclose(f);
    ::remove("/sd/T.TXT");
  }
  DIR *d = opendir("/sd");
  es = errno;
  int n = 0;
  if (d) {
    struct dirent *e;
    while ((e = readdir(d)) != nullptr) {
      n++;
      if (n < 8)
        ESP_LOGI(TAG, "self_test: /sd entry '%s'", e->d_name);
    }
    closedir(d);
  }
  ESP_LOGI(TAG, "self_test: opendir /sd -> %s, %d entries, errno %d", d ? "ok" : "FAIL", n, es);
}

bool SdRawComponent::ensure_dir_() {
  if (!this->mounted_)
    return false;
  const std::string d = this->dir_();
  if (mkdir(d.c_str(), 0775) == 0)
    return true;
  int e = errno;
  struct stat st;
  bool isdir = stat(d.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
  if (!isdir)
    ESP_LOGW(TAG, "ensure_dir_: mkdir %s failed errno %d, stat isdir=%d", d.c_str(), e, (int) isdir);
  return isdir;
}

void SdRawComponent::dump_config() {
  ESP_LOGCONFIG(TAG, "SD raw art cache:");
  ESP_LOGCONFIG(TAG, "  mount point: %s", this->mount_point_.c_str());
  ESP_LOGCONFIG(TAG, "  mounted: %s", this->mounted_ ? "yes" : "no");
  ESP_LOGCONFIG(TAG, "  pins: clk %d, mosi %d, miso %d, cs %d (shared display bus)", PIN_CLK, PIN_MOSI, PIN_MISO, PIN_CS);
}

bool SdRawComponent::exists(const std::string &name) {
  if (!this->mounted_)
    return false;
  struct stat st;
  return stat(this->path_(name).c_str(), &st) == 0 && st.st_size > 0;
}

bool SdRawComponent::save(const std::string &name, const uint8_t *data, size_t len) {
  if (!this->ensure_dir_())
    return false;
  const std::string p = this->path_(name);
  FILE *f = fopen(p.c_str(), "wb");
  if (f == nullptr) {
    ESP_LOGW(TAG, "open for write failed: %s", p.c_str());
    return false;
  }
  size_t w = fwrite(data, 1, len, f);
  fclose(f);
  if (w != len) {
    ESP_LOGW(TAG, "short write %u/%u: %s", (unsigned) w, (unsigned) len, p.c_str());
    return false;
  }
  ESP_LOGI(TAG, "saved %s (%u bytes)", p.c_str(), (unsigned) len);
  return true;
}

bool SdRawComponent::remove_file(const std::string &name) {
  if (!this->mounted_)
    return false;
  return ::remove(this->path_(name).c_str()) == 0;
}

bool SdRawComponent::import_jpeg(const std::string &jpg, const std::string &rgb) {
  if (!this->ensure_dir_())
    return false;
  FILE *f = fopen(this->path_(jpg).c_str(), "rb");
  if (f == nullptr) {
    ESP_LOGW(TAG, "import_jpeg: cannot open %s", this->path_(jpg).c_str());
    return false;
  }
  fseek(f, 0, SEEK_END);
  long sz = ftell(f);
  fseek(f, 0, SEEK_SET);
  if (sz <= 0 || sz > 200000) {
    ESP_LOGW(TAG, "import_jpeg: bad size %ld for %s", sz, jpg.c_str());
    fclose(f);
    return false;
  }
  uint8_t *data = (uint8_t *) malloc((size_t) sz);
  if (data == nullptr) {
    ESP_LOGW(TAG, "import_jpeg: no memory for %ld bytes", sz);
    fclose(f);
    return false;
  }
  size_t got = fread(data, 1, (size_t) sz, f);
  fclose(f);
  if (got != (size_t) sz) {
    free(data);
    return false;
  }
  FILE *o = fopen(this->path_(rgb).c_str(), "wb");
  if (o == nullptr) {
    free(data);
    ESP_LOGW(TAG, "import_jpeg: cannot create %s", this->path_(rgb).c_str());
    return false;
  }
  // pre-size the file so every MCU block lands inside it
  uint8_t zero[ART_W * 2] = {0};
  for (int y = 0; y < ART_H; y++)
    fwrite(zero, 1, sizeof(zero), o);
  g_jpeg_out = o;
  g_jpeg_err = false;
  JPEGDEC *jpeg = new JPEGDEC();
  bool ok = false;
  if (jpeg->openRAM(data, (int) sz, jpeg_draw_cb)) {
    jpeg->setPixelType(RGB565_LITTLE_ENDIAN);
    int rc = jpeg->decode(0, 0, 0);
    ok = (rc == 1) && !g_jpeg_err;
    if (!ok)
      ESP_LOGW(TAG, "import_jpeg: decode rc=%d err=%d (%s)", rc, g_jpeg_err ? 1 : 0, jpg.c_str());
    jpeg->close();
  } else {
    ESP_LOGW(TAG, "import_jpeg: openRAM failed (%s)", jpg.c_str());
  }
  delete jpeg;
  g_jpeg_out = nullptr;
  fclose(o);
  free(data);
  if (!ok) {
    ::remove(this->path_(rgb).c_str());
    return false;
  }
  ESP_LOGI(TAG, "imported %s -> %s (%ld -> %u bytes)", jpg.c_str(), rgb.c_str(), sz, (unsigned) ART_RAW_BYTES);
  return true;
}

bool SdRawComponent::begin_read(const std::string &name) {
  this->end_read();
  if (!this->mounted_)
    return false;
  this->fp_ = fopen(this->path_(name).c_str(), "rb");
  if (this->fp_ == nullptr)
    ESP_LOGW(TAG, "open for read failed: %s", this->path_(name).c_str());
  return this->fp_ != nullptr;
}

size_t SdRawComponent::read_bytes(uint8_t *dst, size_t len) {
  if (this->fp_ == nullptr)
    return 0;
  return fread(dst, 1, len, this->fp_);
}

void SdRawComponent::end_read() {
  if (this->fp_ != nullptr) {
    fclose(this->fp_);
    this->fp_ = nullptr;
  }
}

int SdRawComponent::list_files(std::vector<std::string> *out) {
  out->clear();
  if (!this->mounted_)
    return 0;
  DIR *d = opendir(this->dir_().c_str());
  if (d == nullptr)
    return 0;
  struct dirent *e;
  while ((e = readdir(d)) != nullptr) {
    const char *n = e->d_name;
    size_t l = strlen(n);
    if (l > 4 && strcmp(n + l - 4, ".rgb") == 0)
      out->emplace_back(n);
  }
  closedir(d);
  return (int) out->size();
}

float SdRawComponent::used_pct() {
  if (!this->mounted_)
    return -1.0f;
  uint64_t total = 0, freeb = 0;
  esp_err_t e = esp_vfs_fat_info(this->mount_point_.c_str(), &total, &freeb);
  if (e != ESP_OK || total == 0)
    return -1.0f;
  return 100.0f * (float) (total - freeb) / (float) total;
}

uint64_t SdRawComponent::used_bytes() {
  if (!this->mounted_)
    return 0;
  uint64_t total = 0, freeb = 0;
  if (esp_vfs_fat_info(this->mount_point_.c_str(), &total, &freeb) != ESP_OK || total < freeb)
    return 0;
  return total - freeb;
}

size_t SdRawComponent::file_size(const std::string &name) {
  if (!this->mounted_)
    return 0;
  struct stat st;
  if (stat(this->path_(name).c_str(), &st) != 0)
    return 0;
  return (size_t) st.st_size;
}

bool SdRawComponent::avg_color(const std::string &name, uint8_t *r, uint8_t *g, uint8_t *b) {
  if (!this->mounted_)
    return false;
  FILE *f = fopen(this->path_(name).c_str(), "rb");
  if (f == nullptr)
    return false;
  uint64_t sr = 0, sg = 0, sb = 0, n = 0;
  uint8_t row[320 * 2];
  for (int y = 0; y < 172; y += 4) {
    if (fseek(f, (long) y * 640, SEEK_SET) != 0 || fread(row, 1, sizeof(row), f) != sizeof(row))
      break;
    for (int x = 0; x < 320; x++) {
      uint16_t v = (uint16_t) row[x * 2] | ((uint16_t) row[x * 2 + 1] << 8);
      sr += (v >> 11) & 0x1F;
      sg += (v >> 5) & 0x3F;
      sb += v & 0x1F;
      n++;
    }
  }
  fclose(f);
  if (n == 0)
    return false;
  *r = (uint8_t) ((sr * 255 / n) / 31);
  *g = (uint8_t) ((sg * 255 / n) / 63);
  *b = (uint8_t) ((sb * 255 / n) / 31);
  return true;
}

int SdRawComponent::ensure_free(float min_free_pct) {
  if (!this->mounted_)
    return 0;
  int removed = 0;
  while (this->used_pct() > (100.0f - min_free_pct)) {
    // oldest first: list every .rgb/.jpg in art/ (dated names sort chronologically)
    std::vector<std::string> names;
    DIR *d = opendir(this->dir_().c_str());
    if (d == nullptr)
      break;
    struct dirent *e;
    while ((e = readdir(d)) != nullptr) {
      const char *n = e->d_name;
      size_t l = strlen(n);
      if ((l > 4 && strcmp(n + l - 4, ".rgb") == 0) || (l > 4 && strcmp(n + l - 4, ".jpg") == 0))
        names.emplace_back(n);
    }
    closedir(d);
    if (names.empty())
      break;
    std::sort(names.begin(), names.end());
    // remove the oldest picture as a pair (base name = name without extension)
    std::string base = names.front().substr(0, names.front().size() - 4);
    bool any = false;
    for (const char *ext : {".rgb", ".jpg"}) {
      std::string p = this->path_(base + ext);
      if (::remove(p.c_str()) == 0) {
        any = true;
        removed++;
      }
    }
    if (!any)
      break;
    ESP_LOGI(TAG, "pruned %s (used now %.1f%%)", base.c_str(), this->used_pct());
  }
  return removed;
}

int SdRawComponent::pick(int64_t seed, const std::string &avoid, std::string *out) {
  return this->pick(seed, avoid, "", out);
}

int SdRawComponent::pick(int64_t seed, const std::string &avoid, const std::string &avoid2,
                         std::string *out) {
  std::vector<std::string> files;
  int n = this->list_files(&files);
  if (n <= 0)
    return 0;
  // do not show the same picture twice in a row, or today's picture (it belongs to the final page)
  for (int pass = 0; pass < 2; pass++) {
    std::vector<std::string> kept;
    for (auto &f : files) {
      if (f == avoid || (pass == 1 && f == avoid2))
        continue;
      kept.push_back(f);
    }
    // first pass drops only avoid; if that leaves nothing, fall back to dropping nothing;
    // second pass (if it leaves something) also drops today's picture
    if (!kept.empty()) {
      files.swap(kept);
      if (pass == 1 || avoid2.empty())
        break;
    }
    if (pass == 1)
      break;
  }
  uint64_t s = (uint64_t) seed;
  s ^= s >> 33;
  s *= 0xff51afd7ed558ccdULL;
  s ^= s >> 33;
  *out = files[s % files.size()];
  return 1;
}

}  // namespace sd_raw
}  // namespace esphome
