/*
 * wmotion-render: structured log. Skottie's messages keep their JSON fragment; the shared runtime's
 * messages and the tool's own findings are entries with source "tool".
 */

#ifndef WMOTION_RENDER_HOST_LOG_H
#define WMOTION_RENDER_HOST_LOG_H

#include "skottie_player/wmotion_core/Log.h"

#include <string>
#include <vector>

namespace wmr {

struct LogEntry {
    std::string fLevel;    // "error" or "warning"
    std::string fSource;   // "skottie" or "tool"
    std::string fMessage;
    bool        fHasDetail = false;
    std::string fDetail;
    int         fCount = 1;
};

class HostLog final : public wmotion::LogSink {
public:
    void onSkottie(skottie::Logger::Level level, const char message[], const char* json) override;
    void onRuntime(const char message[]) override;

    void tool(const std::string& message);

    // In emission order, identical consecutive messages folded into one entry with a count.
    const std::vector<LogEntry>& entries() const { return fEntries; }

    size_t countFrom(const char* source) const;

private:
    void add(LogEntry entry);

    std::vector<LogEntry> fEntries;
};

}  // namespace wmr

#endif  // WMOTION_RENDER_HOST_LOG_H
