#include <Geode/Geode.hpp>
#include <dyce.replaybot-api/include/ReplayBotAPI.hpp>

using namespace geode::prelude;

$on_mod(Loaded) {
    log::info("Replay Bot loaded.");

    // Confirm the required ReplayBot API is linked and callable.
    // The API currently reports no capture backend until one is implemented.
    auto capabilities = replaybot::api::getCapabilities();
    if (capabilities.isOk()) {
        auto const& supported = capabilities.unwrap();
        log::info(
            "ReplayBot API connected. Video: {}, game audio: {}, rolling buffer: {}, clip export: {}.",
            supported.videoCapture,
            supported.gameAudioCapture,
            supported.rollingBuffer,
            supported.clipExport
        );
    } else {
        log::warn("ReplayBot API capability query failed.");
    }
}
