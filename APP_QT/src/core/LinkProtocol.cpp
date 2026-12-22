#include "LinkProtocol.h"

namespace LinkProtocol {

bool isEsp32Port(bool hasIds, uint16_t vid, uint16_t pid)
{
    return hasIds && vid == CP2102_VID && pid == CP2102_PID;
}

std::vector<std::string> LineFramer::feed(const char* data, size_t len)
{
    std::vector<std::string> out;
    for (size_t i = 0; i < len; ++i) {
        char c = data[i];
        if (c == '\n') {
            if (!dropping_) {
                while (!buf_.empty() && (buf_[buf_.size() - 1] == '\r' || buf_[buf_.size() - 1] == ' ')) buf_.erase(buf_.size() - 1);
                if (!buf_.empty()) out.push_back(buf_);
            }
            buf_.clear();
            dropping_ = false;
        } else if (!dropping_) {
            if (buf_.size() >= max_) { buf_.clear(); dropping_ = true; ++dropped_; }
            else buf_.push_back(c);
        }
    }
    return out;
}

} // namespace LinkProtocol
