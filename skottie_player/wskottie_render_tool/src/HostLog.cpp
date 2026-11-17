#include "skottie_player/wskottie_render_tool/src/HostLog.h"

namespace wmr {

void HostLog::onSkottie(skottie::Logger::Level level, const char message[], const char* json) {
    LogEntry entry;
    entry.fLevel = level == skottie::Logger::Level::kError ? "error" : "warning";
    entry.fSource = "skottie";
    entry.fMessage = message ? message : "";
    if (json) {
        entry.fHasDetail = true;
        entry.fDetail = json;
    }
    this->add(std::move(entry));
}

void HostLog::onRuntime(const char message[]) { this->tool(message ? message : ""); }

void HostLog::tool(const std::string& message) {
    LogEntry entry;
    entry.fLevel = "warning";
    entry.fSource = "tool";
    entry.fMessage = message;
    this->add(std::move(entry));
}

void HostLog::add(LogEntry entry) {
    if (!fEntries.empty()) {
        LogEntry& last = fEntries.back();
        if (last.fLevel == entry.fLevel && last.fSource == entry.fSource &&
            last.fMessage == entry.fMessage && last.fHasDetail == entry.fHasDetail &&
            last.fDetail == entry.fDetail) {
            ++last.fCount;
            return;
        }
    }
    fEntries.push_back(std::move(entry));
}

size_t HostLog::countFrom(const char* source) const {
    size_t count = 0;
    for (const LogEntry& entry : fEntries) {
        if (entry.fSource == source) ++count;
    }
    return count;
}

}  // namespace wmr
