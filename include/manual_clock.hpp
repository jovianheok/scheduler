#pragma once

class ManualClock {
public:
    int now_ms() const {
        return current_ms_;
    }

    bool advance_to(int target_ms) {
        if (target_ms < current_ms_) {
            return false;
        }

        current_ms_ = target_ms;
        return true;
    }

private:
    int current_ms_ = 0;
};
