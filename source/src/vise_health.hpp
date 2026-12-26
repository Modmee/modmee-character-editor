// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <atomic>
#include <cstdint>
#include <ostream>
#include <vise.hpp>

namespace modmee::compat {
// Local diagnostics only. Never copy arguments, results, host messages or addresses.
// A successful native call touches no counters. A missing optional native is not a fault.
struct NativeHealth {
    std::atomic<uint64_t> missing{}, unavailable{}, internal{}, other{}, first_internal{};
    vise_status_t observe(uint64_t hash, vise_status_t status) noexcept {
        if (status == VISE_OK) return status;
        if (status == VISE_ERR_INTERNAL) {
            if (internal.fetch_add(1, std::memory_order_relaxed) == 0)
                first_internal.store(hash, std::memory_order_relaxed);
        } else if (status == VISE_ERR_NOT_FOUND || status == VISE_ERR_NOT_SUPPORTED)
            missing.fetch_add(1, std::memory_order_relaxed);
        else if (status == VISE_ERR_UNAVAILABLE)
            unavailable.fetch_add(1, std::memory_order_relaxed);
        else
            other.fetch_add(1, std::memory_order_relaxed);
        return status;
    }
    void report(std::ostream& out, const vise_host_api_v1* host) const {
        out << "VISE SDK ABI " << VISE_ABI_MAJOR << '.' << VISE_ABI_MINOR;
        if (host && host->size >= 8)
            out << ", host ABI " << host->abi_major << '.' << host->abi_minor << " (" << host->size << " bytes)";
        out << "\nEditor native calls since core load: missing/unsupported " << missing.load()
            << ", unavailable " << unavailable.load() << ", internal " << internal.load() << ", other errors " << other.load();
        if (auto id = first_internal.load())
            out << ", first internal native 0x" << std::hex << id << std::dec;
        out << '\n';
    }
};

// Only the automatic library inventory waits after a negative hooks probe.
// Never cache permission to touch a model. Interactive requests check immediately.
struct InventoryHooks {
    double retry_at = 0;
    template<class Probe> bool ready(double now, Probe probe) {
        if (now < retry_at) return false;
        if (probe()) return true;
        retry_at = now + 1.0;
        return false;
    }
};
}
