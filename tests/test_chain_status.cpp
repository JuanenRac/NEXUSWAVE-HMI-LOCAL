// NEXUSWAVE-HMI-LOCAL - tests of the chain status model.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <cstdio>
#include <cstring>

#include "../core/chain_status.hpp"

using nexuswave::ChainStatus;
using nexuswave::ChainViewConfig;
using nexuswave::Health;
using nexuswave::StageView;

static int failures = 0;
#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            std::printf("FAIL line %d: %s\n", __LINE__, #condition); \
            ++failures; \
        } \
    } while (false)

int main() {
    ChainViewConfig config;
    config.stale_after_ms = 1000;

    {  // nothing reported yet
        ChainStatus chain(3, config);
        CHECK(chain.stage(0, 0) == StageView::kNoData);
        CHECK(chain.overall(0) == StageView::kNoData);
    }
    {  // all ok, then one degraded, then one fault
        ChainStatus chain(3, config);
        for (std::size_t i = 0; i < 3; ++i) CHECK(chain.report(i, Health::kOk, 100));
        CHECK(chain.overall(200) == StageView::kOk);
        chain.report(1, Health::kDegraded, 200);
        CHECK(chain.overall(300) == StageView::kDegraded);
        chain.report(2, Health::kFault, 300);
        CHECK(chain.overall(400) == StageView::kFault);
        CHECK(chain.stage(2, 400) == StageView::kFault);
    }
    {  // staleness boundary: exactly the window is still current, one more millisecond is not
        ChainStatus chain(1, config);
        chain.report(0, Health::kOk, 100);
        CHECK(chain.stage(0, 1100) == StageView::kOk);
        CHECK(chain.stage(0, 1101) == StageView::kNoData);
    }
    {  // a missing stage stops the chain from showing ok, but never hides a fault
        ChainStatus chain(2, config);
        chain.report(0, Health::kOk, 0);
        CHECK(chain.overall(10) == StageView::kDegraded);
        chain.report(0, Health::kFault, 20);
        CHECK(chain.overall(30) == StageView::kFault);
    }
    {  // a stale ok does not hide a fresh fault elsewhere; time going backwards is not stale
        ChainStatus chain(2, config);
        chain.report(0, Health::kOk, 0);
        chain.report(1, Health::kFault, 5000);
        CHECK(chain.stage(0, 5000) == StageView::kNoData);
        CHECK(chain.overall(5000) == StageView::kFault);
        CHECK(chain.stage(1, 4000) == StageView::kFault);
    }
    {  // limits
        ChainStatus chain(100, config);
        CHECK(chain.stages() == nexuswave::kMaxChainStages);
        CHECK(!chain.report(nexuswave::kMaxChainStages, Health::kOk, 0));
        CHECK(chain.stage(nexuswave::kMaxChainStages, 0) == StageView::kNoData);
        ChainStatus empty(0, config);
        CHECK(empty.overall(0) == StageView::kNoData);
    }
    {  // names and default
        CHECK(std::strcmp(nexuswave::stage_view_name(StageView::kNoData), "no_data") == 0);
        CHECK(std::strcmp(nexuswave::stage_view_name(StageView::kFault), "fault") == 0);
        CHECK(ChainViewConfig().stale_after_ms == 5000);
    }

    std::printf("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
