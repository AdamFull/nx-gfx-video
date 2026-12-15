#pragma once

#include "framework/nxtest.h"
#include "nx/gfx/device.h"

#include <utility>

namespace nx::gfx::test {

/// A test's device: made by init(), freed by shutdown() or with the owner,
/// and usable wherever an nx::gfx::device is. Only use it after init()
/// succeeded.
class OwnedDevice {
public:
  OwnedDevice() = default;
  ~OwnedDevice() { shutdown(); }

  OwnedDevice(const OwnedDevice &) = delete;
  OwnedDevice &operator=(const OwnedDevice &) = delete;

  [[nodiscard]] bool init(const nx::gfx::device_desc &desc) {
    shutdown();
    auto made = nx::gfx::create_device(desc);
    if (!made) {
      m_error = made.error();
      return false;
    }
    m_device = made.value();
    return true;
  }

  void shutdown() noexcept {
    nx::gfx::destroy_device(std::exchange(m_device, nullptr));
  }

  [[nodiscard]] const nx::gfx::device_init_error &error() const noexcept {
    return m_error;
  }

  operator nx::gfx::device &() const noexcept { return *m_device; }
  [[nodiscard]] nx::gfx::device *get() const noexcept { return m_device; }

private:
  nx::gfx::device *m_device = nullptr;
  nx::gfx::device_init_error m_error;
};

/// Whether this machine has no GPU a test can use, the one reason a GPU
/// case may skip. A device that exists but fails to start is no reason.
[[nodiscard]] inline bool gpu_absent() {
  static const bool absent = [] {
    auto made =
        nx::gfx::create_device({.application_name = "nx gfx device probe"});
    if (made) {
      nx::gfx::destroy_device(made.value());
      return false;
    }
    return made.error().report.failure == device_init_failure::Unsupported;
  }();
  return absent;
}

} // namespace nx::gfx::test

/// A GPU case whose fixture did not come up: a skip on a machine with no
/// usable GPU, a failure on one that has it.
#define SKIP_NO_DEVICE()                                                       \
  SKIP_UNAVAILABLE(::nx::gfx::test::gpu_absent(), "no usable device")
