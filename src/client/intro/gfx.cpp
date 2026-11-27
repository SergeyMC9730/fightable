
//          Sergei Baigerov 2024 - 2025.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "fightable/sound_engine.h"
#include <cstring>
#include <fightable/intro.h>
#include <fightable/sound_library.h>
#include <fightable/state.h>

#include <array>
#include <string>
#include <vector>
#include <stdlib.h>

class fintro_shaker_base {
public:
    virtual void update() = 0;
};

template <int rows_to_check, int check_offset>
class fintro_shaker : public fintro_shaker_base {
protected:
    std::array<bool, rows_to_check + check_offset + 1> _shake_lock = {};
    std::vector<std::string> _valid_instruments = {};
    int _check_offset = 0;
    float _shake_level = 1.f;
public:
    ~fintro_shaker() {}
    fintro_shaker(const std::vector<std::string> &valid_instruments) {
        _valid_instruments = valid_instruments;
        _check_offset = check_offset;

        _shake_lock.fill(false);
    }

    std::string get_shake_locks() {
        std::string res = "";

        for (int i = 0; i < _shake_lock.size(); i++) {
            res += std::to_string(_shake_lock[i]) + " ";
        }

        if (res.size() > 0) {
            res.pop_back();
        }

        return res;
    }

    void update() override {
        // std::string rows = get_shake_locks();

        // TraceLog(LOG_INFO, "rows: %s", rows.c_str());

        for (int i = _check_offset; i < _shake_lock.size(); i++) {
            const char* rowc = _fAudioGetChannelRow(&__state.sound_engine, i);

            if (!rowc) {
                TraceLog(LOG_ERROR, "Pattern row at channel %d is null!", i);
                continue;
            }

            std::string row = rowc;
            free((void *)rowc);

            bool should_shake = false;

            for (std::string& instrument : _valid_instruments) {
                should_shake |= (row.find(instrument) != std::string::npos);
            }

            // __state.sound_engine._row--;
            // const char* rowc_1 = _fAudioGetDbg(&__state.sound_engine, i);
            // __state.sound_engine._row++;
            // const char* rowc_2 = _fAudioGetDbg(&__state.sound_engine, i);

            // if (strcmp(rowc_1, rowc_2) != 0) {
            //     TraceLog(LOG_INFO, "Data at %d -> %s", i, row.c_str());
            // }

            // free((void *)rowc_1);
            // free((void *)rowc_2);

            if (should_shake) {
                if (!_shake_lock[i]) {
                    if (!__state.sound_engine.do_not_shake) {
                        _fGfxShake(&__state.gfx, _shake_level);
                    }
                    _shake_lock[i] = 1;
                }
            }
            else {
                _shake_lock[i] = 0;
            }
        }
    }
};

class fintro_ed0_shaker : public fintro_shaker<1, 5> {
public:
    fintro_ed0_shaker() : fintro_shaker({ "0D", "14" }) {}
};
class fintro_ed1_shaker : public fintro_shaker<4, 0> {
public:
    fintro_ed1_shaker() : fintro_shaker({ "08" }) {}
};
class fintro_ed2_shaker : public fintro_shaker<10, 1> {
public:
    fintro_ed2_shaker() : fintro_shaker({ "12", "04" }) {_shake_level = 1.1f;}
};

static fintro_shaker_base*  __current_shaker = nullptr;
bool                        __shaker_enabled = true;

void _fIntroProcessGfx() {
    if (__current_shaker != nullptr && __shaker_enabled) {
        __current_shaker->update();
    }
}

void _fIntroGfxInit() {
// #if defined(TARGET_UNIX) && !defined(TARGET_LINUX)
//     #pragma message("illegal instruction while executing shake code. ignoring this effect")
//     // return;
// #endif

    if (__current_shaker) {
        delete __current_shaker;
    }

    switch (__state.song_id) {
    case MUS_ENDLESS_DREAM: {
        __current_shaker = new fintro_ed0_shaker();
        break;
    }
    case MUS_ELECTRIC_DRUG: {
        __current_shaker = new fintro_ed1_shaker();
        break;
    }
    case MUS_CELESTIAL_FANTASIA: {
        __current_shaker = new fintro_ed2_shaker();
        break;
    }
    }
}

void _fIntroGfxEnable() {
    __shaker_enabled = true;
}
void _fIntroGfxDisable() {
    __shaker_enabled = false;
}
